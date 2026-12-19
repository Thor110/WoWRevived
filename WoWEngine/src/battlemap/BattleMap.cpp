#include "core/Hash.h"
#include "core/DetMath.h"
#include "core/EngineText.h"
#include "battlemap/BattleMap.h"
#include "warmap/WarMapData.h"
#include "core/Station.h"
#include "frontend/PanelLayer.h"
#include "frontend/PopupRows.h"
#include "platform/Sound.h"
#include "frontend/Canvas.h"
#include "frontend/Resources.h"
#include "core/Bytes.h"
#include "core/Random.h"
#include "core/Crumb.h"
#include "core/Fractal.h"
#include "core/MapRepairs.h"
#include <optional>
#include <SDL3/SDL.h>
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <cstdio>
#include <stdexcept>

namespace wow
{
    namespace
    {
        // 0x43FF00 (as in Combat.cpp)
        int Octagonal(int x0, int y0, int x1, int y1)
        {
            const int a = std::abs(x1 - x0), b = std::abs(y1 - y0);
            return b - (std::min(a, b) >> 1) + a;
        }

        std::vector<uint8_t> Need(Resources& res, const std::string& path)
        {
            auto data = res.LoadFile(path);
            if (!data) throw std::runtime_error("battle map: can't load " + path);
            return std::move(*data);
        }
    }

    BattleMap::BattleMap(Resources& res, const Setup& s) : Screen(Id, res, 0, 0x2F0), setup(s)
    {
        // (round 570, V034-PLAN.md 5.5 / 5.9) a larger made map: the war map's places taken out to its scale
        setup.scaleX = std::clamp(setup.scaleX, 1.0, 4.0);
        setup.scaleY = std::clamp(setup.scaleY, 1.0, 4.0);
        if (Scaled())
        {
            for (BattleGroup& g : setup.groups)
            {
                for (auto& [x, y] : g.places)
                    if (x != 0.0f || y != 0.0f) { x = float(x * setup.scaleX); y = float(y * setup.scaleY); }
                for (auto& [x, y] : g.goals)
                    if (x != 0.0f || y != 0.0f) { x = float(x * setup.scaleX); y = float(y * setup.scaleY); }
                if (g.startX || g.startY) { g.startX = OutX(g.startX); g.startY = OutY(g.startY); }
                if (g.hasLine) { g.line[0] = OutX(g.line[0]); g.line[1] = OutY(g.line[1]); g.line[2] = OutX(g.line[2]); g.line[3] = OutY(g.line[3]); }
            }
            for (auto& b : setup.brokenBridges) { b.x = OutX(b.x); b.y = OutY(b.y); }
            for (auto& f : setup.fallenScenery) { f[1] = OutX(f[1]); f[2] = OutY(f[2]); }      // (round 581)
            for (auto& m : setup.sites) { m.x = OutX(m.x); m.y = OutY(m.y); }
            SDL_Log("Battle map: a made map %.2f x %.2f its borrowed map's, the war map's places taken out to it", setup.scaleX, setup.scaleY);
        }
        viewOther = s.viewOther;
        lockstep = s.network && !s.visit;
        viewW = picW = hudW = s.viewW;
        hudHidden = s.hideHud;      // (round 551, [Modern] "Hide the HUD")
        viewH = picH = hudH = s.viewH;
        // WLandscape::CreateTerrain (0x47B900): maps\<name>, its extension swapped for .atm
        std::string base = s.mapName;
        if (auto dot = base.rfind('.'); dot != std::string::npos) base.resize(dot);
        std::vector<uint8_t> clsBytes = Need(res, "maps\\" + base + ".cls"), atmBytes = Need(res, "maps\\" + base + ".atm");
        // (round 619) the original's own mistakes in its maps put right (as the installer does to MAPS.WoW), for a
        // game folder installed before: sector 8's railway fork
        if (const std::string note = maprepairs::Repair(base + ".cls", clsBytes, atmBytes); !note.empty())
            SDL_Log("Battle map: %s", note.c_str());
        Terrain t = Terrain::Load(clsBytes, atmBytes);
        // (update 304: [Tweak] "Max Slope For Building On" and the no-build border from the settings, 0x47B4A0; the
        // engine had made every landscape with their defaults)
        // (round 373, the battle map editor) the ground as it was edited, its patches made again from its own
        if (s.editor || !s.groundEdits.empty())
        {
            editTerrain = t;
            const size_t n = size_t(t.width) * size_t(t.height), m = size_t(t.width - 1) * size_t(t.height - 1);
            if (s.groundEdits.size() >= n + m)
            {
                editGround = landmaker::GroundImage(t);
                editGroundTop = landmaker::GroundTop(t);
                editTerrain.heights.assign(s.groundEdits.begin(), s.groundEdits.begin() + std::ptrdiff_t(n));
                editTerrain.tiles.assign(s.groundEdits.begin() + std::ptrdiff_t(n), s.groundEdits.begin() + std::ptrdiff_t(n + m));
                // (round 409) the clone brush's strokes after them, if any: laid over the map's own ground again
                const uint8_t* tail = s.groundEdits.data() + n + m;
                const size_t left = s.groundEdits.size() - n - m;
                auto i32 = [&](size_t at) { return int32_t(uint32_t(tail[at]) | uint32_t(tail[at + 1]) << 8 | uint32_t(tail[at + 2]) << 16 | uint32_t(tail[at + 3]) << 24); };
                // (round 561: then the road and railway brushes' pieces, "STRP", each chunk after the one before)
                size_t at = 0;
                while (left >= at + 8)
                {
                    const size_t count = size_t(uint32_t(i32(at + 4)));
                    if (std::memcmp(tail + at, "CLON", 4) == 0)
                    {
                        size_t k = 0;
                        for (; k < count && at + 8 + (k + 1) * 20 <= left; k++)
                        {
                            std::array<int, 5> c{};
                            for (int f = 0; f < 5; f++) c[size_t(f)] = i32(at + 8 + k * 20 + size_t(f) * 4);
                            clones.push_back(c);
                        }
                        at += 8 + k * 20;
                    }
                    else if (std::memcmp(tail + at, "PATH", 4) == 0)
                    {
                        size_t p = at + 8;
                        for (size_t k = 0; k < count && p + 32 <= left; k++)
                        {
                            StripPath path;
                            path.kind = i32(p) & 1; path.curves = i32(p + 4) != 0; path.width = i32(p + 8);
                            for (int f = 0; f < 4; f++) path.source[size_t(f)] = i32(p + 12 + size_t(f) * 4);
                            const size_t n = size_t(uint32_t(i32(p + 28)));
                            p += 32;
                            for (size_t q = 0; q < n && p + 8 <= left; q++, p += 8) path.points.push_back({ i32(p), i32(p + 4) });
                            paths.push_back(std::move(path));
                        }
                        at = p;
                    }
                    else break;
                }
                if (!clones.empty() || !paths.empty())
                {
                    groundPlain = editGround;
                    for (const auto& c : clones) landmaker::CloneGround(*editGround, c[0], c[1], c[2], c[3], c[4]);
                    rowScaleForStrips = t.header[10] && t.header[9] ? double(t.header[10]) / double(t.header[9]) : 0.7071;
                    LayStrips();
                    SDL_Log("Battle map: %zu clone brush strokes and %zu roads and railways laid again", clones.size(), paths.size());
                }
                landmaker::Land l{ t.width, t.height, editTerrain.heights, editTerrain.tiles, int32_t(t.header[9]), int32_t(t.header[10]), int32_t(t.header[11]) };
                t = Terrain::Load(landmaker::WriteClsAligned(l, *editGround, editGroundTop, &t), editTerrain.tiles);
                editTerrain = t;
                SDL_Log("Battle map: the ground as edited before");
            }
        }
        // (round 561) a battle skirmish's roads= laid on its map, when the edits kept with a save haven't laid any
        if (!s.roads.empty() && paths.empty())
        {
            paths = ParseRoads(s.roads);
            if (!paths.empty())
            {
                if (editTerrain.heights.empty()) editTerrain = t;
                if (!editGround) { editGround = landmaker::GroundImage(t); editGroundTop = landmaker::GroundTop(t); }
                if (!groundPlain) groundPlain = editGround;
                rowScaleForStrips = t.header[10] && t.header[9] ? double(t.header[10]) / double(t.header[9]) : 0.7071;
                LayStrips();
                landmaker::Land l{ t.width, t.height, editTerrain.heights, editTerrain.tiles, int32_t(t.header[9]), int32_t(t.header[10]), int32_t(t.header[11]) };
                t = Terrain::Load(landmaker::WriteClsAligned(l, *editGround, editGroundTop, &t), editTerrain.tiles);
                editTerrain = t;
                SDL_Log("Battle map: %zu roads and railways from the seed line", paths.size());
            }
        }
        // (round 611, TASKLIST A6f) a made earth's railways, from its seed, toward the sectors they run to
        if (!s.railExits.empty() || !s.madeRailLines.empty()) LayMadeRails(t);
        land = Landscape::Create(t, Landscape::Tweaks{ s.maxSlope, s.noBuildBorder });
        tiles = TerrainTiles::Load(t);
        {
            Hash lh;
            lh.Bytes(t.heights.data(), t.heights.size());
            lh.Bytes(t.tiles.data(), t.tiles.size());
            landHash = lh.Value();
        }
        // the sector's Damage Layer (0x439870): with none yet, one the landscape's size (+0x24 x +0x28, 0x404F50),
        // all 0; then (0x405020) unpacked and every byte less 1000 / [BattleMap] "Damage reduction divisor" (500:
        // 2), at least 0, as the scorch. byte_4D25A0, the shym cheat, clears it first, once.
        {
            std::vector<uint8_t> d = s.damage;
            if (s.clearDamage) std::fill(d.begin(), d.end(), uint8_t(0));
            if (s.damageWidth != land.Width() || s.damageHeight != land.Height() || d.size() != size_t(land.Width()) * size_t(land.Height()))
                d.assign(size_t(land.Width()) * size_t(land.Height()), 0);
            // (round 582) with [Modern] "Scenery stays destroyed" the craters stay as deep as they were left
            const int fade = s.damageDivisor && !s.sceneryStays ? 1000 / s.damageDivisor : 0;
            for (uint8_t& b : d) b = uint8_t(std::max(0, int(b) - fade));
            land.SetScorched(std::move(d));
        }

        // The hour's light (0x47AF10 -> 0x40B030) and the shade tables (0x40B570, 0x40B6C0): the first set's letter
        // names them, L and N becoming X and Y in a Martian game
        static const float noLight[4] = { 0.9f, 0.1f, 0.75f, 0.0f };
        int angle = 90;
        const float* set = noLight;
        char letter = 'M';
        if (s.dayTime)
        {
            angle = s.dayTime->angle;
            set = s.dayTime->sets[0].f;
            if (!s.dayTime->sets[0].name.empty()) letter = s.dayTime->sets[0].name[0];
        }
        if (!s.human && letter == 'L') letter = 'X';
        if (!s.human && letter == 'N') letter = 'Y';
        std::string tail = std::to_string(s.shadeClass) + letter;
        levels = Need(res, "dat\\LANDR" + tail + ".int");
        table = ShadeTable::LoadShh(Need(res, "dat\\LANDR" + tail + ".SHH"));
        sun = Landscape::SunFor(angle, set);
        sun.shade = Landscape::ShadeLevel(levels, set[2], 0.0f);
        land.LightTheMap(sun);
        dither = DitherTables::Build(Need(res, "dat\\dith.dat"));
        // the bm group's tables that go with the hour (0x40C08D): buildings, vehicles and nature by side
        const std::string hour(1, letter);
        const std::pair<int, std::string> slots[] = {
            { 1, "BMHB" + hour }, { 2, "BMHV" + hour }, { 3, "BMMV" + hour }, { 4, "BMMB" + hour },
            { 10, "BMR" + std::to_string(s.shadeClass) + "NA" + hour } };
        for (const auto& [slot, name] : slots)
            if (auto data = res.LoadFile("dat\\" + name + ".SHH")) slotTables[slot] = ShadeTable::LoadShh(*data);
        // slot 20 is the ground's own LANDR table (the bm group fills it too): the sprites drawn through it, the water's
        // twinkles (twink1-3.spr) among them, were skipped without it
        slotTables[20] = table;
        SetUpRouteFinder();     // 0x47AF10, with the landscape, before anything is placed (the bridges add nodes)
        // a vehicle's phase (+0x146) is drawn as the object is made (its constructor, 0x490943), which is on the war
        // map, long before the battle's scenery starts and its tree circles seed rand() again (0x48F42A): so the
        // draws are made here, ahead of the scenery, and don't come between the circles' seeds and the deployment's
        phases.clear();
        if (s.units)
            for (const BattleGroup& g : s.groups)
            {
                auto d = s.units->find(g.type);
                const bool vehicle = d != s.units->end() && d->second.category == 1;
                for (size_t i = 0; i < g.places.size(); i++) phases.push_back(vehicle ? int16_t(random::Rand()) : int16_t(0));
            }
        if (s.loadScenery) LoadScenery(sun, letter);
        // (round 487, V034-PLAN.md 1.9) what the battle map editor placed in this sector, kept beside the save (made
        // lands too, which load no .nsb)
        if (setup.units)
            for (const PlacedObject& o : setup.placedScenery)
            {
                const size_t before = props.size();
                PlaceSceneryObject(o);
                placedProps.push_back(props.size() > before ? int(props.size()) - 1 : -1);
            }
        // the units with saved places start, then the pod lands (0x439ADE-0x439B20: made, added and started before
        // the six deployments, 0x439B24, so the Martians deploy round it), in Deploy
        Deploy();
        SetUpReinforcements();
        // the fog (0x4346C0 at EnterBattleMap +0x1A8, its first decay at +0x625)
        fog.enabled = s.fogEnabled;
        fog.darkness = s.fogDarkness;
        fog.returnRate = s.fogReturnRate;
        fog.updateFreq = s.fogUpdateFreq;
        fog.smooth = std::max(1, s.fogSmooth);
        fog.dropoff = std::max(1, s.fogDropoff);
        fog.damageDelta = s.fogDamageDelta;
        fog.damageRadius = s.fogDamageRadius;
        FogStart();
        // the objects the deployment left where they were saved start now, in their order
        for (size_t i = 0; i < units.size(); i++) StartUnit(i);
        // each object's start (0x495740) ends, for the player's (+0x24 0), in vt+0x100: the fog lifted round it at
        // once, not at the first "Fog update freq" tick (which left the map dark for its first moments); and the
        // other side's hidden or shown by it
        if (fog.enabled)
        {
            FogRevealOwn();
            for (Unit& u : units)
                if (!Mine(u)) u.fogged = !(FogLevel(u) > fog.darkness);
        }
        // the first decay last (0x439D95, after the deployment's reveals), so the revealed start at 255 less the
        // return rate
        FogDecay();
        SetUpGrounds();
        // the group's stance (+0x54, 0x4802E0) is its members' +0xD8 averaged (ftol(sum + 0.5) / n), but the game makes
        // the groups (0x4216E0, from 0x439A8D) before deployment starts the members (0x4222C0's vt+0x14 = 0x495740,
        // which sets +0xD8 from record 56), and its pool allocator (0x440740) reuses freed blocks uncleared, so what it
        // averages is whatever was left there. *Provisional*: Retaliate (1), the usual default.
        groupStance.assign(setup.groups.size(), 1);
        // the groups' targets, modes and engagement ranges (0x4802E0: +0x4E, from 100000 the least of each member's
        // sight (+0x48) and its vt+0xB0, its guns' longest record 12 +0 range, or 10000 with none (0x495850))
        groupTargets.assign(setup.groups.size(), GroupTarget{});
        groupMode.assign(setup.groups.size(), 0);
        groupRange.assign(setup.groups.size(), 100000);
        groupTicks.assign(setup.groups.size(), 0);
        groupInterval.assign(setup.groups.size(), 90);
        for (size_t g = 0; g < setup.groups.size(); g++) RecomputeGroup(int(g));
        groupHomeX.assign(setup.groups.size(), 0);
        groupHomeY.assign(setup.groups.size(), 0);
        groupBusy.assign(setup.groups.size(), false);
        groupHalted.assign(setup.groups.size(), false);
        groupOrdered.assign(setup.groups.size(), false);
        groupArrived.assign(setup.groups.size(), 0);
        groupSelfMove.assign(setup.groups.size(), false);
        AiStart();     // the battle begun, told to the computer player (0x8075 -> 0x445210)
        RekeyViews();

        // The start view (0x439B7E): on the player's HQ (the player's constructions list, HCON, searched for type
        // 278 in London or the Command Post 58 elsewhere in a Human game, 830 in sector 3 or 120 elsewhere in a Martian one), the
        // middle of its units' extent (0x42A2A0 / 0x42A340: (max - min) / 2 + min each way); else on the player's
        // deployment centre (dword_4F742C / 4F7434) unless both are 0; else on the map's middle; projected (with the
        // height there), less half the screen
        int cx = 0, cy = 0;
        // (round 625: the side's command building by the earth's homes, as a moved home's capital stands outside 3 and 30)
        auto isHq = [&s](int type) { return warmap::IsCommandBuilding(type, s.sector, s.human); };
        bool found = false;
        size_t at = 0;
        for (const BattleGroup& g : s.groups)
        {
            const size_t n = g.places.size();
            if (!found && g.list == 2 && isHq(g.type) && n)
            {
                int minX = 1000000, maxX = -1000000, minY = 1000000, maxY = -1000000;
                for (size_t i = at; i < at + n && i < units.size(); i++)
                {
                    if (float(minX) > units[i].x) minX = int(units[i].x);
                    if (units[i].x > float(maxX)) maxX = int(units[i].x);
                    if (float(minY) > units[i].y) minY = int(units[i].y);
                    if (units[i].y > float(maxY)) maxY = int(units[i].y);
                }
                cx = (maxX - minX) / 2 + minX;
                cy = (maxY - minY) / 2 + minY;
                found = true;
            }
            at += n;
        }
        if (!found)
        {
            cx = startX;
            cy = startY;
            if (cx + cy == 0)
            {
                cx = land.WorldWidth() / 2;
                cy = int((int64_t(land.Height()) * land.Cell()) >> 16) / 2;
            }
        }
        SetUpMinimap();
        ScrollTo(cx - viewW / 2, land.ProjectY(cy, land.HeightAt(cx, cy)) - viewH / 2);
    }

    // 0x4868B0: the picture (maps\hmin<sector>.spr, mmin in a Martian game) at the bottom right of the 640 x 480 view,
    // [Screen] "Scroll Border" (4) in; the view's rectangle its size x 640 / the world's width and x 480 / its height
    // (+0x1C, +0x20); drawn through the bm group's slot 21 ({S}MINIB) at level 0. The colours are system colours
    // (0x40B120 -> 0x40B3B0(palette, r, g, b), 6-bit each; the pushes are b, g, r): the rectangle (dword_4DAF9C)
    // 0, 0, 47 (Human) or 12, 42, 4 (Martian); a dot (0x480070) the side's vehicle colour (4DAFA0: 0, 63, 0 /
    // 63, 0, 0) for a category 1 object of the player's, its other colour (4DAFA4: 0, 63, 32 / 63, 32, 0) for the
    // player's others, and the other side's (4DAFA8: 63, 0, 0 / 0, 63, 0). (Update 143: the Human game's had red
    // and blue the wrong way round; the original's view rectangle is blue, seen in the owner's screenshot.)
    // In an 8-bit display these are the palette's nearest entries (0x40B42F), not the colours themselves.
    // (round 463) the minimap's place and size: the picture's own at the bottom right, or with M (bigMap) as large
    // as fits the screen less a margin, its width to height kept, centred
    void BattleMap::SizeMinimap()
    {
        if (!miniPicture) return;
        const int pw = std::max(1, miniPicture->width), ph = std::max(1, miniPicture->height);
        if (bigMap)
        {
            const int margin = 24;
            const float k = std::max(1.0f, std::min(float(hudW - 2 * margin) / float(pw), float(hudH - 2 * margin) / float(ph)));
            miniW = int(float(pw) * k);
            miniH = int(float(ph) * k);
            miniX = (hudW - miniW) / 2;
            miniY = (hudH - miniH) / 2;
        }
        else
        {
            const int border = 4;
            miniW = pw;
            miniH = ph;
            miniX = hudLayout & 1 ? border : hudW - miniW - border;     // (round 502, [Modern] "HUD layout")
            miniY = hudLayout & 2 ? border : hudH - miniH - border;
            hud::Place(miniX, miniY, miniW, miniH, hudOffsets.dx[hud::BattleMinimap], hudOffsets.dy[hud::BattleMinimap], hudW, hudH);   // (round 505)
        }
        rectW = std::min(miniW, miniW * viewW / std::max(1, land.WorldWidth()));
        rectH = std::min(miniH, miniH * viewH / std::max(1, land.WorldHeight()));
        rectX = std::clamp(miniW * scrollX / std::max(1, land.WorldWidth()), 0, std::max(0, miniW - rectW));
        rectY = std::clamp(miniH * scrollY / std::max(1, land.WorldHeight()), 0, std::max(0, miniH - rectH));
    }

    void BattleMap::SetUpMinimap()
    {
        char name[32];
        // (the screen's own faction: setup.human is the simulation's, the host's in a network match)
        std::snprintf(name, sizeof(name), res.Human() ? "maps\\hmin%02d.spr" : "maps\\mmin%02d.spr", setup.sector);
        miniPicture = res.GetFileImage(setup.miniMapFile.empty() ? std::string(name) : setup.miniMapFile);
        if (!miniPicture) return;
        SizeMinimap();
        auto six = [](int r, int g, int b) {
            auto c = [](int v) { return uint32_t((v * 255 + 31) / 63); };
            return c(r) << 16 | c(g) << 8 | c(b);
        };
        if (res.Human())
        {
            rectColour = six(0, 0, 0x2F);
            boxInner = six(0, 0, 0x28);
            vehicleColour = six(0, 0x3F, 0);
            otherColour = six(0, 0x3F, 0x20);
            enemyColour = six(0x3F, 0, 0);
        }
        else
        {
            rectColour = six(0x0C, 0x2A, 4);
            boxInner = six(5, 0x27, 4);
            vehicleColour = six(0x3F, 0, 0);
            otherColour = six(0x3F, 0x20, 0);
            enemyColour = six(0, 0x3F, 0);
        }
    }

    // 0x486CB0 every 16 frames, and Tab showing it: the dots made again from the battle world's objects (0x8077: x x
    // the picture's width / the world's width, y x its height / the rows' extent; at most 1024). *Not yet*: the dots
    // of type 987 (0x487380) and types 694 / 695's own colours (0x48C870); every unit shows, fog or not.
    void BattleMap::MakeDots()
    {
        dots.clear();
        if (!miniPicture || !setup.units) return;
        const int W = std::max(1, land.WorldWidth());
        const int H = std::max(1, int((int64_t(land.Height()) * land.Cell()) >> 16));
        for (const Unit& u : units)
        {
            if (dots.size() >= 0x400) break;
            // 0x47D480: only an object out of the fog (vt+0x9C false) sends its dot (vt+0x68, 0x480070). (Update 265,
            // the owner: the engine had shown every object, the other side's under the fog included.)
            if (u.fogged || u.hidden) continue;
            auto d = setup.units->find(u.type);
            const bool vehicle = d != setup.units->end() && d->second.category == 1;
            const uint32_t colour = !Mine(u) ? enemyColour : vehicle ? vehicleColour : otherColour;
            // (round 634, the owner: with M "the red and yellow dots ... are in the top left") in the picture's own
            // pixels, as the original's (its byte-sized x and y below); the large map scales them as it draws. They had
            // been in the drawn size, which past 255 wrapped round in the byte
            const int pw = std::max(1, miniPicture->width), ph = std::max(1, miniPicture->height);
            const int x = int(int16_t(pw * int(u.x) / W)), y = int(int16_t(ph * int(u.y) / H));
            // (round 553, 5.1) past two sides: an ally's dot light blue, a third and a fourth side's magenta and cyan,
            // as they are (not through the original's 16-bit word below, which would turn them)
            if (!Mine(u) && (Allied(u) || u.side >= 2))     // (round 555: a match's bots too)
            {
                dots.push_back({ x & 0xFF, y & 0xFF, Allied(u) ? 0x60A0FFu : u.side == 2 ? 0xFF40FFu : 0x40FFFFu });
                continue;
            }
            // 0x4A1D80 keeps the dot as x, y and a colour word, and builds the word as the 16-bit colour OR its
            // own low byte moved up (mov dh, al; or edx, eax). A colour with nothing in its low byte is unchanged
            // (the Martian game's red and orange); the Human game's green 0x07E0 becomes 0xE7E0, the yellow the
            // original's Human dots are (#E7FF00 in the owner's screenshots).
            auto stored = [](uint32_t rgb) {
                const uint32_t r = (rgb >> 16) & 0xFF, g = (rgb >> 8) & 0xFF, b = rgb & 0xFF;
                uint32_t c = ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3);
                c = (c | ((c & 0xFF) << 8)) & 0xFFFF;
                const uint32_t r5 = c >> 11, g6 = (c >> 5) & 0x3F, b5 = c & 0x1F;
                return ((r5 << 3 | r5 >> 2) << 16) | ((g6 << 2 | g6 >> 4) << 8) | (b5 << 3 | b5 >> 2);
            };
            dots.push_back({ x & 0xFF, y & 0xFF, stored(colour) });
        }
    }

    // An object's screen point (+0x2C / +0x30, the view's coordinates; 0x47F480 -> 0x4406A0): x, and y projected at
    // its height (+0x80: the ground plus its lift) less the type's +0x41 byte, then less the scroll. The brackets,
    // the power bar, the click and the box all use it, so on a walker they sit up at its body, not its feet.
    bool BattleMap::UnitScreen(const Unit& u, int& sx, int& sy) const
    {
        const int ix = int(u.x), iy = int(u.y);
        int raise = 0;
        if (setup.units)
            if (auto t = setup.units->find(u.type); t != setup.units->end()) raise = t->second.size41;
        sx = ix - scrollX;
        sy = land.ProjectY(iy, land.HeightAt(ix, iy) + int(u.drive.lift)) - raise - scrollY;
        return true;
    }

    // The hotspot's half size: the type's +0x40 byte (0x48A660 makes it 2 x that square)
    int BattleMap::Selectable(const Unit& u) const
    {
        if (!setup.units) return 0;
        auto d = setup.units->find(u.type);
        return d == setup.units->end() ? 0 : d->second.size40;
    }

    // 0x485930 / 0x497770, the left button let go in cursor mode 0:
    //  - with a box (0x49C350): every object that counts (0x48A4C0 / 0x48A530: the player's, its screen point inside
    //    the box, a vehicle or with +0x3C set) is a hit; with at least one (world +0x114), the selection is cleared
    //    (packet 4) and each hit's group selected (0x8088 to +0x48)
    //  - else on an object's hotspot (0x497680): the player's, not selected yet, and with Ctrl only a vehicle: the
    //    selection is cleared and its group selected
    // *Provisional*: +0x3C isn't read (only vehicles count for the box); the hotspot is taken as centred on the screen
    // point, the frontmost (largest y) when they overlap.
    void BattleMap::ReleaseLeft(int x, int y)
    {
        if (!setup.units) return;
        auto vehicle = [&](const Unit& u) {
            auto d = setup.units->find(u.type);
            return d != setup.units->end() && d->second.category == 1;
        };
        if (boxActive)
        {
            boxActive = false;
            const int l = std::min(dragX0, dragX1), r = std::max(dragX0, dragX1);
            const int t = std::min(dragY0, dragY1), b = std::max(dragY0, dragY1);
            std::vector<int> hits;
            // (round 605) with [Modern] "Selection keys", a box with no vehicles in it takes the defence guns in it
            int kind = 1;
            for (int pass = 0; pass < (setup.selectionKeys ? 2 : 1) && hits.empty(); pass++)
            {
                kind = pass == 0 ? 1 : 2;
                for (const Unit& u : units)
                {
                    if (!Mine(u) || (pass == 0 ? !vehicle(u) : SelectKind(u) != 2) || u.fogged) continue;
                    int sx, sy;
                    UnitScreen(u, sx, sy);
                    if (sx >= l && sx < r && sy >= t && sy < b && std::find(hits.begin(), hits.end(), u.ref) == hits.end()) hits.push_back(u.ref);
                }
            }
            if (hits.empty()) return;
            // each object's war map object selected (0x8088 -> 0x439000): their units one group
            if (AddingToSelection(kind)) SelectMore(hits);      // MODERN: Shift adds them to the selection
            else SelectRefs(hits);
            for (size_t g = 0; g < selected.size(); g++) if (selected[g]) { SelectionSpeech(int(g)); break; }
            return;
        }
        const Unit* best = HotspotAt(x, y);
        // in mode 1 a reinforcement point's marker is an object too: an attack on it goes through it (0x481F70)
        if (!best && Mode() == 1)
            if (const int k = MarkerAt(x, y); k >= 0)
            {
                Issue({ game::BattleToMarker, 0, SelectedGroups(), { k } });
                return;
            }
        if (!best)
        {
            // cursor mode 1 on the ground (0x485A53): the point the mouse looks at (0x47B3F0), packet 0x0E to the
            // selection, or with Ctrl force fire there (packet 0x13); mode 1 from the popup's Force Fire (+0x1DC,
            // 0x481CA0) makes the 0x0E force fire too
            if (Mode() == 1)
            {
                const int wx = x + scrollX;
                const int wy = land.ScreenYToWorldY(wx, y + scrollY);
                const bool force = (SDL_GetModState() & SDL_KMOD_CTRL) != 0;
                // (0x485C5F-0x485CD5: sent with 0x47B3F0's y even when it found none, 0)
                Issue({ force ? game::BattleForceFire : game::BattleMove, 0, SelectedGroups(), { wx, wy } });
                // (a group in mode 1 fires there instead, 0x481CA0)
            }
            return;
        }
        const bool ctrl = (SDL_GetModState() & SDL_KMOD_CTRL) != 0;
        if (Mode() == 0)
        {
            // 0x497680: the player's (or the debug flag), and with Ctrl only a vehicle; then always packet 4 (the
            // selection cleared, 0x4976DA) and the object's war map object selected (0x8088), so clicking one of
            // several selected groups narrows the selection to it
            // With the developers' flag Mat (byte_4D1279, 0x49769D) the other side's are taken too, and (0x4976F5)
            // the object itself is selected by packet 5, with Shift's state, not its war map object's group.
            if (!Mine(*best) && !setup.mat) return;
            if (ctrl && !vehicle(*best)) return;
            if (setup.mat)
            {
                SelectUnit(size_t(best - units.data()));
                for (size_t g = 0; g < selected.size(); g++) if (selected[g]) { SelectionSpeech(int(g)); break; }
                return;
            }
            const int ref = best->ref;
            SelectRefs({ ref });      // (nothing is selected in mode 0, so Shift has nothing to add to)
            for (size_t g = 0; g < selected.size(); g++) if (selected[g]) { SelectionSpeech(int(g)); break; }
            return;
        }
        // mode 1 (0x497794): with Ctrl force fire at the ground under it (packet 0x13); else the player's selects
        // its group and the other side's is attacked (packet 0x10)
        if (ctrl)
        {
            const int wx = x + scrollX;
            const int wy = land.ScreenYToWorldY(wx, y + scrollY);
            Issue({ game::BattleForceFire, 0, SelectedGroups(), { wx, wy } });
        }
        else if (Mine(*best))
        {
            const int ref = best->ref;
            const int kind = SelectKind(*best);
            const bool inSelection = best->group >= 0 && size_t(best->group) < selected.size() && selected[size_t(best->group)];
            if (AddingToSelection(kind) && kind == 2 && inSelection)
            {
                // (round 605) Shift on a gun already selected takes it out again
                selected[size_t(best->group)] = false;
                if (std::none_of(selected.begin(), selected.end(), [](bool b) { return b; })) ClearSelection();
                return;
            }
            if (AddingToSelection(kind)) SelectMore({ ref });     // MODERN: Shift adds it (a vehicle, or round 605 a gun)
            else SelectRefs({ ref });
            for (size_t g = 0; g < selected.size(); g++) if (selected[g]) { SelectionSpeech(int(g)); break; }
        }
        else Issue({ game::BattleAttack, 0, SelectedGroups(), { best->id } });
    }

    // The hotspot under a point: the frontmost (lowest on screen) of those whose square holds it
    const BattleMap::Unit* BattleMap::HotspotAt(int x, int y) const
    {
        const Unit* best = nullptr;
        int bestY = INT32_MIN;
        for (const Unit& u : units)
        {
            // the other side's in the fog have no hotspot (0x48B2D0: 0x4405C0(0) as it goes in, 0x48A660 as it
            // comes out), so they can't be hovered or clicked
            if (u.fogged) continue;
            const int half = Selectable(u);
            if (!half) continue;
            int sx, sy;
            UnitScreen(u, sx, sy);
            if (x >= sx - half && x < sx + half && y >= sy - half && y < sy + half && sy > bestY) { best = &u; bestY = sy; }
        }
        return best;
    }

    // The cursor (WM_SETCURSOR): over the minimap 0 (0x486E80); over a hotspot (0x497110) in mode 0 1 for the
    // player's (the other side's leave the view's), in mode 1 5 for the other side's and the player's with Ctrl, else
    // 1; elsewhere (0x485F60) mode 0 gives 4 with something selected else 0, mode 1 5 with Ctrl else 4. The table
    // (FrontEnd::DrawCursor) makes 1 hselcurs, 4 h-move and 5 h-attack.
    int BattleMap::CursorAt(int px, int py) const
    {
        const int x = ViewX(px), y = ViewY(py);
        const int hx = HudX(px), hy = HudY(py);
        if (!popup.empty()) return 0;
        if (InMinimap(hx, hy)) return 0;
        const bool ctrl = (SDL_GetModState() & SDL_KMOD_CTRL) != 0;
        const int mode = Mode();
        // over a group icon (its 0x20, 0x4844CD): the select cursor in modes 0 and 1 (the icon's object is the
        // player's), cursor 0xC in the others
        if (GroupIconAt(hx, hy) >= 0) return lastCursor = (mode == 0 || mode == 1) ? 1 : 0xC;
        int cursor = mode == 1 ? (ctrl ? 5 : 4) : 0;
        if (const Unit* u = HotspotAt(x, y))
        {
            // mode 0 over the other side's (0x4971B7-0x4971C3): handled with no cursor set, so the last one stays
            if (mode == 0 && !Mine(*u) && !setup.mat) return lastCursor;     // (with Mat they are picked as the player's are)
            if (mode == 0) cursor = 1;
            if (mode == 1) cursor = (!Mine(*u) || ctrl) ? 5 : 1;
        }
        lastCursor = cursor;
        return cursor;
    }

    // Home (0x43A480): the middle of the selection's extent (its group's bounds, 0x4836A0: each half rounded to 0),
    // projected with the height of the vertex nearest it (0x47B120), less half the view
    void BattleMap::CentreOnSelection()
    {
        bool any = false;
        int minX = 0, maxX = 0, minY = 0, maxY = 0;
        for (const Unit& u : units)
        {
            if (!Mine(u) || !selected[size_t(u.group)]) continue;
            const int x = int(u.x), y = int(u.y);
            if (!any) { minX = maxX = x; minY = maxY = y; any = true; }
            minX = std::min(minX, x); maxX = std::max(maxX, x);
            minY = std::min(minY, y); maxY = std::max(maxY, y);
        }
        if (!any) return;
        const int cx = (minX + maxX) / 2, cy = (minY + maxY) / 2;
        // a Zoomer there at "Battlemap Zoomer Speed" (0x43A592)
        ZoomTo(cx - viewW / 2, land.ProjectY(cy, land.HeightAtNearest(cx, cy)) - viewH / 2);
    }

    // 0x446690: the target kept within the scroll (0 to the size less the view), the start the view's place now
    // (the scroller's +0x58 / +0x5C), the way there's heading and length (0x43FDA0), half of it (+0x2C), the speed
    // (+0x20), the step 0 (+0x24)
    void BattleMap::ZoomTo(int x, int y)
    {
        x = std::max(0, std::min(x, land.WorldWidth() - viewW - 1));
        y = std::max(0, std::min(y, land.WorldHeight() - viewH - 1));
        zoomer = Zoomer{};
        zoomer.active = true;
        zoomer.x = float(scrollX);
        zoomer.y = float(scrollY);
        const float fx = float(x) - zoomer.x, fy = float(y) - zoomer.y;
        const float d = float(std::sqrt(double(fx) * fx + double(fy) * fy));
        if (d > 0.0f) { zoomer.dx = fx / d; zoomer.dy = fy / d; }
        else { zoomer.dx = 1.0f; zoomer.dy = 0.0f; }
        zoomer.half = float(double(d) * 0.5);
        zoomer.speed = setup.zoomerSpeed;
    }

    // 0x446850, each update: the half less the step; past the middle (under 0) the step less the speed, else more;
    // the place moved on by the step along the heading (0x43FE90) and the view put there (0x7A, whole); at a step
    // of 0 or less it's done (0x4393D0)
    void BattleMap::ZoomTick()
    {
        if (!zoomer.active) return;
        zoomer.half -= zoomer.step;
        if (zoomer.half < 0.0f) zoomer.step -= zoomer.speed;
        else zoomer.step += zoomer.speed;
        zoomer.x += zoomer.dx * zoomer.step;
        zoomer.y += zoomer.dy * zoomer.step;
        ScrollTo(int(zoomer.x), int(zoomer.y));
        if (!(zoomer.step > 0.0f)) zoomer.active = false;
    }

    // 0x421D70 (',') / 0x421E50 ('.') over the player's units list (0x446370(1, 1): +0x4C): the object whose id is
    // the nearest below (',') or above ('.') the last one stepped to, else the highest (',') or lowest ('.')
    // *Provisional*: the war map object's index in the table stands for its id (+0x08).
    int BattleMap::StepObject(bool up)
    {
        int best = -1, bestId = 0, wrap = -1, wrapId = 0;
        for (size_t g = 0; g < setup.groups.size(); g++)
        {
            const BattleGroup& bg = setup.groups[g];
            if (!bg.Players() || bg.list / 2 != 0 || bg.ref < 0) continue;
            if (std::none_of(units.begin(), units.end(), [&](const Unit& u) { return u.ref == int(g); })) continue;
            const int id = bg.ref;
            if (up ? (id > lastStepped && (best < 0 || id < bestId)) : (id < lastStepped && (best < 0 || id > bestId))) { best = int(g); bestId = id; }
            if (wrap < 0 || (up ? id < wrapId : id > wrapId)) { wrap = int(g); wrapId = id; }
        }
        if (best < 0) { best = wrap; bestId = wrapId; }
        if (best >= 0) lastStepped = bestId;
        return best;
    }

    // The view on a war map object's units (0x43BE50 / 0x43BF30): the middle of their extent (0x42A2A0 /
    // 0x42A340), projected with the nearest vertex's height (0x47B120), less half the view; ',' puts it there at
    // once (0x7A), '.' glides there (a Zoomer at "Battlemap Zoomer Speed")
    void BattleMap::ViewOnGroup(int group, bool glide)
    {
        bool any = false;
        int minX = 0, maxX = 0, minY = 0, maxY = 0;
        for (const Unit& u : units)
        {
            if (u.ref != group) continue;    // the war map object's units
            const int x = int(u.x), y = int(u.y);
            if (!any) { minX = maxX = x; minY = maxY = y; any = true; }
            minX = std::min(minX, x); maxX = std::max(maxX, x);
            minY = std::min(minY, y); maxY = std::max(maxY, y);
        }
        if (!any) return;
        const int cx = (maxX - minX) / 2 + minX, cy = (maxY - minY) / 2 + minY;
        const int x = cx - viewW / 2, y = land.ProjectY(cy, land.HeightAtNearest(cx, cy)) - viewH / 2;
        if (glide) ZoomTo(x, y);
        else { zoomer.active = false; ScrollTo(x, y); }
    }

    // The selected units' brackets (0x4972F0 / 0x497000: GType 5, hselec.spr, frames 0-3 at the hotspot's corners 8 in)
    // and power bar (GType 7, hpower.spr, at the middle of its bottom 8 up; its frame the frame count x the damage,
    // 1 - health / max, at most the last: frame 0 green at full health, to red); then the drag box (0x49C3E0): two lines a side
    // (dword_4DAF9C outside, dword_4DAFB8 inside) 12 short of each corner where the side is 23 or longer, and GType 6
    // (ho-selec.spr) frames 0-3 at its corners 7 in
    void BattleMap::DrawSelection(Canvas& canvas) const
    {
        for (const Unit& u : units)
        {
            // (0x4972F0 returns at once for an object that isn't the player's, unless Mat is set)
            if ((!Mine(u) && !setup.mat) || !selected[size_t(u.group)]) continue;
            const int half = Selectable(u);
            int sx, sy;
            UnitScreen(u, sx, sy);
            const int l = sx - half, t = sy - half, r = sx + half, b = sy + half;
            canvas.DrawSprite(5, 0, l + 8, t + 8);
            canvas.DrawSprite(5, 1, r - 8, t + 8);
            canvas.DrawSprite(5, 2, l + 8, b - 8);
            canvas.DrawSprite(5, 3, r - 8, b - 8);
            if (const Sprite* bar = res.GetSprite(7))
            {
                // +0x98 = 1 - the health (vt+0xB4) / its type's (0x47DA20) (0x496DE3; 0x497290 as it's damaged):
                // frame ftol(the frame count x it), at most the last, at least 0, so full health is frame 0
                const int frames = bar->FrameCount();
                const int max = MaxHealth(u.type, u.players);
                const float damage = 1.0f - (max > 0 ? float(u.health) / float(max) : 1.0f);
                const int frame = std::clamp(int(float(frames) * damage), 0, std::max(0, frames - 1));
                canvas.DrawSprite(7, frame, (l + r) / 2, b - 8);
            }
        }
        if (!dragging || !boxActive) return;
        const int l = std::min(dragX0, dragX1), r = std::max(dragX0, dragX1);
        const int t = std::min(dragY0, dragY1), b = std::max(dragY0, dragY1);
        uint32_t* px = canvas.Pixels();
        const int cw = canvas.Width(), ch = canvas.Height();
        auto plot = [&](int x, int y, uint32_t c) { if (x >= 0 && y >= 0 && x < cw && y < ch) px[size_t(y) * size_t(cw) + size_t(x)] = c; };
        auto hline = [&](int x0, int x1, int y, uint32_t c) { for (int x = x0; x <= x1; x++) plot(x, y, c); };
        auto vline = [&](int x, int y0, int y1, uint32_t c) { for (int y = y0; y <= y1; y++) plot(x, y, c); };
        if (b - t >= 23)
        {
            vline(l, t + 12, b - 12, rectColour);
            vline(l + 1, t + 12, b - 12, boxInner);
            vline(r, t + 12, b - 12, rectColour);
            vline(r - 1, t + 12, b - 12, boxInner);
        }
        if (r - l >= 23)
        {
            hline(l + 12, r - 12, t, rectColour);
            hline(l + 12, r - 12, t + 1, boxInner);
            hline(l + 12, r - 12, b, rectColour);
            hline(l + 12, r - 12, b - 1, boxInner);
        }
        canvas.DrawSprite(6, 0, l + 7, t + 7);
        canvas.DrawSprite(6, 1, r - 7, t + 7);
        canvas.DrawSprite(6, 2, l + 7, b - 7);
        canvas.DrawSprite(6, 3, r - 7, b - 7);
    }

    // 0x486E80's 0x201 / 0x200: the point under the mouse, as a share of the world, less half the view (0x7A)
    void BattleMap::MinimapScroll(int x, int y)
    {
        ScrollTo(land.WorldWidth() * (x - miniX) / std::max(1, miniW) - viewW / 2, land.WorldHeight() * (y - miniY) / std::max(1, miniH) - viewH / 2);
    }

    // The deployment (0x421FE0 for each list, in EnterBattleMap's order: HCON, HRES, ACON, ARES, HUNI, AUNI). Every
    // battle unit starts at its saved place; each war map object then gets a centre:
    //  - the other side's (its faction isn't the sector's owner): the pod's place (this battle's, or type 179 in the scenery
    //    list) for Martians, else the entry point from the sector it came from (0x436050)
    //  - the owner's: a command building's place (the last of 830 / 120 or 278 / 58 among all the battle units,
    //    either side's), else a pod's for Martians, else the entry point if it came from somewhere, else the middle
    // and the player's last centre is where the view starts. Its units are placed round it (Place).
    // The battle's own pod (LandPod) lands first, so it is a centre; one in the scenery list (type 179) would be
    // too, but none of the .nsb files has one.
    void BattleMap::Deploy()
    {
        units.clear();
        for (const BattleGroup& g : setup.groups)
            for (size_t slot = 0; slot < g.places.size(); slot++)
            {
                const auto& [x, y] = g.places[slot];
                Unit u{};
                u.slot = int(slot);
                if (slot < g.healths.size()) u.savedHealth = g.healths[slot];
                if (slot < g.goals.size() && (g.goals[slot].first != 0.0f || g.goals[slot].second != 0.0f))
                {
                    u.hasGoal = true;
                    u.goalX = g.goals[slot].first;
                    u.goalY = g.goals[slot].second;
                }
                u.type = g.type;
                u.x = x;
                u.y = y;
                u.heading = 0;
                u.players = g.Players();
                u.side = g.Side();      // (round 552)
                u.group = int(&g - &setup.groups[0]);
                u.ref = u.group;
                u.id = nextId++;
                units.push_back(u);
            }
        // (round 573, V034-PLAN.md 5.10) the groups that came in riding carriers go aboard them
        aboard.clear();
        std::vector<char> riding;
        SetUpCarrying(riding);
        auto unitsOf = [&](size_t gi) { return riding[gi] ? size_t(0) : setup.groups[gi].places.size(); };
        selected.assign(setup.groups.size(), false);
        groupPlayers.clear();
        for (const BattleGroup& g : setup.groups) groupPlayers.push_back(g.Players());
        // the battle is on (the report's +0x54, 0x439D22-0x439D83) by the lists' numbers of war map objects (0x4216D0):
        // (HUNI and (AUNI + ACON)) or ((HUNI + HCON) and AUNI); resources never count, and buildings alone on both
        // sides are no battle
        {
            int count[6] = {};
            for (const BattleGroup& g : setup.groups)
                if (g.list >= 0 && g.list < 6) count[g.list]++;
            battleOn = (count[0] && count[1] + count[3]) || (count[0] + count[2] && count[1]);
        }
        groupRetreat.assign(setup.groups.size(), 0);
        groupLeft.assign(setup.groups.size(), false);
        if (!setup.units) return;
        // the groups are made, with their grounds (0x4216E0 from 0x439A8D -> 0x4802E0), before the deployment asks
        // them where their vehicles can stand (0x480740)
        SetUpGrounds();
        // 0x439AC0: the battle world's list (+0x118: HUNI, HCON, HRES, AUNI, ACON, ARES as 0x4216E0 added them) is
        // activated (vt+0x14, 0x47D030): every object whose saved place isn't nothing (+0x78 + +0x7C + +0x84 not
        // 0.0) gets vt+0x24 and vt+0x14, so the buildings stand, their footprints down, before anything is placed.
        // *Provisional*: one that then answers vt+0x64 is taken out again (vt+0x78); not traced.
        {
            static const int Added[6] = { 0, 2, 4, 1, 3, 5 };
            size_t at = 0;
            std::vector<size_t> first;
            for (size_t gi = 0; gi < setup.groups.size(); gi++) { first.push_back(at); at += unitsOf(gi); }
            for (int list : Added)
                for (size_t gi = 0; gi < setup.groups.size(); gi++)
                    if (setup.groups[gi].list == list)
                        for (size_t i = 0; i < unitsOf(gi); i++)
                            if (const Unit& u = units[first[gi] + i]; u.x + u.y != 0.0f) StartUnit(first[gi] + i);
        }
        // (round 582, V034-PLAN.md 5.13) [Modern] "Scenery stays destroyed": the pods that landed in this sector's
        // earlier battles and weren't destroyed stand where they came down (their place no deployment's centre)
        if (setup.sceneryStays)
        {
            const int keepX = podX, keepY = podY;
            int kept = 0, built = 0;
            for (const auto& f : setup.fallenScenery)
                if (f[0] == -0xB3) { LandPod(sun, f[1], f[2], false); kept++; }
                else if (f[0] < 0 && PlaceBuiltScenery(-f[0], f[1], f[2])) built++;     // (round 583) built before
            podX = keepX;
            podY = keepY;
            if (kept) SDL_Log("Scenery stays destroyed: %d pod(s) from earlier battles standing", kept);
            if (built) SDL_Log("Scenery stays destroyed: %d piece(s) built in earlier battles standing", built);
        }
        if (setup.pod) LandPod(sun);
        auto unit = [&](int type) -> const ObjOjd::UnitData* {
            auto u = setup.units->find(type);
            return u == setup.units->end() ? nullptr : &u->second;
        };
        const int midX = land.WorldWidth() / 2;
        const int midY = int((int64_t(land.Height()) * land.Cell()) >> 16) / 2;
        // each group's first unit in units
        std::vector<size_t> first;
        size_t at = 0;
        for (size_t gi = 0; gi < setup.groups.size(); gi++) { first.push_back(at); at += unitsOf(gi); }
        static const int Order[6] = { 2, 4, 3, 5, 0, 1 };
        for (int list : Order)
        {
            // the command building, as the units stand now
            int hqX = -1, hqY = -1;
            for (const Unit& u : units)
                if (warmap::IsCommandBuilding(u.type, setup.sector))     // (round 625: by the earth's homes)
                {
                    hqX = int(u.x);
                    hqY = int(u.y);
                }
            // the list's faction: its first object's (0x4406E0). Here as the side code ownerFaction is given in (the
            // played faction for the player's lists, the even ones, the other for the rest), which is the same in the
            // campaigns and keeps the two sides apart in a civil war, where both are one faction: by the faction
            // alone the owner's side took the attackers' place, or the attackers the owner's, and a side with no
            // sector it came from stood at (0, 0), the map's top left
            const int played = setup.human ? 0 : 1;
            const int faction = list % 2 == 0 ? played : 1 - played;
            for (size_t gi = 0; gi < setup.groups.size(); gi++)
            {
                const BattleGroup& g = setup.groups[gi];
                if (g.list != list || g.places.empty() || riding[gi]) continue;
                const ObjOjd::UnitData* d = unit(g.type);
                const int moveClass = d ? d->field52 : 0;
                int cx = midX, cy = midY;
                // 0x4220CB: the pod (type 0xB3 in the world's +0x11C) a centre for a Martian list (its first object's
                // faction 1, 0x4406E0)
                const bool pod = podX != -1 && podY != -1 && faction == 1;
                if (g.startX || g.startY) { cx = g.startX; cy = g.startY; }     // (round 554: round its own base)
                else if (g.enterFrom)        // (round 552: an added side's own way in)
                {
                    EntryPointHere(g.enterFrom, moveClass, cx, cy);
                    SDL_Log("Deploy: side %d's group %zu comes in from sector %d's way, at %d,%d", g.Side(), gi, g.enterFrom, cx, cy);
                }
                else if (setup.ownerFaction != faction)
                {
                    if (pod) { cx = podX; cy = podY; }
                    else EntryPointHere(EntryFrom(g.previous), moveClass, cx, cy);
                }
                else if (hqX != -1 || hqY != -1) { cx = hqX; cy = hqY; }
                else if (pod) { cx = podX; cy = podY; }
                else if (g.previous) EntryPointHere(EntryFrom(g.previous), moveClass, cx, cy);
                if (g.Players()) { startX = cx; startY = cy; }
                std::vector<size_t> members;
                for (size_t i = 0; i < g.places.size(); i++) members.push_back(first[gi] + i);
                Place(members, cx, cy);
            }
        }
    }

    // An object's start as the deployment places it (0x422756-0x422775: with +0x18 clear, vt+0x24, which makes its
    // renderer and its parts, 0x47EE10, then vt+0x14), so each one is in the world, its footprint down (vt+0xE4,
    // 0x48A950, its parts' with it as 0x47EF30 starts them), before the next is placed. A building's start
    // (0x48E9D0) first takes out the scenery standing on it (ClearScenery).
    // The rand() calls of one start, in the original's order: the light parts' rolls (0x48DE80) as the parts are
    // made and started, then the look round's count (0x4957A2). The phase isn't one of them (see the constructor).
    void BattleMap::StartUnit(size_t index)
    {
        if (units[index].started) return;
        units[index].started = true;
        units[index].startSeq = ++startCount;
        NoteModel(units[index].type, false);
        if (IsBuilding(units[index])) ClearScenery(index);
        Unit& u = units[index];
        // a vehicle (category 1) drives: 0x490820 / 0x490E70 (the turn limit by move class, the phase from rand())
        // every object's +0xAC is its type's +0x44 word (the neighbours keep apart by it); an IOB object's is its
        // model's radius (0x47EB10)
        u.drive.radius = Radius44(u.type);
        u.health = MaxHealth(u.type, u.players);
        // an object comes with the health its war map object's save kept (+0xC4, read back with the rest of BAMO,
        // 0x489ED0); one made fresh has its type's
        if (u.savedHealth > 0) u.health = u.savedHealth;
        // 0x48E9D0: a building whose construction isn't done (+0x7C / +0x78 at most 0.9999; +0xC0 bit 0 clear)
        // starts with that much of its health, at least 1
        const float progress = Progress(u);
        const bool unfinished = double(progress) <= 0.9999;
        if (IsBuilding(u) && unfinished) u.health = std::max(1, int(float(u.health) * progress));
        // a fence (0x4989F0): no model, footprint or parts of its own; it lays its posts (Fences.cpp)
        if (IsFence(u.type))
        {
            if (unfinished) u.health = std::max(1, int(float(MaxHealth(u.type, u.players)) * progress));
            LayFence(index);
            return;
        }
        if (auto d = setup.units->find(u.type); d != setup.units->end()) u.stance = d->second.field43;   // 0x495740
        SetUpGuns(u);
        // 0x48F7C0: an emplacement not on a vehicle whose construction is under 1.0 has no children (+0x3C 0): no
        // guns, no turret, no part drawn, only its base (round 638, Darth1138: "with defences, they are shown as
        // completely built, just unable to fire"; the turret had stayed, drawn whole and turning to its targets)
        const bool bareEmplacement = IsEmplacement(u.type) && progress < 1.0f;
        if (bareEmplacement)
        {
            u.guns.clear();
            u.turrets.clear();
            SDL_Log("Battle: emplacement type %d under construction (%d%%): its base only, no turret or guns", u.type, int(progress * 100.0f));
        }
        if (auto d = setup.units->find(u.type); d != setup.units->end() && d->second.category == 1)
        {
            u.vehicle = true;
            const int mc = d->second.field52;
            u.drive.turnRate = mc >= 0 && mc <= 4 ? 64 : (mc == 5 || mc == 6) ? 8 : mc == 7 ? 16 : 0;
            u.drive.arrival = float(double(u.drive.radius) * setup.vehicles.arrivalRadius - -20.0);
            u.drive.phase = index < phases.size() ? phases[index] : int16_t(random::Rand());   // (see the constructor)
        }
        AddRenderer(u.type, u.x, u.y, u.heading, int(index));
        if (!bareEmplacement) AddPartRenderers(index);
        // 0x48E9D0 at 0x48EB0D: then the parts its health doesn't stretch to are taken off from the last (0x48A7D0
        // with the part count less 1: the parts less 1, less ftol(the part count x the health / its most); each
        // started and given vt+0x78), so a building going up has only its first parts, more as its progress (its
        // health, above) rises, and one saved damaged comes back without the parts it had lost; their ground is
        // let go with them (update 276, the owner and a tester: every building had stood whole from the start, and
        // the unbuilt parts' ground had kept other buildings off spots the game allows)
        if (IsBuilding(units[index])) LoseParts(index, true);
        // the look round's count (+0xDA) rand() % 30 (0x4957A2), so the units don't all look on one update: drawn
        // after the base start (0x495785 -> 0x48A8B0) has started the parts, the light parts' rolls among them
        units[index].scanCount = random::Rand() % 30;
        if (IsBuilding(u) && unfinished && (u.players || setup.network)) AddCorners(index);   // (both sides' in a match)
        // vt+0xE4: the mines' class (0x273-0x276, 0x48C8E0) has its own (0x48CB10): only once built (+0xC0 bit 0),
        // the vertices within its type's +0x46 get flag 8, not 2, which the ground's cost refuses to the groups
        // of the sector's owner (0x480680): a side keeps off its own minefield
        if (units[index].type >= 0x273 && units[index].type <= 0x276)
        {
            if (!unfinished) land.MarkOccupied(int(units[index].x), int(units[index].y), Radius46(units[index].type), 8);
        }
        // a fence's post, finished, marks the ground round it (vt+0xE4 0x48B690: 0x47C280 radius 32, bit 8)
        else if (units[index].fenceOf >= 0)
        {
            if (!unfinished) land.MarkOccupied(int(units[index].x), int(units[index].y), 32, 8);
        }
        else Occupy(units[index].type, units[index].x, units[index].y);
    }

    // 0x4222C0: a war map object's units. They keep their saved places unless the first stands at (0, 0), or is a
    // vehicle (category 1) and either the computer's or within the no-build border of the map's edge. Otherwise a
    // spot is looked for round the centre, ring by ring: the k x k block they stand in (k = ftol(sqrt(n) + 0.5),
    // each 2 x size apart, size the type's +0x46 word) must fit, e vertices round the spot (e = k x size in
    // vertices, rounded), on passable ground for vehicles with no unit already in the block's places, on ground a
    // building could go for the rest (0x47B610). The rings are 0.7075 x k x size apart, each with ftol(radius / step)
    // + 1 spots from angle 0; past the map's width and height the middle is used. Each unit then takes its place in
    // the block, row by row, and a heading of rand() & 0xFFF.
    // The vehicles' ground check (0x47EB00 -> 0x480740): every vertex of the area through the first unit's group's
    // cost (0x480680, not strict), which refuses ground the group can't cross and vertices an object stands on
    // (flag bit 1: the footprints of the buildings and scenery started so far, their parts' among them); an area
    // off the map fails. Then each place in the block against the world's objects (0x47FE10 -> 0x47FD40, the
    // buckets round the place): one that gets in the first unit's way (vt+0xBC) nearer (octagonal, whole
    // positions) than its radius (+0xAC) + the size refuses the spot. Each unit placed is started at once
    // (StartUnit), so the next object's checks see it.
    // The world's objects are the grid's (dword_4D2550's +0x118, the four buckets round the place, 0x449920): the
    // units started so far and the scenery.
    // *Provisional*: whether a building's parts are in the grid as well; the walkers' pass over low scenery
    // (0x492A04) isn't applied to the scenery here; +0x188 bit 13 (a fixed place) and +0x18C aren't read.
    // MODERN FIX (update 297, a tester: "the bigger Ironclads spawn ON LAND during offensives in a small coastal
    // sector"): a block of vehicles that fits nowhere went to the map's middle, as in the game, whatever the ground
    // there: the ironclads' +0x46 (161, 210, 251) asks a square of water some 500 across for even one, which a
    // sector with a narrow strip of sea hasn't, so they stood on land. Now such a group's vehicles are placed one
    // by one, and one that still fits nowhere is placed where its centre's ground suits it (`tight`), searched the
    // same way; only with neither does it go to the middle.
    void BattleMap::Place(std::vector<size_t> members, int cx, int cy, bool tight)
    {
        if (members.empty()) return;
        Unit& head = units[members[0]];
        auto u = setup.units->find(head.type);
        if (u == setup.units->end()) return;
        const int n = int(members.size());
        const int size = Radius46(head.type);
        const int k = int(std::sqrt(double(n)) - -0.5);
        const int span = k * size;
        const int32_t cell = land.Cell();
        const int e = tight ? 0 : int((int64_t(int32_t(uint32_t(span) << 16)) + cell / 2) / cell);
        const int step = int(double(span) * 0.7075);
        const bool vehicle = u->second.category == 1;
        bool needs = head.x == 0.0f && head.y == 0.0f;
        if (vehicle)
        {
            if (head.players)
            {
                const int vx = int((int64_t(int32_t(uint32_t(int(head.x)) << 16)) + cell / 2) / cell);
                const int vy = int((int64_t(int32_t(uint32_t(int(head.y)) << 16)) + cell / 2) / cell);
                const int b = setup.noBuildBorder;
                if (vx < b || vy < b || vx > land.Width() - b || vy > land.Height() - b) needs = true;
                // (round 628, a player's notes: "It would be great if units were moved towards their assigned
                // positions after the player leaves the map, so that they have already reached their destination
                // when you next open the same map, as they did in the original game.") 0x422412: a place inside
                // the border with +0x188 bit 13 still set (it was going as the map was left, and 0x490F10 made its
                // target the route's last node) is placed afresh round that target, so it stands where it was going
                else if (!needs && head.hasGoal)
                {
                    cx = int(head.goalX);
                    cy = int(head.goalY);
                    needs = true;
                }
            }
            else needs = true;
        }
        const int W = land.WorldWidth(), H = int((int64_t(land.Height()) * cell) >> 16);
        if (!needs)
        {
            // 0x4227F0: each told 0x80C3 with the map's middle (+0x1C / 2, the height in world units / 2)
            for (size_t idx : members) Muster(idx, W / 2, H / 2);
            return;
        }
        auto toVertex = [&](int v) { return int(int32_t(uint32_t(v) << 16) / cell); };
        // (update 341, a developer's: WOWENGINE_DEPLOY_TRACE=1 logs every spot the search tries and why each is
        // refused, for London's open question (PLAN A5: the original takes ring 95's 288 degree spot, the engine its
        // 72); WOWENGINE_DEPLOY_ANGLES=reverse runs the angles the other way, a hypothesis to compare, never for play)
        // (=2: the rest of the ring the spot was found on is tried too, for the log only)
        static const int trace = [] { const char* t = std::getenv("WOWENGINE_DEPLOY_TRACE"); return t ? std::atoi(t) : 0; }();
        static const bool reverse = [] { const char* t = std::getenv("WOWENGINE_DEPLOY_ANGLES"); return t && std::string(t) == "reverse"; }();
        if (trace)
            SDL_Log("Deployment trace: %d of type %d (%s), round %d,%d, block %d x %d, size %d, e %d, step %d%s", n, head.type,
                    head.players ? "the player's" : "the computer's", cx, cy, k, k, size, e, step, reverse ? ", angles reversed" : "");
        int px = W / 2, py = H / 2;
        bool found = false, giveUp = false;
        float r = 0.0f;
        while (!found && !giveUp)
        {
            const float stepF = float(step);
            const int m = stepF != 0.0f ? int(r / stepF) : 0;
            const float angleStep = float(6.283185307 / double(m));
            float a = 0.0f;
            for (int i = 0; i <= m && (!found || trace >= 2); i++)
            {
                const int tx = int(detmath::Cos(double(a)) * r + cx), ty = int((reverse ? -1.0 : 1.0) * detmath::Sin(double(a)) * r + cy);
                const int vx = toVertex(tx), vy = toVertex(ty);
                bool ok;
                std::string why;     // (the trace's: the first thing that refused the spot)
                if (vehicle)
                {
                    // 0x480740: off the map fails; else every vertex's cost for the group
                    const int x0 = vx - e, y0 = vy - e, x1 = vx + e + 1, y1 = vy + e + 1;
                    ok = x0 >= 0 && y0 >= 0 && x1 <= land.Width() && y1 <= land.Height();
                    if (!ok && trace) why = "off the map";
                    // (the single-vertex search keeps inside the no-build border, as a player's vehicle's place must be)
                    if (tight)
                    {
                        const int b = setup.noBuildBorder;
                        ok = ok && vx >= b && vy >= b && vx <= land.Width() - b && vy <= land.Height() - b;
                        // (update 306) and clear of the vehicles placed already, by the two drive radii: the grid's
                        // test let five ironclads go on one spot, where they pushed each other ashore and sank
                        ok = ok && ClearOfVehicles(members[0], tx, ty);
                        if (!ok && trace && why.empty()) why = "the border or a vehicle";
                    }
                    for (int y = y0; y < y1 && ok; y++)
                        for (int x = x0; x < x1 && ok; x++)
                            if (CellCost(head.group, x, y, false) == 0)
                            {
                                ok = false;
                                if (trace)
                                {
                                    // (round 438) and what the ground there is: its type, slope and flags
                                    const auto& gv = land.At(x, y);
                                    why = "the ground at vertex " + std::to_string(x) + "," + std::to_string(y) + " (type " + std::to_string(gv.atm & 15) +
                                          ", slope " + std::to_string(gv.atm >> 4) + ", flags " + std::to_string(int(gv.flags)) + ")";
                                }
                            }
                    // each member's place in the block, asked by that member of the world's grid (0x4225B5 ->
                    // 0x47FE10: ObjectAt): the units started so far, the scenery, the buildings' parts and the
                    // bridges' segments
                    int bx = size + tx - span, by = size + ty - span, col = 0;
                    for (int j = 0; j < n && ok; j++)
                    {
                        Obstacle found;
                        if (ObjectAt(units[members[size_t(j)]], bx, by, size, found))
                        {
                            ok = false;
                            if (trace)
                                why = "member " + std::to_string(j) + " at " + std::to_string(bx) + "," + std::to_string(by) + " meets type " +
                                      std::to_string(found.type) + " (radius " + std::to_string(found.radius) + ") at " +
                                      std::to_string(int(found.x)) + "," + std::to_string(int(found.y));
                        }
                        bx += 2 * size;
                        if (++col == k) { col = 0; by += 2 * size; bx = size + tx - span; }
                    }
                }
                else
                {
                    ok = land.CanBuildAt(vx - e, vy - e, vx + e + 1, vy + e + 1, false);
                    if (!ok && trace) why = "no building ground";
                }
                if (ok && !found) { found = true; px = tx; py = ty; }
                if (trace)
                    SDL_Log("Deployment trace:   ring %.0f, angle %.0f (%d of %d): %d,%d %s%s", double(r), double(a) * 57.29577951308232, i, m,
                            tx, ty, ok ? (found && px == tx && py == ty ? "taken" : "would pass") : "refused: ", why.c_str());
                a = float(double(angleStep) + a);
            }
            r = float(double(r) + stepF);
            if (!(r <= float(W)) && float(H) < r) giveUp = true;
            if (step <= 0) giveUp = true;
        }
        // a boat (move class 5, 6) with no water it may sail anywhere near: the water vertex nearest the point,
        // rather than the land in the middle
        if (!found && vehicle && tight && (u->second.field52 == 5 || u->second.field52 == 6))
        {
            int64_t bestD = -1;
            const int b = setup.noBuildBorder;
            // inside the no-build border and clear of the vehicles placed first, then inside it, then anywhere
            for (int pass = 0; pass < 3 && bestD < 0; pass++)
            for (int y = 0; y < land.Height(); y++)
                for (int x = 0; x < land.Width(); x++)
                    if (Landscape::IsWater(land.At(x, y).atm & 15) &&
                        (pass == 2 || (x >= b && y >= b && x <= land.Width() - b && y <= land.Height() - b)))
                    {
                        const int wx = int((int64_t(x) * cell) >> 16), wy = int((int64_t(y) * cell) >> 16);
                        if (pass == 0 && !ClearOfVehicles(members[0], wx, wy)) continue;
                        const int64_t d = int64_t(wx - cx) * (wx - cx) + int64_t(wy - cy) * (wy - cy);
                        if (bestD < 0 || d < bestD) { bestD = d; px = wx; py = wy; }
                    }
            found = bestD >= 0;
            // (round 408, the owner: boats on a map without water "should be specially logged if they ever find
            // themselves anywhere", the editors' freedom aside) said, and placed in the middle as before
            if (!found)
                SDL_Log("Deployment: BOAT ON DRY LAND: type %d in sector %d, whose battle map has no water at all%s", head.type,
                        setup.sector, setup.editor ? " (a game in the editor)" : "");
        }
        if (!found && vehicle)
        {
            if (members.size() > 1)
            {
                SDL_Log("Deployment: no room for %d of type %d together; placed one by one", n, head.type);
                for (size_t idx : members) Place({ idx }, cx, cy);
                return;
            }
            if (!tight)
            {
                Place(members, cx, cy, true);
                SDL_Log("Deployment: no room for type %d's footprint; placed by its centre's ground, at %.0f,%.0f", units[members[0]].type,
                        double(units[members[0]].x), double(units[members[0]].y));
                return;
            }
        }
        if (!found) { px = W / 2; py = H / 2; }
        const int x0 = px + size - span;
        int x = x0, y = py + size - span, col = 0;
        for (size_t idx : members)
        {
            Unit& m = units[idx];
            m.x = float(x);
            m.y = float(y);
            m.heading = random::Rand() & 0xFFF;
            StartUnit(idx);          // 0x422756: not yet started (+0x18), vt+0x24 and vt+0x14
            Muster(idx, px, py);     // 0x422787: 0x80C3 with the spot
            x += 2 * size;
            if (++col == k) { col = 0; y += 2 * size; x = x0; }
        }
    }

    // (update 306) a point for the unit clear of every vehicle placed already, by the two drive radii
    bool BattleMap::ClearOfVehicles(size_t index, int x, int y) const
    {
        const int r = Radius44(units[index].type);
        for (size_t i = 0; i < units.size(); i++)
        {
            const Unit& o = units[i];
            if (i == index || !o.started || !o.vehicle) continue;
            const int need = r + Radius44(o.type);
            if (Octagonal(x, y, int(o.x), int(o.y)) < need) return false;
        }
        return true;
    }

    // 0x47EB10 (see BattleMap.h): the radius an IOB object takes from its model, kept by type as the game's write
    // over the unit table keeps it
    void BattleMap::NoteModel(int type, bool footprint)
    {
        auto u = setup.units->find(type);
        if (u == setup.units->end()) return;
        const GType* g = res.FindGType(u->second.field28);
        if (!g || g->gclass != 1) return;
        const IsoModel* m = LoadIob(u->second.field28);
        if (!m) return;
        modelRadius[type] = int(float(std::max(2 * IsoObject::HalfWidth(m->model), IsoObject::Depth(m->model))) * setup.isoColRadMul);
        // (round 606) a station's is its office's: its picture's width is mostly the platform, and the line beside it
        // stays open
        if (type == station::Type) modelRadius[type] = station::Radius;
        if (footprint) modelFootprint.insert(type);
    }

    int BattleMap::Radius44(int type) const
    {
        if (auto m = modelRadius.find(type); m != modelRadius.end()) return m->second;
        auto u = setup.units->find(type);
        return u == setup.units->end() ? 0 : int(int16_t(u->second.hitPoints));
    }

    int BattleMap::Radius46(int type) const
    {
        if (modelFootprint.count(type))
            if (auto m = modelRadius.find(type); m != modelRadius.end()) return m->second;
        auto u = setup.units->find(type);
        return u == setup.units->end() ? 0 : int(int16_t(u->second.currentHitPoints));
    }

    // The factory's (0x446B30) types built on a class whose vt+0xB8 is true: WScenery (0x489380: 0xD5-0x10F,
    // 0x111-0x115, 721-741, 845-904, 973-985), 0x48B480 (696) and 0x4873F0 (987)
    bool BattleMap::SceneryClass(int type)
    {
        return (type >= 0xD5 && type <= 0x10F) || (type >= 0x111 && type <= 0x115) || (type >= 721 && type <= 741) ||
               (type >= 845 && type <= 904) || (type >= 973 && type <= 985) || type == 696 || type == 987;
    }

    // A building's start (0x48E9D0 at 0x48EB3A-0x48EBD0): every object of the scenery list (the world's +0x11C)
    // nearer (octagonal, whole positions) than its radius (+0xAC) + the building's type's +0x46 word is taken out
    // (vt+0x78, 0x4895A0: no explosion). A tree circle goes with its trees, its children.
    // A pod is taken out the same way (its vt+0x78 is 0x4895A0 too), and a bridge (0x48D2E0 -> 0x4895A0), which
    // breaks as it goes (BridgeDies).
    void BattleMap::ClearScenery(size_t building)
    {
        const Unit& b = units[building];
        const int reach = Radius46(b.type);
        const int bx = int(b.x), by = int(b.y);
        for (size_t c = 0; c < circles.size(); c++)
        {
            Circle& circle = circles[c];
            if (!circle.alive || Octagonal(bx, by, circle.x, circle.y) >= Radius44(circle.type) + reach) continue;
            circle.alive = false;
            for (size_t i = 0; i < props.size(); i++)
                if (props[i].alive && props[i].circle == int(c)) RemoveProp(i);
        }
        for (size_t i = 0; i < props.size(); i++)
        {
            const Prop& p = props[i];
            if (!p.alive || p.circle >= 0) continue;
            if (Octagonal(bx, by, int(p.x), int(p.y)) < Radius44(p.type) + reach) RemoveProp(i);
        }
        for (size_t i = 0; i < bridgeLinks.size(); i++)
            if (!bridgeLinks[i].gone && Octagonal(bx, by, bridgeLinks[i].x, bridgeLinks[i].y) < Radius44(bridgeLinks[i].type) + reach)
                BridgeDies(i, true);
    }

    // A battle unit's renderer by its GType's class (0x47EB10): a WOF model (2) posed at its place and heading, an
    // IOB model (1) or a sprite (0). Drawn with the ground like the scenery.
    // The unit's turrets' WOF models (0x47EE10 makes each part a child object with its renderer: 742 on the Armoured
    // Lorry), turned with the turret; posed each update at the unit's point plus the part's offset turned by the
    // unit's heading, its height the unit's plus the part's z (PoseParts)
    // A part with a record 27 box is held to a point of its unit's model (+0xB0, 0x47F340): the lorries' turret
    // to piece 1, point 0, the roof. The shadows (0x13B-0x14A) and the light parts (334-346) are made here too.
    // *Provisional*: the offset's turn (x along the heading, y across it) for the parts not held; the parts' own
    // parts (a turret's gun has a sprite, GType class 6) aren't drawn.
    void BattleMap::AddPartRenderers(size_t index)
    {
        Unit& u = units[index];
        u.attached.clear();
        auto t = setup.units->find(u.type);
        if (t == setup.units->end()) return;
        int turret = 0;
        // every part is a child (0x47EE10 -> 0x47D190, added at the tail of +0x50): a building loses them from the
        // last (LoseParts)
        u.partsLeft = int(t->second.parts.size());
        for (size_t pi = 0; pi < t->second.parts.size(); pi++)
        {
            const auto& part = t->second.parts[pi];
            const bool isTurret = (part.a >= 0x2E6 && part.a <= 0x313) || (part.a >= 0x389 && part.a <= 0x38C);
            const int thisTurret = isTurret ? turret++ : -1;
            // the vehicles' shadows (0x13B-0x14A, WShadow 0x48E680): gone as they start without "Show vehicle
            // shadows" (0x48E6D0)
            const bool isShadow = part.a >= 0x13B && part.a <= 0x14A;
            if (isShadow && (!setup.showShadows || ShadowBlend().empty())) continue;
            if (part.a >= 334 && part.a <= 346)
            {
                // a light part (0x48DE80): under a parent of category 0-3 it stays when rand() % 100 is at most 100 x
                // the hour's fourth float and the parent isn't Martian; then only with "Show lights" (AddLight). It
                // goes with its unit, at the part's offset (PoseParts).
                // (the rand() only under a parent of category 0-3, 0x48DE80)
                const float chance = setup.dayTime ? setup.dayTime->sets[0].f[3] : 0.0f;
                const int category = t->second.category;
                if (category >= 0 && category <= 3)
                {
                    const int roll = random::Rand() % 100;
                    if (double(chance) * 100.0 < double(roll) || t->second.faction == 1) continue;
                }
                const int x = int(u.x) + int16_t(part.b), y = int(u.y) + int16_t(part.c);
                const int li = AddLight(part.a, x, y, land.HeightAt(x, y) + int(u.drive.lift) + int16_t(part.d));
                if (li < 0) continue;
                // its view object goes with the unit's (a dead unit's are taken out together)
                for (ViewObject& o : objects)
                    if (o.light == li) o.unit = int(index);
                Attached a;
                a.part = int(pi);
                a.light = li;
                a.ox = int16_t(part.b);
                a.oy = int16_t(part.c);
                a.oz = int16_t(part.d);
                u.attached.push_back(a);
                continue;
            }
            auto pt = setup.units->find(part.a);
            if (pt == setup.units->end()) continue;
            const int gtype = pt->second.field28;
            const GType* g = res.FindGType(gtype);
            if (g && g->gclass == 1)
            {
                // an IOB part (a building's roofs, walls and chimneys: the Factory's F_1r, Vf_2, OR_Chim): at the
                // unit's point plus its offset, on the unit's ground (0x48E9D0 puts each child at its own +0xA0 plus
                // the building's ground less the child's: the building's ground, flat under all its parts).
                // *Provisional*: the offset isn't turned with a unit's heading (the buildings don't turn).
                const IsoModel* m = LoadIob(gtype, CivilOwnLook(gtype, int(index)));
                if (!m) continue;
                const int x = int(u.x) + int16_t(part.b), y = int(u.y) + int16_t(part.c);
                // a child (+0x44 set before its vt+0x24, 0x47EE89): its model's radius is its type's +0x46 too
                // (0x47EB10), and as its parent starts it (0x47EF30 -> its vt+0x14, 0x48A8B0) its footprint goes
                // down round its own point (vt+0xE4)
                NoteModel(part.a, true);
                Occupy(part.a, float(x), float(y));
                // the part's own parts are made and started with it (0x47EE10 on the child): each wing, leg and pod of
                // a Martian building has a shadow part (331) of its own, laid from the part's renderer at its point
                LayShadows(pt->second, float(x), float(y), IsoObject::HalfWidth(m->model), IsoObject::Depth(m->model));
                const int depth = int16_t(part.c) + IsoObject::Depth(m->model);
                ViewObject v{ int(u.y) + depth, x, land.ProjectY(y, land.HeightAt(int(u.x), int(u.y)) + int16_t(part.d)), m };
                v.unit = int(index);
                v.depth = depth;
                v.part = int(pi);
                v.ownLook = m->ownLook;
                objects.push_back(v);
                Attached a;
                a.part = int(pi);
                a.ox = int16_t(part.b);
                a.oy = int16_t(part.c);
                a.oz = int16_t(part.d);
                u.attached.push_back(a);
                continue;
            }
            if (!g || g->gclass != 2 || !(isTurret || isShadow)) continue;
            const bool ownLook = CivilOwnLook(gtype, int(index));     // (MODERN: the texture pack)
            const std::vector<uint8_t>* f = &WofFile(gtype, ownLook);
            if (f->empty()) continue;
            float scale = 65536.0f;
            int follow = 0, depth = 0;
            if (setup.six)
                if (auto six = setup.six->find(gtype); six != setup.six->end())
                {
                    scale = six->second.a;
                    follow = six->second.c;
                    depth = 2 * int16_t(six->second.d);
                }
            // the object's scale (+0xA4): 1.0 as it's made (0x47D779), times the part's float (0x47EEC0), then its
            // type's (+0xA8, 0x47EE24) as it starts; the model's scales then ftol(ftol(the GType's float) x it)
            // (0x49DCA0, 0x47ED08)
            scale = float(int(float(int(scale)) * (part.f * pt->second.scale)));
            std::unique_ptr<WofInstance> w;
            try { w = std::make_unique<WofInstance>(*f, scale, follow); }
            catch (const std::exception&) { continue; }
            Attached a;
            a.part = int(pi);
            a.wof = w.get();
            a.ox = int16_t(part.b);
            a.oy = int16_t(part.c);
            a.oz = int16_t(part.d);
            a.turret = thisTurret;
            if (part.box[0] >= 0) { a.piece = part.box[0]; a.vertex = part.box[1]; }
            if (isShadow)
            {
                // 0x48E700: drawn darkening (+0x48 0x20), its x scale x (|the sun's cos| + 1); one behind its
                // unit (0x48E850: its renderer's +0x26 and +0x1E the parent's less 1)
                a.shadow = true;
                w->SetShadow(ShadowBlend().data());
                w->ScaleX(std::fabs(sun.across) - -1.0f);
                depth = -1;
                for (const ViewObject& o : objects)
                    if (o.unit == int(index) && o.light < 0 && (!o.wof || o.wof == u.wof)) { depth = o.depth - 1; break; }
            }
            u.attached.push_back(a);
            objects.push_back({ int(u.y) + depth, 0, 0, nullptr, w.get(), g->paletteSlot, 0, -1, int(index), depth, -1, -1, int(pi) });
            objects.back().ownLook = ownLook;
            wofs.push_back(std::move(w));
        }
        PoseParts(u);
        PoseLightViews();
        // its shadow parts (0x14B-0x14D): a unit's are laid as they start like the scenery's (0x48E460), from its
        // renderer as it stands: an IOB model's half width and depth; a WOF's +0x28 / +0x2A are still what its
        // constructor gave them (0x49DB06: less and plus its GType's record 6 second word, 0x4F0532; the drawn
        // extents only replace them at its first draw, 0x49DC2C) and its +0x26 the posed model's (0x47F3A3)
        if (!u.vehicle)
        {
            int hw = 0, depth = 1;
            bool has = false;
            for (const ViewObject& o : objects)
            {
                if (o.unit != int(index) || o.part >= 0 || o.light >= 0) continue;
                if (o.model) { hw = IsoObject::HalfWidth(o.model->model); depth = IsoObject::Depth(o.model->model); has = true; }
                else if (o.wof && o.wof == u.wof)
                {
                    if (setup.six)
                        if (auto six = setup.six->find(t->second.field28); six != setup.six->end()) hw = int16_t(six->second.d);
                    depth = u.wof->PosedDepth();
                    has = true;
                }
                if (has) break;
            }
            if (has) LayShadows(t->second, u.x, u.y, hw, depth);
        }
    }

    // The guns' own visuals (vt+0x4C 0x495180 and vt+0xE4 0x495280, the quads made at the gun's start, vt+0xE0
    // 0x4950D0: four atlas quads of the gun type's GType, 16-pixel cells, +0x26 0x40). While the fire cycle is in 2
    // (firing) and the type has a GType (0x4950D0 also sets each quad's level, vt+0x18 = 0x40F040, to the type's +0xA1
    // / 4): quad i shows cell (the type's +0x2C x 16 + i + the phase), the phase (+0xA8)
    // going on by 4 each draw and back to 0 at 16; then the quads are laid from the gun's point (+0x78..+0x80) to
    // its target's (+0xBC..+0xC4), both projected (x, the iso y less the height x 0x2C3E63FB >> 14, plus the top),
    // in four steps of a quarter of the way, each one's half width (along the screen normal) going from the type's
    // record 12 +0xA to +0xC by a quarter of the difference a step; a quad's near corners are (X +- p, Y +- q) and
    // its far ones (X' +- p', Y' +- q'), the texture's far end at the target. Each is put in the view a quarter of
    // the way further back (its +0x1E from the gun's y + 40), and its +0x26 0x40 (0x495162) added for the sort.
    // Drawn with the view's objects by their places (BeamItem keys), the shells' class's sprite at the target too.
    // *Provisional*: a gun not held to a point is taken at its unit's place and height. The sprite's flag (+0x14 bit
    // 0) draws it at 50% (update 170; the engine had taken the blend for the 8-bit screen's only).
    void BattleMap::BuildBeams(std::vector<BeamItem>& out) const
    {
        out.clear();
        if (!setup.units || !setup.weapons) return;
        auto project = [&](int x, int y, int z, int& sx, int& sy) {
            sx = x - scrollX;
            sy = land.ProjectY(y, z) - scrollY;
        };
        for (const Unit& u : units)
        {
            if (u.fogged || u.hidden) continue;
            for (const Gun& g : u.guns)
            {
                // the shells' class's draw (0x4885C0) steps its sprite (0x40EFB0 with 0x100) on every draw, firing or
                // not; 0x495180 shows it only in state 2
                int flash = 0;
                if (g.cls == 0)
                    if (const Sprite* sp = res.GetSprite(0xFF); sp && sp->FrameCount() > 0)
                    {
                        flash = g.flashFrame % sp->FrameCount();
                        g.flashFrame = (g.flashFrame + 1) % sp->FrameCount();
                    }
                if (g.state != 2) continue;
                auto gt = setup.units->find(g.type);
                if (gt == setup.units->end() || !gt->second.field28) continue;
                const GType* gg = res.FindGType(gt->second.field28);
                if (!gg || gg->gclass != 6) continue;
                const std::vector<uint8_t>* atlas = res.GetRaw(gt->second.field28);
                if (!atlas || atlas->empty()) continue;
                auto st = slotTables.find(gg->paletteSlot);
                const ShadeTable* shade = st != slotTables.end() ? &st->second : res.GetShade(gg->paletteSlot);
                if (!shade) continue;
                const int level = (gt->second.fieldA1 & 0xFFFF) >> 2;
                auto w = setup.weapons->find(g.type);
                const int w1 = w != setup.weapons->end() ? int16_t(w->second[5]) : 0;
                const int w2 = w != setup.weapons->end() ? int16_t(w->second[6]) : 0;
                // 0x495180: the frames
                int frames[4];
                for (int i = 0; i < 4; i++) frames[i] = int(double(int64_t(gt->second.counterFrame) * 16 + i) + g.beamPhase);
                g.beamPhase = float(g.beamPhase - -4.0f);
                if (g.beamPhase == 16.0f) g.beamPhase = 0;
                // the gun's own point (PoseChildren)
                const int gx = g.x, gy = g.y, gz = g.z;
                // 0x495280: the quads
                int x0, y0, x1, y1;
                project(gx, gy, gz, x0, y0);
                project(g.tx, g.ty, g.tz, x1, y1);
                double len = std::sqrt(double(x0 - x1) * (x0 - x1) + double(y0 - y1) * (y0 - y1));
                if (!(len > 0.0)) continue;
                // the rockets' and mortars' (0x488980, their vt+0xE4): the quads end record 12's +0xE (word 7) plus
                // 0 to 4 from the gun, whatever the target's distance (0x495280's last argument: the far end taken to
                // that length along the way); the shells' and WProjectile's (0x4885F0, 0x495180) pass 0 and reach the
                // target. (Update 265, a tester's report: the rockets' firing was stretched to the target.)
                // The game takes the 0-4 from its random table (0x4025F0) as it draws; here from the gun and the
                // draw, so drawing never moves the game's random numbers
                if ((g.cls == 1 || g.cls == 2) && w != setup.weapons->end())
                    if (const int reach = int16_t(w->second[7]) + int((uint32_t(g.flashFrame) * 2654435761u + uint32_t(ticks) * 40503u + uint32_t(g.type)) >> 29) % 5; reach > 0)
                    {
                        x1 = int(double(x1 - x0) * reach / len + x0);
                        y1 = int(double(y1 - y0) * reach / len + y0);
                        len = std::sqrt(double(x0 - x1) * (x0 - x1) + double(y0 - y1) * (y0 - y1));
                        if (!(len > 0.0)) continue;
                    }
                const float dx = float(x1 - x0), dy = float(y1 - y0);
                const float ux = float(dx / len), uy = float(dy / len);
                const float stepX = dx * 0.25f, stepY = dy * 0.25f;
                float px = uy * float(w1), py = -ux * float(w1);
                const float pxg = uy * float(w2 - w1) * 0.25f, pyg = -ux * float(w2 - w1) * 0.25f;
                float X = float(x0), Y = float(y0);
                // each quad's place in the view (+0x1E): the gun's y + 40, a quarter of the way on each; the view
                // sorts by +0x1E + +0x26 (0x40D993), and the gun's start gives each quad +0x26 0x40 (0x495162), so
                // a ray is drawn over what stands within 64 in front of its target, as the HQ's corner sandbags
                // (update 265: without it the corners covered rays aimed at the HQ)
                int key = gy + 40 + 0x40;
                const int keyStep = (g.ty - gy) / 4;
                for (int i = 0; i < 4; i++)
                {
                    const float X1 = X + stepX, Y1 = Y + stepY;
                    const float pn = px + pxg, qn = py + pyg;
                    BeamItem b;
                    b.key = key;
                    b.atlas = atlas;
                    b.shade = shade;
                    b.level = level;
                    const int q[4][2] = { { int(X1 - pn), int(Y1 - qn) }, { int(X1 + pn), int(Y1 + qn) },
                                          { int(X + px), int(Y + py) }, { int(X - px), int(Y - py) } };
                    std::memcpy(b.q, q, sizeof(q));
                    // 0x49D7E0: the cell's place in the 256-wide atlas
                    const int f = frames[i];
                    b.cell = size_t(f / 16) * 16 * 256 + size_t(f % 16) * 16;
                    out.push_back(b);
                    px = pn;
                    py = qn;
                    X = X1;
                    Y = Y1;
                    if (i < 3) key += keyStep;
                }
                // the shells' class (0x4884C0 / 0x4885C0 / 0x4885F0) also shows a sprite at the target, GType 0xFF
                // (BOTTOM2.SPR) at the type's +0xA1 / 4, a frame on each draw (0x40EFB0), 4 nearer than the last quad
                if (g.cls == 0)
                    if (const Sprite* sp = res.GetSprite(0xFF); sp && sp->FrameCount() > 0)
                    {
                        BeamItem b;
                        b.key = key - 4;
                        b.sprite = 0xFF;
                        b.frame = flash;
                        b.x = x1;
                        b.y = y1;
                        b.level = level;
                        out.push_back(b);
                    }
            }
        }
        std::stable_sort(out.begin(), out.end(), [](const BeamItem& a, const BeamItem& b) { return a.key < b.key; });
    }

    void BattleMap::DrawBeam(const BeamItem& b, Canvas& canvas, const TerrainView::Target& t) const
    {
        if (b.sprite)
        {
            const GType* g = res.FindGType(b.sprite);
            const IndexedImage* image = res.GetFrame(b.sprite, b.frame);
            const ShadeTable* shade = g ? res.GetShade(g->paletteSlot) : nullptr;
            // the glow's sprite has +0x14 bit 0 too (0x48855F): at 50%
            if (g && image && shade) canvas.DrawImage(*image, shade->Level(b.level), b.x - g->hotX, b.y - g->hotY, Canvas::Blend::Translucent);
            return;
        }
        if (b.atlas && b.shade) DrawAtlasQuad(t, *b.shade, *b.atlas, b.cell, 16, b.q, b.level);
    }


    // dat\b16.hsh, loaded once (PolyLib's set-up 0x40FEA0 reads it for a 16-bit screen; b15.hsm and b8.shl are the
    // other depths')
    const std::vector<uint16_t>& BattleMap::ShadowBlend()
    {
        if (shadowBlend.empty())
            if (auto data = res.LoadFile("dat\\b16.hsh"); data && data->size() >= 64 * 512)
            {
                shadowBlend.resize(64 * 256);
                for (size_t i = 0; i < shadowBlend.size(); i++) shadowBlend[i] = uint16_t((*data)[i * 2] | ((*data)[i * 2 + 1] << 8));
            }
        return shadowBlend;
    }

    // (round 591) each light PoseParts moved: its view objects where it now is (as AddLight put them: its point, the
    // key its y less 32 and its range), from the light as it stands, so a slot taken again since is right too
    void BattleMap::PoseLightViews()
    {
        if (std::find(lightsPosed.begin(), lightsPosed.end(), char(1)) == lightsPosed.end()) return;
        for (ViewObject& o : objects)
            if (o.light >= 0 && size_t(o.light) < lightsPosed.size() && lightsPosed[size_t(o.light)] && size_t(o.light) < lights.size())
            {
                const Light& l = lights[size_t(o.light)];
                o.x = l.x;
                o.y = l.y;
                o.key = l.y + (-32 - l.range);
            }
        std::fill(lightsPosed.begin(), lightsPosed.end(), char(0));
    }

    void BattleMap::PoseParts(Unit& u)
    {
        const double a = double(u.heading & 0xFFF) * 0.000244140625 * 6.283185307;
        const double c = detmath::Cos(a), s = detmath::Sin(a);
        for (Attached& p : u.attached)
        {
            if (p.light >= 0 && size_t(p.light) < lights.size())
            {
                // the light keeps to its unit: the part's offset turned with it, raised 16 (as AddLight)
                Light& l = lights[size_t(p.light)];
                l.x = int(u.x + float(p.ox * c - p.oy * s));
                l.y = int(u.y + float(p.ox * s + p.oy * c));
                l.z = land.HeightAt(l.x, l.y) + int(u.drive.lift) + p.oz + 16;
                if (lightsPosed.size() <= size_t(p.light)) lightsPosed.resize(size_t(p.light) + 1, 0);
                lightsPosed[size_t(p.light)] = 1;
                continue;
            }
            if (!p.wof) continue;   // an IOB part stays where it was put (a building's)
            if (p.shadow)
            {
                // 0x48E750: its height offset (+0xA0) takes it down to the ground (0 on a bridge link), and its x
                // offset (+0x98) is ((h / 12) + 1) x the sun's cos x -6, h the unit's height plus its model's lowest
                // screen point (+0x70; that alone on a link)
                const int lowest = u.wof ? u.wof->MaxY() : 0;
                const double h = u.drive.link ? double(lowest) : double(u.drive.lift) + lowest;
                p.oz = u.drive.link ? 0 : int(-u.drive.lift);
                p.ox = int(float((h * 0.08333333333333333 - -1.0) * sun.across * -6.0));
            }
            int heading = u.heading;
            if (p.turret >= 0 && size_t(p.turret) < u.turrets.size()) heading += u.turrets[size_t(p.turret)].turn;
            // held to a point of its unit's model (+0xB0): after the unit's pose (0x47F3C3) its offset is that point
            // less the unit's place (vt+0x38), so it's put on the point itself (vt+0x7C)
            if (int at[3]; p.piece >= 0 && u.wof && u.wof->WorldPoint(p.piece, p.vertex, at))
            {
                p.wof->Transform(land, heading & 0xFFF, at[0], at[1], at[2]);
                continue;
            }
            const int x = int(u.x + float(p.ox * c - p.oy * s));
            const int y = int(u.y + float(p.ox * s + p.oy * c));
            p.wof->Transform(land, heading & 0xFFF, x, y, int(float(land.HeightAt(x, y)) + u.drive.lift) + p.oz);
        }
        PoseChildren(u);
    }

    // The children's own points (+0x78..+0x80), as 0x47F340 poses each child after its parent: a turret on the point
    // of its unit's model it's held to (+0xB0), else at its offset turned with the unit; a gun on the point of its
    // parent's model (its turret's, else its unit's) it's held to, else at its offset turned with its parent. The
    // range tests, the shells' launch and the aim's jitter measure from these.
    void BattleMap::PoseChildren(Unit& u)
    {
        const double a = double(u.heading & 0xFFF) * 0.000244140625 * 6.283185307;
        const double c = detmath::Cos(a), s = detmath::Sin(a);
        const int ground = land.HeightAt(int(u.x), int(u.y)) + int(u.drive.lift);
        for (size_t k = 0; k < u.turrets.size(); k++)
        {
            Turret& t = u.turrets[k];
            const Attached* at = nullptr;
            for (const Attached& p : u.attached)
                if (p.turret == int(k)) { at = &p; break; }
            if (int w[3]; at && at->piece >= 0 && u.wof && u.wof->WorldPoint(at->piece, at->vertex, w)) { t.x = w[0]; t.y = w[1]; t.z = w[2]; continue; }
            t.x = int(u.x + float(t.ox * c - t.oy * s));
            t.y = int(u.y + float(t.ox * s + t.oy * c));
            t.z = ground + t.oz;
        }
        for (Gun& g : u.guns)
        {
            const WofInstance* parent = u.wof;
            int px = int(u.x), py = int(u.y), pz = ground, heading = u.heading;
            if (g.turret >= 0 && size_t(g.turret) < u.turrets.size())
            {
                const Turret& t = u.turrets[size_t(g.turret)];
                px = t.x; py = t.y; pz = t.z; heading += t.turn;
                parent = nullptr;
                for (const Attached& p : u.attached)
                    if (p.turret == g.turret) parent = p.wof;
            }
            if (int w[3]; g.piece >= 0 && parent && parent->WorldPoint(g.piece, g.vertex, w)) { g.x = w[0]; g.y = w[1]; g.z = w[2]; continue; }
            const double b = double(heading & 0xFFF) * 0.000244140625 * 6.283185307;
            const double cb = detmath::Cos(b), sb = detmath::Sin(b);
            g.x = int(float(px) + float(g.ox * cb - g.oy * sb));
            g.y = int(float(py) + float(g.ox * sb + g.oy * cb));
            g.z = pz + g.oz;
        }
    }

    void BattleMap::AddRenderer(int type, float x, float y, int heading, int unit)
    {
        if (!setup.units) return;
        auto u = setup.units->find(type);
        if (u == setup.units->end()) return;
        const int gtype = u->second.field28;
        const GType* g = res.FindGType(gtype);
        if (!g) return;
        const int ix = int(x), iy = int(y);
        if (g->gclass == 2)
        {
            const bool ownLook = CivilOwnLook(gtype, unit);           // (MODERN: the texture pack)
            const std::vector<uint8_t>* f = &WofFile(gtype, ownLook);
            if (f->empty()) return;
            float scale = 65536.0f;
            int follow = 0, depth = 0;
            if (setup.six)
                if (auto six = setup.six->find(gtype); six != setup.six->end())
                {
                    scale = six->second.a;
                    follow = six->second.c;
                    depth = 2 * int16_t(six->second.d);
                }
            // the object's scale (+0xA4: 1.0 times its type's +0xA8 float, 0x47EE24) on the model's (0x47ED08)
            scale = float(int(float(int(scale)) * u->second.scale));
            std::unique_ptr<WofInstance> w;
            try { w = std::make_unique<WofInstance>(*f, scale, follow); }
            catch (const std::exception&) { return; }
            w->Transform(land, heading, ix, iy, land.HeightAt(ix, iy));
            objects.push_back({ iy + depth, 0, 0, nullptr, w.get(), g->paletteSlot, 0, -1, unit, depth });
            objects.back().ownLook = ownLook;
            if (unit >= 0) units[size_t(unit)].wof = w.get();
            wofs.push_back(std::move(w));
        }
        else if (g->gclass == 1)
        {
            const IsoModel* m = LoadIob(gtype, CivilOwnLook(gtype, unit));
            if (!m) return;
            // with its unit, so it goes as the unit does
            ViewObject v{ iy + IsoObject::Depth(m->model), ix, land.ProjectY(iy, land.HeightAt(ix, iy)), m };
            v.unit = unit;
            v.ownLook = m->ownLook;
            v.depth = IsoObject::Depth(m->model);
            objects.push_back(v);
        }
        else if (g->gclass == 0 && res.GetFrame(gtype, 0))
        {
            // (a sprite child, such as a building's corner markers, goes with its unit too: until update 239 it
            // was left behind when its building was destroyed unfinished)
            ViewObject v{ iy + 1, ix, land.ProjectY(iy, land.HeightAt(ix, iy)), nullptr, nullptr, g->paletteSlot, gtype };
            v.unit = unit;
            objects.push_back(v);
        }
    }

    // Each renderer's key is its +0x1E (the object's y, 0x47F516) + its +0x26, as the original's view list sorts them
    // (0x40D750), worked out each update after the poses:
    //   a unit's own WOF: +0x26 half the posed model's depth extent (0x47F340, every pose); on a bridge link the
    //     bridge adds 0x30 to +0x1E and 0x40 to +0x26 (0x491730 -> 0x4984C0), so a rider draws over the deck;
    //   a turret: the hull's +0x1E + 1 and +0x26 + 1 (0x489AE0), just after its hull;
    //   a shadow: the hull's less 1 each (0x48E850), only while the hull's height is 0 or more (else it stays);
    //   another WOF part: its own place and posed depth;
    //   a mine's or sinker's marker: +0x1E never set (0x4650) and +0x26 0x20 (0x48CD69, 0x499320), so after
    //     everything, at the object's +0x2C / +0x30, its point raised by its type's +0x41 (0x47F480 / 0x4406A0);
    //   the rest (IOB models, building parts, corners): the unit's y + their own depth.
    void BattleMap::RekeyViews()
    {
        struct Hull { int y = 0, depth = 0; bool set = false; };
        std::vector<Hull> hulls(units.size());
        for (ViewObject& o : objects)
        {
            if (o.unit < 0 || size_t(o.unit) >= units.size() || o.light >= 0) continue;
            const Unit& u = units[size_t(o.unit)];
            if (!o.wof || o.wof != u.wof || o.part >= 0) continue;
            int y = int(u.y), depth = o.wof->PosedDepth();
            if (u.drive.link) { y += 0x30; depth += 0x40; }
            o.depth = depth;
            o.key = y + depth;
            hulls[size_t(o.unit)] = { y, depth, true };
        }
        for (ViewObject& o : objects)
        {
            if (o.unit < 0 || size_t(o.unit) >= units.size() || o.light >= 0 || o.effect >= 0) continue;
            const Unit& u = units[size_t(o.unit)];
            const Hull& h = hulls[size_t(o.unit)];
            if (o.sprite == 0x359 || o.sprite == 0x35A)
            {
                const int ix = int(u.x), iy = int(u.y);
                int raise = 0;
                if (auto t = setup.units->find(u.type); t != setup.units->end()) raise = t->second.size41;
                o.x = ix;
                o.y = land.ProjectY(iy, land.HeightAt(ix, iy) + int(u.drive.lift)) - raise;
                o.depth = 0x20;
                o.key = 0x4650 + 0x20;
                continue;
            }
            if (o.wof && o.wof == u.wof && o.part < 0) continue;
            if (o.wof && o.part >= 0)
            {
                const Attached* a = nullptr;
                for (const Attached& at : u.attached)
                    if (at.part == o.part) { a = &at; break; }
                if (a && a->shadow)
                {
                    if (!h.set || u.drive.lift < 0.0f) continue;
                    o.depth = h.depth - 1;
                    o.key = h.y - 1 + o.depth;
                }
                else if (a && a->turret >= 0 && h.set)
                {
                    o.depth = h.depth + 1;
                    o.key = h.y + 1 + o.depth;
                }
                else
                {
                    o.depth = o.wof->PosedDepth();
                    o.key = o.wof->WorldY() + o.depth;
                }
                continue;
            }
            o.key = int(u.y) + o.depth;
        }
        // the renderer's level (vt+0x5C, from each object's update 0x48B3D0): ftol(the fog level there (0x48B050) x
        // 255) (0x48B2A0, 0x48B2D0, WScenery's 0x4897D0), or x its type's +0xA1 for a street lamp (type 0x110,
        // 0x48F2E0) or type 0x1C0 (0x48D000); a sprite keeps it >> 2 (0x40F040). The flying objects' vt+0x5C does
        // nothing (nullsub_3), nor do the lights'.
        std::vector<int> unitBright(units.size(), 255);
        for (size_t i = 0; i < units.size(); i++) unitBright[i] = int(FogLevelAt(units[i].type, units[i].x, units[i].y) * 255.0f);
        for (ViewObject& o : objects)
        {
            if (o.light >= 0 || o.effect >= 0) continue;
            if (o.unit >= 0 && size_t(o.unit) < units.size())
            {
                if (o.sprite == 0x359 || o.sprite == 0x35A) continue;   // the markers are renderers of their own
                o.bright = unitBright[size_t(o.unit)];
                continue;
            }
            if (o.prop >= 0 && size_t(o.prop) < props.size())
            {
                const Prop& p = props[size_t(o.prop)];
                int of = 255;
                if (p.type == 0x110 || p.type == 0x1C0)
                    if (auto t = setup.units->find(p.type); t != setup.units->end()) of = t->second.fieldA1 & 0xFF;
                o.bright = int(FogLevelAt(p.type, p.x, p.y) * float(of));
                if (o.sprite) o.level = o.bright >> 2;
            }
            else if (o.wof && o.unit < 0)
            {
                // a bridge's segments (types 0x1CC-0x1CE) are objects of type 0x1C0's class (the factory's 0x447541,
                // 0x48CFB0), children of the bridge each at its own point: their vt+0x5C is that class's (0x48D000),
                // the fog level round the point x the type's +0xA1 (150 for the three), so a deck is drawn at
                // 150 / 255 of a vehicle's brightness at best
                for (const BridgeLink& b : bridgeLinks)
                    for (size_t k = 0; k < b.segments.size() && k < b.segmentAt.size(); k++)
                        if (b.segments[k] == o.wof)
                        {
                            int of = 255;
                            if (auto t = setup.units->find(b.segmentType); t != setup.units->end()) of = t->second.fieldA1 & 0xFF;
                            o.bright = int(FogLevelAt(b.segmentType, float(b.segmentAt[k].first), float(b.segmentAt[k].second)) * float(of));
                        }
            }
        }
        std::stable_sort(objects.begin(), objects.end(), [](const ViewObject& a, const ViewObject& b) { return a.key < b.key; });
    }

    float BattleMap::Progress(const Unit& u) const
    {
        if (u.ref < 0 || size_t(u.ref) >= setup.groups.size()) return 1.0f;
        return setup.groups[size_t(u.ref)].progress;
    }

    int BattleMap::AddGroup(bool players)
    {
        const int g = int(groupTargets.size());
        groupPlayers.push_back(players);
        selected.push_back(false);
        groupStance.push_back(1);
        groupTargets.push_back(GroupTarget{});
        groupMode.push_back(0);
        groupRange.push_back(100000);
        groupTicks.push_back(0);
        groupInterval.push_back(90);
        groupHomeX.push_back(0);
        groupHomeY.push_back(0);
        groupBusy.push_back(false);
        groupHalted.push_back(false);
        groupOrdered.push_back(false);
        groupArrived.push_back(0);
        groupSelfMove.push_back(false);
        grounds.push_back(GroundGroup{});
        return g;
    }

    // 0x4802E0: +0x4E the engagement range, from 100000 the least of each member's sight (+0x48) and its vt+0xB0, its
    // guns' longest record 12 +0 range, or 10000 with none (0x495850); +0x5C the think interval, its members' type
    // +0x92 words summed over the count (ftol; 0x480533, 0x4805B5-0x4805E1); +0x54 the stance, the members' +0xD8
    // averaged (ftol(sum + 0.5) / n) once they've started; and the ground costs (SetUpGrounds)
    void BattleMap::RecomputeGroup(int group)
    {
        if (group < 0 || size_t(group) >= groupRange.size()) return;
        int range = 100000, sum = 0, n = 0, stances = 0;
        for (const Unit& u : units)
        {
            if (u.group != group) continue;
            auto t = setup.units->find(u.type);
            if (t == setup.units->end()) continue;
            // the range only from the vehicle members (+0xB8 bit 0, 0x48043A-0x48050E)
            if (u.vehicle)
            {
                int r = u.guns.empty() ? 10000 : 0;
                for (const Gun& g : u.guns) r = std::max(r, WeaponData(g.type)[0]);
                range = std::min({ range, ObjOjd::Vision(t->second, setup.armour), r });
            }
            sum += int16_t(t->second.field92);
            stances += u.stance;
            n++;
        }
        groupRange[size_t(group)] = int16_t(range);    // a word (+0x4E): a group with no vehicle keeps 100000 as 0x86A0
        groupInterval[size_t(group)] = n ? sum / n : 0;     // (an empty group's +0x5C 0, 0x4802E0: update 306)
        if (n && size_t(group) >= setup.groups.size()) groupStance[size_t(group)] = int(double(stances) + 0.5) / n;
    }

    // (round 411, TASKLIST A3 and O1, the owner: the map markers, "suggestions for where AI should build things") in
    // the battle map editor, the sector's build sites from AI.ojd (the computer player's plan, each faction's own) as
    // markers on the ground: the Humans' blue, the Martians' red, a cross in a square; the one under the mouse named
    // in a box as a unit's label is. I hides and shows them. Only in the editor: a game is drawn as it was.
    void BattleMap::DrawNodes(Canvas& canvas) const
    {
        if (!setup.editor || !nodesShown || rfX.empty()) return;
        uint32_t* out = canvas.Pixels();
        const int W = canvas.Width(), H = canvas.Height();
        auto put = [&](int x, int y, uint32_t c) { if (x >= 0 && y >= 0 && x < W && y < H) out[size_t(y) * size_t(W) + size_t(x)] = c; };
        const int32_t cell = land.Cell(), half = land.HalfCell();
        // a node's vertex to the screen, as a waypoint is aimed at (Driving.cpp: v x the cell less a half, >> 16)
        auto screen = [&](int vx, int vy, int& sx, int& sy) {
            const int wx = int32_t(int64_t(vx) * cell - half) >> 16, wy = int32_t(int64_t(vy) * cell - half) >> 16;
            sx = wx - scrollX;
            sy = land.ProjectY(wy, land.HeightAt(std::max(0, wx), std::max(0, wy))) - scrollY;
        };
        auto line = [&](int x0, int y0, int x1, int y1, uint32_t c) {
            const int n = std::max({ std::abs(x1 - x0), std::abs(y1 - y0), 1 });
            if (n > 4000) return;
            for (int i = 0; i <= n; i++) put(x0 + (x1 - x0) * i / n, y0 + (y1 - y0) * i / n, c);
        };
        // the group a red node is judged for: the first selected vehicle's
        int group = -1;
        for (const Unit& u : units)
            if (u.health > 0 && u.vehicle && u.group >= 0 && size_t(u.group) < selected.size() && selected[size_t(u.group)]) { group = u.group; break; }
        const size_t gridNodes = size_t(rfCols) * size_t(rfRows);
        for (size_t n = 0; n < rfX.size(); n++)
        {
            int sx = 0, sy = 0;
            screen(rfX[n], rfY[n], sx, sy);
            if (sx < -4 || sy < -4 || sx > W + 4 || sy > H + 4) continue;
            if (n >= gridNodes)
            {
                for (int dy = -2; dy <= 2; dy++)
                    for (int dx = -2; dx <= 2; dx++) put(sx + dx, sy + dy, 0xFFE040u);
                continue;
            }
            const int vx = std::clamp(int(rfX[n]), 0, land.Width() - 1), vy = std::clamp(int(rfY[n]), 0, land.Height() - 1);
            uint32_t c = Landscape::IsWater(land.At(vx, vy).atm & 15) ? 0x4080FFu : 0xD0D0D0u;
            if (group >= 0 && CellCost(group, rfX[n], rfY[n], true) == 0) c = 0xFF3030u;
            put(sx, sy, c); put(sx + 1, sy, c); put(sx, sy + 1, c); put(sx + 1, sy + 1, c);
        }
        for (const BridgeLink& b : bridgeLinks)
        {
            if (b.gone || b.nodeA < 0 || b.nodeB < 0 || size_t(b.nodeA) >= rfX.size() || size_t(b.nodeB) >= rfX.size()) continue;
            int ax = 0, ay = 0, bx = 0, by = 0;
            screen(rfX[size_t(b.nodeA)], rfY[size_t(b.nodeA)], ax, ay);
            screen(rfX[size_t(b.nodeB)], rfY[size_t(b.nodeB)], bx, by);
            line(ax, ay, bx, by, 0xFFE040u);
        }
        // the selected units' routes, as they follow them
        for (const Unit& u : units)
        {
            if (u.health <= 0 || !u.drive.route || u.group < 0 || size_t(u.group) >= selected.size() || !selected[size_t(u.group)]) continue;
            const auto& nodes = u.drive.route->nodes;
            int px = 0, py = 0;
            for (size_t k = 0; k < nodes.size(); k++)
            {
                int sx = 0, sy = 0;
                screen(nodes[k].x, nodes[k].y, sx, sy);
                if (k > 0) line(px, py, sx, sy, 0x40FF60u);
                const uint32_t c = int(k) == u.drive.waypoint + 1 ? 0xFFFFFFu : 0x40FF60u;
                for (int dy = -1; dy <= 1; dy++)
                    for (int dx = -1; dx <= 1; dx++) put(sx + dx, sy + dy, c);
                px = sx; py = sy;
            }
        }
    }

    void BattleMap::DrawSites(Canvas& canvas) const
    {
        if (!setup.editor || !sitesShown || setup.sites.empty()) return;
        uint32_t* out = canvas.Pixels();
        const int W = canvas.Width(), H = canvas.Height();
        auto put = [&](int x, int y, uint32_t c) { if (x >= 0 && y >= 0 && x < W && y < H) out[size_t(y) * size_t(W) + size_t(x)] = c; };
        const Setup::SiteMark* hovered = nullptr;
        int hx = 0, hy = 0;
        for (const Setup::SiteMark& s : setup.sites)
        {
            if (!s.x && !s.y) continue;
            const int sx = s.x - scrollX, sy = land.ProjectY(s.y, land.HeightAt(s.x, s.y)) - scrollY;
            if (sx < -8 || sy < -8 || sx > W + 8 || sy > H + 8) continue;
            const uint32_t c = s.faction == 0 ? 0x40A0FFu : 0xFF5030u;
            for (int d = -5; d <= 5; d++)
            {
                put(sx + d, sy - 5, c); put(sx + d, sy + 5, c); put(sx - 5, sy + d, c); put(sx + 5, sy + d, c);
                if (d >= -3 && d <= 3) { put(sx + d, sy + d, c); put(sx + d, sy - d, c); }
            }
            if (mouseX >= 0 && std::abs(mouseX - sx) <= 7 && std::abs(mouseY - sy) <= 7) { hovered = &s; hx = sx; hy = sy; }
        }
        if (!hovered || !setup.units) return;
        const Font* font = res.GetFont(0x6F);
        auto t = setup.units->find(hovered->type);
        if (!font || t == setup.units->end() || !t->second.nameText) return;
        const std::string name = res.String(t->second.nameText);
        if (name.empty()) return;
        const int tw = font->Measure(name), th = font->Height();
        const Rect box{ hx - tw / 2 - 3, hy - 9 - th - 4, tw + 6, th + 4 };
        for (int y = box.y; y < box.y + box.h; y++)
            for (int x = box.x; x < box.x + box.w; x++)
            {
                const bool edge = x == box.x || y == box.y || x == box.x + box.w - 1 || y == box.y + box.h - 1;
                put(x, y, edge ? (hovered->faction == 0 ? 0x40A0FFu : 0xFF5030u) : (res.Human() ? 0xC0C0C0u : 0u));   // (the labels' fill: font 0x6F reads on it)
            }
        canvas.DrawString(0x6F, name, { box.x + 3, box.y + 2, tw, th }, 0);
    }

    // The label of a unit gone under (vt+0x17C, 0x4991D0, made as vt+0x188(1) hides one of the player's, 0x499150;
    // gone again as it comes up, vt+0x180): a BoxedText (0x49D260, the tool tip's class) of the unit's name
    // (0x440720) in font 0x6F at its screen point (+0x2C / +0x30), made with grey (dword_4DAF90) in a Human game
    // and black (dword_4DAF88) in a Martian one, its box 2 out on the left and top and 1 on the right and bottom
    // (0x4163C0); it draws as the tool tip does (0x49D300: the box filled, a 1 pixel outline).
    // *Provisional*: taken as centred on the screen point, like the tool tip on its own.
    void BattleMap::DrawLabels(Canvas& canvas) const
    {
        if (!setup.units) return;
        const Font* font = res.GetFont(0x6F);
        if (!font) return;
        for (const Unit& u : units)
        {
            if (!Mine(u) || !u.under || !Sinker(u.type)) continue;
            auto t = setup.units->find(u.type);
            if (t == setup.units->end() || !t->second.nameText) continue;
            const std::string& name = res.String(t->second.nameText);
            if (name.empty()) continue;
            int sx = 0, sy = 0;
            UnitScreen(u, sx, sy);
            const int tw = font->Measure(name), th = font->Height();
            const int w = tw + 2, h = th + 2;
            const Rect text{ sx - w / 2 + 1, sy - h / 2 + 1, tw, th };
            const Rect box{ sx - w / 2 - 2, sy - h / 2 - 2, w + 3, h + 3 };
            const uint32_t fill = res.Human() ? 0xC0C0C0 : 0;
            auto six = [](int v) { return uint32_t((v * 255 + 31) / 63); };
            const uint32_t outline = res.Human() ? 0 : (six(12) << 16 | six(42) << 8 | six(4));
            uint32_t* out = canvas.Pixels();
            for (int y = box.y; y < box.y + box.h; y++)
                for (int x = box.x; x < box.x + box.w; x++)
                {
                    if (x < 0 || y < 0 || x >= canvas.Width() || y >= canvas.Height()) continue;
                    const bool edge = x == box.x || y == box.y || x == box.x + box.w - 1 || y == box.y + box.h - 1;
                    out[size_t(y) * size_t(canvas.Width()) + size_t(x)] = edge ? outline : fill;
                }
            canvas.DrawString(0x6F, name, text, TextCentreX | TextCentreY);
        }
    }

    // 0x422910 / 0x483F90 / 0x484070: an icon for the first of the list's objects that is the sector's command
    // building, then for each of its objects of category 1 (its vehicles), in the list's order; one whose object has
    // left the battle is taken out (0x483FF0) and the rest laid out again. The layout: from 32, 32 (the windowed
    // game's dword_4BA05C in place of 32), each icon its width + 2 on from the last; one that would pass the
    // window's width less 32 starts a new row, the height + 2 down.
    // The icon is a window of GType 0x76's size showing the type's war map counter frame (+0x2C, 0x40F000).
    void BattleMap::LayOutGroupIcons() const
    {
        std::vector<GroupIcon> icons;
        if (!setup.units) { groupIcons.clear(); return; }
        auto add = [&](size_t gi) {
            const BattleGroup& g = setup.groups[gi];
            const bool alive = std::any_of(units.begin(), units.end(), [&](const Unit& u) { return u.ref == int(gi) && Mine(u); }) ||
                               std::any_of(aboard.begin(), aboard.end(), [&](const Aboard& a) { return a.unit.ref == int(gi) && Mine(a.unit); });   // (round 573) riding
            if (!alive) return;
            GroupIcon icon;
            icon.ref = int(gi);
            auto t = setup.units->find(g.type);
            icon.frame = t == setup.units->end() ? 0 : t->second.counterFrame;
            const IndexedImage* image = res.GetFrame(0x76, icon.frame);
            icon.w = image ? image->width : 32;
            icon.h = image ? image->height : 32;
            icon.refs = { icon.ref };
            for (const GroupIcon& old : groupIcons)
                if (old.ref == icon.ref) icon.clicked = old.clicked;
            icons.push_back(icon);
        };
        // the list is the player's units' (the world's +0x4C as the battle is set up, 0x439A7E)
        int list = -1;
        for (const BattleGroup& g : setup.groups)
            if ((g.Players() != viewOther)) { auto t = setup.units->find(g.type); if (t != setup.units->end() && t->second.category == 1) { list = g.list; break; } }
        for (size_t gi = 0; gi < setup.groups.size() && list >= 0; gi++)
        {
            const BattleGroup& g = setup.groups[gi];
            if (g.list != list || !(g.Players() != viewOther)) continue;
            if (warmap::IsCommandBuilding(g.type, setup.sector)) { add(gi); break; }     // (round 625: by the earth's homes)
        }
        for (size_t gi = 0; gi < setup.groups.size() && list >= 0; gi++)
        {
            const BattleGroup& g = setup.groups[gi];
            if (g.list != list || !(g.Players() != viewOther)) continue;
            auto t = setup.units->find(g.type);
            if (t != setup.units->end() && t->second.category == 1) add(gi);
        }
        const int start = 32;
        // (round 571, V034-PLAN.md 5.5, [Modern] "Group icons") each unit type's groups under one icon, its first's
        // place in the list: always (2), or (1) when the icons one a group would take more than a row
        if (setup.groupIcons > 0 && icons.size() > 1)
        {
            int width = 0;
            for (const GroupIcon& icon : icons) width += icon.w + 2;
            if (setup.groupIcons == 2 || start + width > hudW - start)
            {
                std::vector<int> types;
                for (const GroupIcon& icon : icons) types.push_back(setup.groups[size_t(icon.ref)].type);
                std::vector<GroupIcon> merged;
                for (const std::vector<size_t>& same : hud::IconsByType(types))
                {
                    GroupIcon icon = icons[same[0]];
                    icon.refs.clear();
                    for (size_t i : same) icon.refs.push_back(icons[i].ref);
                    merged.push_back(icon);
                }
                icons = std::move(merged);
            }
        }
        // (round 594, TASKLIST H1, [Modern] "Health boxes a row") with the boxes in rows, every icon's place is as wide
        // as the widest row of boxes and as deep as the most rows need, the group with the most setting both, so no
        // icon's boxes run into another's; the original's one row (0) keeps the original's spacing
        int slotW = 0, extraH = 0;
        if (setup.healthRow > 0)
            if (const IndexedImage* pip = res.GetFrame(8, 0))
            {
                int most = 0;
                for (const GroupIcon& icon : icons)
                {
                    int n = 0;
                    for (const Unit& u : units)
                        if (std::find(icon.refs.begin(), icon.refs.end(), u.ref) != icon.refs.end() && Mine(u)) n++;
                    most = std::max(most, n);
                }
                const hud::PipGrid grid = hud::PipRows(most, setup.healthRow);
                slotW = grid.cols * (pip->width - 1) + 1;
                extraH = std::max(0, grid.rows - 1) * (pip->height - 1);
            }
        int x = start, y = start;
        for (GroupIcon& icon : icons)
        {
            const int w = std::max(icon.w, slotW);
            if (x + w + 2 > hudW - start) { x = start; y += icon.h + extraH + 2; }
            // (round 502, [Modern] "HUD layout") the rows from the right and / or up from the foot, the same order
            const int ix = x + (w - icon.w) / 2;
            icon.x = hudLayout & 1 ? hudW - ix - icon.w : ix;
            icon.y = hudLayout & 2 ? hudH - y - icon.h - extraH : y;
            hud::Place(icon.x, icon.y, icon.w, icon.h, hudOffsets.dx[hud::BattleIcons], hudOffsets.dy[hud::BattleIcons], hudW, hudH);   // (round 505)
            x += w + 2;
        }
        groupIcons = std::move(icons);
    }

    int BattleMap::GroupIconAt(int x, int y) const
    {
        if (hudHidden) return -1;   // (round 551: F9, nothing to hit)
        LayOutGroupIcons();     // (the icons are windows in the game; here they're laid out as they're asked for)
        for (size_t i = 0; i < groupIcons.size(); i++)
        {
            const GroupIcon& g = groupIcons[i];
            if (x >= g.x && y >= g.y && x < g.x + g.w && y < g.y + g.h) return int(i);
        }
        return -1;
    }

    // 0x484920, the left button let go on an icon: its object selected alone (0x8088 after the selection's cleared);
    // in cursor mode 1, on one already selected, a second click under 10 frames after the last centres the view on
    // the selection instead (0x43A480).
    void BattleMap::ClickGroupIcon(size_t index)
    {
        GroupIcon& icon = groupIcons[index];
        const int since = Frame() - icon.clicked;
        icon.clicked = Frame();
        const std::vector<int> refs = icon.refs.empty() ? std::vector<int>{ icon.ref } : icon.refs;     // (round 571: a type's groups)
        auto in = [&](int ref) { return std::find(refs.begin(), refs.end(), ref) != refs.end(); };
        const bool isSelected = std::any_of(units.begin(), units.end(), [&](const Unit& u) { return in(u.ref) && Mine(u) && selected[size_t(u.group)]; });
        if (Mode() == 1 && isSelected)
        {
            if (since > 0 && since < 10) CentreOnSelection();
            return;
        }
        if (Mode() != 0 && Mode() != 1) return;
        if (AddingToSelection()) SelectMore(refs);      // MODERN: Shift adds its group (or its groups)
        else SelectRefs(refs);
        for (size_t g = 0; g < selected.size(); g++) if (selected[g]) { SelectionSpeech(int(g)); break; }
    }

    // 0x4842E0: the icon; with its object selected (0x8012 to the icon, 0x484840) the four corners of GType 5 8 in
    // from its corners; under it the strength pips (0x449150 / 0x449340): one for each of the object's units, GType
    // 8 (hwpower.spr) at frame ftol(0.5 + 9 x its health / its type's), each the sprite's width - 1 on from the
    // last, the row centred under the icon.
    // *Provisional*: the icon's lit state (its renderer's level 1 under the mouse, and flashing while +0x94 counts
    // down) isn't drawn; the pips' row is placed by eye against the original (its sprite's own offsets aren't read).
    void BattleMap::DrawGroupIcons(Canvas& canvas) const
    {
        LayOutGroupIcons();
        for (const GroupIcon& icon : groupIcons)
        {
            canvas.DrawSprite(0x76, icon.frame, icon.x, icon.y);
            bool isSelected = false;
            std::vector<int> frames;
            for (const Unit& u : units)
            {
                if ((icon.refs.size() > 1 ? std::find(icon.refs.begin(), icon.refs.end(), u.ref) == icon.refs.end() : u.ref != icon.ref) || !Mine(u)) continue;
                if (selected[size_t(u.group)]) isSelected = true;
                const int max = MaxHealth(u.type, u.players);
                frames.push_back(max > 0 ? int(0.5 - double(float(u.health) / float(max)) * -9.0) : 0);
            }
            if (isSelected)
            {
                canvas.DrawSprite(5, 0, icon.x + 8, icon.y + 8);
                canvas.DrawSprite(5, 1, icon.x + icon.w - 8, icon.y + 8);
                canvas.DrawSprite(5, 2, icon.x + 8, icon.y + icon.h - 8);
                canvas.DrawSprite(5, 3, icon.x + icon.w - 8, icon.y + icon.h - 8);
            }
            const IndexedImage* pip = res.GetFrame(8, 0);
            const int pipRows = pip && setup.healthRow > 0 ? hud::PipRows(int(frames.size()), setup.healthRow).rows : 1;
            const int below = pip ? std::max(0, pipRows - 1) * (pip->height - 1) : 0;
            // (round 571, [Modern] "Group icons") a type's icon: how many groups it holds, under its pips, bright
            if (icon.refs.size() > 1)
            {
                int alive = 0;
                for (int r : icon.refs)
                    if (std::any_of(units.begin(), units.end(), [&](const Unit& u) { return u.ref == r && Mine(u); })) alive++;
                canvas.DrawString(0x72, "x" + std::to_string(alive), { icon.x - 6, icon.y + icon.h + 3 + below, icon.w + 12, 14 }, TextCentreX);
            }
            if (!pip || frames.empty()) continue;
            const int step = pip->width - 1;
            const int y0 = icon.y + icon.h - 3;     // (by eye: on the original's rows in the owner's frames)
            if (setup.healthRow <= 0)
            {
                const int count = int(std::min<size_t>(frames.size(), 8));
                const int x0 = icon.x + icon.w / 2 - (step * count) / 2;
                for (int i = 0; i < count; i++) canvas.DrawSprite(8, frames[size_t(i)], x0 + i * step, y0);
                continue;
            }
            // (round 594, TASKLIST H1) every unit's box, in rows of [Modern] "Health boxes a row" going down, each row
            // centred under the icon, in the units' order as the one row has them
            const int count = int(frames.size());
            for (int i = 0; i < count; i++)
            {
                int col = 0, row = 0, inRow = 0;
                hud::PipAt(i, count, setup.healthRow, col, row, inRow);
                const int x0 = icon.x + icon.w / 2 - (step * inRow) / 2;
                canvas.DrawSprite(8, frames[size_t(i)], x0 + col * step, y0 + row * (pip->height - 1));
            }
        }
    }

    // MODERN (not in the game): the war map objects the selection holds, in the units' order
    std::vector<int> BattleMap::SelectedRefs() const
    {
        std::vector<int> refs;
        for (const Unit& u : units)
            if (Mine(u) && u.group >= 0 && size_t(u.group) < selected.size() && selected[size_t(u.group)] &&
                std::find(refs.begin(), refs.end(), u.ref) == refs.end()) refs.push_back(u.ref);
        return refs;
    }

    // Shift held with vehicles selected: what is picked next joins them. (A building is selected on its own, as
    // the game has it.) (Round 605) and with defence guns selected, another gun joins them: each keeps its own
    // group (SelectMembers), so Force Fire and the attack orders go to them all.
    bool BattleMap::AddingToSelection(int kind) const
    {
        if (!setup.selectionKeys || !(SDL_GetModState() & SDL_KMOD_SHIFT) || !setup.units || kind == 0) return false;
        bool any = false;
        for (const Unit& u : units)
            if (Mine(u) && u.group >= 0 && size_t(u.group) < selected.size() && selected[size_t(u.group)])
            {
                if (SelectKind(u) != kind) return false;
                any = true;
            }
        return any;
    }

    int BattleMap::SelectKind(const Unit& u) const
    {
        if (!setup.units) return 0;
        auto d = setup.units->find(u.type);
        if (d == setup.units->end()) return 0;
        if (d->second.category == 1) return 1;
        return (d->second.category == 2 || d->second.category == 3) && Armed(d->second) ? 2 : 0;
    }

    void BattleMap::SelectMore(std::vector<int> refs)
    {
        std::vector<int> all = SelectedRefs();
        for (int r : refs) if (std::find(all.begin(), all.end(), r) == all.end()) all.push_back(r);
        SelectRefs(all);
    }

    // Packet 5 (0x497730, only with Mat): the one object selected, taken out of its group into one of its own
    // (the selection's group is the one the orders go to, as with 0x439000).
    // *Provisional*: Shift's state goes with the packet; in cursor mode 0, the only one this is reached in,
    // nothing is selected for it to add to.
    void BattleMap::SelectUnit(size_t index)
    {
        ClearSelection();
        if (index >= units.size()) return;
        SelectMembers({ index });
    }

    void BattleMap::SelectRefs(const std::vector<int>& refs)
    {
        ClearSelection();
        std::vector<size_t> members;
        for (size_t i = 0; i < units.size(); i++)
            if (Mine(units[i]) && std::find(refs.begin(), refs.end(), units[i].ref) != refs.end()) members.push_back(i);
        SelectMembers(members);
    }

    // The members selected: already one whole group, it's the selection (0x4480F0 moves nothing); otherwise they're
    // made a group of their own. In a network match that's asked of both machines (BattleGroup) and shown at once
    // by their groups; the orders given meanwhile name the units, so they reach the new group.
    void BattleMap::SelectMembers(const std::vector<size_t>& members)
    {
        pendingGroup.clear();
        if (members.empty()) return;
        // (round 605) buildings are never put into one group: each one's own is selected (a kept selection of
        // defence guns brought back, or Shift adding a gun)
        if (std::any_of(members.begin(), members.end(), [&](size_t i) { return SelectKind(units[i]) != 1; }))
        {
            for (size_t i : members)
                if (units[i].group >= 0 && size_t(units[i].group) < selected.size()) selected[size_t(units[i].group)] = true;
            return;
        }
        const int first = units[members[0]].group;
        const bool same = std::all_of(members.begin(), members.end(), [&](size_t i) { return units[i].group == first; }) &&
                          GroupCount(first) == int(members.size());
        if (same) { selected[size_t(first)] = true; return; }
        if (NamesUnits())
        {
            std::vector<int32_t> ids;
            for (size_t i : members)
            {
                ids.push_back(units[i].id);
                if (units[i].group >= 0 && size_t(units[i].group) < selected.size()) selected[size_t(units[i].group)] = true;
            }
            pendingGroup = ids;
            Issue({ game::BattleGroup, 0, ids, {} });
            return;
        }
        selected[size_t(Regroup(members))] = true;
    }

    int BattleMap::Regroup(const std::vector<size_t>& members)
    {
        // (the members' own side: the engine made every such group the host's, update 300)
        const int g = AddGroup(units[members[0]].players);
        std::vector<int> old;
        for (size_t i : members)
        {
            if (std::find(old.begin(), old.end(), units[i].group) == old.end()) old.push_back(units[i].group);
            units[i].group = g;
        }
        RecomputeGroup(g);
        for (int o : old) RecomputeGroup(o);
        SetUpGrounds();
        return g;
    }

    // 0x48E9D0, for a building not yet finished (+0xC0 bit 0 clear) of the player's side (+0x24 0): four type 0x17B
    // objects (WEffect 0x487730, its plain kind) made children (0x47D190, after its parts, so a hit takes them
    // first) at (-h, -h), (h, -h), (-h, h) and (h, h) from it, h its type's +0x46 word, each drawn at its type's
    // +0xA1 level. They go with the building.
    void BattleMap::AddCorners(size_t index)
    {
        Unit& u = units[index];
        auto t = setup.units->find(u.type);
        if (t == setup.units->end()) return;
        const int h = Radius46(u.type);
        const int at[4][2] = { { -h, -h }, { h, -h }, { -h, h }, { h, h } };
        const int first = int(t->second.parts.size());
        for (int k = 0; k < 4; k++)
        {
            const size_t before = objects.size();
            AddRenderer(0x17B, u.x + float(at[k][0]), u.y + float(at[k][1]), 0, int(index));
            for (size_t o = before; o < objects.size(); o++)
            {
                objects[o].part = first + k;
                objects[o].depth = objects[o].key - int(u.y);
                // at its type's +0xA1 (0x48EC7A: the renderer's vt+0x18 with the byte, 180 >> 2 = 45)
                if (auto ct = setup.units->find(0x17B); ct != setup.units->end()) objects[o].level = (ct->second.fieldA1 & 0xFF) >> 2;
            }
            Attached a;
            a.part = first + k;
            a.ox = at[k][0];
            a.oy = at[k][1];
            u.attached.push_back(a);
            u.partsLeft++;
        }
        std::stable_sort(objects.begin(), objects.end(), [](const ViewObject& a, const ViewObject& b) { return a.key < b.key; });
    }

    void BattleMap::Begin()
    {
        if (begun) return;
        begun = true;
        // each building's own sound started as it's added (0x48E9D0)
        for (Unit& u : units)
            if (IsBuilding(u)) BuildingSound(u);
        // the pod's blasts were set off as the battle was built (behind the Briefing): heard now
        if (setup.sound)
            for (const auto& [id, x, y] : heldSounds) setup.sound->Play(id, 1.0f, 0, x, y);
        heldSounds.clear();
    }

    const BattleMap::IsoModel* BattleMap::LoadIob(int gtype, bool civilOther)
    {
        const int key = civilOther ? (gtype | OtherModelKey) : gtype;
        auto m = models.find(key);
        if (m == models.end())
        {
            IsoModel im;
            if (const GType* g = res.FindGType(gtype))
            {
                if (auto file = res.LoadFile(g->file))
                {
                    try { im.model = IobModel::Load(*file); } catch (const std::exception&) { im.model = {}; }
                    PackIob(im.model, gtype, civilOther);      // (MODERN: the texture pack)
                    if (!im.model.patches.empty()) im.lights = IsoObject::BaseLights(im.model, sun, levels);
                }
                im.slot = g->paletteSlot;
                im.ownLook = civilOther;
            }
            m = models.emplace(key, std::move(im)).first;
        }
        return m->second.model.patches.empty() ? nullptr : &m->second;
    }

    // A pod landed since the last battle (the sector's +0x64, set by 0x41A330 when it came down among the Humans):
    // EnterBattleMap (0x439AE5) makes one (type 0xB3: WPod 0x48F590, Pod.iob), adds it and starts it, then clears
    // the flag. As it starts (0x48F620) it picks a place at random, x rand() % the world's width and y rand() % its
    // height, until a vehicle could stand on every vertex within its radius (+0xAC, 200: 0x47B520); it's put there
    // at height 0, and 0x3DA goes off there twice, as its type has it (0x488070) and again with radius and power 300
    // (0x4880F0); then WScenery's start (0x4896D0).
    // *Provisional*: the explosions' firer (the pod's type at +0xC4) isn't kept; its shadow parts and lights
    // aren't added; a hundred tries at most.
    void BattleMap::LandPod(const Landscape::Sun& sun, int atX, int atY, bool blasts)
    {
        constexpr int Pod = 0xB3;
        auto u = setup.units->find(Pod);
        if (u == setup.units->end()) return;
        NoteModel(Pod, false);      // Pod.iob: its +0xAC is its model's radius (0x47EB10)
        const int radius = Radius44(Pod);
        const int r = (int(uint32_t(radius) << 16) + land.HalfCell()) / land.Cell();
        const int worldH = int((int64_t(land.Cell()) * land.Height()) >> 16);
        float x = 0, y = 0;
        bool found = false;
        if (atX >= 0 && atY >= 0) { x = float(atX); y = float(atY); found = true; }     // (round 373: the editor's, where asked)
        for (int tries = 0; tries < 100 && !found; tries++)
        {
            x = float(random::Rand() % std::max(1, land.WorldWidth()));
            y = float(random::Rand() % std::max(1, worldH));
            const int vx = (int(uint32_t(int(x)) << 16) + land.HalfCell()) / land.Cell();
            const int vy = (int(uint32_t(int(y)) << 16) + land.HalfCell()) / land.Cell();
            found = land.IsAreaPassable(vx - r, vy - r, vx + r, vy + r);
        }
        if (!found) return;
        podX = int(x);
        podY = int(y);
        // the blasts first: the pod isn't in the world until its start (0x4896D0), so they don't reach it
        if (blasts)
        {
            Explode(0x3DA, int(x), int(y), 0);
            Explode(0x3DA, int(x), int(y), 0, -1, 0, 0, 300, 300);
        }
        const GType* g = res.FindGType(u->second.field28);
        if (g && g->gclass == 1)
        {
            auto m = models.find(u->second.field28);
            if (m == models.end())
            {
                IsoModel im;
                if (auto file = res.LoadFile(g->file))
                    try
                    {
                        im.model = IobModel::Load(*file);
                        PackIob(im.model, u->second.field28, false);
                        im.lights = IsoObject::BaseLights(im.model, sun, levels);
                        im.slot = g->paletteSlot;
                    }
                    catch (const std::exception&) {}
                m = models.emplace(u->second.field28, std::move(im)).first;
            }
            if (!m->second.model.patches.empty())
            {
                const int ix = int(x), iy = int(y);
                props.push_back({ Pod, x, y, 0.0f, MaxHealth(Pod) });
                InsertView({ iy + IsoObject::Depth(m->second.model), ix, land.ProjectY(iy, land.HeightAt(ix, iy)), &m->second, nullptr, 0, 0,
                             -1, -1, 0, -1, int(props.size()) - 1 });
            }
        }
        Occupy(Pod, x, y);
        land.SetPointLight(int(x), int(y), sun);
    }

    // (round 487: the scenery loader's body, one object at a time, so the battle map editor can place one) an object
    // of the scenery started on the map: a bridge, a sprite (the lamps) or an IOB model, its shadow and its light
    void BattleMap::PlaceSceneryObject(const PlacedObject& o)
    {
        const int worldW = land.WorldWidth(), worldH = land.Height() * land.Cell() >> 16;
        auto lightPart = [&](int type) -> const ObjOjd::UnitData::Part* {
            auto u = setup.units->find(type);
            if (u == setup.units->end()) return nullptr;
            for (const auto& part : u->second.parts)
                if (part.a >= 334 && part.a <= 346) return &part;
            return nullptr;
        };
        // 0x48DE80, as the light starts: for a parent of category 0 to 3 it stays when rand() % 100 is at most 100 x
        // the hour's fourth float (flt_4DA768: 1 at night, 0 by day) and the parent isn't Martian; then only with
        // "Show lights" on. It's raised 16 (+0xA0), and lights the ground (RTypeLight, 0x4A2980) with record 13's
        // float as its intensity (0x48E050) out to its type's +0x44 word.
        const float chance = setup.dayTime ? setup.dayTime->sets[0].f[3] : 0.0f;
        auto addLight = [&](const PlacedObject& o, const ObjOjd::UnitData& parent) {
            const ObjOjd::UnitData::Part* part = lightPart(o.type);
            if (!part) return;
            const int c = parent.category;
            if (c >= 0 && c <= 3)
            {
                if (double(chance) * 100.0 < double(o.roll)) return;
                if (parent.faction == 1) return;
            }
            if (!setup.showLights) return;
            auto pu = setup.units->find(part->a);
            if (pu == setup.units->end()) return;
            float intensity = 0;
            if (setup.lights)
                if (auto t = setup.lights->find(part->a); t != setup.lights->end()) intensity = t->second.f;
            const int range = int(int16_t(pu->second.hitPoints));
            const int x = int(o.x) + int16_t(part->b), y = int(o.y) + int16_t(part->c);
            const int z = land.HeightAt(x, y) + int(o.z) + int16_t(part->d) + 16;
            objects.push_back({ y + (-32 - range), x, y, nullptr, nullptr, 0, 0, int(lights.size()) });
            lights.push_back({ x, y, z, range, intensity });
        };
        auto u = setup.units->find(o.type);
        if (u == setup.units->end()) return;
        if (o.type >= 445 && o.type <= 447) { Occupy(o.type, o.x, o.y, o.tree); PlaceBridge(o); return; }
        // (round 606) a station's model is the one made for its heading
        const int gtype = o.type == station::Type ? station::GTypeFor(o.extra[0]) : u->second.field28;
        const GType* g = res.FindGType(gtype);
        if (!g || (g->gclass != 0 && g->gclass != 1)) { Occupy(o.type, o.x, o.y, o.tree); return; }
        if (g->gclass == 0)
        {
            // a sprite (RType 0x40EC50, the street lamps): drawn from its hot spot at the renderer's point, its
            // +0x26 1; the half width its shadow takes is half the sprite's width
            const IndexedImage* image = res.GetFrame(gtype, 0);
            Occupy(o.type, o.x, o.y, o.tree);
            if (!image) return;
            const int ix = int(o.x), iy = int(o.y);
            const int h = int(float(land.HeightAt(ix, iy)) + o.z);
            props.push_back({ o.type, o.x, o.y, o.z, MaxHealth(o.type) });
            props.back().circle = o.circle;
            props.back().tree = o.tree;
            objects.push_back({ iy + 1, ix, land.ProjectY(iy, h), nullptr, nullptr, g->paletteSlot, gtype, -1, -1, 0, -1, int(props.size()) - 1 });
            // its level (+0x34, the sprite's vt+0x18 0x40F040 keeps the argument >> 2): WScenery's 0x4897D0 gives
            // ftol(255 x the fog level), a street lamp's (type 0x110, 0x48F2E0) and type 0x1C0's (0x48D000)
            // ftol(its type's +0xA1 x it); 1.0 out of the fog. (Was 0, the darkest: the lamps looked black.)
            objects.back().level = (o.type == 0x110 || o.type == 0x1C0 ? (u->second.fieldA1 & 0xFF) : 255) >> 2;
            LayShadows(u->second, o.x, o.y, image->width / 2, 1);
            if (const size_t before = lights.size(); addLight(o, u->second), lights.size() > before) props.back().light = int(before);
            land.SetPointLight(ix, iy, sun);
            return;
        }
        auto m = models.find(gtype);
        if (m == models.end())
        {
            IsoModel im;
            auto file = res.LoadFile(g->file);
            if (!file) { models[gtype]; Occupy(o.type, o.x, o.y, o.tree); return; }
            try { im.model = IobModel::Load(*file); }
            catch (const std::exception&) { models[gtype]; Occupy(o.type, o.x, o.y, o.tree); return; }
            PackIob(im.model, gtype, false);        // (MODERN: the texture pack)
            im.lights = IsoObject::BaseLights(im.model, sun, levels);
            im.slot = g->paletteSlot;
            m = models.emplace(gtype, std::move(im)).first;
        }
        if (m->second.model.patches.empty()) { Occupy(o.type, o.x, o.y, o.tree); return; }
        const IobModel& model = m->second.model;
        // 0x47EB10: the collision radius, max(2 x half width, depth) x [Tweak] "ISO obj col rad mul" (0.66);
        // 0x47F960 keeps the object that far inside the map
        const int r = int(float(std::max(2 * IsoObject::HalfWidth(model), IsoObject::Depth(model))) * setup.isoColRadMul);
        // its type's +0x44 from then on, and its +0x46 for the scenery classes (vt+0xB8)
        NoteModel(o.type, SceneryClass(o.type));
        float x = o.x, y = o.y;
        if (float(worldW - r) < x) x = float(worldW - r);
        if (float(worldH - r) < y) y = float(worldH - r);
        if (float(r) > x) x = float(r);
        if (float(r) > y) y = float(r);
        Occupy(o.type, x, y, o.tree);
        // 0x47F480: the renderer's point, the ground's height there plus the object's own (+0x80)
        const int ix = int(x), iy = int(y);
        const int h = int(float(land.HeightAt(ix, iy)) + o.z);
        props.push_back({ o.type, x, y, o.z, MaxHealth(o.type) });
        props.back().circle = o.circle;
        props.back().tree = o.tree;
        objects.push_back({ iy + IsoObject::Depth(model), ix, land.ProjectY(iy, h), &m->second, nullptr, 0, 0, -1, -1, 0, -1, int(props.size()) - 1 });
        LayShadows(u->second, x, y, (IsoObject::HalfWidth(model) - -IsoObject::HalfWidth(model)) / 2, IsoObject::Depth(model));
        if (const size_t before = lights.size(); addLight(PlacedObject{ o.type, x, y, o.z, {}, o.roll }, u->second), lights.size() > before)
            props.back().light = int(before);
        land.SetPointLight(ix, iy, sun);
    }

    // EnterBattleMap's scenery (0x439770 with [Debug] "Load scenery"): dat\<sector>.nsb, placed as the game does
    // (core/Scenery.h). The objects with an RTypeISO model (GType class 1) and the bridges (core/Bridge.h) are drawn;
    // *not yet*: the sprites (class 0, 14: lamps, the buildings' shadows) and the ambient sound scenery.
    void BattleMap::LoadScenery(const Landscape::Sun& sun, char)
    {
        auto data = res.LoadFile(setup.sceneryFile.empty() ? "dat\\" + std::to_string(setup.sector) + ".nsb" : setup.sceneryFile);
        if (!data || !setup.units) return;
        std::vector<SceneryObject> list;
        try { list = wow::LoadScenery(*data); }
        catch (const std::exception&) { return; }
        // WScenery::Load (0x4895E0, 0x489653): an object off the map (x past the world's width, y past its height, or
        // either under 0) is put at (0, 0), both at once
        {
            const int worldH = int((int64_t(land.Height()) * land.Cell()) >> 16);
            for (SceneryObject& o : list)
                if (o.x < 0 || o.y < 0 || o.x >= land.WorldWidth() || o.y >= worldH) { o.x = 0; o.y = 0; }
            // (round 647, the owner: "I found a building on the railway") a made earth's railways laid over this map:
            // its buildings and woods on the new track taken away (a procedural map's are kept off it already)
            if (!madeRails.empty())
                if (const size_t gone = railways::ClearOfLines(list, madeRails, MadeRailBed, double(land.Cell()) / 65536.0))
                    SDL_Log("Railways: %zu buildings and tree circles taken off the made railways", gone);
            // (round 606, core/Station.h) [Modern] "Railway stations": the game's own sector maps' stations beside their
            // railways, after the rest (no rand() of theirs), unless one stands there already (a sector's own file)
            // (round 611, [Modern] "Stations on every railway") or by rule, on any map with a railway, a made one too
            if (setup.stationsByRule)
            {
                const std::vector<SceneryObject> ruled = station::RuleStations(RailLines(), land, land.WorldWidth(), worldH);
                SDL_Log("Railways: %zu stations by rule on %zu lines", ruled.size(), RailLines().size());
                for (const SceneryObject& st : ruled)
                {
                    bool there = false;
                    for (const SceneryObject& o : list)
                        if (o.type == station::Type && std::abs(o.x - st.x) + std::abs(o.y - st.y) < int(station::RuleApart)) there = true;
                    if (!there) list.push_back(st);
                }
            }
            else if (setup.railwayStations && setup.sceneryFile.empty())
                for (const SceneryObject& st : station::SectorStations(setup.sector, RailLines(), land))
                {
                    bool there = false;
                    for (const SceneryObject& o : list)
                        if (o.type == station::Type && std::abs(o.x - st.x) + std::abs(o.y - st.y) < 100) there = true;
                    if (!there && st.x >= 0 && st.y >= 0 && st.x < land.WorldWidth() && st.y < worldH) list.push_back(st);
                }
        }
        auto radius = [&](int type) {
            auto u = setup.units->find(type);
            return u == setup.units->end() ? 0 : int(int16_t(u->second.hitPoints));
        };
        // its shadow parts (types 0x14B-0x14D, 0x48E2A0): as one starts (0x48E460) it lays its 32 x 32 mask (the
        // GType's .raw) on the ground beside the object, away from the sun: 2 x the half width plus 10 x |cos| x
        // its scale wide, the depth / sqrt 2 either side of y, mirrored when the sun's cos is 0 or less (0x47C900,
        // the moving light the ground view takes off). The half width and depth are the parent renderer's (+0x28
        // to +0x2A halved, +0x26).
        // WScenery's start (0x4896D0): after its parts, every object of a category 0, 2 or 3 type (the scenery is
        // all category 0, so all of it: 0x47D828 sets +0xB8 bit 1) puts the sun's point level (SetPointLight) on the
        // vertex it stands on, a dark spot the ground view takes off. The tree circles do too, at their centres.
        // *Provisional*: done here for the objects drawn (sprites and IOB models) and the circles; the classes of
        // the others (the ambient sound scenery) aren't checked.
        circles.clear();
        for (const SceneryObject& c : list)
            if (c.type >= 0xCF && c.type <= 0xD4)
            {
                land.SetPointLight(c.x, c.y, sun);
                circles.push_back({ c.type, c.x, c.y, true, MaxHealth(c.type) });
            }
        // the light parts (types 334-346, 0x48DD50) and which types have one
        auto lightPart = [&](int type) -> const ObjOjd::UnitData::Part* {
            auto u = setup.units->find(type);
            if (u == setup.units->end()) return nullptr;
            for (const auto& part : u->second.parts)
                if (part.a >= 334 && part.a <= 346) return &part;
            return nullptr;
        };
        auto category = [&](int type) {
            auto u = setup.units->find(type);
            return u == setup.units->end() ? -1 : u->second.category;
        };
        auto rolls = [&](int type) { const int c = category(type); return lightPart(type) && c >= 0 && c <= 3; };
        for (const PlacedObject& o : PlaceScenery(list, setup.enemyCount, radius, rolls))
        {
            const size_t before = props.size();
            PlaceSceneryObject(o);
            // (round 581) its place in the loading, so "Scenery stays destroyed" knows it again at the next battle
            if (props.size() > before) { props.back().keyX = int(o.x); props.back().keyY = int(o.y); }
        }
        // ActivateAll (0x47D030), after each object's start: one that answers vt+0x64 is taken out again (vt+0x78,
        // 0x4895A0, no explosion). For WScenery (0x489380), the street lamp (0x48F290), the pod's class (0x48F590:
        // 0xB3, 0xCB-0xCE) and the tree circles vt+0x64 is 0x489750: whether the sector's Damage Layer (the
        // world's +0x8C) is anything but 0 at the vertex nearest it. Scenery standing on ground that earlier
        // battles scorched doesn't come back. A circle goes with its trees. (The other classes' vt+0x64 is
        // 0x48B580, never: the units and buildings among them.)
        {
            const std::vector<uint8_t>& layer = land.Scorched();
            const int w = land.Width(), h = land.Height();
            auto damaged = [&](int x, int y) {
                if (layer.size() != size_t(w) * size_t(h)) return false;
                const int vx = std::clamp((int(uint32_t(x) << 16) + land.HalfCell()) / land.Cell(), 0, w - 1);
                const int vy = std::clamp((int(uint32_t(y) << 16) + land.HalfCell()) / land.Cell(), 0, h - 1);
                return layer[size_t(vy) * size_t(w) + size_t(vx)] != 0;
            };
            for (size_t c = 0; c < circles.size(); c++)
                if (circles[c].alive && damaged(circles[c].x, circles[c].y))
                {
                    circles[c].alive = false;
                    for (size_t i = 0; i < props.size(); i++)
                        if (props[i].alive && props[i].circle == int(c)) RemoveProp(i);
                }
            for (size_t i = 0; i < props.size(); i++)
            {
                const int t = props[i].type;
                const bool asks = (t >= 0xD5 && t <= 0x10F) || (t >= 0x111 && t <= 0x115) || (t >= 721 && t <= 741) ||
                                  (t >= 845 && t <= 904) || (t >= 973 && t <= 985) || t == 0x110 || t == 0xB3 || (t >= 0xCB && t <= 0xCE);
                if (props[i].alive && props[i].circle < 0 && asks && damaged(int(props[i].x), int(props[i].y))) RemoveProp(i);
            }
        }
        // (round 581, V034-PLAN.md 5.13) [Modern] "Scenery stays destroyed": what fell in this sector's earlier battles
        // isn't there (a circle with its trees), and stays on the list the battle hands back
        if (setup.sceneryStays && !setup.fallenScenery.empty())
        {
            int left = 0;
            auto fallen = [&](int type, int x, int y) {
                for (const auto& f : setup.fallenScenery) if (f[0] == type && f[1] == x && f[2] == y) return true;
                return false;
            };
            for (size_t c = 0; c < circles.size(); c++)
                if (fallen(circles[c].type, circles[c].x, circles[c].y))
                {
                    circles[c].fell = true;
                    left++;
                    if (!circles[c].alive) continue;
                    circles[c].alive = false;
                    for (size_t i = 0; i < props.size(); i++)
                        if (props[i].alive && props[i].circle == int(c)) RemoveProp(i);
                }
            for (size_t i = 0; i < props.size(); i++)
                if (props[i].keyX >= 0 && props[i].circle < 0 && fallen(props[i].type, props[i].keyX, props[i].keyY))
                {
                    props[i].fell = true;
                    left++;
                    if (props[i].alive) RemoveProp(i);
                }
            SDL_Log("Scenery stays destroyed: %d of the sector's %zu fallen piece(s) left down", left, setup.fallenScenery.size());
        }
        std::stable_sort(objects.begin(), objects.end(), [](const ViewObject& a, const ViewObject& b) { return a.key < b.key; });
    }

    // The shadow parts of an object (types 0x14B-0x14D, 0x48E2A0), laid as they start (0x48E460): see LoadScenery.
    // The half width and depth are the parent renderer's (+0x28 to +0x2A halved, +0x26) as they stand then.
    void BattleMap::LayShadows(const ObjOjd::UnitData& unit, float x, float y, int halfWidth, int depth)
    {
        for (const auto& part : unit.parts)
        {
            if (part.a < 0x14B || part.a > 0x14D) continue;
            auto pu = setup.units->find(part.a);
            if (pu == setup.units->end()) continue;
            const GType* pg = res.FindGType(pu->second.field28);
            if (!pg) continue;
            auto mask = masks.find(pg->file);
            if (mask == masks.end())
            {
                auto data = res.LoadFile(pg->file);
                mask = masks.emplace(pg->file, data && data->size() >= 1024 ? *data : std::vector<uint8_t>{}).first;
            }
            if (mask->second.empty()) continue;
            const float px = x + float(int16_t(part.b)), py = y + float(int16_t(part.c));
            const float scale = part.f * pu->second.scale; // the part's, then its type's (0x47EE10)
            const int hw = halfWidth;
            const int across = int(double(2 * hw) - double(std::fabs(sun.across)) * double(scale) * -10.0);
            const int dy = (depth * 362) >> 9;
            const int y0 = int(py - float(dy)), y1 = int(py + float(dy));
            int x0, x1;
            const bool flip = !(sun.across > 0.0f);
            if (!flip) { x1 = int(px + float(hw)); x0 = x1 - across; }
            else { x0 = int(px - float(hw)); x1 = x0 + across; }
            land.ProjectLight(mask->second.data(), x0 - 8, y0 - 8, x1, y1, flip, sun);
        }
    }

    // vt+0xE4 (0x48A950) as an object is added to the world (0x48A8B0): an object whose type is of class 0, 2 or 3
    // (+0xB8 bit 1, 0x47D828) and not a tree (made as 0xCF-0xE5, bit 2: a tree made burnt too) marks the vertices within its type's +0x46 word of
    // it blocked (0x47C280 with 2: QuickDistance from the vertex nearest it, in whole cells), which the ground's
    // cost (0x480680) then refuses.
    // An IOB object's +0x46 is its model's radius when it has a parent or is of a scenery class (Radius46); taken
    // off again as it goes (vt+0xE8, 0x48A9A0).
    void BattleMap::Occupy(int type, float x, float y, bool tree)
    {
        if (tree || (type >= 0xCF && type <= 0xE5)) return;
        auto u = setup.units->find(type);
        if (u == setup.units->end()) return;
        const int c = u->second.category;
        if (c != 0 && c != 2 && c != 3) return;
        land.MarkOccupied(int(x), int(y), Radius46(type), 2);
    }

    // A bridge (core/Bridge.h): its part, the segment model (Country 445 bridge_1, City 446 bridge_2, Railway 447
    // bridge_4), once for each segment, each posed at its point with the bridge's heading (0x497900), then its ends
    // rebuilt from the joints either side (0x498110): joint i is segment i's start and segment i - 1's end. The game
    // redoes the joints every update; the ground under a bridge doesn't change yet, so here it's done once.
    void BattleMap::PlaceBridge(const PlacedObject& o)
    {
        // MODERN ("Bridges stay broken", update 249): a bridge down from an earlier battle isn't built (no deck, no
        // route over it); while it's being rebuilt the building site's flags (0x17B) stand at its two ends
        for (const auto& b : setup.brokenBridges)
            if (b.x == int(o.x) && b.y == int(o.y))
            {
                bridgesLeftDown.push_back({ b.x, b.y });
                if (b.rebuilding)
                {
                    AddRenderer(0x17B, float(o.extra[0]), float(o.extra[1]), 0);
                    AddRenderer(0x17B, float(o.extra[2]), float(o.extra[3]), 0);
                }
                return;
            }
        auto u = setup.units->find(o.type);
        const GType* g = nullptr;
        int gtype = 0;
        int segmentType = 0;
        float objectScale = 1.0f;
        for (const auto& part : u->second.parts)
        {
            auto pu = setup.units->find(part.a);
            if (pu == setup.units->end()) continue;
            const GType* pg = res.FindGType(pu->second.field28);
            // the segment's own scale (+0xA4): the part's float (0x47EEC0) times its type's (+0xA8, 0x47EE24)
            if (pg && pg->gclass == 2) { segmentType = part.a; g = pg; gtype = pu->second.field28; objectScale = part.f * pu->second.scale; break; }
        }
        if (!g) return;
        const std::vector<uint8_t>* file = &WofFile(gtype, false);     // (MODERN: the texture pack's too)
        if (file->empty()) return;
        float scale = 65536.0f;
        int follow = 0;
        if (setup.six)
            if (auto six = setup.six->find(gtype); six != setup.six->end())
            {
                scale = six->second.a;
                follow = six->second.c;
            }
        // the model's scales are ftol(ftol(the GType's float) x the object's) (0x47ED08), as a unit's parts'
        // (*provisional*: the segments made after the first, 0x497900, are given the first's)
        scale = float(int(float(int(scale)) * objectScale));
        const Bridge bridge = Bridge::Create(land, o.extra[0], o.extra[1], o.extra[2], o.extra[3]);
        AddBridgeNodes(bridge);
        const size_t link = bridgeLinks.size() - 1;
        bridgeLinks[link].type = o.type;
        bridgeLinks[link].x = int(o.x);
        bridgeLinks[link].y = int(o.y);
        bridgeLinks[link].health = MaxHealth(o.type);
        bridgeLinks[link].segmentType = segmentType;
        const size_t first = wofs.size();
        for (int i = 0; i < bridge.Count(); i++)
        {
            int x = 0, y = 0;
            bridge.SegmentAt(i, o.x, o.y, x, y);
            std::unique_ptr<WofInstance> w;
            try { w = std::make_unique<WofInstance>(*file, scale, follow); }
            catch (const std::exception&) { break; }
            w->Transform(land, bridge.Heading(), x, y, land.HeightAt(x, y));
            // posed as a child (0x4981B0 -> 0x47F340): its +0x26 half the posed segment's depth extent, before the
            // stitching, not record 6's
            const int segDepth = w->PosedDepth();
            objects.push_back({ y + segDepth, 0, 0, nullptr, w.get(), g->paletteSlot });
            bridgeLinks[link].segments.push_back(w.get());
            bridgeLinks[link].segmentAt.push_back({ x, y });
            wofs.push_back(std::move(w));
        }
        const int made = int(wofs.size() - first);
        for (int i = 0; i <= made; i++)
        {
            const BridgeJoint j = bridge.Joint(land, bridge.JointDistance(i), i);
            if (i > 0) wofs[first + size_t(i) - 1]->Stitch(j, true);
            if (i < made) wofs[first + size_t(i)]->Stitch(j, false);
        }
    }

    std::vector<std::array<int, 3>> BattleMap::FallenScenery() const
    {
        std::vector<std::array<int, 3>> out;
        if (!setup.sceneryStays) return out;
        for (const Circle& c : circles) if (c.fell) out.push_back({ c.type, c.x, c.y });
        for (const Prop& p : props) if (p.fell && p.keyX >= 0 && p.circle < 0) out.push_back({ p.type, p.keyX, p.keyY });
        // (round 582) the landed pods still standing (this battle's and the kept ones; not the .nsb's own type 179s)
        for (const Prop& p : props)
            if (p.type == 0xB3 && p.keyX < 0 && p.circle < 0 && p.alive && !p.fell) out.push_back({ -0xB3, int(p.x), int(p.y) });
        // (round 583) the pieces built in play that still stand (any of their props)
        for (const BuiltPiece& b : builtScenery)
            for (size_t i = b.first; i < b.last && i < props.size(); i++)
                if (props[i].alive && !props[i].fell) { out.push_back({ -b.type, b.x, b.y }); break; }
        if (Scaled()) for (auto& f : out) { f[1] = BackX(f[1]); f[2] = BackY(f[2]); }
        return out;
    }

    station::Tally BattleMap::StationTally() const
    {
        std::vector<station::Standing> standing;
        for (size_t i = 0; i < props.size(); i++)
            if (props[i].type == station::Type && props[i].alive && !props[i].fell)
                standing.push_back({ int(props[i].x), int(props[i].y), std::max(0, PropHeading(i)) });
        return station::Count(standing);
    }

    std::vector<std::pair<int, int>> BattleMap::BrokenBridges() const
    {
        std::vector<std::pair<int, int>> out = bridgesLeftDown;
        for (const BridgeLink& b : bridgeLinks)
            if (b.gone) out.push_back({ b.x, b.y });
        // (round 570) on the war map's scale, as they came in
        if (Scaled()) for (auto& [x, y] : out) { x = BackX(x); y = BackY(y); }
        return out;
    }

    // The view's scroll (0x42F6F0 through the camera, 0x40E5A0): 0 to the world's size (the landscape's +0x1C and
    // +0x20, 0x484DA4) less the view's, less 1
    void BattleMap::ScrollTo(int x, int y)
    {
        scrollX = std::max(0, std::min(x, land.WorldWidth() - viewW - 1));
        scrollY = std::max(0, std::min(y, land.WorldHeight() - viewH - 1));
        // 0x8004 to the minimap: its rectangle at the scroll's share of the picture, kept inside it
        if (miniPicture)
        {
            rectX = std::max(0, miniW * scrollX / std::max(1, land.WorldWidth()));
            rectY = std::max(0, miniH * scrollY / std::max(1, land.WorldHeight()));
            if (rectW + rectX > miniW) rectX = miniW - rectW;
            if (rectH + rectY > miniH) rectY = miniH - rectH;
        }
    }

    void BattleMap::SetView(int pictureW, int pictureH, int landW, int landH, int panelW, int panelH)
    {
        if (pictureW == picW && pictureH == picH && landW == viewW && landH == viewH && panelW == hudW && panelH == hudH) return;
        const int mx = scrollX + viewW / 2, my = scrollY + viewH / 2;
        picW = std::max(1, pictureW);
        picH = std::max(1, pictureH);
        viewW = std::max(1, landW);
        viewH = std::max(1, landH);
        hudW = std::max(1, panelW);
        hudH = std::max(1, panelH);
        mouseX = mouseY = hudMouseX = hudMouseY = -1;
        dragging = boxActive = false;
        popup.clear();          // laid out for the old size
        zoomer.active = false;
        SetUpMinimap();
        ScrollTo(mx - viewW / 2, my - viewH / 2);
    }

    // 0x485610: each press (and repeat) of a key is one step, sent as 0x7A with the view's new top left
    std::optional<Command> BattleMap::OnKey(int key)
    {
        if (endBox)
        {
            if (key == SDLK_RETURN || key == SDLK_SPACE || key == SDLK_KP_ENTER) return EndBoxCommand();
            if (key == SDLK_ESCAPE && endBox->question) { questionAnswer = false; endBox.reset(); }
            // (update 300, the agents' review) a question's Y and N, as the line at the top has them
            if (endBox && endBox->question && key == SDLK_Y) return EndBoxCommand();
            if (endBox && endBox->question && key == SDLK_N) { questionAnswer = false; endBox.reset(); }
            return std::nullopt;
        }
        if (!popup.empty())
        {
            if (key == SDLK_ESCAPE) ClosePopup(true);
            return std::nullopt;
        }
        // (round 551) F9: the HUD (the group icons, the minimap, the replay's clock) hidden or shown, in any view
        if (key == SDLK_F9)
        {
            hudHidden = !hudHidden;
            SDL_Log(hudHidden ? "Battle map: the HUD hidden (F9 to show it)" : "Battle map: the HUD shown");
            return std::nullopt;
        }
        // (round 551) a replay's clock: '1'-'9' its speed, '0' being 10, as the war map's digits (0x41F640)
        if (ReplayClockOn() && key >= int(SDLK_0) && key <= int(SDLK_9))
        {
            SetPlaySpeed(key == SDLK_0 ? 10 : int(key - SDLK_0));
            return std::nullopt;
        }
        // (round 607) X with a railway station being placed: the track's other side (the wheel does the same)
        if (key == SDLK_X && PlacingWheel(1)) return std::nullopt;
        // (round 458) Escape with a hologram: set down where U was pressed (the war map's counter is made already)
        if (holo && key == SDLK_ESCAPE)
        {
            BattleGroup g = std::move(*holo);
            holo.reset();
            holoPic.clear();
            EditorPlace(std::move(g));
            return std::nullopt;
        }
        // (update 353, the save editor) in a game opened in the editor: Delete takes the selected groups off the field
        // (quietly, no explosion; gone from the war map and the save as units lost in a battle are), and Insert moves
        // the selected vehicles to the point under the mouse, as they stand round their middle (their places go back
        // to the war map with them, as a battle's do)
        if (setup.editor && !setup.network && (key == SDLK_DELETE || key == SDLK_INSERT) && popup.empty() && !walk.on)
        {
            // (the selection itself: SelectedGroups names units by id when the battle is recorded)
            auto picked = [&](const Unit& u) { return u.group >= 0 && size_t(u.group) < selected.size() && selected[size_t(u.group)] && Mine(u); };
            if (key == SDLK_DELETE)
            {
                int gone = 0;
                for (size_t i = 0; i < units.size();)
                    if (picked(units[i])) { Die(i, true); gone++; }
                    else i++;
                SDL_Log("Editor: %d units taken off the battle map", gone);
            }
            else if (mouseX >= 0 && mouseY >= 0)
            {
                const int wx = mouseX + scrollX, wy = land.ScreenYToWorldY(wx, mouseY + scrollY);
                double cx = 0, cy = 0;
                int n = 0;
                for (const Unit& u : units) if (picked(u) && u.vehicle) { cx += u.x; cy += u.y; n++; }
                if (n > 0)
                {
                    cx /= n;
                    cy /= n;
                    for (size_t i = 0; i < units.size(); i++)
                    {
                        Unit& u = units[i];
                        if (!picked(u) || !u.vehicle) continue;
                        const float x = std::clamp(float(wx + (u.x - cx)), 0.0f, float(land.WorldWidth() - 1));
                        const float y = std::max(0.0f, float(wy + (u.y - cy)));
                        u.x = x;
                        u.y = y;
                        Muster(i, int(x), int(y));      // (told to stay where it now stands)
                    }
                    SDL_Log("Editor: %d vehicles moved to %d,%d", n, wx, wy);
                }
                else SDL_Log("Editor: no vehicles selected to move");
            }
            return std::nullopt;
        }
        // (round 373, the battle map editor) the ground under the mouse: Page Up raises it, Page Down lowers it, End
        // flattens it to the middle's height, W makes it water (or land again), P lands a Martian pod there; (round
        // 378, docs/FRACTALS.md) F stamps the chosen fractal into it (raised; with Shift cut down, to water), G picks
        // the next fractal (Shift+G the one before)
        // (round 395, TASKLIST A3) U: a unit of either faction placed where the mouse is, for the side being ordered
        if (setup.editor && !setup.network && popup.empty() && (key == SDLK_U || key == SDLK_N) && mouseX >= 0 && mouseY >= 0 && !walk.on)
        {
            placeX = mouseX + scrollX;
            placeY = land.ScreenYToWorldY(placeX, mouseY + scrollY);
            return Command{ PlaceCommand, 0 };
        }
        // (round 486, V034-PLAN.md 1.7j) E: the Unit records panel over the held battle, the selected type's
        if (setup.editor && !setup.network && popup.empty() && key == SDLK_E && !walk.on && !holo && !Dragging())
            return Command{ UnitRecordsCommand, EditorPickedType() };
        // (round 488) A: the AI tables over the held battle (the war map AI's tweaks; the selected type's strength)
        if (setup.editor && !setup.network && popup.empty() && key == SDLK_A && !walk.on && !holo && !Dragging())
            return Command{ AiTablesCommand, EditorPickedType() };
        // (round 489) T: the texts over the held battle (the selected type's, or every text)
        if (setup.editor && !setup.network && popup.empty() && key == SDLK_T && !walk.on && !holo && !Dragging())
            return Command{ TextsCommand, EditorPickedType() };
        // (round 463, the owner: "maybe both should get their own key as well B and N") B: the selected builder's own
        // Build List, as the popup's Build gives it (the same rules: AddOrders), or shut if it's open; N is U's
        // place menu (above). M: the minimap made large, nearly the whole screen, its shape kept
        if (popup.empty() && key == SDLK_B && setup.build && !walk.on && !holo && !Dragging())
        {
            if (setup.build->WindowOpen()) { setup.build->CloseWindow(); return std::nullopt; }
            for (const Unit& u : units)
            {
                if (!Mine(u) || u.group < 0 || size_t(u.group) >= selected.size() || !selected[size_t(u.group)]) continue;
                AddOrders(u);
                const bool build = std::any_of(popup.begin(), popup.end(), [](const PopupItem& p) { return p.param == 0x8065; });
                const int ref = popupBuildRef;
                ClosePopup(false);
                if (build && ref >= 0) { setup.build->OpenBattleWindow(ref, hudH); return std::nullopt; }
            }
            SDL_Log("Battle: B with no builder selected");
            return std::nullopt;
        }
        if (popup.empty() && key == SDLK_M && !walk.on && miniPicture)
        {
            bigMap = !bigMap;
            miniShown = true;
            SizeMinimap();
            MakeDots();
            return std::nullopt;
        }
        // (round 393, TASKLIST A2) Ctrl+Z undoes the last ground edit, Ctrl+R puts the ground back as it was before
        if (setup.editor && !setup.network && popup.empty() && (SDL_GetModState() & SDL_KMOD_CTRL) && (key == SDLK_Z || key == SDLK_R))
        {
            // (round 460) Ctrl+Z: a drag undone first when it came after the last ground edit
            if (key == SDLK_Z && !moveUndo.empty() && moveUndo.back().groundAt >= groundUndo.size())
            {
                EditorDragUndo();
                return std::nullopt;
            }
            GroundBack(key == SDLK_R);
            return std::nullopt;
        }
        // (round 494: not while walking about, whose W and Page Up / Down are its own, the hand checks' find)
        if (setup.editor && !setup.network && popup.empty() && !walk.on &&
            (key == SDLK_PAGEUP || key == SDLK_PAGEDOWN || key == SDLK_END || key == SDLK_W || key == SDLK_P || key == SDLK_F || key == SDLK_G))
        {
            EditGround(key);
            return std::nullopt;
        }
        // (round 480) Space: the editor's pause, the battle held while the map is edited
        if (setup.editor && !setup.network && popup.empty() && key == SDLK_SPACE && !walk.on)
        {
            editorPaused = !editorPaused;
            SDL_Log("Editor: the battle %s (%zu order(s) waiting)", editorPaused ? "paused" : "running again", issued.size());
            return std::nullopt;
        }
        // (round 487) O shows and hides the route finder's path nodes
        if (setup.editor && !setup.network && popup.empty() && key == SDLK_O && !walk.on)
        {
            nodesShown = !nodesShown;
            SDL_Log("Editor: path nodes %s (%zu, %d x %d grid)", nodesShown ? "shown" : "hidden", rfX.size(), rfCols, rfRows);
            return std::nullopt;
        }
        // (round 411) I hides and shows the build sites' markers
        if (setup.editor && !setup.network && popup.empty() && key == SDLK_I && !walk.on)
        {
            sitesShown = !sitesShown;
            SDL_Log("Editor: build sites %s (%zu)", sitesShown ? "shown" : "hidden", setup.sites.size());
            return std::nullopt;
        }
        // (round 561, TASKLIST A6b) the road (L), railway (K) and bridge (J) tools; Shift picks up a stretch (L, K) or
        // the next kind of bridge (J)
        if (setup.editor && !setup.network && popup.empty() && !walk.on && (key == SDLK_L || key == SDLK_K || key == SDLK_J))
        {
            const bool shift = (SDL_GetModState() & SDL_KMOD_SHIFT) != 0;
            if ((SDL_GetModState() & SDL_KMOD_CTRL) && key != SDLK_J)
            {
                setup.stripCurves = !setup.stripCurves;
                if (setup.stripCurvesChanged) setup.stripCurvesChanged(setup.stripCurves);
                SDL_Log("Editor: roads and railways drawn %s", setup.stripCurves ? "curved" : "straight");
                return std::nullopt;
            }
            if (key == SDLK_J) BridgeKey(shift);
            else StripKey(key == SDLK_K ? 1 : 0, shift);
            return std::nullopt;
        }
        // (round 409, TASKLIST A6) the clone brush: Shift+C picks up the ground under the mouse, C lays it down
        if (setup.editor && !setup.network && popup.empty() && key == SDLK_C && !walk.on)
        {
            CloneStroke((SDL_GetModState() & SDL_KMOD_SHIFT) != 0);
            return std::nullopt;
        }
        // (update 326, [Modern] "Walk about") F8 pauses the battle and walks it in first person; never in a network match
        // (round 544) Shift+F8 the same, looking down from above round the middle of the view (the orbit view; Ctrl+F8
        // is the editors' switch to the TEXT editor)
        if (key == SDLK_F8 && setup.walkAbout && !setup.network && !lockstep)
        {
            WalkToggle(!walk.on && (SDL_GetModState() & SDL_KMOD_SHIFT) != 0);
            return std::nullopt;
        }
        if (walk.on && walk.orbit)
        {
            const bool fast = (SDL_GetModState() & SDL_KMOD_SHIFT) != 0, ctrl = (SDL_GetModState() & SDL_KMOD_CTRL) != 0;
            const int step = fast ? 4 : 1;
            switch (key)
            {
            case SDLK_ESCAPE: WalkToggle(); break;
            case SDLK_UP: if (ctrl) WalkStep(0, 0, 0, step, 0); else WalkStep(step, 0, 0, 0, 0); break;
            case SDLK_DOWN: if (ctrl) WalkStep(0, 0, 0, -step, 0); else WalkStep(-step, 0, 0, 0, 0); break;
            case SDLK_LEFT: if (ctrl) WalkStep(0, 0, -step, 0, 0); else WalkStep(0, -step, 0, 0, 0); break;
            case SDLK_RIGHT: if (ctrl) WalkStep(0, 0, step, 0, 0); else WalkStep(0, step, 0, 0, 0); break;
            case SDLK_W: WalkStep(step, 0, 0, 0, 0); break;
            case SDLK_S: WalkStep(-step, 0, 0, 0, 0); break;
            case SDLK_A: WalkStep(0, -step, 0, 0, 0); break;
            case SDLK_D: WalkStep(0, step, 0, 0, 0); break;
            case SDLK_Q: case SDLK_COMMA: WalkStep(0, 0, -step * 3, 0, 0); break;
            case SDLK_E: case SDLK_PERIOD: WalkStep(0, 0, step * 3, 0, 0); break;
            case SDLK_EQUALS: case SDLK_PAGEUP: case SDLK_F24: WalkStep(0, 0, 0, 0, step); break;
            case SDLK_MINUS: case SDLK_PAGEDOWN: case SDLK_F23: WalkStep(0, 0, 0, 0, -step); break;
            case SDLK_HOME: walk.watching = false; OrbitHome(); break;
            case SDLK_V: walk.watching = false; WalkSwitch(); break;
            case SDLK_P: WalkRun(!walk.running); break;           // (round 548) the battle running in the view
            case SDLK_C: WalkWatching(!walk.watching); break;     // (round 548) the view following the fighting
            case SDLK_L: WalkMissing(); break;                    // (round 548) what's missing shown
            case SDLK_R: WalkRide(); break;                       // (round 549) into a unit
            default: break;
            }
            return std::nullopt;
        }
        if (walk.on && walk.ride >= 0)
        {
            // (round 587) Ctrl with them: the camera's seat on this type moved, RideCameras.ini written
            if ((SDL_GetModState() & SDL_KMOD_CTRL) && WalkRideTune(key)) return std::nullopt;
            // (round 549) riding a unit: the keys drive it
            switch (key)
            {
            case SDLK_UP: case SDLK_W: WalkRideKey(1, 0, false); break;
            case SDLK_DOWN: case SDLK_S: WalkRideKey(-1, 0, false); break;
            case SDLK_LEFT: case SDLK_A: WalkRideKey(0, -1, false); break;
            case SDLK_RIGHT: case SDLK_D: WalkRideKey(0, 1, false); break;
            case SDLK_SPACE: WalkRideKey(0, 0, true); break;
            case SDLK_EQUALS: WalkStep(0, 0, 0, 0, 1); break;
            case SDLK_MINUS: WalkStep(0, 0, 0, 0, -1); break;
            case SDLK_R: WalkRide(); break;
            case SDLK_ESCAPE: WalkRide(); WalkToggle(); break;
            // (round 549, the owner) first or third person; the Martian HUD's arrangements; the chase camera nearer
            case SDLK_V:
                walk.rideThird = !walk.rideThird;
                walk.seatFresh = true;          // (round 587: the seat's pitch, or third person's look down)
                SDL_Log("Walk about: riding, %s person", walk.rideThird ? "third" : "first");
                WalkRideUpdate();
                break;
            case SDLK_H:
                walk.hudLayout = (walk.hudLayout + 1) % 9;
                SDL_Log("Walk about: the Martian HUD's layout %d", walk.hudLayout);
                break;
            case SDLK_G:
                walk.hudSight = (walk.hudSight + 1) % 3;
                SDL_Log("Walk about: the Martian HUD's sight %d", walk.hudSight);
                break;
            case SDLK_PAGEUP: walk.rideBack = std::max(20.0f, walk.rideBack - 30.0f); WalkRideUpdate(); break;
            case SDLK_PAGEDOWN: walk.rideBack = std::min(600.0f, walk.rideBack + 30.0f); WalkRideUpdate(); break;
            case SDLK_L: WalkMissing(); break;
            default: break;
            }
            return std::nullopt;
        }
        if (walk.on)
        {
            const bool fast = (SDL_GetModState() & SDL_KMOD_SHIFT) != 0;
            const int step = fast ? 4 : 1;
            switch (key)
            {
            case SDLK_V: WalkSwitch(); break;      // (round 544) up to the view from above, round the point ahead
            case SDLK_P: WalkRun(!walk.running); break;           // (round 548) the battle running in the view
            case SDLK_C: WalkSwitch(); WalkWatching(true); break; // (round 548) up, following the fighting
            case SDLK_L: WalkMissing(); break;                    // (round 548) what's missing shown
            case SDLK_R: WalkRide(); break;                       // (round 549) into a unit
            case SDLK_ESCAPE: WalkToggle(); break;
            case SDLK_UP: case SDLK_W: WalkStep(step, 0, 0, 0, 0); break;
            case SDLK_DOWN: case SDLK_S: WalkStep(-step, 0, 0, 0, 0); break;
            case SDLK_LEFT: WalkStep(0, 0, -step, 0, 0); break;
            case SDLK_RIGHT: WalkStep(0, 0, step, 0, 0); break;
            case SDLK_A: case SDLK_COMMA: WalkStep(0, -step, 0, 0, 0); break;
            case SDLK_D: case SDLK_PERIOD: WalkStep(0, step, 0, 0, 0); break;
            case SDLK_PAGEUP: WalkStep(0, 0, 0, step, 0); break;
            case SDLK_PAGEDOWN: WalkStep(0, 0, 0, -step, 0); break;
            case SDLK_EQUALS: WalkStep(0, 0, 0, 0, step); break;
            case SDLK_MINUS: WalkStep(0, 0, 0, 0, -step); break;
            case SDLK_HOME: walk.pitch = 0; break;
            case SDLK_O: walk.fly = !walk.fly; break;
            default: break;
            }
            return std::nullopt;
        }
        const bool ctrl = (SDL_GetModState() & SDL_KMOD_CTRL) != 0;
        const int32_t w = land.WorldWidth(), h = land.WorldHeight();
        // the steps as the compiler wrote them: h / 16 or h / 8; w / 7 or w / 3 (magic multiplies, rounded to 0)
        auto hi = [](int32_t a, int32_t m) { return int32_t((int64_t(a) * m) >> 32); };
        auto round0 = [](int32_t v) { return v + int32_t(uint32_t(v) >> 31); };
        switch (key)
        {
        case SDLK_ESCAPE: return Command{ MenuCommand, 0 };
        // Tab (0x80C8): the minimap hidden, or its dots made again and shown
        case SDLK_TAB:
            if (miniShown) miniShown = false;
            else { MakeDots(); miniShown = true; }
            break;
        case SDLK_PAGEUP: ScrollTo(scrollX, 0); break;
        case SDLK_PAGEDOWN: ScrollTo(scrollX, h); break;
        case SDLK_UP: ScrollTo(scrollX, scrollY - (ctrl ? h / 8 : h / 16)); break;
        case SDLK_DOWN: ScrollTo(scrollX, scrollY + (ctrl ? h / 8 : h / 16)); break;
        case SDLK_LEFT:
            ScrollTo(scrollX + (ctrl ? round0((hi(w, 0x55555555) - w) >> 1) : round0((hi(w, 0x6DB6DB6D) - w) >> 2)), scrollY);
            break;
        case SDLK_RIGHT:
            ScrollTo(scrollX + (ctrl ? round0(hi(w, 0x55555556)) : round0((hi(w, int32_t(0x92492493)) + w) >> 2)), scrollY);
            break;
        case SDLK_HOME: CentreOnSelection(); break;
        case SDLK_COMMA: if (const int g = StepObject(false); g >= 0) ViewOnGroup(g, false); break;
        case SDLK_PERIOD: if (const int g = StepObject(true); g >= 0) ViewOnGroup(g, true); break;
        case SDLK_BACKSPACE: Issue({ game::BattleHalt, 0, SelectedGroups(), {} }); break;
        case SDLK_U: if (AnyUnload()) Issue({ game::BattleUnload, 0, SelectedGroups(), {} }); break;   // (round 573)
        // The digits build packet 0x12 (select group n, 0 as 10), but the selection that runs the packets (0x4812B0)
        // has no case for it: in the game they do nothing.
        // MODERN ([Modern] "Selection keys", docs/MODERN.md): Ctrl + a digit keeps the selection under it, the
        // digit alone selects what was kept (those still on the map), and a second press looks at them.
        default:
            if (setup.selectionKeys && key >= int(SDLK_0) && key <= int(SDLK_9))
            {
                std::vector<int>& kept = keptSelections[key - int(SDLK_0)];
                if (ctrl) kept = SelectedRefs();
                else if (!kept.empty())
                {
                    const bool already = SelectedRefs() == kept;
                    SelectRefs(kept);
                    if (Mode() == 0) break;                 // none of them is left
                    if (already) CentreOnSelection();
                    else for (size_t g = 0; g < selected.size(); g++) if (selected[g]) { SelectionSpeech(int(g)); break; }
                }
            }
            break;
        }
        return std::nullopt;
    }

    void BattleMap::OnKeyUp(int) { CloseInfoPage(); }      // (0x101 closes the information page, 0x4A41A9)

    void BattleMap::OnMouseMove(int px, int py)
    {
        // (round 548) the battle running in the 3D view: the mouse made the battle view's at the ground under it
        if (walk.on)
        {
            walk.rawHx = HudX(px); walk.rawHy = HudY(py);
            if (!walk.running || walk.leaving) return;
            if (WalkRawMouse(px, py))
            {
                // (round 550) over the popup or the Build List: the panels' own hover, the mouse as it is
                hudMouseX = walk.rawHx; hudMouseY = walk.rawHy;
                if (setup.build && setup.build->WindowOpen()) setup.build->WindowHover(hudMouseX, hudMouseY);
                const int was = popupHover;
                popupHover = PopupItemAt(hudMouseX, hudMouseY);
                if (popupHover >= 0 && popupHover != was) sounds.push_back(0x194);
                if (popupHover >= 0) popupOpenRow = popup[size_t(popupHover)].row;
                return;
            }
            if (walk.ride >= 0) return;         // (riding: the sight is the unit's, the mouse only for the panels)
            if (!WalkOnPanels(px, py) && !WalkMouse(px, py, tool.has_value(), tool.has_value())) return;
        }
        // (the mouse comes in the picture's pixels: the panels are hit in their space, the land in its view)
        const int x = ViewX(px), y = ViewY(py);
        const int hx = HudX(px), hy = HudY(py);
        mouseX = x;
        mouseY = y;
        hudMouseX = hx;
        hudMouseY = hy;
        if (miniDrag) MinimapScroll(hx, hy);
        // 0x200 with the button held (0x485D00 -> 0x49C250): the rectangle's far corner; it's a box once it's more
        // than 4 pixels from where it started either way (+0x18 / +0x1C)
        if (dragging)
        {
            dragX1 = x;
            dragY1 = y;
            if (std::abs(dragX1 - dragX0) > 4 || std::abs(dragY1 - dragY0) > 4) boxActive = true;
        }
        if (setup.build && setup.build->WindowOpen()) setup.build->WindowHover(hx, hy);
        // a WHotButton (0x434390): the mouse coming onto an item (0x20) plays 0x194
        const int was = popupHover;
        popupHover = PopupItemAt(hx, hy);
        if (popupHover >= 0 && popupHover != was) sounds.push_back(0x194);
        // 0x80F1 with the item's command (0x433330): its row opened out, the others closed
        if (popupHover >= 0) popupOpenRow = popup[size_t(popupHover)].row;
    }

    // 0x484DF0: with the mouse within 4 pixels of an edge (32 in a window), the view moves by the mouse's distance
    // from the centre over (half the width / 40), both ways at once
    void BattleMap::EdgeScroll()
    {
        if (mouseX < 0 || !popup.empty()) return;
        const int margin = Screen::windowed ? 32 : Screen::scrollBorder, W = viewW, H = viewH;    // 0x484E2C (update 304: the setting)
        if (mouseX > margin && mouseX < W - margin && mouseY > margin && mouseY < H - margin) return;
        // (round 628, a player's notes) [Screen] "Scroll Speed" (dword_4BA058), as the war map: 0x484DF0 serves both
        // views; the battle map had the default's 40 written in, so the Options slider didn't reach it
        const int div = std::max(1, (W / 2) / std::max(1, Screen::scrollSpeed));
        ScrollTo(scrollX - (W / 2 - mouseX) / div, scrollY - (H / 2 - mouseY) / div);
    }

    BattleMap::~BattleMap()
    {
        if (setup.sound)
            for (const Unit& u : units)
                if (u.engineSound) setup.sound->Stop(u.engineSound);
    }

    // 0x481770: speech at the listener, the group's voice (0x449120: its first member's type's +0xA0) choosing the
    // samples
    // 0x439000, an object added to the selection (0x8088 to +0x48): with byte_4D2554 set and the selection holding just
    // it (0x4216D0 = 1), the player's (+0x24 0) vehicle (+0xB8 bit 0) says 0x109 in its type's voice (byte_51A190).
    // So a fresh selection speaks once, by its first object.
    // *Provisional*: byte_4D2554 is taken as set; a group stands for its war map object.
    void BattleMap::SelectionSpeech(int group)
    {
        for (const Unit& u : units)
            if (u.group == group)
            {
                if (Mine(u) && u.vehicle) Speak(0x109, group);
                return;
            }
    }

    void BattleMap::Speak(int id, int group)
    {
        if (!setup.sound) return;
        int voice = 0;
        for (const Unit& u : units)
            if (u.group == group)
            {
                if (auto t = setup.units->find(u.type); t != setup.units->end()) voice = t->second.fieldA0;
                break;
            }
        setup.sound->Play(id, 1.0f, voice);
    }

    // (update 283) a paused network match's update: the commands carried out and the view kept going (scrolling,
    // the placement tool, the popup), nothing of the battle moving
    void BattleMap::PausedUpdate()
    {
        viewTicks++;
        for (const game::Command& c : std::exchange(due, {})) Apply(c);
        UpdatePlacing();
        if (rightDownAt >= 0 && popup.empty() && viewTicks - rightDownAt == setup.quickCancelTimeout && mouseX >= 0)
            OpenPopup(mouseX, mouseY);
        EdgeScroll();
        ZoomTick();
    }

    void BattleMap::Update()
    {
        Crumb("battle map: update");
        // (update 326: walking about, the battle paused; round 548: or running on round it, P)
        // (round 551, V034-PLAN.md 4.4) [Modern] "Watch in 3D": a demo battle or a replay opens in the 3D view from
        // above, the battle running and the camera following the fighting (C); Escape or F8 back to the battle's own
        if (setup.watch3D && !walk.watchStarted && !walk.on && !setup.network && !lockstep)
        {
            walk.watchStarted = true;
            WalkToggle(true);
            WalkWatching(true);
            SDL_Log("Walk about: watching this battle in 3D ([Modern] \"Watch in 3D\")");
        }
        if (walk.on) { WalkUpdate(); if (!walk.on || !walk.running || walk.glideLeft > 0) return; }
        if (editorPaused && setup.editor && !setup.network) { PausedUpdate(); return; }   // (round 480: the editor's pause)
        if (watchPaused && !setup.network) { PausedUpdate(); return; }      // (round 572: a demo battle held)
        // (round 551, the owner: "can use the time progression clock from the warmap in the battlemap for the replay
        // system") a replay played at the war map clock's speeds: 1 the battle's own, up to 10 ticks an update
        const int n = ReplayClockOn() ? std::clamp(playSpeed, 1, 10) : 1;
        if (ReplayClockOn()) clockCycle += res.Human() ? std::max(1, n / 2) : 4 * n;    // (the pendulum, the goo)
        for (int i = 0; i < n; i++)
        {
            UpdateTick();
            if (endBox || !playingBack) break;
        }
    }

    void BattleMap::UpdateTick()
    {
        // (round 591) the view list sorted once, by RekeyViews at the end, not at each object added on the way
        inTick = true;
        // (update 338, a developer's) WOWENGINE_DUMP_TICK=<tick> with WOWENGINE_WALK_DUMP=<file.bmp>: the whole
        // battlefield saved at that tick of any battle, a network match's too (only drawn: nothing in play changes)
        static const int dumpTick = std::getenv("WOWENGINE_DUMP_TICK") ? std::atoi(std::getenv("WOWENGINE_DUMP_TICK")) : -1;
        if (dumpTick >= 0 && ticks == dumpTick) WalkCapture();
        viewTicks++;
        ticks++;
        if (!pendingDrops.empty()) DropRiders();      // (round 576)
        // (round 497, a developer's) WOWENGINE_PLACE=<tick>,<type>: the Build List's placement of that type started at
        // that tick, as if chosen from a Build List, so the placement's look can be seen in a headless run
        static const std::pair<int, int> placeAt = [] { int t = -1, ty = 0; if (const char* e = std::getenv("WOWENGINE_PLACE")) std::sscanf(e, "%d,%d", &t, &ty); return std::pair<int, int>{ t, ty }; }();
        if (placeAt.first >= 0 && ticks == placeAt.first && !setup.network) { StartPlacing(placeAt.second); SDL_Log("Placing (WOWENGINE_PLACE) type %d at tick %d", placeAt.second, ticks); }
        // (update 309, docs/SKIRMISH.md "Checking a seed") WOWENGINE_BATTLE_CHECKSUMS=1: the battle's state every
        // 30 ticks in the log, so two runs of one seed can be compared line by line
        // (round 555) WOWENGINE_BATTLE_EVERY=<ticks> another period than 30 (1 every tick), WOWENGINE_BATTLE_FROM=<tick>
        // none before that tick: a narrow window round a network match's first difference
        static const bool checksums = std::getenv("WOWENGINE_BATTLE_CHECKSUMS") != nullptr;
        static const int every = [] { const char* e = std::getenv("WOWENGINE_BATTLE_EVERY"); const int n = e ? std::atoi(e) : 0; return n > 0 ? n : 30; }();
        static const int from = [] { const char* e = std::getenv("WOWENGINE_BATTLE_FROM"); return e ? std::atoi(e) : 0; }();
        const bool sumNow = checksums && ticks >= from && ticks % every == 0;
        if (sumNow) SDL_Log("Battle checksum %d %016llx", ticks, static_cast<unsigned long long>(Checksum()));
        // (update 324, docs/SKIRMISH.md "Sweeps that narrow") each unit's part of the checksum, a line a unit, so two
        // runs that differ can be told apart unit by unit (WOWENGINE_BATTLE_UNITS=1 beside the checksums)
        static const bool unitLines = std::getenv("WOWENGINE_BATTLE_UNITS") != nullptr;
        if (sumNow && unitLines)
            for (const Unit& u : units)
                SDL_Log("Battle unit %d id=%d type=%d at=%.3f,%.3f heading=%d lift=%.3f health=%d dieAt=%d group=%d seq=%d", ticks, u.id, u.type,
                        double(u.x), double(u.y), u.heading, double(u.drive.lift), u.health, u.dieAt, u.group, u.started ? u.startSeq : -1);
        // the game loop (0x403680): the players' updates (the computer player's), then the queued messages (0x434FA0:
        // the delayed 0x80A0 deaths, posted by 0x48AB20, and the 0x80F4 posts), then the screen (0x43A980: the fog's
        // decay, the twinkles, the end check, then its children in start order)
        if (infoPage && infoPage->speechIn > 0 && --infoPage->speechIn == 0 && setup.sound)
            if (const int id = res.Text().Extra(infoPage->textId)) infoPage->speech = setup.sound->Play(id);
        AiUpdate();
        // the players' orders for this tick (the game loop's 0x403680: the local player's records, then the
        // opponent's, after the computer player's update and before the queued messages)
        {
            std::vector<game::Command> now = lockstep ? std::exchange(due, {}) : std::exchange(issued, {});
            if (playingBack)
            {
                // (update 310, the review) the battle left as the record's was, at its tick
                if (playbackEnd >= 0 && ticks >= playbackEnd && playbackEndCommand) { sent = ::wow::Command{ playbackEndCommand, 1 }; playbackEnd = -1; }
                now.clear();
                while (playbackAt < playback.size() && playback[playbackAt].first <= ticks) now.push_back(playback[playbackAt++].second);
            }
            for (const game::Command& c : now)
            {
                if (recordTo) recordTo->push_back({ ticks, c });
                Apply(c);
            }
            // (update 310, docs/HOOKS.md) every 30 ticks the state's checksum, after the tick's orders: kept with a
            // record, or compared with the one being played back
            if (ticks % 30 == 0 && (sumsTo || expectAt < expect.size()))
            {
                const uint64_t sum = Checksum();
                if (sumsTo) sumsTo->push_back({ ticks, sum });
                // (round 613, a developer's) WOWENGINE_SUMS_LOG: each checksum logged, so a kept record whose play changed on
                // purpose (tests/records, e.g. a made map's ground) has its checksum lines written again from a --verify run
                static const bool logSums = std::getenv("WOWENGINE_SUMS_LOG") != nullptr;
                if (logSums) SDL_Log("Sum: =%d %016llX", ticks, static_cast<unsigned long long>(sum));
                while (expectAt < expect.size() && expect[expectAt].first < ticks) expectAt++;
                if (expectAt < expect.size() && expect[expectAt].first == ticks)
                {
                    if (expect[expectAt].second != sum && firstDifference < 0)
                    {
                        firstDifference = ticks;
                        SDL_Log("Replay: the state differs from the record's at tick %d", ticks);
                    }
                    if (++expectAt == expect.size() && firstDifference < 0) SDL_Log("Replay: every checksum agrees with the record's (to tick %d)", ticks);
                }
            }
        }
        UpdatePlacing();
        // the Build List closed once its builder isn't selected (a tester, update 253; *provisional*: the original
        // closes it through the factory's vt+0x18, 0x45FB00, whose call on deselecting wasn't traced)
        if (setup.build && setup.build->WindowOpen() && !tool)
        {
            const int ref = setup.build->WindowRef();
            bool held = false;
            for (const Unit& u : units)
            {
                if (u.group < 0 || size_t(u.group) >= selected.size() || !selected[size_t(u.group)]) continue;
                // (round 359) the unit's own war map object (u.ref is its war map group's place, not the object), so a
                // builder in a group made on the battle map still holds its Build List
                const int own = u.ref >= 0 ? u.ref : u.group;
                const int objectRef = own >= 0 && size_t(own) < setup.groups.size() ? setup.groups[size_t(own)].ref : -1;
                if (objectRef == ref) { held = true; break; }
            }
            if (!held) setup.build->CloseWindow();
        }
        for (size_t i = 0; i < units.size();)
            if (units[i].dieAt >= 0 && ticks >= units[i].dieAt) Die(i, units[i].dieQuietly);
            else i++;
        // a forfeit's 0x76 (0x43AA18, posted 150 updates on through 0x4355A0): back to the war map
        if (forfeitAt >= 0 && ticks >= forfeitAt)
        {
            forfeitAt = -1;
            sent = Command{ ReturnCommand, setup.sector };
        }
        for (size_t k = 0; k < controlPosts.size();)
        {
            if (controlPosts[k].at > ticks) { k++; continue; }
            const ControlPost p = controlPosts[k];
            controlPosts.erase(controlPosts.begin() + std::ptrdiff_t(k));
            ControlArrives(p);
        }
        // the moves put off while the route finder was another group's (0x804F, 10 updates on)
        for (size_t k = 0; k < heldMoves.size();)
        {
            if (heldMoves[k].at > ticks) { k++; continue; }
            const HeldMove h = heldMoves[k];
            heldMoves.erase(heldMoves.begin() + std::ptrdiff_t(k));
            std::vector<size_t> members;
            for (size_t i = 0; i < units.size(); i++)
                if (units[i].group == h.group && std::find(h.ids.begin(), h.ids.end(), units[i].id) != h.ids.end()) members.push_back(i);
            OrderGroupMove(h.group, members, h.x, h.y, false);   // (0x482E60 posted again: the bits as they are, update 306)
        }
        FogTick();
        WaterTwinkles();
        // the listener (dword_4E9250 / dy): the view's centre
        if (setup.sound) setup.sound->SetListener(scrollX + viewW / 2, scrollY + viewH / 2);
        // the right button held for [Tweak] "Quick Cancel Timeout" updates opens the popup (0x805B -> 0x485DE0)
        if (rightDownAt >= 0 && popup.empty() && viewTicks - rightDownAt == setup.quickCancelTimeout && mouseX >= 0)
            OpenPopup(mouseX, mouseY);
        EdgeScroll();
        ZoomTick();
        CheckBattleEnd();
        // the world list (0x47D610) in start order: each unit's whole update (0x4967E0 / the vehicles' 0x4913B0), then
        // its children's, its turrets and guns, made as it started (0x47EE10), before the next unit's
        // (update 244) The screen's children are a list each object is put at the head of as it starts (0x495740 ->
        // 0x440060: its +0x14 the old head, the list's +0x18 it), and the update walks it from the head (0x440030,
        // vtable 0x4AA610's +0x10: each one's vt+0x10, then its +0x14): the last started first. The parity review
        // (battle-setup 14) had them in start order; the engine went through them in the order the deployment made
        // them, by list, until 244. One started during the update isn't reached until the next (it went in before
        // the walk's place). Any not started go after, in the deployment's order, as before.
        bool moved = false;
        std::vector<std::pair<int, int>> order;     // (start order, id)
        order.reserve(units.size());
        for (const Unit& u : units) order.push_back({ u.started ? -u.startSeq : (1 << 30), u.id });
        std::stable_sort(order.begin(), order.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
        for (const auto& [seq, id] : order)
        {
            (void)seq;
            size_t i = 0;
            while (i < units.size() && units[i].id != id) i++;
            if (i == units.size()) continue;        // gone already this update
            const float x = units[i].x, y = units[i].y;
            Drive(i);
            // a retreating unit (steering bit 9) arrived at its route's end leaves the map (0x491A96)
            if (units[i].leaving)
            {
                LeaveMap(i);
                continue;
            }
            ShipTick(i);
            StatusTick(units[i]);
            BuildingTick(units[i]);
            DroneTick(i);
            if (SinkTick(i)) { moved = true; continue; }
            moved |= units[i].sink != 0;
            MarkerTick(i);
            // 0x496862: after the look round, health under 0 calls vt+0x78 and the update ends there (no smoulder): for
            // a vehicle 0x495BB0 takes it off the map with no explosion, so a kill whose look round comes before its
            // delayed 0x80A0 (10-29 updates) vanishes quietly; for anything else 0x48AC50 (the key building's message,
            // which the engine sends from Die)
            if (LookRound(i) && units[i].health < 0)
            {
                if (units[i].vehicle)
                {
                    Die(i, true);
                    moved = true;
                    continue;
                }
            }
            else Smoulder(i);
            moved |= units[i].x != x || units[i].y != y;
            // 0x47F630 from the object's update (0x48B3D0), unless +0xB8 bit 3 (vt+0x9C): with a renderer (+0x4C)
            // and +0xB8 bit 5 clear, its type is met (byte_51A19C, the research triggers' 0x45B9D0)
            if (!units[i].hidden) encountered.insert(units[i].type);   // (*provisional*: bit 5 taken as hidden)
            for (Turret& t : units[i].turrets) TurretTick(units[i], t);
            for (Gun& g : units[i].guns) GunTick(i, g);
            PoseParts(units[i]);
            // (round 628) a post's update (0x48C5F0): the object's (0x496560), then its power (0x48C650)
            if (units[i].fenceOf >= 0) PostPowerTick(units[i]);
        }
        PoseLightViews();
        // the groups (0x483B70, the chase first): each went on the same list as it was made (the constructor 0x480190,
        // 0x440060 at 0x480263), before any unit started (0x4216E0, then the deployment), so the walk from the head
        // reaches them after the units, the last made first (update 244; until then the engine ran them first, in
        // the order they were made)
        for (size_t g = groupTicks.size(); g-- > 0;) GroupTick(int(g));
        for (size_t c = 0; c < circles.size(); c++)
            if (circles[c].alive && circles[c].dieAt >= 0 && ticks >= circles[c].dieAt) CircleDies(c);
        for (size_t b = 0; b < bridgeLinks.size(); b++)
            if (!bridgeLinks[b].gone && bridgeLinks[b].dieAt >= 0 && ticks >= bridgeLinks[b].dieAt) BridgeDies(b, false);
        // the scenery: 0x80A0 arriving, the damage smoke
        for (size_t i = 0; i < props.size(); i++)
        {
            if (!props[i].alive) continue;
            if (props[i].dieAt >= 0 && ticks >= props[i].dieAt) { PropDies(i); continue; }
            if (props[i].updating) SmoulderProp(i);
        }
        UpdateEffects();
        UpdateLights();
        // the view list is rebuilt in key order every frame (0x40D750), and the keys follow the poses
        (void)moved;
        RekeyViews();
        inTick = false;
        if (miniShown && (miniFrames & 0xF) == 0) MakeDots();
        miniFrames++;
    }

    // 0x485DE0: "Battlemap menu" (WPopupMenu 0x432C60, font 0x71): Cancel (0x73), and Return to Warmap (0x76, icon
    // 0x2C, 0x47A) unless the player has a selection or both sides have objects on the map; then the items of
    // whoever answers 0x805C (the tool, the selection, the world: none yet). Placed and sounded as the war map's.
    void BattleMap::OpenPopup(int x, int y)
    {
        popup.clear();
        popupHover = -1;
        popupOpenRow = -1;
        auto add = [&](int command, int icon, int text) {
            Rect r = SpriteRect(icon, 0, 0);
            if (r.w <= 0) r.w = r.h = 32;
            popup.push_back({ command, icon, text, r });
        };
        add(0x73, 0x1C, 0x476);
        // Return to Warmap only with nothing selected (0x4391F0) and one side without units on the map (0x47D610 /
        // 0x47D660 on the battle world's list)
        bool ours = false, theirs = false;
        for (const Unit& u : units) (u.players ? ours : theirs) = true;
        if (Mode() == 0 && (!ours || !theirs)) add(ReturnCommand, 0x2C, 0x47A);
        // then the selection's (0x805C, 0x4482D0): all of one kind, its first member's orders; else only the orders
        // every member answers (0x448500: each asked 0x8130 / 0x8131 / 0x8132)
        // *Provisional*: "one kind" taken as one type; the world's own items (0x485EFD) aren't traced
        std::vector<const Unit*> members;
        for (const Unit& u : units)
            if (Mine(u) && selected[size_t(u.group)]) members.push_back(&u);
        if (!members.empty())
        {
            const size_t base = popup.size();
            AddOrders(*members[0]);
            std::vector<int> seen{ members[0]->type };
            for (const Unit* m : members)
            {
                if (std::find(seen.begin(), seen.end(), m->type) != seen.end()) continue;
                seen.push_back(m->type);
                const std::vector<PopupItem> mine(popup.begin() + std::ptrdiff_t(base), popup.end());
                popup.resize(base);
                AddOrders(*m);
                std::vector<PopupItem> theirs(popup.begin() + std::ptrdiff_t(base), popup.end());
                popup.resize(base);
                for (const PopupItem& item : mine)
                    if (std::any_of(theirs.begin(), theirs.end(), [&](const PopupItem& o) { return o.command == item.command && o.param == item.param; }))
                        popup.push_back(item);
            }
            // (round 573, V034-PLAN.md 5.10) Unload (U), with a loaded carrier among them where it can set down
            if (AnyUnload())
            {
                Rect r = SpriteRect(UnloadIcon, 0, 0);
                if (r.w <= 0) r.w = r.h = 32;
                popup.push_back({ 0x80CE, UnloadIcon, enginetext::CuUnload, r, UnloadParam });
            }
        }
        // WSelectableObject's own answer to 0x805C (0x440300, which every object's handler hands on to: 0x47E00C):
        // with a page for its type (+0x18), "Information" (0x808C, icon 0x2A, text 0x478), after its other items.
        // The object asked is the one under the mouse if it answers 0x8111 (0x485EB0), else the player's current
        // one (0x439230).
        // *Provisional*: 0x8111 is taken as "the player's"; an object under the mouse that isn't selected adds
        // only this item here (its own orders aren't asked for), and a selection of several kinds adds none.
        popupInfoText = 0;
        {
            const Unit* asked = HotspotAt(x, y);
            if (asked && !Mine(*asked)) asked = nullptr;
            bool oneKind = !members.empty();
            for (const Unit* m : members) if (m->type != members[0]->type) oneKind = false;
            if (!asked && oneKind) asked = members[0];
            if (asked)
                if (auto t = setup.units->find(asked->type); t != setup.units->end() && t->second.infoPage)
                {
                    popupInfoText = t->second.infoPage;
                    UnitScreen(*asked, popupInfoX, popupInfoY);
                    add(0x808C, 0x2A, 0x478);
                }
        }
        LayOutPopup(x, y);
        sounds.push_back(0x193);
    }

    // The page (0x4A3E60): a window over the whole screen that takes the mouse. The type's page text wrapped at
    // 256 in font 0x73 (0x4161E0), as a BoxedText (0x49D260) made with dword_4DAFC8, 32 right and 32 down of the
    // object's screen point (0x440440), its box 4 out on the left and top and 3 on the right and bottom (0x4163C0)
    // and kept inside the window (0x416400), its level word_4B9424 (15). Fifteen updates on (0x812C) the text's
    // speech starts (0x414700). Any key let go, or either mouse button let go, closes it (0x4A4190 -> 0x42F2A0).
    // In the owner's frame of the original: a black box 259 x 139 for eight lines, centred on the point, the
    // text 132, 121, 99.
    // The speech (0x4A41C2, the 0x812C timer 15 updates after the page is made, 0x4A4046): the text's sound (TEXT.ojd's
    // type 4 record for the id, 0x414700) at the listener, kept at +0x84; the page going fades it over 30 updates
    // (0x4A40FE).
    // *Provisional*: the colours are the frame's.
    void BattleMap::CloseInfoPage()
    {
        if (infoPage && infoPage->speech && setup.sound) setup.sound->FadeOut(infoPage->speech, 30);
        infoPage.reset();
    }

    void BattleMap::DrawInfoPage(Canvas& canvas) const
    {
        if (!infoPage) return;
        const Font* font = res.GetFont(0x73);
        if (!font) return;
        const std::string text = canvas.Wrap(0x73, infoPage->text, 0x100);
        int tw = 0, lines = 0;
        for (size_t start = 0;;)
        {
            const size_t end = text.find('\n', start);
            tw = std::max(tw, font->Measure(text.substr(start, end == std::string::npos ? std::string::npos : end - start)));
            lines++;
            if (end == std::string::npos) break;
            start = end + 1;
        }
        const int spacing = 4;      // a free-standing text object's (0x40F620, [Tweak] "Text Line Spacing")
        const int th = font->Height() * lines + spacing * (lines - 1);
        Rect box{ infoPage->x - tw / 2 - 4, infoPage->y - th / 2 - 4, tw + 7, th + 7 };
        if (box.x + box.w > canvas.Width()) box.x = canvas.Width() - box.w;
        if (box.y + box.h > canvas.Height()) box.y = canvas.Height() - box.h;
        if (box.x < 0) box.x = 0;
        if (box.y < 0) box.y = 0;
        uint32_t* out = canvas.Pixels();
        for (int y = box.y; y < box.y + box.h; y++)
            for (int x = box.x; x < box.x + box.w; x++)
                if (x >= 0 && y >= 0 && x < canvas.Width() && y < canvas.Height()) out[size_t(y) * size_t(canvas.Width()) + size_t(x)] = 0;
        canvas.DrawString(0x73, text, { box.x + 4, box.y + 4, tw, th }, TextCentreX, setup.infoPageLevel, spacing);
    }

    // the rows and the placement: frontend/PopupRows.h
    void BattleMap::LayOutPopup(int x, int y)
    {
        // (x, y are in the land's view; the popup is a panel)
        // (round 550) in the 3D view, where the mouse is on it (x, y are the ground's point under it)
        if (walk.on && walk.rawHx >= 0) LayOutPopupRows(popup, walk.rawHx, walk.rawHy, hudW, hudH);
        else LayOutPopupRows(popup, ViewToHudX(x), ViewToHudY(y), hudW, hudH);
        popupOpenRow = -1;
    }

    // +0x3C (0x47EF30): how many of its children are weapons (+0xB8 bit 11): the turrets (0x489820, types
    // 0x2E6-0x313 and 0x389-0x38C) and the shot classes on WProjectile 0x4949A0, as the object factory 0x446B30
    // makes them (0x488930: 0x197-0x199, 0x1A3-0x1AA, 0x1B1-0x1B4, 0x1C9-0x1CB, 0x2BF-0x2C4, 0x3AA, 0x3EB-0x3ED;
    // 0x4887E0: 0x19D-0x1A2, 0x1B8-0x1BB, 0x2B9-0x2BB, 0x320-0x322, 0x3B5-0x3B7; 0x488460: 0x1AB-0x1B0,
    // 0x1B5-0x1B7, 0x3AB; 0x488410: 0x2BC-0x2BE; 0x48DBE0: 0x19A-0x19C). (Update 239 added the ranges that were
    // missing, which left the Handling Machine (part 0x1AB) and the Electric Machines without Force Fire and the
    // attack stances.)
    bool BattleMap::Armed(const ObjOjd::UnitData& unit)
    {
        auto weapon = [](int t) {
            return (t >= 0x2E6 && t <= 0x313) || (t >= 0x389 && t <= 0x38C) || (t >= 0x197 && t <= 0x1BB) ||
                   (t >= 0x1C9 && t <= 0x1CB) || (t >= 0x2B9 && t <= 0x2C4) || (t >= 0x320 && t <= 0x322) ||
                   t == 0x3AA || t == 0x3AB || (t >= 0x3B5 && t <= 0x3B7) || (t >= 0x3EB && t <= 0x3ED);
        };
        for (const auto& part : unit.parts)
            if (weapon(part.a)) return true;
        return false;
    }

    // 0x47DA80: which types may give a special order, some only once a research item is done (Martian items by
    // their place in the tree: 2 and 3 triggers, 32 / 37 / 44-47 / 54-56 units; Human 39, an enhancement)
    bool BattleMap::CanDo(int t, int command, bool players) const
    {
        auto m = [&](int index) { return ResearchDone(false, players, index); };
        auto h = [&](int index) { return ResearchDone(true, players, index); };
        auto in = [&](std::initializer_list<int> types) { return std::find(types.begin(), types.end(), t) != types.end(); };
        switch (command)
        {
        case 0x80EF: return in({ 0x16, 0x17, 0x18 });                       // Submerge
        case 0x80EE: return in({ 7, 8, 9 });                                // Tunnel
        case 0x80D5: return in({ 0x42, 0x43, 0x47, 0x44, 0x45 });           // Black Dust
        case 0x80D6: return in({ 0x48, 0x46 });
        case 0x80D7: return t == 0x49;
        case 0x80D8: return m(32) && in({ 0x47, 0x45 });                    // Shock Bomb
        case 0x80D9: return m(32) && in({ 0x48, 0x46 });
        case 0x80DA: return m(32) && t == 0x49;
        case 0x80DB: return t == 0x20;                                      // Explosives
        case 0x80DC: return in({ 0x11, 0x21 });
        case 0x80DD: return in({ 0x12, 0x22 });
        case 0x80DE: return in({ 0x11, 0x12, 0x20, 0x56, 0x50 });           // Infiltrate
        case 0x80DF: return in({ 0x21, 0x57, 0x51 });
        case 0x80E0: return in({ 0x22, 0x58, 0x52 });
        case 0x80E1: return (m(37) && t == 0x4A) || (m(46) && t == 0x50);  // Pulse
        case 0x80E2: return (m(37) && t == 0x4B) || (m(46) && t == 0x51);
        case 0x80E3: return m(37) && t == 0x4C;
        case 0x80E4: return (m(47) && in({ 0x50, 0x51, 0x52 })) || (m(54) && t == 0x56) || (h(39) && in({ 0xB, 0xC })); // Freeze
        case 0x80E5: return m(54) && t == 0x57;
        case 0x80E6: return m(54) && t == 0x58;
        case 0x80E7: return m(55) && t == 0x56;                             // Scare
        case 0x80E8: return m(55) && t == 0x57;
        case 0x80E9: return m(55) && t == 0x58;
        case 0x80EA: return m(56) && t == 0x56;                             // Control
        case 0x80EB: return m(56) && t == 0x57;
        case 0x80EC: return m(56) && t == 0x58;
        case 0x80F0:                                                        // Scan
            if ((m(44) || m(45)) && in({ 0x50, 0x51, 0x52 })) return true;
            // the command building of the battle's kind: the Martian Base (0x33E) where it's 3, else the
            // Communications Centre (0x78)
            return (m(2) || m(3)) && warmap::IsCommandBuilding(t, setup.sector, false);     // (round 625: by the earth's homes)
        default: return false;
        }
    }

    // 0x47E1E0, an object's orders: Build and Suspend / Resume (only while its sector is quiet, 0x43D010: not on a
    // battle's map); the stances Roam and Attack (armed and moving: the type's +0x52 not 0), Attack and Retaliate
    // (armed), Avoid (moving) and Retreat (moving, a battle on, its sector not quiet, reinforcement points,
    // dword_4F76E8); Abandon; Force Fire (armed); then each special order 0x47DA80 allows, in order.
    void BattleMap::AddOrders(const Unit& first)
    {
        auto t = setup.units->find(first.type);
        if (t == setup.units->end()) return;
        const bool armed = Armed(t->second), still = t->second.field52 == 0;
        auto add = [&](int command, int param, int icon, int text) {
            Rect r = SpriteRect(icon, 0, 0);
            if (r.w <= 0) r.w = r.h = 32;
            popup.push_back({ command, icon, text, r, param });
        };
        // Build (0x47E1E0): its war map object (+0x48) has a factory (+0x54), the sector doesn't hold both sides
        // (0x43D010: one side's two lists, units +0x4C / +0x50 and constructions +0x54 / +0x58, both empty; traced
        // in update 307. Asked here of the battle's objects, which are those lists: a unit's war map object goes as
        // it dies, 0x47EB00, and a dead unit leaves `units`; the markers are view objects, not units), and it's
        // a vehicle or a finished construction (0x42AA70); then, with something queued (+0x128), Suspend while
        // it's busy (+0x12C) or Resume
        popupBuildRef = -1;
        // (round 359, a player's report: a builder moved with other units, or made part of a battle group, lost Build
        // until the battle map was opened again) the unit's own war map object, as the game's +0x48 is the unit's:
        // a group made on the battle map (Regroup) has no war map object of its own, so asking the group's lost it
        const int own = first.ref >= 0 ? first.ref : first.group;     // (the unit's war map group: setup.groups' place)
        const int ref = own >= 0 && size_t(own) < setup.groups.size() ? setup.groups[size_t(own)].ref : -1;
        if (setup.build && ref >= 0)
        {
            const BuildHost::Factory f = setup.build->FactoryOf(ref);
            bool ours = false, theirs = false;
            for (const Unit& u : units) (u.players ? ours : theirs) = true;
            // (round 462) the editor's Build Lists: Build with both sides about too
            const bool editorLists = setup.editor && !setup.network && setup.build->EditorLists();
            if (f.exists && (editorLists || !(ours && theirs)) && (t->second.category == 1 || double(Progress(first)) > 0.9999))
            {
                popupBuildRef = ref;
                add(0x813E, 0x8065, 0x20, 0x470);
                if (f.queued) add(0x813E, 0x813F, f.busy ? 0x22 : 0x23, f.busy ? 0x495 : 0x496);
            }
        }
        if (armed && !still) add(0x80CE, 3, 0x34F, 0x474);
        if (armed)
        {
            add(0x80CE, 2, 0x34E, 0x473);
            add(0x80CE, 1, 0x34D, 0x472);
        }
        if (!still) add(0x80CE, 0, 0x34C, 0x471);
        // (round 628) Retreat also asks that the sector isn't quiet (0x43D010, as Build above: both sides still
        // have something in it), so it isn't offered once the other side is gone
        bool bothSides = false;
        {
            bool ours = false, theirs = false;
            for (const Unit& u : units) (u.players ? ours : theirs) = true;
            bothSides = ours && theirs;
        }
        if (!still && battleOn && bothSides && !rpoints.empty()) add(0x80CE, 0x80B7, 0x2D, 0x479);
        add(0x80CE, 0x8067, 0x34B, 0x46F);
        if (armed) add(0x80F3, 0x80ED, 0x1E, 0x48A);
        struct Special { int command, icon, text; };
        static constexpr Special specials[] = {
            { 0x80EF, 0x349, 0x48C }, { 0x80EE, 0x34A, 0x48B },
            { 0x80D5, 0x25, 0x482 }, { 0x80D6, 0x25, 0x482 }, { 0x80D7, 0x25, 0x482 },
            { 0x80D8, 0x26, 0x483 }, { 0x80D9, 0x26, 0x483 }, { 0x80DA, 0x26, 0x483 },
            { 0x80DB, 0x351, 0x484 }, { 0x80DC, 0x351, 0x484 }, { 0x80DD, 0x351, 0x484 },
            { 0x80DE, 0x352, 0x485 }, { 0x80DF, 0x352, 0x485 }, { 0x80E0, 0x352, 0x485 },
            { 0x80E1, 0x353, 0x486 }, { 0x80E2, 0x353, 0x486 }, { 0x80E3, 0x353, 0x486 },
            { 0x80E4, 0x354, 0x487 }, { 0x80E5, 0x354, 0x487 }, { 0x80E6, 0x354, 0x487 },
            { 0x80E7, 0x355, 0x488 }, { 0x80E8, 0x355, 0x488 }, { 0x80E9, 0x355, 0x488 },
            { 0x80EA, 0x356, 0x489 }, { 0x80EB, 0x356, 0x489 }, { 0x80EC, 0x356, 0x489 },
            { 0x80F0, 0x358, 0x48D } };
        for (const Special& sp : specials)
            if (CanDo(first.type, sp.command, first.players)) add(0x80F3, sp.command, sp.icon, sp.text);
    }

    void BattleMap::ClosePopup(bool escape)
    {
        popup.clear();
        popupHover = -1;
        popupOpenRow = -1;
        if (escape) sounds.push_back(0x196);
    }

    std::optional<Command> BattleMap::OnMouseButton(int px, int py, bool down)
    {
        // (round 548, V034-PLAN.md 4.3) the battle running in the 3D view: a click selects and orders as in the
        // battle's own view, at the ground (or the unit) under the mouse; paused, the 3D view takes no clicks
        // (round 551) a replay's clock: its slider, or any other press back to the battle's own speed
        if (down && ReplayClockClick(HudX(px), HudY(py))) return std::nullopt;
        if (walk.on && (!walk.running || walk.leaving)) return std::nullopt;
        if (walk.on) { walk.rawHx = HudX(px); walk.rawHy = HudY(py); }
        if (walk.on && WalkRawMouse(px, py)) {}     // (round 550) the popup, the Build List: hit as they are
        else if (walk.on && walk.ride >= 0)
        {
            // (round 550) riding: only the placement tool takes a click, put at the sight
            if (!tool) return std::nullopt;
            px = walk.lastW / 2; py = walk.lastH / 2;
            if (!WalkMouse(px, py, down, true)) return std::nullopt;
        }
        else if (walk.on && WalkOnPanels(px, py))
        {
            // (round 549) the minimap moves the 3D view's camera there; the group icons work as in the battle
            if (InMinimap(HudX(px), HudY(py)))
            {
                if (down) WalkToMinimap(HudX(px), HudY(py));
                return std::nullopt;
            }
        }
        else if (walk.on && !WalkMouse(px, py, down)) return std::nullopt;
        const int x = ViewX(px), y = ViewY(py);       // the land's view
        const int hx = HudX(px), hy = HudY(py);       // the panels' space
        if (infoPage) { if (!down) CloseInfoPage(); return std::nullopt; }   // (0x202 closes the page, 0x4A41EF)
        if (endBox)
        {
            if (!down && EndBoxButtonRect().Contains(hx, hy)) return EndBoxCommand();
            return std::nullopt;
        }
        if (swallowLeftUp && !down) { swallowLeftUp = false; return std::nullopt; }   // (round 463: after a cancel)
        // (round 460) the editor's drag: Ctrl + the left button on a vehicle picks it up, letting go sets it down
        if (Dragging())
        {
            if (!down) EditorDragDrop();
            return std::nullopt;
        }
        if (setup.editor && !setup.network && down && !holo && popup.empty() && !walk.on && (SDL_GetModState() & SDL_KMOD_CTRL)
            && EditorDragStart(x, y, (SDL_GetModState() & SDL_KMOD_SHIFT) != 0))
            return std::nullopt;
        // (round 458) the hologram set down where the left button is pressed; the right button too (as Escape)
        if (holo && popup.empty())
        {
            if (!down) return std::nullopt;
            int wx = placeX, wy = placeY;
            if (mouseX >= 0) HoloPoint(wx, wy);
            if (!HoloOk(wx, wy)) SDL_Log("Editor: set down where play wouldn't take it");
            placeX = wx; placeY = wy;
            BattleGroup g = std::move(*holo);
            holo.reset();
            holoPic.clear();
            EditorPlace(std::move(g));
            return std::nullopt;
        }
        // the popup has the mouse (0x42E9B0). The game's (WPopupMenu 0x4330B0): a press or a release of either button
        // off its items closes it (0x42F2A0); an item acts as a button is let go on it (0x202 / 0x205). With
        // [Modern] "Sticky popup menus" an item acts as it's pressed and a press elsewhere closes the popup.
        if (!popup.empty())
        {
            const int item = PopupItemAt(hx, hy);
            if (setup.stickyPopup)
            {
                if (!down) return std::nullopt;
                if (item >= 0) return ActivatePopupItem(size_t(item));
                ClosePopup(false);
                return std::nullopt;
            }
            if (item < 0) { ClosePopup(false); return std::nullopt; }
            if (!down) return ActivatePopupItem(size_t(item));
            return std::nullopt;
        }
        // the Build List (a child window, so it has the mouse before the view): a construction's item starts the
        // placement, a cancelled construction dies
        if (setup.build && setup.build->WindowOpen() && iconDown < 0 && !miniDrag && !dragging)
        {
            const BuildHost::Click c = setup.build->WindowClick(hx, hy, down);
            if (c.taken)
            {
                if (c.placeType) StartPlacing(c.placeType);
                if (c.pod && setup.editor) EditorLandPodBy(setup.build->WindowRef());     // (round 473)
                if (c.sceneryType && (setup.editor || !setup.network)) StartPlacing(c.sceneryType, true);       // (round 514; 583 in play)
                if (c.action) Issue({ game::BattleBuild, 0, {}, { c.action, c.actionRef, c.actionValue } });
                return std::nullopt;
            }
        }
        // the placement tool (the view's +0x88) takes the land's clicks while it's there (0x485930): a building on
        // the button's release where it can go (0x4A1460); a fence's anchor on the first press and the order on the
        // second (0x4A0490, the release taken); the bridge's anchor on the press and the order on the release
        if (tool && GroupIconAt(hx, hy) < 0 && !InMinimap(hx, hy))
        {
            PlaceTool& t = *tool;
            if (t.mode == 4)
            {
                // (round 514, V034-PLAN.md 2.21) the editor's scenery: set down there, the tool kept for the next
                if (t.scenery)
                {
                    if (!down && t.ok && !t.fresh)
                    {
                        if (setup.editor) { placeX = t.cx; placeY = t.cy; EditorPlaceScenery(t.type); }
                        // (round 583) in play an order, as a building's, and the tool put away
                        else if (setup.build)
                        {
                            const int ref = setup.build->WindowRef(), type = t.type, x = t.cx, y = t.cy;
                            tool.reset();
                            Issue({ game::BattlePlaceScenery, 0, {}, { ref, type, x, y } });
                        }
                    }
                    return std::nullopt;
                }
                if (!down && t.ok && !t.fresh) PlaceNow(t.cx, t.cy, 0, 0);
                return std::nullopt;
            }
            if (down)
            {
                if (t.presses % 2 == 0 && !t.ok) return std::nullopt;
                t.presses++;
                if (t.presses % 2 == 1) { t.ax = t.cx; t.ay = t.cy; t.anchorOk = t.endOk; t.lineOk = false; t.ok = false; }
                else if (t.ok) PlaceNow(t.ax, t.ay, t.cx, t.cy);
                return std::nullopt;
            }
            if (t.mode == 5 && t.presses % 2 == 1 && t.ok) PlaceNow(t.ax, t.ay, t.cx, t.cy);
            return std::nullopt;
        }
        if (!down)
        {
            const bool wasMini = miniDrag;
            miniDrag = false;
            // a group icon takes the mouse as it's pressed (0x42E9B0) and acts as it's let go (0x202, 0x484920)
            if (iconDown >= 0)
            {
                const int at = GroupIconAt(hx, hy);
                if (at == iconDown && size_t(at) < groupIcons.size()) ClickGroupIcon(size_t(at));
                iconDown = -1;
                dragging = false;
                return std::nullopt;
            }
            if (dragging && !wasMini) ReleaseLeft(x, y);
            dragging = false;
            return std::nullopt;
        }
        if (const int at = GroupIconAt(hx, hy); at >= 0)
        {
            iconDown = at;
            return std::nullopt;
        }
        if (popup.empty() && down && InMinimap(hx, hy))
        {
            miniDrag = true;   // the minimap takes the mouse (0x42E9B0) until the button's let go
            MinimapScroll(hx, hy);
            return std::nullopt;
        }
        // 0x201 (cursor modes 0 and 1): a drag rectangle starts here (0x49C230) and the view keeps the mouse
        dragging = true;
        boxActive = false;
        dragX0 = dragX1 = x;
        dragY0 = dragY1 = y;
        return std::nullopt;
    }

    // A popup item clicked (WHotButton 0x434390 on 0x202 / 0x205): its click sound, the popup closed, its command
    std::optional<Command> BattleMap::ActivatePopupItem(size_t index)
    {
        const PopupItem& item = popup[index];
        int command = item.command;
        const int param = item.param;
        sounds.push_back(0x195);    // the item's click (0x434390 on 0x202 / 0x205)
        ClosePopup(false);
        if (command == ReturnCommand) return Command{ ReturnCommand, setup.sector };
        // 0x47DF20's 0x111 with 0x813E: Build opens the Build List in battle mode (0x47DF9D), 0x813F suspends or
        // resumes (0x47DF74)
        if (command == 0x813E && setup.build && popupBuildRef >= 0)
        {
            if (param == 0x8065) setup.build->OpenBattleWindow(popupBuildRef, hudH);
            else if (param == 0x813F) Issue({ game::BattleSuspend, 0, {}, { popupBuildRef } });     // (update 283: a command)
            return std::nullopt;
        }
        if (command == 0x808C)
        {
            // 0x4403A0: the page opened at the object (InfoPage)
            if (popupInfoText) infoPage = InfoPage{ res.String(popupInfoText), ViewToHudX(popupInfoX) + 0x20, ViewToHudY(popupInfoY) + 0x20, popupInfoText };
            return std::nullopt;
        }
        if (command == 0x80CE && param >= 0 && param <= 3)
        {
            // packet 0x15 -> 0x4817C0: the stance (0x80B2) to the group and each member (+0xD8); the group
            // keeps it at +0x54 and, for Roam and Attack, its centre as home (0x483AE0)
            Issue({ game::BattleStance, 0, SelectedGroups(), { param } });
            return std::nullopt;
        }
        if (command == 0x80CE && param == UnloadParam)
        {
            Issue({ game::BattleUnload, 0, SelectedGroups(), {} });     // (round 573)
            return std::nullopt;
        }
        if (command == 0x80CE && param == 0x80B7)
        {
            // Retreat (0x4817C0 -> 0x480EF0) for each selected group of the player's
            Issue({ game::BattleRetreat, 0, SelectedGroups(), {} });
            return std::nullopt;
        }
        if (command == 0x80CE && param == 0x8067)
        {
            // Abandon (0x4817C0): each member gets 0x8067, which sends itself 0x80A0 at once (0x489FA0)
            Issue({ game::BattleAbandon, 0, SelectedGroups(), {} });
            return std::nullopt;
        }
        if (command == 0x80F3)
        {
            // Force Fire and the specials (0x4817C0): each selected group's mode (+0x1DC) for the next click
            Issue({ game::BattleGroupMode, 0, SelectedGroups(), { param } });
            return std::nullopt;
        }
        if (command == 0x80CE)
        {
            SDL_Log("order 0x%X 0x%X: not in yet", command, param);
            return std::nullopt;
        }
        ClearSelection(); // 0x73, Cancel
        return std::nullopt;
    }

    int BattleMap::PopupItemAt(int x, int y) const
    {
        for (size_t i = 0; i < popup.size(); i++) if (PopupShown(i) && popup[i].rect.Contains(x, y)) return int(i);
        return -1;
    }

    // 0x204 / 0x205: held, the popup (above); let go quickly, 0x73 (Cancel) to the selection
    std::optional<Command> BattleMap::OnRightButton(int px, int py, bool down)
    {
        // (round 550, V034-PLAN.md 4.3) the battle running in the 3D view: the right button's menu as in the battle,
        // opened where the mouse is, about the unit (or ground) under it; riding, about the unit ridden
        if (down && ReplayClockClick(HudX(px), HudY(py))) return std::nullopt;     // (round 551)
        if (walk.on)
        {
            if (!walk.running || walk.leaving || walk.glideLeft > 0) return std::nullopt;
            walk.rawHx = HudX(px); walk.rawHy = HudY(py);
            if (walk.ride >= 0 && down && popup.empty() && size_t(walk.ride) < units.size())
            {
                const Unit& me = units[size_t(walk.ride)];
                ClearSelection();
                if (me.group >= 0 && size_t(me.group) < selected.size()) selected[size_t(me.group)] = true;
            }
            if (popup.empty() && !tool)
            {
                int gx = walk.ride >= 0 ? walk.lastW / 2 : px, gy = walk.ride >= 0 ? walk.lastH / 2 : py;
                if (WalkMouse(gx, gy, true)) { mouseX = ViewX(gx); mouseY = ViewY(gy); }
            }
        }
        const int x = walk.on ? walk.rawHx : HudX(px), y = walk.on ? walk.rawHy : HudY(py);     // (only the popup, a panel, is hit here)
        if (infoPage) { if (!down) CloseInfoPage(); return std::nullopt; }   // (0x205 closes the page)
        // (round 463, the owner: "drag release has a right click potential to cancel unit placement rather than drop
        // the unit or building") the right button while dragging puts everything back where it was; on the U
        // hologram it's taken away, its war map object with it
        if (Dragging())
        {
            if (down) { EditorDragDrop(true); swallowLeftUp = true; SDL_Log("Editor: the drag cancelled"); }
            return std::nullopt;
        }
        if (holo && popup.empty())
        {
            if (down)
            {
                if (setup.build) setup.build->EditorUnmake(holo->ref);
                holo.reset();
                holoPic.clear();
                holoOffsets.clear();
                SDL_Log("Editor: the placing cancelled");
            }
            return std::nullopt;
        }
        if (!popup.empty())
        {
            // held open: let go on an item it acts, anywhere else (or pressed off the items) the popup closes
            rightDownAt = -1;
            if (setup.stickyPopup) return std::nullopt;
            const int item = PopupItemAt(x, y);
            if (item < 0) { ClosePopup(false); return std::nullopt; }
            if (!down) return ActivatePopupItem(size_t(item));
            return std::nullopt;
        }
        if (down) rightDownAt = viewTicks;     // (update 283: the view's updates, which go on through a paused match)
        else
        {
            // 0x205 let go before the popup came: the drag rectangle goes and 0x73 (Cancel) clears the selection
            if (rightDownAt >= 0)
            {
                dragging = boxActive = false;
                tool.reset();      // (0x42C6A0: the placement tool released first)
                ClearSelection();
            }
            rightDownAt = -1;
        }
        return std::nullopt;
    }

    int BattleMap::TipOwner(int x, int y) const
    {
        if (const int i = PopupItemAt(HudX(x), HudY(y)); i >= 0) return 100 + i;
        if (setup.build && setup.build->WindowOpen())
            if (const int hit = setup.build->WindowHit(HudX(x), HudY(y)); hit >= 200 && hit < 400) return 10000 + hit;
        // (round 628) a retreat arrow's tooltip (0x487580): sprintf("%s %s") of text 0x518 and the name of the
        // sector it leads to (text sector+2), so the arrows can be told for what they are
        if (popup.empty() && !InMinimap(HudX(x), HudY(y)) && GroupIconAt(HudX(x), HudY(y)) < 0)
            if (const int k = MarkerAt(ViewX(x), ViewY(y)); k >= 0) return 20000 + k;
        return -1;
    }

    std::optional<std::pair<int, int>> BattleMap::TipAnchor(int owner) const
    {
        if (owner < 100 || size_t(owner - 100) >= popup.size()) return std::nullopt;
        const Rect& r = popup[size_t(owner - 100)].rect;      // in the panels' space
        return std::make_pair(int(int64_t(r.x + r.w - 4) * picW / hudW), int(int64_t(r.y) * picH / hudH));
    }

    std::string BattleMap::TipText(int owner, int) const
    {
        if (owner >= 100 && size_t(owner - 100) < popup.size()) return res.String(popup[size_t(owner - 100)].text);
        if (owner >= 20000)
        {
            const size_t k = size_t(owner - 20000);
            if (k >= rpoints.size()) return {};
            return res.String(0x518) + " " + res.String(warmap::NameText(rpoints[k].sector));
        }
        if (owner >= 10000 && setup.build && setup.build->WindowOpen()) return setup.build->WindowTip(owner - 10000);
        return {};
    }

    // The land and what stands on it, then the panels over it. MODERN: with a zoom the land is drawn at its view's
    // size and scaled to the picture; with a HUD scale the panels are drawn in their space and laid on the picture
    // (frontend/PanelLayer.h); with neither it is the game's one pass, straight onto the picture.
    void BattleMap::Draw(Canvas& canvas) const
    {
        Crumb("battle map: drawing");
        const int cw = canvas.Width(), ch = canvas.Height();
        if (walk.on)
        {
            DrawWalk(canvas);
            // (round 549, 4.3) the battle running in the 3D view: its panels (the group icons, the minimap) over it
            if (walk.running && walk.glideLeft == 0 && setup.walkDrawing >= 1 &&
                (walk.ride < 0 || !popup.empty() || (setup.build && setup.build->WindowOpen())))
                LayPanels(canvas.Pixels(), cw, ch, hudW, hudH, panelUnder, panelPixels, [&](uint32_t* pixels, int w, int h) {
                    Canvas panels(pixels, w, h, res);
                    DrawPanels(panels);
                });
            return;
        }
        if (viewW == cw && viewH == ch) DrawLand(canvas);
        else
        {
            landPixels.resize(size_t(viewW) * size_t(viewH));
            Canvas landCanvas(landPixels.data(), viewW, viewH, res);
            DrawLand(landCanvas);
            ScaleInto(landPixels.data(), viewW, viewH, canvas.Pixels(), cw, ch);
        }
        LayPanels(canvas.Pixels(), cw, ch, hudW, hudH, panelUnder, panelPixels, [&](uint32_t* pixels, int w, int h) {
            Canvas panels(pixels, w, h, res);
            DrawPanels(panels);
        });
    }

    // the table an object is drawn through: its slot's (the battle's own or the resources'), turned to its side's hue
    // (DrawLand; round 546 the 3D walk's models too)
    const ShadeTable* BattleMap::ShadeFor(const ViewObject& o) const
    {
        const int slot = o.model ? o.model->slot : o.slot;
        auto st = slotTables.find(slot);
        const ShadeTable* shade = st != slotTables.end() ? &st->second : res.GetShade(slot);
        if (!shade) return nullptr;
        // MODERN (the civil wars): the other side's units in their faction's colours turned, so the two sides
        // can be told apart (a copy of each slot's table, made once)
        // (update 331: each side's turn a setting, [Colours] "Hue ..."; by default the civil war's other side
        // alone, 150 degrees, as before)
        if (!o.ownLook && o.unit >= 0 && size_t(o.unit) < units.size())
        {
            const Unit& un = units[size_t(o.unit)];
            int hue = 0;
            if (setup.civilWar && !Mine(un)) hue = setup.hueCivilOther;
            else
            {
                const bool unitHuman = un.players ? setup.human : !setup.human;
                hue = unitHuman ? setup.hueHumans : setup.hueMartians;
            }
            // (round 552, 5.1) a third or fourth side turned again, its own colour ([Colours] "Hue third side" /
            // "Hue fourth side")
            if (un.side >= 2 && un.side <= 3) hue += setup.hueSides[un.side - 2];
            hue = ShadeTable::NormalDegrees(hue);
            if (hue != 0)
            {
                auto ot = otherSideTables.find({ slot, hue });
                if (ot == otherSideTables.end()) ot = otherSideTables.emplace(std::make_pair(slot, hue), shade->HueRotated(float(hue))).first;
                shade = &ot->second;
            }
        }
        return shade;
    }

    void BattleMap::DrawLand(Canvas& canvas) const
    {
        canvas.Clear(0);
        TerrainView::Target t{ canvas.Pixels(), canvas.Width(), 0, 0, canvas.Width(), canvas.Height() };
        // the ground row by row, each object drawn once the rows reach its depth (0x49F610)
        size_t next = 0;
        TerrainView::Window window;
        // the lights as the models' faces see them (0x49ED90): their level the landscape's .INT table at the
        // intensity they have now x 256 (+0x48, 0x40CB10)
        std::vector<WofInstance::PointSource> faceLights;
        for (const Light& l : lights)
        {
            if (!l.alive) continue;
            const float now = l.fading ? l.current : l.intensity;
            int at = int(std::clamp(double(now) * 256.0, 0.0, 255.0));
            const float level = levels.size() >= 256 ? float(levels[size_t(at)]) : float(at);
            faceLights.push_back({ l.x, l.y, l.z, l.range, level });
        }
        std::vector<BeamItem> beams;
        BuildBeams(beams);
        size_t nextBeam = 0;
        auto beamsTo = [&](int key) {
            for (; nextBeam < beams.size() && beams[nextBeam].key < key; nextBeam++) DrawBeam(beams[nextBeam], canvas, t);
        };
        // (round 424) the margin round the window an object is still drawn within: the largest model's reach from its
        // point (the tallest buildings and the walkers' legs) is well inside it
        constexpr int CullMargin = 640;
        const bool cull = !capturing && captureUnit < 0 && captureProps < 0 && captureOneProp < 0 && !captureGroundOnly;
        const int viewW = canvas.Width(), viewH = canvas.Height();
        auto between = [&](int limit) {
            for (; next < objects.size() && objects[next].key < limit; next++)
            {
                const ViewObject& o = objects[next];
                if (captureGroundOnly) continue;                   // (update 326: the walk's ground picture)
                if (captureUnit >= 0 && o.unit != captureUnit) continue;   // (round 364: CutOut's one unit)
                if (captureProps >= 0 && o.prop < captureProps) continue;  // (round 512: CutOutScenery's props)
                if (captureOneProp >= 0 && o.prop != captureOneProp) continue;   // (round 545: one prop alone)
                beamsTo(o.key);
                if (o.unit >= 0 && size_t(o.unit) < units.size() && units[size_t(o.unit)].fogged) continue;   // 0x48B2D0
                if (capturing && o.light >= 0) continue;           // (the walk's pictures: lights left out of both)
                if (o.light >= 0)
                {
                    const Light& l = lights[size_t(o.light)];
                    if (!l.alive) continue;
                    TerrainView::AddLight(land, window, l.x, l.y, l.z, l.range, l.intensity);
                    continue;
                }
                // (round 424, the performance review) an object well off the window isn't shaded, lit or drawn: the
                // whole map's props and units went through all of it every frame. Only the drawing is skipped (what's
                // drawn decides nothing in the game); the pictures made of the whole map (the walk's, CutOut) keep all
                if (cull)
                {
                    int sx = o.x, sy = o.y;
                    if (o.wof)
                    {
                        if (o.unit < 0 || size_t(o.unit) >= units.size()) sx = sy = INT32_MIN;
                        else
                        {
                            const Unit& un = units[size_t(o.unit)];
                            sx = int(un.x);
                            sy = land.ProjectY(int(un.y), land.HeightAt(int(un.x), int(un.y)));
                        }
                    }
                    if (sx != INT32_MIN && (sx < scrollX - CullMargin || sx > scrollX + viewW + CullMargin ||
                                            sy < scrollY - CullMargin || sy > scrollY + viewH + CullMargin)) continue;
                }
                const ShadeTable* shade = ShadeFor(o);
                if (!shade) continue;
                if (o.wof)
                {
                    o.wof->Draw(sun, *shade, t, -scrollX, -scrollY, faceLights, setup.wofBrightness, float(o.bright) * (1.0f / 255.0f));
                    continue;
                }
                if (o.sprite)
                {
                    // 0x40EE10: the frame at the point less the hot spot, through the slot's table at level 0
                    const int frame = o.effect >= 0 ? effects[size_t(o.effect)].counter >> 8 : o.frame;
                    const IndexedImage* image = res.GetFrame(o.sprite, frame);
                    const GType* g = res.FindGType(o.sprite);
                    // a flying object's sprite is at its type's +0xA1 / 4 (0x487846: its renderer's vt+0x18, the
                    // sprite's 0x40F040, sets +0x34, the table's level); the others at 0
                    int level = o.level >= 0 ? o.level : 0;
                    if (o.level < 0 && o.effect >= 0 && size_t(o.effect) < effects.size())
                        if (auto et = setup.units->find(effects[size_t(o.effect)].type); et != setup.units->end()) level = (et->second.fieldA1 & 0xFFFF) >> 2;
                    // an animated effect's sprite has +0x14 bit 0 (WAnimEffect's view, 0x489000 at 0x48902E; the
                    // explosions' 0x488350 and the smoke's 0x48DD00 go through it): the blitter's 50% blend, each
                    // channel halved and added on a 16-bit screen. The shells and the plain object (0x488EF0,
                    // 0x488D10, 0x487800) are drawn solid. (The owner's frame of the original: a burst and its
                    // smoke seen through.)
                    Canvas::Blend blend = Canvas::Blend::Opaque;
                    if (o.effect >= 0 && size_t(o.effect) < effects.size())
                    {
                        const EffectKind kind = effects[size_t(o.effect)].kind;
                        if (kind == EffectKind::Animated || kind == EffectKind::Smoke) blend = Canvas::Blend::Translucent;
                    }
                    if (image && g) canvas.DrawImage(*image, shade->Level(level), o.x - g->hotX - scrollX, o.y - g->hotY - scrollY, blend);
                    continue;
                }
                const IobModel& m = o.model->model;
                // 0x4113F0: the two nearest lights (dword_4B8E28) whose ranges reach the object (its point, +0x38..+0x3C,
                // within the range + its radius +0x3E, the octagonal distance, each further than the last) add to a
                // copy of its levels at their level x [Game] "ISO Brightness" (0.5), at most 63 x its level / 255
                // (255 here: cap 63)
                // its base lights at the renderer's level (0x49E2C0 -> 0x49DF40 when the fog changes it): made once
                // for each model and level
                const std::vector<uint8_t>* base = &o.model->lights;
                if (o.bright != 255)
                {
                    auto& cached = isoLights[{ o.model, o.bright }];
                    if (cached.empty()) cached = IsoObject::BaseLights(m, sun, levels, o.bright);
                    base = &cached;
                }
                const std::vector<uint8_t>* use = base;
                std::vector<uint8_t> lit;
                if (!faceLights.empty())
                {
                    int ox = 0, oy = 0, oz = 0, radius = 0, type = -1;
                    if (o.prop >= 0 && size_t(o.prop) < props.size())
                    {
                        const Prop& pr = props[size_t(o.prop)];
                        ox = int(pr.x); oy = int(pr.y); oz = land.HeightAt(ox, oy) + int(pr.z); type = pr.type;
                    }
                    else if (o.unit >= 0 && size_t(o.unit) < units.size())
                    {
                        const Unit& un = units[size_t(o.unit)];
                        ox = int(un.x); oy = int(un.y); oz = land.HeightAt(ox, oy) + int(un.drive.lift); type = un.type;
                        // a part is an object of its own (0x47EE10): it is lit from its own point (the unit's plus
                        // its offset, on the unit's ground) with its own type's radius, not the unit's (past the
                        // type's parts: AddCorners' markers, type 0x17B)
                        if (o.part >= 0)
                        {
                            auto ut = setup.units->find(un.type);
                            const int count = ut == setup.units->end() ? 0 : int(ut->second.parts.size());
                            type = o.part < count ? ut->second.parts[size_t(o.part)].a : 0x17B;
                            for (const Attached& at : un.attached)
                                if (at.part == o.part) { ox += at.ox; oy += at.oy; oz += at.oz; break; }
                        }
                    }
                    if (type >= 0)
                    {
                        radius = Radius44(type);
                        int last = -1;
                        for (int n = 0; n < 2; n++)
                        {
                            int best = 1000000;
                            const WofInstance::PointSource* pick = nullptr;
                            for (const WofInstance::PointSource& l : faceLights)
                            {
                                const int d = Octagonal(ox, oy, l.x & 0xFFFF, l.y & 0xFFFF);
                                if (d < (l.range & 0xFFFF) + radius && d < best && d > last) { best = d; pick = &l; }
                            }
                            last = best;
                            if (!pick) break;
                            if (lit.empty()) lit = *base;
                            // at most max(8, ftol(the level / 255 x 63)) (0x4111B0)
                            // the object's height is taken a quarter of the model's (header 0x12) up (0x41141C:
                            // sar 2, added before the lights are picked), so a lamp at the foot of a tall
                            // model is under the point it's lit from and its top stays dark
                            IsoObject::AddPointLight(m, lit, ox - (pick->x & 0xFFFF), oy - (pick->y & 0xFFFF), oz + (m.field12 >> 2) - (pick->z & 0xFFFF),
                                                     int(pick->level * setup.isoBrightness), pick->range & 0xFFFF, radius,
                                                     int(float(o.bright) * (1.0f / 255.0f) * 63.0f));
                        }
                        if (!lit.empty()) use = &lit;
                    }
                }
                IsoObject::Draw(m, *use, o.x - IsoObject::HalfWidth(m) - scrollX, o.y + IsoObject::OffsetY(m) - scrollY,
                                *shade, dither, t);
            }
        };
        // the fog the ground darkens by (0x4A0045: FogMap +0x18, the width +0x84, the smooth index +0x9C, the
        // darkness +0x90)
        TerrainView::Fog fogView{ fog.map.empty() ? nullptr : fog.map.data(), land.Width(), fog.smooth, fog.darkness };
        TerrainView::Render(land, tiles, table, levels, dither, t, -scrollX, -scrollY, fog.enabled ? &fogView : nullptr, between, &window);
        // (round 545: a thing drawn alone for the 3D walk has no wires over it)
        if (capturing) { if (!captureGroundOnly) { beamsTo(0x7FFFFFFF); if (captureUnit < 0 && captureOneProp < 0) DrawWires(canvas); } return; }
        beamsTo(0x7FFFFFFF);
        DrawWires(canvas);
        DrawSelection(canvas);
        DrawPlacing(canvas);
        DrawHolo(canvas);
        DrawLabels(canvas);
        DrawRiders(canvas);     // (round 573)
        DrawNodes(canvas);
        DrawSites(canvas);
    }

    // (the game draws the group icons before the sunken units' labels; the labels are on the land, so with a zoom
    // they go with it, and the icons with the panels)
    void BattleMap::DrawPanels(Canvas& canvas) const
    {
        // (round 551, the owner: "the ability to turn off HUDs during playbacks and or in general") F9 or [Modern]
        // "Hide the HUD": no group icons, minimap or replay clock (the popup, the pages and the end box still come up)
        if (!hudHidden) DrawGroupIcons(canvas);
        // (round 551) the replay's clock: the war map's calendar, its speed slider (GType 0x97) the speed
        if (!hudHidden && ReplayClockOn()) DrawReplayClock(canvas);
        // the minimap (0x486CB0): the picture, the dots (2 x 2 each, 0x4A1DD0), the view's rectangle (0x49C7C0)
        if (miniShown && miniPicture && !hudHidden)
            if (const ShadeTable* shade = res.GetShade(21))
            {
                uint32_t* px = canvas.Pixels();
                const int cw = canvas.Width(), ch = canvas.Height();
                auto plot = [&](int x, int y, uint32_t c) { if (x >= 0 && y >= 0 && x < cw && y < ch) px[size_t(y) * size_t(cw) + size_t(x)] = c; };
                if (miniW == miniPicture->width && miniH == miniPicture->height)
                    canvas.DrawImage(*miniPicture, shade->Level(0), miniX, miniY);
                else
                {
                    // (round 463, M) the picture drawn larger, each of its pixels a block (nearest)
                    const uint32_t* colours = shade->Level(0);
                    for (int y = 0; y < miniH; y++)
                    {
                        const int sy = y * miniPicture->height / miniH;
                        for (int x = 0; x < miniW; x++)
                        {
                            const uint8_t c = miniPicture->pixels[size_t(sy) * size_t(miniPicture->width) + size_t(x * miniPicture->width / miniW)];
                            if (c) plot(miniX + x, miniY + y, colours[c]);
                        }
                    }
                }
                const int pw = std::max(1, miniPicture->width), ph = std::max(1, miniPicture->height);
                const int dotSize = bigMap ? std::max(2, 2 * miniW / pw) : 2;
                for (const Dot& d : dots)       // (round 634: the picture's pixels to the drawn size's)
                {
                    const int dx = miniX + d.x * miniW / pw, dy = miniY + d.y * miniH / ph;
                    for (int j = 0; j < dotSize; j++)
                        for (int i = 0; i < dotSize; i++) plot(dx + i, dy + j, d.colour);
                }
                const int x0 = miniX + rectX, y0 = miniY + rectY, x1 = x0 + rectW - 1, y1 = y0 + rectH - 1;
                for (int x = x0; x <= x1; x++) { plot(x, y0, rectColour); plot(x, y1, rectColour); }
                for (int y = y0; y <= y1; y++) { plot(x0, y, rectColour); plot(x1, y, rectColour); }
            }
        // (round 480) the editor's pause, said at the top with the orders waiting for it
        if (editorPaused && setup.editor)
        {
            std::string note = res.String(enginetext::BeEdPaused);
            if (!issued.empty()) note += " " + enginetext::FillText(res.String(enginetext::BeEdWaiting), std::to_string(issued.size()));
            canvas.DrawString(0x72, note, { 8, 4, canvas.Width() - 16, 14 }, TextCentreX);
        }
        // (round 572) a battle held by the Pause key (or a demo's Space): said at the foot
        if (watchPaused)
            canvas.DrawString(0x72, res.String(enginetext::BtPaused), { 8, canvas.Height() - 20, canvas.Width() - 16, 14 }, TextCentreX);
        // the Build List (a child of the view, 0x460B00)
        if (setup.build && setup.build->WindowOpen()) setup.build->DrawWindow(canvas);
        // the popup over everything, each item's next frame under the mouse
        for (size_t i = 0; i < popup.size(); i++)
        {
            if (!PopupShown(i)) continue;
            const PopupItem& item = popup[i];
            bool lit = int(i) == popupHover && res.GetFrame(item.icon, 1);
            canvas.DrawSprite(item.icon, lit ? 1 : 0, item.rect.x, item.rect.y);
        }
        DrawInfoPage(canvas);
        // the battle's end box (0x432520's layout, as the war map draws it): the backdrop (GType 0x68) centred 4 above
        // the bottom, in Martian games ma_scrn (0x69) over it at 50%; the text (font 0x73, level 21) wrapped at 320
        // pixels and centred, 0x2B below the top (0x17 below ma_scrn's in Martian games); the button (0x6A)
        if (endBox)
        {
            const bool human = res.Human();
            const Rect b = EndBoxRect();
            canvas.DrawSprite(0x68, 0, b.x, b.y);
            if (!human) canvas.DrawSprite(0x69, 0, b.x + 0x0B, b.y - 0x5E, 0, Canvas::Blend::Translucent);
            const Font* font = res.GetFont(0x73);
            const int lineH = font ? font->Height() : 12;
            std::vector<std::string> lines;
            std::string line, word;
            auto width = [&](const std::string& t) { return font ? font->Measure(t) : int(t.size()) * 8; };
            auto flush = [&]() {
                if (word.empty()) return;
                std::string t = line.empty() ? word : line + " " + word;
                if (!line.empty() && width(t) > 320) { lines.push_back(line); line = word; }
                else line = t;
                word.clear();
            };
            for (char c : endBox->text)
                if (c == ' ') flush();
                else if (c == '\n') { flush(); lines.push_back(line); line.clear(); }
                else word += c;
            flush();
            if (!line.empty()) lines.push_back(line);
            const int ox = human ? b.x : b.x + 0x0B;
            int y = (human ? b.y : b.y - 0x5E) + (human ? 0x2B : 0x17);
            for (const std::string& l : lines)
            {
                canvas.DrawString(0x73, l, { ox, y, b.w, lineH }, TextCentreX, setup.boxDetailLevel);
                y += lineH;
            }
            const Rect bt = EndBoxButtonRect();
            const bool over = bt.Contains(hudMouseX, hudMouseY);
            canvas.DrawSprite(0x6A, over && res.GetFrame(0x6A, 1) ? 1 : 0, bt.x, bt.y);
        }
    }

    // (round 551, the owner: "it needs the full clock and or earth display to look correct") the replay's clock: the
    // war map's whole calendar (GType 0x93 and what's drawn on it), top right of the panels' space as the war map's
    // (WarMap::CalendarRect: 4 in from the right and the top)
    Rect BattleMap::ReplayCalendarRect() const
    {
        const IndexedImage* f = res.GetFrame(0x93, 0);
        const int w = f ? f->width : 0, h = f ? f->height : 0;
        return { hudW - w - 4, 4, w, h };
    }

    // its speed slider where the war map has it (WarMap::SpeedRect): 0, 0x1F in the Human calendar, 0x30, 0x16 in the
    // Martian one
    Rect BattleMap::ReplayClockRect() const
    {
        const Rect c = ReplayCalendarRect();
        const IndexedImage* f = res.GetFrame(0x97, 0);
        const bool human = res.Human();
        return { c.x + (human ? 0 : 0x30), c.y + (human ? 0x1F : 0x16), f ? f->width : 0, f ? f->height : 0 };
    }

    // The war map's calendar (WarMap::DrawCalendar) for a replay: its time the battle's (the war map's date and clock
    // as the battle began, on by the battle's own time), its wheels on their places (the war map turns them to their
    // targets; a replay's jumps), the pendulum or the goo going as the clock runs, faster with the speed
    void BattleMap::DrawReplayClock(Canvas& canvas) const
    {
        const Rect c = ReplayCalendarRect();
        canvas.DrawSprite(0x93, 0, c.x, c.y);
        const int s = std::clamp(playSpeed, 0, 10);
        const int minutes = ticks / 1800;       // (30 ticks a second)
        if (res.Human())
        {
            const int dayMinutes = int(setup.date[2]) * 60 + int(setup.date[1]) + minutes;
            const int hour = dayMinutes / 60 % 24;
            const int face = (hour % 12) * 8 + dayMinutes % 60 * 8 / 60;
            static constexpr int FaceStep[11] = { 2, 3, 3, 5, 6, 9, 13, 17, 21, 25, 35 };
            canvas.DrawSprite(0x96, FaceStep[s] >= 21 ? 0x60 + face / 2 : face, c.x + 0x52, c.y + 4);
            canvas.DrawSprite(0x94, (hour / 12 & 1) * 5, c.x + 0x5A, c.y + 0x2B);
            canvas.DrawSprite(0x95, int(setup.date[4] % 12) * 5, c.x + 0x15, c.y + 0xC);
            canvas.DrawSprite(0x9B, 30 + clockCycle % 30 * 11 / 30, c.x + 0x54, c.y + 0x41, 0, Canvas::Blend::Translucent);
            const IndexedImage* twirl = res.GetFrame(0x9A, 0);
            canvas.DrawSprite(0x9A, 0, c.x - (twirl ? twirl->width : 0), c.y + 6);
            const int day = int(setup.date[3]) + 1, year = int(setup.date[5]);
            const int digit[6] = { day / 10 % 10, day % 10, year / 1000 % 10, year / 100 % 10, year / 10 % 10, year % 10 };
            static constexpr int X[6] = { 7, 14, 48, 55, 62, 69 };
            for (int i = 0; i < 6; i++) canvas.DrawSprite(i == 0 ? 0x99 : 0x98, digit[i] * 5, c.x + X[i], c.y + 0xC);
        }
        else
        {
            // the globe the hour of the day, the six digits the days gone by to two places (the war map's)
            const float hours = setup.hours + float(minutes) / 60.0f;
            canvas.DrawSprite(0x96, int(hours) % 24, c.x + 0xB, c.y + 8);
            static constexpr float Powers[6] = { 24000, 2400, 240, 24, 2.4f, 0.24f };
            static constexpr int X[6] = { 32, 41, 50, 59, 74, 83 };
            for (int i = 0; i < 6; i++) canvas.DrawSprite(0x98, (int(hours / Powers[i]) % 10) * 5, c.x + X[i], c.y + 0x35);
            canvas.DrawSprite(0x9B, clockCycle % 100, c.x + 0x31, c.y + 7);
        }
        const Rect r = ReplayClockRect();
        canvas.DrawSprite(0x97, s + (r.Contains(hudMouseX, hudMouseY) ? 11 : 0), r.x, r.y);
    }

    // a press on the replay's clock sets its speed as the war map's slider does (0x431EF0: the margins 18 and 31 on
    // the Human slider, 8 and 11 on the Martian one), any other press of either button back to the battle's own
    // speed (the war map's clicks stop its clock); true if the press was the slider's
    bool BattleMap::ReplayClockClick(int hx, int hy)
    {
        if (!ReplayClockOn()) return false;
        const Rect r = ReplayClockRect();
        if (!hudHidden && r.Contains(hx, hy))
        {
            const int left = res.Human() ? 18 : 8, right = res.Human() ? 31 : 11;
            const int span = std::max(r.w - left - right, 1);
            SetPlaySpeed(std::clamp(11 * (hx - r.x - left) / span, 1, 10));
            return true;
        }
        if (playSpeed != 1) SetPlaySpeed(1);
        // (the rest of the calendar takes the press too, as the war map's does: nothing under it is clicked)
        return !hudHidden && ReplayCalendarRect().Contains(hx, hy);
    }

    void BattleMap::SetPlaySpeed(int speed)
    {
        playSpeed = std::clamp(speed, 1, 10);
        SDL_Log("Replay: %d tick%s an update", playSpeed, playSpeed == 1 ? "" : "s");
    }

    Rect BattleMap::EndBoxRect() const
    {
        const IndexedImage* f = res.GetFrame(0x68, 0);
        const int w = f ? f->width : 0, h = f ? f->height : 0;
        return { (hudW - w) / 2, hudH - h - 4, w, h };
    }

    Rect BattleMap::EndBoxButtonRect() const
    {
        const Rect b = EndBoxRect();
        const IndexedImage* f = res.GetFrame(0x6A, 0);
        const bool human = res.Human();
        return { b.x + (human ? 0x52 : 0x87), b.y + (human ? 0x76 : 0x28), f ? f->width : 0, f ? f->height : 0 };
    }

    // The box's button: 0x76 back to the war map; 0x8024 only closes it, the battle map going on (Return to Warmap
    // is then in the popup, with one side gone)
    std::optional<Command> BattleMap::EndBoxCommand()
    {
        const int command = endBox ? endBox->command : 0;
        if (endBox && endBox->question) { questionAnswer = true; endBox.reset(); return std::nullopt; }
        endBox.reset();
        if (command == ReturnCommand) return Command{ ReturnCommand, setup.sector };
        return std::nullopt;
    }

    // 0x43A980, each update with the battle on (+0x54) and no box up yet (dword_4F7450): each side's objects in the
    // battle (0x47D610 / 0x47D660: those whose side, 0x4406E0, is 0 / 1), the player's taken as its own, plus its
    // construction list's objects in the sector (+0x54 / +0x58, 0x4216D0; a side keeps the sector while its
    // buildings stand). The player's at 0: the report filled (0x43A800)
    // and the box "Sector Lost" (0x49D) when the player held the sector (the report's +0x6C), else "Attack Failed"
    // (0x49B), its button 0x76. The other side's at 0: the report filled, and "Invaders Repelled!" (0x49C) with
    // 0x8024 when the player held it, else "Attack Successful!" (0x49A), with 0x76 if that ends the game (+0x55:
    // after the owner is recomputed, sector 3 the Humans' (dword_4EB05C) or London the Martians' (dword_4EC49C)),
    // else 0x8024.
    // *Provisional*: the units are what's counted (the game counts every object with a side in the battle's list);
    // a construction's war map object is taken as gone with its last battle unit; the report's +0x6C is taken as the side that held
    // the sector as the battle began;.
    void BattleMap::CheckBattleEnd()
    {
        // 0x43AA18, before the battle-on test: with no box up, a forfeit (byte_4E9B94, the key building lost with no
        // battle on) posts 0x76 to the screen 150 updates on (0x111 / 0x76 through 0x4355A0) and marks the box up
        if (forfeit && !battleDecided)
        {
            battleDecided = true;
            forfeitAt = ticks + 150;
            return;
        }
        if (!battleOn || battleDecided) return;
        int ours = 0, theirs = 0;
        // (round 555) a network match with bots: decided the same on both machines, when no more than one team is left
        // (a player whose side is gone waits on, watching, till then); ours the player's team's, theirs the rest
        if (setup.networkBots)
        {
            bool alive[8] = {};
            for (const Unit& u : units) alive[std::clamp(TeamOf(u), 0, 7)] = true;
            for (size_t g = 0; g < setup.groups.size(); g++)
            {
                const BattleGroup& bg = setup.groups[g];
                if ((bg.list == 2 || bg.list == 3) && bg.places.empty()) alive[std::clamp(setup.teams[SideOf(bg.Players(), bg.Side())], 0, 7)] = true;
            }
            int left = 0;
            for (bool a : alive) left += a ? 1 : 0;
            if (left > 1) return;
            ours = alive[std::clamp(MyTeam(), 0, 7)] ? 1 : 0;
            theirs = ours ? 0 : 1;
        }
        // (ours: the screen's side, the joining player's own in a network match; the end box is each player's)
        else for (const Unit& u : units) (Mine(u) || Allied(u) ? ours : theirs)++;      // (round 553: an ally's with ours)
        // plus the sector's construction lists (0x43AA59 / 0x43AAF6: +0x54 the player's, +0x58 the other side's,
        // 0x4216D0): a construction stands while any of its battle units does, and one with no battle places (never
        // on this map) always counts
        for (size_t g = 0; g < setup.groups.size(); g++)
        {
            const BattleGroup& bg = setup.groups[g];
            if (bg.list != 2 && bg.list != 3) continue;
            bool counts = bg.places.empty();
            if (!counts)
                for (const Unit& u : units) if (u.ref == int(g)) { counts = true; break; }
            if (counts && !setup.networkBots) (Own(bg.Players()) ? ours : theirs)++;
        }
        if (ours != 0 && theirs != 0) return;
        battleDecided = true;
        // (round 618, the owner: "after a battle, constructors can still not build a HQ or any buildings, the build
        // list and availability needs to be updated after winning a battle in the battlemap") the war map held the
        // sector as the battle began until the battle map was left, and its Build List takes the holder's side, so
        // the winner's constructors had nothing to build while play went on here. Now the sector is the winner's as
        // the battle is decided (the original works the owner out again here, 0x43AA18 on)
        if (setup.build && !setup.networkBots) setup.build->SectorDecided((ours != 0) == Own(true));
        // (update 324, wave 1) in the editor the side looked at is the player's for the box (outside a civil war, where
        // both sides are one faction): "ours" above is counted for that side too
        const bool viewHuman = setup.editor && viewOther && !setup.civilWar ? !res.Human() : res.Human();
        const int playerSide = viewHuman ? 0 : 1;
        const bool held = setup.ownerFaction == playerSide;
        EndBox box;
        if (ours == 0)
        {
            box.text = res.String(held ? 0x49D : 0x49B);
            box.command = ReturnCommand;
        }
        else
        {
            // the other side's home: the Martians' (3) for a Human player, London for a Martian one; MODERN: the
            // other way round in a civil war (core/CivilWar.h)
            const bool gameOver = setup.sector == (setup.otherHome ? setup.otherHome : viewHuman != setup.civilWar ? 3 : 30);
            box.text = res.String(held ? 0x49C : 0x49A);
            box.command = !held && gameOver ? ReturnCommand : 0x8024;
        }
        endBox = box;
        popup.clear();
        // (round 635) the box takes the mouse: a drag on the minimap or a selection box under way is let go, or the
        // box would swallow the button's release and the view go on following the mouse
        miniDrag = false;
        dragging = boxActive = false;
    }

    // *Provisional*: a unit that died while others of its object live on isn't told (the game takes it out of the
    // object's list, 0x8057); the engine's objects keep their battle units as the save had them, so it comes back
    // in the next battle.
    std::vector<BattleMap::UnitHealth> BattleMap::UnitHealths() const
    {
        std::vector<UnitHealth> out;
        for (const Unit& u : units)
            if (u.ref >= 0 && size_t(u.ref) < setup.groups.size() && u.slot >= 0 && setup.groups[size_t(u.ref)].ref >= 0)
                // (round 570) a place on a larger made map given back on the war map's scale
            {
                out.push_back({ setup.groups[size_t(u.ref)].ref, u.slot, std::max(1, u.health), Scaled() ? float(u.x / setup.scaleX) : u.x,
                                Scaled() ? float(u.y / setup.scaleY) : u.y, (u.vehicle && !u.leaving) || u.editorMoved });
                // (round 628) 0x490F10, the map left (0x439ED0 stops every object): a vehicle with a route that's still
                // going (+0x188 bit 13) has its target set to the route's last node (in world units, as 0x483590's flag)
                if (u.vehicle && !u.leaving && (u.drive.flags & 0x2000) && u.drive.route && !u.drive.route->nodes.empty())
                {
                    const RouteNode& last = u.drive.route->nodes.back();
                    const int32_t cell = land.Cell(), half = land.HalfCell();
                    const float gx = float(int32_t(int64_t(last.x) * cell - half) >> 16), gy = float(int32_t(int64_t(last.y) * cell - half) >> 16);
                    UnitHealth& h = out.back();
                    h.goal = true;
                    h.gx = Scaled() ? float(gx / setup.scaleX) : gx;
                    h.gy = Scaled() ? float(gy / setup.scaleY) : gy;
                }
            }
        // (round 573) riders still aboard: their health as it came in (untouched aboard), no place
        for (const Aboard& a : aboard)
            if (const Unit& u = a.unit; u.savedHealth > 0 && u.ref >= 0 && size_t(u.ref) < setup.groups.size() && u.slot >= 0 && setup.groups[size_t(u.ref)].ref >= 0)
                out.push_back({ setup.groups[size_t(u.ref)].ref, u.slot, u.savedHealth, 0.0f, 0.0f, false });
        return out;
    }

    // A unit destroyed (not one that left the map): kept for the war map, where it goes from its object's list of
    // battle units (0x47EB00), and for the battle report's vehicles lost (0x4212F0)
    void BattleMap::NoteDead(const Unit& u)
    {
        if (u.ref >= 0 && size_t(u.ref) < setup.groups.size() && u.slot >= 0 && setup.groups[size_t(u.ref)].ref >= 0)
            deadUnits.push_back({ setup.groups[size_t(u.ref)].ref, u.slot });
    }

    std::vector<int> BattleMap::LostRefs() const
    {
        std::vector<int> out;
        for (size_t g = 0; g < setup.groups.size(); g++)
        {
            if (setup.groups[g].places.empty() || setup.groups[g].ref < 0) continue;
            if (g < groupLeft.size() && groupLeft[g]) continue;     // it left by a reinforcement point
            // (an object whose every unit left has its death posted counts as gone: the buildings a lost command
            // building takes with it (KeyBuildingLost) die 30-60 updates apart, and a battle left before the last
            // had gone kept them on the war map, the sector then held by both sides and still the other side's, so
            // the winner couldn't build there; the owner, update 266)
            bool left = false;
            for (const Unit& u : units) if (u.ref == int(g) && u.dieAt < 0) { left = true; break; }
            for (const Aboard& a : aboard) if (a.unit.ref == int(g)) { left = true; break; }   // (round 573) riding
            if (!left) out.push_back(setup.groups[g].ref);
        }
        return out;
    }

    std::string BattleMap::AgentSummary() const
    {
        std::string out;
        char line[256];
        std::snprintf(line, sizeof line, "battle map: sector %d, battle %s, view at %d,%d (picture %d x %d)\n", setup.sector,
                      battleDecided ? "decided" : battleOn ? "on" : "not on (a visit)", scrollX, scrollY, viewW, viewH);
        out += line;
        auto list = [&](bool own) {
            std::map<int, std::pair<int, size_t>> groups;   // group: count, its first unit
            for (size_t i = 0; i < units.size(); i++)
            {
                const Unit& u = units[i];
                if (Mine(u) != own || u.health <= 0 || !u.started) continue;
                if (!own && (u.fogged || u.hidden)) continue;     // (update 300: only what the player can see)
                auto& g = groups[u.group];
                if (g.first++ == 0) g.second = i;
            }
            int n = 0;
            for (const auto& [group, g] : groups)
            {
                const Unit& u = units[g.second];
                const int sx = int(u.x) - scrollX, sy = land.ProjectY(int(u.y), land.HeightAt(int(u.x), int(u.y))) - scrollY;
                const bool onScreen = sx >= 0 && sy >= 0 && sx < viewW && sy < viewH;
                if (!own && !onScreen) continue;
                auto t = setup.units->find(u.type);
                const std::string name = t == setup.units->end() ? std::to_string(u.type) : res.String(t->second.nameText);
                const bool sel = own && size_t(group) < selected.size() && selected[size_t(group)];
                std::snprintf(line, sizeof line, "  %s%s x%d at %d,%d%s\n", sel ? "*" : "", name.c_str(), g.first, sx, sy, onScreen ? "" : " (off screen)");
                out += line;
                if (++n >= 30) { out += "  ...\n"; break; }
            }
        };
        if (!popup.empty())
        {
            out += "popup (the right button still held: move onto an item and let go there, rup:x:y):\n";
            for (size_t i = 0; i < popup.size(); i++)
                if (PopupShown(i))
                {
                    const PopupItem& it = popup[i];
                    std::snprintf(line, sizeof line, "  %s at %d,%d\n", it.text ? res.String(it.text).c_str() : std::to_string(it.command).c_str(),
                                  it.rect.x + it.rect.w / 2, it.rect.y + it.rect.h / 2);
                    out += line;
                }
        }
        out += "your groups (x,y on screen; * selected):\n";
        list(true);
        out += "the other side's in view:\n";
        list(false);
        return out;
    }

    void BattleMap::EditGround(int key)
    {
        if (mouseX < 0 || mouseY < 0) return;
        const int wx = mouseX + scrollX, wy = land.ScreenYToWorldY(wx, mouseY + scrollY);
        if (key == SDLK_P) { LandPod(sun, wx, wy); SDL_Log("Editor: a pod landed at %d,%d", wx, wy); return; }
        const bool shift = (SDL_GetModState() & SDL_KMOD_SHIFT) != 0;
        const auto& templates = fractal::Templates();
        if (key == SDLK_G)
        {
            if (templates.empty()) { SDL_Log("Editor: no fractal templates (the Fractals folder)"); return; }
            const int n = int(templates.size());
            fractalAt = ((fractalAt + (shift ? -1 : 1)) % n + n) % n;
            SDL_Log("Editor: fractal %d of %d, %s (%s)", fractalAt + 1, n, templates[size_t(fractalAt)].name.c_str(), templates[size_t(fractalAt)].title.c_str());
            return;
        }
        Terrain& t = editTerrain;
        if (t.width <= 1 || t.heights.empty()) return;
        const int col = int((int64_t(wx) << 16) / land.Cell()), row = int((int64_t(wy) << 16) / land.Cell());
        if (col < 0 || row < 0 || col >= t.width || row >= t.height) return;
        std::optional<fractal::Field> stamp;
        if (key == SDLK_F)
        {
            if (templates.empty()) { SDL_Log("Editor: no fractal templates (the Fractals folder)"); return; }
            const fractal::Template& ft = templates[size_t(std::clamp(fractalAt, 0, int(templates.size()) - 1))];
            auto rs = fractal::Parse(ft.text);
            if (!rs) return;
            stamp = fractal::Soften(fractal::Draw(*rs, 41, 41), 1, 1);
        }
        // (round 393) what it was, kept to undo (round 578: with the paths, as the other strokes keep them; without, undoing
        // a fractal stamp took every path drawn before it away)
        groundUndo.push_back({ t.heights, t.tiles, clones.size(), paths });
        if (!groundFirst) groundFirst = groundUndo.back();
        if (groundUndo.size() > 64) groundUndo.erase(groundUndo.begin());
        const int R = stamp ? 20 : 5;
        const int centre = t.heights[size_t(row) * size_t(t.width) + size_t(col)];
        const bool toWater = key == SDLK_W && centre > 0;
        for (int dy = -R; dy <= R; dy++)
            for (int dx = -R; dx <= R; dx++)
            {
                const int x = col + dx, y = row + dy, d2 = dx * dx + dy * dy;
                if (stamp)
                {
                    // the fractal's square laid over the ground, its lines raised (or cut) by up to 40
                    if (x < 0 || y < 0 || x >= t.width || y >= t.height) continue;
                    const int v = stamp->At(dx + R, dy + R);
                    if (!v) continue;
                    uint8_t& h = t.heights[size_t(y) * size_t(t.width) + size_t(x)];
                    h = uint8_t(std::clamp(int(h) + (shift ? -1 : 1) * (v * 40 / 255), 0, 255));
                    continue;
                }
                if (x < 0 || y < 0 || x >= t.width || y >= t.height || d2 > R * R) continue;
                const double fall = 1.0 - std::sqrt(double(d2)) / (R + 1);
                uint8_t& h = t.heights[size_t(y) * size_t(t.width) + size_t(x)];
                int v = h;
                if (key == SDLK_PAGEUP) v += int(12 * fall + 0.5);
                else if (key == SDLK_PAGEDOWN) v -= int(12 * fall + 0.5);
                else if (key == SDLK_END) v += int((centre - v) * fall);
                else if (key == SDLK_W) v = toWater ? 0 : std::max(v, 8);
                h = uint8_t(std::clamp(v, 0, 255));
            }
        // the cells about it: water where all four corners are at the water's level, land (type 4) where a water cell
        // rose, each cell's slope again
        for (int y = std::max(0, row - R - 1); y <= std::min(t.height - 2, row + R); y++)
            for (int x = std::max(0, col - R - 1); x <= std::min(t.width - 2, col + R); x++)
            {
                auto H = [&](int xx, int yy) { return int(t.heights[size_t(yy) * size_t(t.width) + size_t(xx)]); };
                const int h0 = H(x, y), h1 = H(x + 1, y), h2 = H(x, y + 1), h3 = H(x + 1, y + 1);
                uint8_t& a = t.tiles[size_t(y) * size_t(t.width - 1) + size_t(x)];
                int type = a & 15;
                const bool wet = h0 == 0 && h1 == 0 && h2 == 0 && h3 == 0;
                if (wet) type = 1;
                else if (type >= 1 && type <= 3) type = 4;
                a = uint8_t(type | (wet ? 0 : landmaker::SlopeNibble(h0, h1, h2, h3, int32_t(t.heightScale ? t.heightScale : 69070)) << 4));
            }
        RebuildGround();
        if (setup.groundEdited) setup.groundEdited(t.heights, t.tiles, CloneTail());
        if (stamp) { SDL_Log("Editor: %s stamped %s at %d,%d", templates[size_t(std::clamp(fractalAt, 0, int(templates.size()) - 1))].name.c_str(), shift ? "down" : "up", col, row); return; }
        SDL_Log("Editor: the ground at %d,%d %s", col, row, key == SDLK_PAGEUP ? "raised" : key == SDLK_PAGEDOWN ? "lowered" : key == SDLK_END ? "flattened" : toWater ? "made water" : "made land");
    }

    const std::vector<railways::Line>& BattleMap::RailLines()
    {
        if (!railTracedDone)
        {
            railTraced = railways::Trace(land);
            railTracedDone = true;
            railPathsKey = size_t(-1);
            SDL_Log("Railways: %zu lines traced from the map's ground", railTraced.size());
        }
        size_t key = paths.size();
        for (const StripPath& p : paths) key = key * 31 + p.points.size() * 7 + size_t(p.kind);
        if (key != railPathsKey)
        {
            railPathsKey = key;
            railLines = railTraced;
            railLines.insert(railLines.end(), madeRails.begin(), madeRails.end());     // (round 611) a made earth's
            // the railway brush's paths: their points in the ground picture, back to the world's
            for (const StripPath& p : paths)
            {
                if (p.kind != 1 || p.points.size() < 2) continue;
                railways::Line l;
                for (const auto& [px, py] : p.points)
                    l.points.push_back({ double(px), double(land.ScreenYToWorldY(px, py - land.HeightOffset() + land.TopY() + editGroundTop)) });
                railLines.push_back(std::move(l));
            }
        }
        return railLines;
    }

    station::Spot BattleMap::StationSpot(int x, int y, bool flip)
    {
        station::Spot spot = station::Snap(RailLines(), land, x, y, flip);
        // (PlaceSceneryObject keeps a model its collision radius inside the map: a station nearer the edge would be
        // moved off its line)
        constexpr int Inside = 200;
        const int worldH = int((int64_t(land.Height()) * land.Cell()) >> 16);
        if (spot.x < Inside || spot.y < Inside || spot.x > land.WorldWidth() - Inside || spot.y > worldH - Inside) spot.ok = false;
        return spot;
    }

    int BattleMap::PropHeading(size_t index) const
    {
        if (index >= props.size() || props[index].type != station::Type) return -1;
        for (const ViewObject& o : objects)
            if (o.prop == int(index) && o.model)
                for (const auto& [gtype, m] : models)
                    if (&m == o.model) return station::HeadingOf(gtype);
        return -1;
    }

    bool BattleMap::PlaceBuiltScenery(int type, int x, int y)
    {
        if (type <= 0 || type == 0xB3 || !setup.units || setup.units->find(type) == setup.units->end()) return false;
        PlacedObject o;
        o.type = type;
        if (type == station::Type)
        {
            // (round 607) only beside a railway, as the placement tool showed it
            const station::Spot spot = StationSpot(x, y);
            if (!spot.ok) { SDL_Log("Built scenery: a railway station only stands beside a railway (%d,%d)", x, y); return false; }
            x = spot.x; y = spot.y; o.extra[0] = spot.heading;
        }
        o.x = float(std::clamp(x, 0, land.WorldWidth() - 1));
        o.y = float(std::max(0, y));
        o.roll = 0;
        const size_t before = props.size();
        PlaceSceneryObject(o);
        if (props.size() == before) { SDL_Log("Built scenery: type %d has nothing to show", type); return false; }
        for (size_t i = before; i < props.size(); i++) props[i].keyX = props[i].keyY = -1;
        builtScenery.push_back({ type, int(o.x), int(o.y), before, props.size() });
        RekeyViews();
        SDL_Log("Built scenery: type %d at %d,%d", type, int(o.x), int(o.y));
        return true;
    }

    // (round 395, TASKLIST A3) a group the war map made in the editor, its units set down in a small square round where
    // U was pressed (the battle's own placing then spreads them over open ground)
    bool BattleMap::EditorPlaceScenery(int type)
    {
        if (!setup.editor || setup.network || !setup.units || setup.units->find(type) == setup.units->end()) return false;
        PlacedObject o;
        o.type = type;
        int px = placeX, py = placeY;
        if (type == station::Type)
        {
            const station::Spot spot = StationSpot(px, py);
            if (!spot.ok) { SDL_Log("Editor: a railway station only stands beside a railway"); return false; }
            px = spot.x; py = spot.y; o.extra[0] = spot.heading;
        }
        o.x = float(std::clamp(px, 0, land.WorldWidth() - 1));
        o.y = float(std::max(0, py));
        o.roll = 0;
        const size_t before = props.size();
        PlaceSceneryObject(o);
        if (props.size() == before) { SDL_Log("Editor: scenery type %d has nothing to show", type); return false; }
        RekeyViews();
        setup.placedScenery.push_back(o);
        placedProps.push_back(int(props.size()) - 1);
        moveUndo.push_back({ { DragMove{ int(props.size()) - 1, o.x, o.y, -1, false, true, true } }, groundUndo.size() });
        if (setup.sceneryPlaced) setup.sceneryPlaced(setup.placedScenery);
        SDL_Log("Editor: scenery type %d placed at %d,%d", type, int(o.x), int(o.y));
        return true;
    }

    std::vector<int> BattleMap::EditorSceneryHere() const
    {
        std::vector<int> types;
        for (const Prop& p : props)
            if (p.alive && std::find(types.begin(), types.end(), p.type) == types.end()) types.push_back(p.type);
        std::sort(types.begin(), types.end());
        return types;
    }

    int BattleMap::EditorPickedType() const
    {
        for (const Unit& u : units)
            if (u.health > 0 && u.group >= 0 && size_t(u.group) < selected.size() && selected[size_t(u.group)]) return u.type;
        return 0;
    }

    void BattleMap::EditorViewMiddle(int& x, int& y) const
    {
        x = scrollX + viewW / 2;
        y = land.ScreenYToWorldY(x, scrollY + viewH / 2);
    }

    std::vector<int> BattleMap::EditorTypesHere() const
    {
        std::vector<int> types;
        for (const Unit& u : units)
            if (u.health > 0 && std::find(types.begin(), types.end(), u.type) == types.end()) types.push_back(u.type);
        std::sort(types.begin(), types.end());
        return types;
    }

    void BattleMap::EditorHealthScaled(int type, double ratio)
    {
        for (Unit& u : units)
            if (u.type == type && u.health > 0) u.health = std::max(1, int(std::lround(double(u.health) * ratio)));
    }

    void BattleMap::EditorPlace(BattleGroup g)
    {
        const size_t n = std::max<size_t>(1, g.places.empty() ? 1 : g.places.size());
        g.places.assign(n, { float(placeX), float(placeY) });
        const size_t first = units.size();
        const bool building = g.list >= 2;
        // (round 396) a building stands where it's put, finished (the editor's), whether or not the ground would take
        // it in play: the log says when it wouldn't
        if (building)
        {
            g.progress = 1.0f;
            auto u = setup.units->find(g.type);
            const int half = u == setup.units->end() ? 8 : u->second.currentHitPoints;
            if (!PostOk(placeX, placeY, ((2 * half) + 14) & ~15, false)) SDL_Log("Editor: type %d placed where the ground wouldn't take it in play", g.type);
        }
        AddGroup(g);
        std::vector<size_t> members;
        for (size_t i = first; i < units.size(); i++) members.push_back(i);
        // (round 460, the owner: "spread them out a bit as per how many there are to triangle formations") the units
        // set in a triangle (a grid for many) round the point, as the hologram showed them
        if (!members.empty() && !building)
        {
            const auto at = Formation(int(members.size()), g.type);
            for (size_t k = 0; k < members.size(); k++)
            {
                Unit& u = units[members[k]];
                u.x = std::clamp(float(placeX) + at[k].first, 0.0f, float(land.WorldWidth() - 1));
                u.y = std::max(0.0f, float(placeY) + at[k].second);
                Muster(members[k], int(u.x), int(u.y));
            }
        }
        SDL_Log("Editor: type %d placed at %d,%d (%zu units)", g.type, placeX, placeY, members.size());
    }

    // (round 393, TASKLIST A2) the ground a step back (Ctrl+Z), or as it was before the first edit (Ctrl+R); kept with
    // the sector as an edit is
    void BattleMap::GroundBack(bool toFirst)
    {
        Terrain& t = editTerrain;
        if (toFirst ? !groundFirst : groundUndo.empty()) { SDL_Log("Editor: no ground edit to undo"); return; }
        const GroundState back = toFirst ? *groundFirst : groundUndo.back();
        if (toFirst) groundUndo.clear(); else groundUndo.pop_back();
        if (back.heights.size() != t.heights.size() || back.tiles.size() != t.tiles.size()) return;
        t.heights = back.heights;
        t.tiles = back.tiles;
        if (back.clones != clones.size() || back.paths.size() != paths.size() || (!paths.empty() && back.paths.back().points.size() != paths.back().points.size()))
        {
            clones.resize(std::min(back.clones, clones.size()));
            paths = back.paths;
            for (StripTool& tool : stripTools) tool.open = -1;
            ReplayClones();
        }
        RebuildGround();
        if (setup.groundEdited) setup.groundEdited(t.heights, t.tiles, CloneTail());
        if (setup.roadsEdited) setup.roadsEdited(RoadsText(paths));     // (round 561)
        SDL_Log(toFirst ? "Editor: the ground as it was before the first edit" : "Editor: the last ground edit undone (%d left)", int(groundUndo.size()));
    }

    // (round 409, TASKLIST A6, the owner: "a road brush ... the ground painted from the map's own road texels") the
    // clone brush: the ground the original painted under the mouse picked up (Shift+C), then laid down wherever C is
    // pressed, a disc about a road's width across; so a road, a field's edge or a town's square is carried where it's
    // wanted, from the map's own pictures. The heights and ground types stay as they are (a road painted over water is
    // still water); each stroke is kept with the sector and undone with Ctrl+Z as the rest are.
    void BattleMap::CloneStroke(bool pick)
    {
        if (mouseX < 0 || mouseY < 0) return;
        Terrain& t = editTerrain;
        if (t.width <= 1 || t.heights.empty()) return;
        const int wx = mouseX + scrollX, wy = land.ScreenYToWorldY(wx, mouseY + scrollY);
        const int col = int((int64_t(wx) << 16) / land.Cell()), row = int((int64_t(wy) << 16) / land.Cell());
        if (col < 0 || row < 0 || col >= t.width || row >= t.height) return;
        if (!editGround)
        {
            editGround = landmaker::GroundImage(editTerrain);
            editGroundTop = landmaker::GroundTop(editTerrain);
        }
        // the point under the mouse in the ground picture: the view puts a corner at its projection less the height
        // offset plus the landscape's top (Landscape::ScreenYToWorldY), and the patches read the picture at the
        // projection less its top (WriteClsAligned); so the picture's y is the view's plus the offset, less the
        // landscape's top and the picture's; its x is the view's
        const std::pair<int, int> at{ wx, mouseY + scrollY + land.HeightOffset() - land.TopY() - editGroundTop };
        if (pick)
        {
            cloneFrom = at;
            SDL_Log("Editor: the ground at %d,%d picked up for the clone brush (C lays it down)", col, row);
            return;
        }
        if (!cloneFrom) { SDL_Log("Editor: nothing picked up for the clone brush yet (Shift+C over the ground to copy)"); return; }
        if (!groundPlain) groundPlain = editGround;
        groundUndo.push_back({ t.heights, t.tiles, clones.size(), paths });
        if (!groundFirst) groundFirst = groundUndo.back();
        if (groundUndo.size() > 64) groundUndo.erase(groundUndo.begin());
        constexpr int Radius = 24;      // pixels of the ground picture: a little over a cell either way
        clones.push_back({ cloneFrom->first, cloneFrom->second, at.first, at.second, Radius });
        landmaker::CloneGround(*editGround, cloneFrom->first, cloneFrom->second, at.first, at.second, Radius);
        RebuildGround();
        if (setup.groundEdited) setup.groundEdited(t.heights, t.tiles, CloneTail());
        SDL_Log("Editor: the clone brush laid down at %d,%d (%zu strokes)", col, row, clones.size());
    }

    std::vector<uint8_t> BattleMap::CloneTail() const
    {
        std::vector<uint8_t> out;
        if (clones.empty() && paths.empty()) return out;
        auto put = [&](uint32_t v) { for (int b = 0; b < 4; b++) out.push_back(uint8_t(v >> (8 * b))); };
        out.insert(out.end(), { 'C', 'L', 'O', 'N' });
        put(uint32_t(clones.size()));
        for (const auto& c : clones) for (int v : c) put(uint32_t(v));
        if (!paths.empty())         // (round 561)
        {
            out.insert(out.end(), { 'P', 'A', 'T', 'H' });
            put(uint32_t(paths.size()));
            for (const StripPath& p : paths)
            {
                put(uint32_t(p.kind)); put(p.curves ? 1u : 0u); put(uint32_t(p.width));
                for (int v : p.source) put(uint32_t(v));
                put(uint32_t(p.points.size()));
                for (const auto& q : p.points) { put(uint32_t(q.first)); put(uint32_t(q.second)); }
            }
        }
        return out;
    }

    // the map's own ground again with the strokes still kept laid over it (after an undo)
    void BattleMap::ReplayClones()
    {
        if (!groundPlain) return;
        editGround = groundPlain;
        for (const auto& c : clones) landmaker::CloneGround(*editGround, c[0], c[1], c[2], c[3], c[4]);
        LayStrips();
    }

    // (round 561) the road and track pieces laid over the ground, from the map's own (before any stroke)
    void BattleMap::LayStrips()
    {
        if (!groundPlain || !editGround) return;
        for (const StripPath& p : madePaths) LayPath(p, railSourceGround ? &*railSourceGround : nullptr);
        for (const StripPath& p : paths) LayPath(p);
    }

    // (round 611, TASKLIST A6f, the owner: "generated railways will become a part of the seed, we should also ensure
    // they actually flow from battlemap to battlemap as if they were connected") a made earth's railways: each runs
    // from this map's edge, at the point facing the sector it goes to (the same entry points the war map's units come
    // in by, so the two maps' ends face each other), to a junction the sector's seed places; laid with the railway
    // brush, its track taken from a straight stretch of this map's own railway or, with none, the source map's
    void BattleMap::LayMadeRails(Terrain& t)
    {
        const Landscape here = Landscape::Create(t);
        const double w = here.WorldWidth(), h = double((int64_t(here.Height()) * here.Cell()) >> 16);
        madeRails = !setup.madeRailLines.empty() ? setup.madeRailLines     // (round 647: the earth's own)
                  : railways::PlanFromPlaces(setup.railSeed, setup.railExits, w, h);     // (round 642: shared with the procedural maps)
        if (madeRails.empty()) return;
        if (setup.levelRails) GradeMadeRails(t);
        const Landscape graded = Landscape::Create(t);
        // the track to copy: a straight stretch, 240 world units, of a railway of this map's or the source's
        std::array<double, 2> a{}, b{};
        const Terrain* from = &t;
        Terrain source;
        const Landscape* fromLand = &here;
        std::optional<Landscape> sourceLand;
        if (!railways::StraightStretch(railways::Trace(here), 120, a, b))
        {
            if (setup.railSourceMap.empty()) { madeRails.clear(); return; }
            std::string base = setup.railSourceMap;
            if (auto dot = base.rfind('.'); dot != std::string::npos) base.resize(dot);
            auto cls = res.LoadFile("maps\\" + base + ".cls"), atm = res.LoadFile("maps\\" + base + ".atm");
            if (!cls || !atm) { madeRails.clear(); return; }
            try { source = Terrain::Load(*cls, *atm); }
            catch (const std::exception&) { madeRails.clear(); return; }
            sourceLand = Landscape::Create(source);
            if (!railways::StraightStretch(railways::Trace(*sourceLand), 120, a, b)) { madeRails.clear(); return; }
            from = &source;
            fromLand = &*sourceLand;
            railSourceGround = landmaker::GroundImage(source);
        }
        // (round 614) the ground picture drawn again over the graded heights, the seed's roads already in it
        editTerrain = t;
        editGround = landmaker::GroundImage(t); editGroundTop = landmaker::GroundTop(t);
        if (!groundPlain) groundPlain = editGround;
        rowScaleForStrips = t.header[10] && t.header[9] ? double(t.header[10]) / double(t.header[9]) : 0.7071;
        // world to the ground picture: x as it is, y the point's place on the screen less the picture's top
        auto picY = [](const Landscape& l, int top, double x, double y) {
            return l.WorldYToScreenY(int(x), int(y)) + l.HeightOffset() - l.TopY() - top; };
        const int sourceTop = from == &t ? editGroundTop : landmaker::GroundTop(*from);
        const std::array<int, 4> src{ int(a[0]), picY(*fromLand, sourceTop, a[0], a[1]), int(b[0]), picY(*fromLand, sourceTop, b[0], b[1]) };
        // each line's whole bed, both tracks and the gravel each side (about 120 world units across, railways::Trace),
        // then (round 612) every line's two tracks again, so where lines cross each one's rails lie over the other's
        // gravel, as the original's diamond crossings do. Straight from point to point: the plan's points are close
        // and smooth already, so what's laid is the line the stations snap to
        for (int pass = 0; pass < 2; pass++)
            for (const railways::Line& line : madeRails)
            {
                StripPath p;
                p.kind = 1; p.curves = false; p.source = src;
                p.width = pass ? MadeTrackWidth : MadeRailWidth;
                p.inner = pass ? MadeTrackInner : 0;
                for (const auto& q : line.points) p.points.push_back({ int(q[0]), picY(graded, editGroundTop, q[0], q[1]) });
                madePaths.push_back(std::move(p));
            }
        for (const StripPath& p : madePaths) LayPath(p, railSourceGround ? &*railSourceGround : nullptr);
        landmaker::Land l{ t.width, t.height, editTerrain.heights, editTerrain.tiles, int32_t(t.header[9]), int32_t(t.header[10]), int32_t(t.header[11]) };
        t = Terrain::Load(landmaker::WriteClsAligned(l, *editGround, editGroundTop, &t), editTerrain.tiles);
        editTerrain = t;
        SDL_Log("Battle map: %zu railways laid toward %zu neighbours (the seed's rails=)", madeRails.size(), setup.railExits.size());
    }

    // (round 614, the owner: "we should also flatten railway tracks a little or entirely, gauge how they are done
    // across the original maps ... tracks across bumpy terrain look terrible and wouldnt work of course") the
    // originals' railway beds (ATM class 11) are near flat across: a cell's corners differ by 0.1 to 4 height steps,
    // where grass differs by 2 to 7. So a made line's ground is graded: its height along the line smoothed (a long
    // running mean, so it climbs and falls gently, no steps), the bed (MadeRailBed world units each side) set to
    // that, the ground past it eased back to its own over MadeRailBlend more, and the bed's cells made class 11
    void BattleMap::GradeMadeRails(Terrain& t)
    {
        if (t.width < 2 || t.height < 2 || t.header[9] == 0) return;
        const double cell = double(t.header[9]) / 65536.0;
        const int W = t.width, H = t.height;
        auto heightAt = [&](double x, double y) {
            const double fx = std::clamp(x / cell, 0.0, W - 1.001), fy = std::clamp(y / cell, 0.0, H - 1.001);
            const int ix = int(fx), iy = int(fy);
            const double u = fx - ix, v = fy - iy;
            auto hv = [&](int a, int b) { return double(t.heights[size_t(b) * W + a]); };
            return (hv(ix, iy) * (1 - u) + hv(ix + 1, iy) * u) * (1 - v) + (hv(ix, iy + 1) * (1 - u) + hv(ix + 1, iy + 1) * u) * v;
        };
        // each line's profile: samples a cell apart along it, smoothed
        struct Sample { double x, y, h; };
        std::vector<std::vector<Sample>> profiles;
        for (const railways::Line& line : madeRails)
        {
            std::vector<Sample> s;
            for (size_t i = 1; i < line.points.size(); i++)
            {
                const auto& a = line.points[i - 1];
                const auto& b = line.points[i];
                const double len = std::hypot(b[0] - a[0], b[1] - a[1]);
                const int n = std::max(1, int(len / cell));
                for (int k = (i == 1 ? 0 : 1); k <= n; k++)
                {
                    const double u = double(k) / n, x = a[0] + (b[0] - a[0]) * u, y = a[1] + (b[1] - a[1]) * u;
                    s.push_back({ x, y, std::max(1.0, heightAt(x, y)) });
                }
            }
            if (s.size() < 2) continue;
            for (int pass = 0; pass < MadeRailGradePasses; pass++)
            {
                std::vector<double> next(s.size());
                for (size_t i = 0; i < s.size(); i++)
                {
                    const size_t lo = i ? i - 1 : i, hi = i + 1 < s.size() ? i + 1 : i;
                    next[i] = (s[lo].h + s[i].h + s[hi].h) / 3.0;
                }
                for (size_t i = 0; i < s.size(); i++) s[i].h = next[i];
            }
            profiles.push_back(std::move(s));
        }
        if (profiles.empty()) return;
        // the nearest sample of any line to a point, and how far
        auto nearest = [&](double x, double y, double& dist) {
            double best = 1e18, h = 0;
            for (const auto& s : profiles)
                for (const Sample& q : s)
                {
                    const double d = (q.x - x) * (q.x - x) + (q.y - y) * (q.y - y);
                    if (d < best) { best = d; h = q.h; }
                }
            dist = std::sqrt(best);
            return h;
        };
        const std::vector<uint8_t> before = t.heights;
        for (int y = 0; y < H; y++)
            for (int x = 0; x < W; x++)
            {
                uint8_t& v = t.heights[size_t(y) * W + x];
                if (before[size_t(y) * W + x] == 0) continue;           // water stays water
                double d = 0;
                const double target = nearest(x * cell, y * cell, d);
                if (d >= MadeRailBed + MadeRailBlend) continue;
                const double k = d <= MadeRailBed ? 1.0 : 1.0 - (d - MadeRailBed) / MadeRailBlend;
                const double e = k * k * (3 - 2 * k);
                v = uint8_t(std::clamp(int(std::lround(v * (1 - e) + target * e)), 1, 255));
            }
        // the bed's cells: the railway class, where they're land
        if (t.tiles.size() >= size_t(W - 1) * size_t(H - 1))
            for (int y = 0; y + 1 < H; y++)
                for (int x = 0; x + 1 < W; x++)
                {
                    uint8_t& c = t.tiles[size_t(y) * (W - 1) + x];
                    const int kind = c & 15;
                    if (kind <= 1 || kind == 8) continue;                  // water and impassable kept
                    double d = 0;
                    nearest((x + 0.5) * cell, (y + 0.5) * cell, d);
                    if (d <= MadeRailBed) c = uint8_t((c & 0xF0) | 11);
                }
        // how flat, as the originals were measured: the mean span of a bed cell's corner heights, before and after
        double spanBefore = 0, spanAfter = 0;
        int cells = 0;
        if (t.tiles.size() >= size_t(W - 1) * size_t(H - 1))
            for (int y = 0; y + 1 < H; y++)
                for (int x = 0; x + 1 < W; x++)
                    if ((t.tiles[size_t(y) * (W - 1) + x] & 15) == 11)
                    {
                        auto span = [&](const std::vector<uint8_t>& hs) {
                            const int a = hs[size_t(y) * W + x], b = hs[size_t(y) * W + x + 1];
                            const int c = hs[size_t(y + 1) * W + x], e = hs[size_t(y + 1) * W + x + 1];
                            return std::max({ a, b, c, e }) - std::min({ a, b, c, e }); };
                        spanBefore += span(before); spanAfter += span(t.heights); cells++;
                    }
        if (cells) SDL_Log("Battle map: railway bed graded, %d cells, corner span %.2f before, %.2f after", cells, spanBefore / cells, spanAfter / cells);
    }

    // a path's pieces from its points: straight, or (round 561, the owner: "straight and curved line options")
    // curved, each leaving in the direction the last ended and bending to the next point (a Hermite curve, its end's
    // direction the start's mirrored about the chord; the first piece straight), laid as short straight steps, the
    // stretch running on from piece to piece
    void BattleMap::LayPath(const StripPath& path, const landmaker::Ground* source)
    {
        if (!groundPlain || !editGround || path.points.size() < 2) return;
        const landmaker::Ground& from = source ? *source : *groundPlain;
        const double ry = rowScaleForStrips > 0 ? rowScaleForStrips : 1.0;
        const int width = std::clamp(path.width, 4, 128);     // (round 611: to 128, a made railway's whole bed)
        double phase = 0, dirX = 0, dirY = 0;
        bool hasDir = false;
        for (size_t i = 1; i < path.points.size(); i++)
        {
            const auto a = path.points[i - 1], b = path.points[i];
            const double p0x = a.first, p0y = a.second / ry, p1x = b.first, p1y = b.second / ry;
            const double chordX = p1x - p0x, chordY = p1y - p0y, chord = std::hypot(chordX, chordY);
            if (chord < 1) continue;
            std::vector<std::pair<int, int>> steps{ a };
            double endX = chordX / chord, endY = chordY / chord;
            if (path.curves && hasDir)
            {
                const double t0x = dirX * chord, t0y = dirY * chord;
                const double cx = chordX / chord, cy = chordY / chord, d = dirX * cx + dirY * cy;
                const double t1x = (2 * d * cx - dirX) * chord, t1y = (2 * d * cy - dirY) * chord;
                const int n = std::clamp(int(chord / 6), 2, 64);
                for (int k = 1; k <= n; k++)
                {
                    const double u = double(k) / n, u2 = u * u, u3 = u2 * u;
                    const double h00 = 2 * u3 - 3 * u2 + 1, h10 = u3 - 2 * u2 + u, h01 = -2 * u3 + 3 * u2, h11 = u3 - u2;
                    steps.push_back({ int(std::lround(h00 * p0x + h10 * t0x + h01 * p1x + h11 * t1x)),
                                      int(std::lround((h00 * p0y + h10 * t0y + h01 * p1y + h11 * t1y) * ry)) });
                }
                const double l1 = std::hypot(t1x, t1y);
                if (l1 > 0) { endX = t1x / l1; endY = t1y / l1; }
            }
            else steps.push_back(b);
            for (size_t k = 1; k < steps.size(); k++)
            {
                if (steps[k] == steps[k - 1]) continue;
                const landmaker::StripStroke s{ path.source[0], path.source[1], path.source[2], path.source[3],
                                                steps[k - 1].first, steps[k - 1].second, steps[k].first, steps[k].second, width, int(phase), path.inner };
                landmaker::LayStrip(*editGround, from, s, ry);
                phase += landmaker::StripLength(s, ry);
            }
            dirX = endX; dirY = endY; hasDir = true;
        }
    }

    std::string BattleMap::RoadsText(const std::vector<StripPath>& paths)
    {
        std::string out;
        for (const StripPath& p : paths)
        {
            if (p.points.size() < 2) continue;
            if (!out.empty()) out += ",";
            out += std::to_string(p.kind) + ":" + (p.curves ? "1" : "0") + ":" + std::to_string(p.width);
            for (int v : p.source) out += ":" + std::to_string(v);
            for (const auto& q : p.points) out += ":" + std::to_string(q.first) + ":" + std::to_string(q.second);
        }
        return out;
    }

    std::vector<BattleMap::StripPath> BattleMap::ParseRoads(const std::string& text)
    {
        std::vector<StripPath> paths;
        size_t at = 0;
        while (at < text.size())
        {
            size_t end = text.find(',', at);
            if (end == std::string::npos) end = text.size();
            std::vector<int> v;
            for (size_t i = at; i < end;)
            {
                size_t c = text.find(':', i);
                if (c == std::string::npos || c > end) c = end;
                v.push_back(std::atoi(text.substr(i, c - i).c_str()));
                i = c + 1;
            }
            at = end + 1;
            if (v.size() < 11 || (v.size() - 7) % 2) continue;
            StripPath p;
            p.kind = v[0] & 1; p.curves = v[1] != 0; p.width = std::clamp(v[2], 4, 64);
            for (int f = 0; f < 4; f++) p.source[size_t(f)] = v[size_t(3 + f)];
            for (size_t i = 7; i + 1 < v.size(); i += 2) p.points.push_back({ v[i], v[i + 1] });
            paths.push_back(std::move(p));
        }
        return paths;
    }

    // the paths changed: kept with the sector (the ground's file) and, in a battle skirmish, its seed line's roads=
    void BattleMap::PathsChanged()
    {
        if (setup.groundEdited) setup.groundEdited(editTerrain.heights, editTerrain.tiles, CloneTail());
        if (setup.roadsEdited) setup.roadsEdited(RoadsText(paths));
    }

    std::optional<std::pair<int, int>> BattleMap::GroundPointAtMouse()
    {
        if (mouseX < 0 || mouseY < 0) return std::nullopt;
        Terrain& t = editTerrain;
        if (t.width <= 1 || t.heights.empty()) return std::nullopt;
        const int wx = mouseX + scrollX, wy = land.ScreenYToWorldY(wx, mouseY + scrollY);
        const int col = int((int64_t(wx) << 16) / land.Cell()), row = int((int64_t(wy) << 16) / land.Cell());
        if (col < 0 || row < 0 || col >= t.width || row >= t.height) return std::nullopt;
        if (!editGround)
        {
            editGround = landmaker::GroundImage(editTerrain);
            editGroundTop = landmaker::GroundTop(editTerrain);
        }
        rowScaleForStrips = land.Cell() ? double(land.RowStep()) / double(land.Cell()) : 0.7071;
        // (as the clone brush's: the picture's y is the view's plus the height offset, less the tops)
        return std::pair<int, int>{ wx, mouseY + scrollY + land.HeightOffset() - land.TopY() - editGroundTop };
    }

    // (round 561, V034-PLAN.md 5.6, TASKLIST A6b) the road (kind 0, L) and railway (kind 1, K) brushes
    void BattleMap::StripKey(int kind, bool pick)
    {
        const auto at = GroundPointAtMouse();
        if (!at) return;
        StripTool& tool = stripTools[kind & 1];
        const char* what = kind ? "railway" : "road";
        if (pick)
        {
            // the first press one end of a straight stretch of the map's own road or track, the second the other
            if (!tool.pickStart) { tool.pickStart = at; tool.open = -1; SDL_Log("Editor: the %s brush's stretch begins at %d,%d (press again at its other end)", what, at->first, at->second); return; }
            const auto a = *tool.pickStart;
            tool.pickStart.reset();
            if (std::abs(a.first - at->first) + std::abs(a.second - at->second) < 8) { SDL_Log("Editor: the %s's stretch is too short (press at both ends of a straight piece)", what); return; }
            tool.source = std::array<int, 4>{ a.first, a.second, at->first, at->second };
            SDL_Log("Editor: the %s brush picked up %d,%d to %d,%d", what, a.first, a.second, at->first, at->second);
            return;
        }
        if (!tool.source) { SDL_Log("Editor: no %s picked up yet (Shift+%s at both ends of a straight piece of the map's own)", what, kind ? "K" : "L"); return; }
        Terrain& t = editTerrain;
        StripPath* open = tool.open >= 0 && size_t(tool.open) < paths.size() ? &paths[size_t(tool.open)] : nullptr;
        if (open && !open->points.empty() && std::abs(open->points.back().first - at->first) + std::abs(open->points.back().second - at->second) < 4)
        {
            tool.open = -1;
            SDL_Log("Editor: the %s ends (%zu points)", what, open->points.size());
            return;
        }
        if (!groundPlain) groundPlain = editGround;
        groundUndo.push_back({ t.heights, t.tiles, clones.size(), paths });
        if (!groundFirst) groundFirst = groundUndo.back();
        if (groundUndo.size() > 64) groundUndo.erase(groundUndo.begin());
        if (!open)
        {
            StripPath path;
            path.kind = kind & 1;
            path.curves = setup.stripCurves;
            path.width = std::clamp(setup.stripWidth[kind & 1], 4, 64);
            path.source = *tool.source;
            path.points.push_back(*at);
            paths.push_back(std::move(path));
            tool.open = int(paths.size()) - 1;
            PathsChanged();
            SDL_Log("Editor: a %s begins at %d,%d", what, at->first, at->second);
            return;
        }
        open->points.push_back(*at);
        ReplayClones();     // (the whole path laid again from its points: a curve bends through its newest point too)
        RebuildGround();
        PathsChanged();
        SDL_Log("Editor: the %s goes on to %d,%d (%zu points)", what, at->first, at->second, open->points.size());

    }

    // (round 561) the bridge tool: J at one end, J at the other; Shift+J the next kind
    void BattleMap::BridgeKey(bool next)
    {
        if (next)
        {
            bridgeType = bridgeType >= 447 ? 445 : bridgeType + 1;
            SDL_Log("Editor: the bridge tool lays %s bridges (%d)", bridgeType == 445 ? "Country" : bridgeType == 446 ? "City" : "Railway", bridgeType);
            return;
        }
        if (!setup.editor || setup.network || !setup.units || setup.units->find(bridgeType) == setup.units->end() || mouseX < 0) return;
        const int wx = std::clamp(mouseX + scrollX, 0, land.WorldWidth() - 1), wy = std::max(0, land.ScreenYToWorldY(mouseX + scrollX, mouseY + scrollY));
        if (!bridgeEnd) { bridgeEnd = std::pair<int, int>{ wx, wy }; SDL_Log("Editor: a bridge begins at %d,%d (J at its other end)", wx, wy); return; }
        const auto a = *bridgeEnd;
        bridgeEnd.reset();
        if (std::abs(a.first - wx) + std::abs(a.second - wy) < 40) { SDL_Log("Editor: the bridge's ends are too close"); return; }
        PlacedObject o;
        o.type = bridgeType;
        o.x = float((a.first + wx) / 2);
        o.y = float((a.second + wy) / 2);
        o.extra[0] = a.first; o.extra[1] = a.second; o.extra[2] = wx; o.extra[3] = wy;
        o.roll = 0;
        const size_t before = props.size();
        PlaceSceneryObject(o);
        RekeyViews();
        setup.placedScenery.push_back(o);
        if (props.size() > before)
        {
            placedProps.push_back(int(props.size()) - 1);
            moveUndo.push_back({ { DragMove{ int(props.size()) - 1, o.x, o.y, -1, false, true, true } }, groundUndo.size() });
        }
        if (setup.sceneryPlaced) setup.sceneryPlaced(setup.placedScenery);
        SDL_Log("Editor: a bridge (%d) laid from %d,%d to %d,%d", bridgeType, a.first, a.second, wx, wy);
    }

    // the map's patches made again from its heights, painted with its own ground where it was (the land itself, its
    // light and its scorch made again; what stands on it stays)
    void BattleMap::RebuildGround()
    {
        if (!editGround)
        {
            editGround = landmaker::GroundImage(editTerrain);
            editGroundTop = landmaker::GroundTop(editTerrain);
        }
        const Terrain& t = editTerrain;
        landmaker::Land l{ t.width, t.height, t.heights, t.tiles, int32_t(t.header[9]), int32_t(t.header[10]), int32_t(t.header[11]) };
        Terrain nt = Terrain::Load(landmaker::WriteClsAligned(l, *editGround, editGroundTop, &t), t.tiles);
        std::vector<uint8_t> scorch = land.Scorched();
        land = Landscape::Create(nt, Landscape::Tweaks{ setup.maxSlope, setup.noBuildBorder });
        land.SetScorched(std::move(scorch));
        land.LightTheMap(sun);
        tiles = TerrainTiles::Load(nt);
    }

    // (round 570, V034-PLAN.md 5.5 / 5.9) the original sector's entry point, on a larger made map's scale
    void BattleMap::EntryPointHere(int previous, int moveClass, int& x, int& y) const
    {
        if (setup.entryPoint && setup.entryPoint(previous, moveClass, x, y)) return;    // (round 640)
        deploy::EntryPoint(previous, setup.sector, moveClass, x, y);
        if (Scaled() && (x || y)) { x = OutX(x); y = OutY(y); }
    }
}
