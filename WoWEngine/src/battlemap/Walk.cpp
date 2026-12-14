// MODERN (update 326, docs/WALKABOUT.md): walking about the battle map in first person, the battle paused.
//
// The trick: the battle map is 2.5D (an isometric land of height cells, buildings as pre-rendered pictures, vehicles
// as models seen from one angle), so there is no 3D scene to walk through. Instead the game's own renderer draws the
// whole battlefield twice from its usual angle, once with only the ground and once with everything, into pictures
// the size of the map. The ground picture gives each point of the land its colour (its height is the landscape's);
// where the two pictures differ, something stands there: each column of those pixels is stood up at the point of the
// ground it rises from, its pixels stacked by the iso projection's height scale (a screen row is 1 / 0.691 of a
// world unit of height). The first-person view is then drawn as the early 1990s' landscape renderers drew theirs:
// each screen column a ray over the height map, front to back, filling upward from the last row drawn. The objects
// come out as cut-outs facing the way the original camera looked, the trick the sprite games of that time used too.
// Nothing here touches the battle's state: walking is a view of a paused battle.
#include "battlemap/BattleMap.h"
#include "core/Station.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_log.h>
#include <SDL3/SDL_timer.h>

#include "core/Bmp.h"
#include "core/Raster3D.h"
#include "core/FileBytes.h"
#include "core/IsoObject.h"
#include "core/TexturePack.h"
#include "core/MenuLayout.h"
#include <fstream>
#include <cctype>
#include "frontend/Canvas.h"

namespace wow
{
    namespace
    {
        constexpr double Pi = 3.14159265358979323846;
        constexpr float HeightPerRow = 1.0f / 0.691f;     // the iso projection: a screen row is this much height
        // (round 547) the battle's own view's angle, down from level: its projection leaves out (0, 0.6913, 0.7071)
        const double GameTilt = std::atan2(1.0 + double(int32_t(0xB4B10D5Du)) / 4294967296.0, double(0x2C3E63FB) / 4294967296.0 * 4.0) * 180.0 / Pi;
        double Focal(double fov, int w) { return double(w) * 0.5 / std::tan(fov * Pi / 360.0); }
        uint32_t Mix(uint32_t a, uint32_t b, float t)
        {
            auto ch = [&](int s) { return uint32_t(float((a >> s) & 255) * (1 - t) + float((b >> s) & 255) * t) & 255; };
            return 0xFF000000u | ch(16) << 16 | ch(8) << 8 | ch(0);
        }
    }

    void BattleMap::SetWalkCamera(const std::string& line) { walk.camera = line; }

    void BattleMap::WalkToggle(bool orbit)
    {
        if (walk.on)
        {
            // (round 547) in 3D, back by a glide to the battle's own view of what's looked at (WalkUpdate ends it)
            if (setup.walkDrawing >= 1 && !walk.leaving)
            {
                GlideFromHere();
                walk.leaving = true;
                walk.entryX = float(walk.glideFrom.tx);      // (the battle's view to come back to: what's looked at)
                walk.entryY = float(walk.glideFrom.ty);
                return;
            }
            if (walk.leaving) return;
            walk.on = false; walk.fly = false; walk.orbit = false;
            walk.running = walk.watching = false; walk.ride = -1;
            SDL_Log("Walk about: back to the battle");
            return;
        }
        WalkCapture();
        walk.leaving = false;
        walk.running = walk.watching = false; walk.ride = -1;
        walk.effectPics.clear();
        walk.on = true;
        walk.orbit = false;
        // the camera: from the line given (WOWENGINE_WALK or SetWalkCamera), else over the middle of the view,
        // looking the way the original camera does (up the map)
        const int cx = scrollX + viewW / 2;
        const int cy = land.ScreenYToWorldY(cx, scrollY + viewH / 2);
        walk.x = float(cx);
        walk.y = float(cy + 300);
        walk.eye = 60;
        walk.angle = 270;
        walk.pitch = 0;
        std::string line = walk.camera.value_or("");
        if (line.empty()) if (const char* e = std::getenv("WOWENGINE_WALK")) line = e;
        if (!line.empty())
        {
            float v[6] = { walk.x, walk.y, walk.eye, walk.angle, walk.pitch, 0 };
            std::sscanf(line.c_str(), "%f,%f,%f,%f,%f,%f", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5]);
            walk.x = v[0]; walk.y = v[1]; walk.eye = v[2]; walk.angle = v[3]; walk.pitch = v[4]; walk.fly = v[5] != 0;
        }
        // (round 547) in 3D, in by a glide from the battle's own view round its middle
        if (setup.walkDrawing >= 1 && line.empty())
        {
            walk.glideFromOriginal = true;
            walk.entryX = float(cx);
            walk.entryY = float(cy);
            walk.glideLeft = walk.glideTotal = Walk::GlideUpdates;
        }
        SDL_Log("Walk about: at %.0f,%.0f, eye %.0f, facing %.0f (arrows or W/S to walk and turn, A/D to step aside, "
                "Page Up/Down to rise, +/- to look, O to fly, V to look down from above, F8 or Escape to go back)", double(walk.x), double(walk.y),
                double(walk.eye), double(walk.angle));
        if (orbit)
        {
            // (round 544) from above: round the middle of the view, the original's way and angle
            walk.orbit = true;
            walk.fx = float(cx);
            walk.fy = float(cy);
            // (round 547) the battle's own angle, things their size in it
            walk.dist = float(OriginalDist());
            walk.tilt = float(GameTilt);
            walk.angle = 270;
            if (!line.empty()) { walk.fx = walk.x; walk.fy = walk.y; }
            OrbitPlace();
            SDL_Log("Walk about, from above: round %.0f,%.0f (arrows or W/A/S/D to pan, Ctrl+Left/Right or Q/E to turn, "
                    "Ctrl+Up/Down to tilt, +/- or the wheel to come closer, Home the original's way, V on foot)",
                    double(walk.fx), double(walk.fy));
        }
    }

    double BattleMap::OriginalDist() const
    {
        // the distance along the ground at the game's angle where the 70 degree lens shows a world unit as the
        // battle does (a pixel of the land's view)
        return double(viewW) * 0.5 / std::tan(35.0 * Pi / 180.0) * std::cos(GameTilt * Pi / 180.0);
    }

    BattleMap::Walk::Pose BattleMap::OriginalPose(double x, double y, int pictureW) const
    {
        // the battle's view looks along (0, -0.691, -0.707) (what its projection leaves out): down at 45.65 degrees;
        // a narrow lens from far away is near enough its flat projection, at its size (the picture's pixels for the
        // land's view's, so its zoom too)
        Walk::Pose p;
        p.tx = x; p.ty = y;
        p.tz = walk.texW > 0 ? WalkGround(float(x), float(y)) : 0;
        p.yaw = 270;
        p.pitch = GameTilt;
        p.fov = 8;
        p.scale = double(pictureW) / double(std::max(1, viewW));
        return p;
    }

    float BattleMap::WalkGround(float x, float y) const
    {
        if (walk.texW <= 0 || walk.texH <= 0) return 0;
        const int i = std::clamp(int(x) / Walk::Step, 0, walk.texW - 1), j = std::clamp(int(y) / Walk::Step, 0, walk.texH - 1);
        return float(walk.height[size_t(j) * size_t(walk.texW) + size_t(i)]);
    }

    BattleMap::Walk::Pose BattleMap::CurrentPose(int W, int H) const
    {
        Walk::Pose p;
        p.yaw = walk.angle;
        p.fov = 70;
        const double focal = Focal(70, W);
        if (walk.orbit)
        {
            // round the point looked at, at the tilt, from the distance along the ground
            p.tx = walk.fx; p.ty = walk.fy; p.tz = WalkGround(walk.fx, walk.fy);
            p.pitch = walk.tilt;
            p.scale = focal / (double(walk.dist) / std::cos(double(walk.tilt) * Pi / 180.0));
            return p;
        }
        // on foot: the point 300 ahead of the eye
        p.pitch = -std::atan(double(walk.pitch) * double(H) / 480.0 / focal) * 180.0 / Pi;
        r3d::Camera c;
        c.yaw = p.yaw; c.pitch = p.pitch;
        double r[3], u[3], f[3];
        c.Axes(r, u, f);
        const double ez = WalkGround(walk.x, walk.y) + walk.eye;
        p.tx = walk.x + f[0] * 300; p.ty = walk.y + f[1] * 300; p.tz = ez + f[2] * 300;
        p.scale = focal / 300.0;
        return p;
    }

    r3d::Camera BattleMap::PoseCamera(const Walk::Pose& p, int W) const
    {
        r3d::Camera c;
        c.yaw = p.yaw; c.pitch = p.pitch; c.fov = p.fov;
        double r[3], u[3], f[3];
        c.Axes(r, u, f);
        const double dist = Focal(p.fov, W) / std::max(1e-6, p.scale);
        c.x = p.tx - f[0] * dist; c.y = p.ty - f[1] * dist; c.z = p.tz - f[2] * dist;
        return c;
    }

    // (round 547) V: on foot up to the view from above round the point ahead, or down onto the ground under the
    // point looked at, facing the same way; Home: the view from above back to the battle's own way and size. Gliding.
    void BattleMap::WalkSwitch()
    {
        GlideFromHere();
        if (!walk.orbit)
        {
            const double a = double(walk.angle) * Pi / 180.0;
            walk.fx = walk.x + float(std::cos(a)) * 300.0f;
            walk.fy = walk.y + float(std::sin(a)) * 300.0f;
            walk.orbit = true; walk.fly = false; walk.dist = float(OriginalDist()); walk.tilt = float(GameTilt);
            OrbitPlace();
            return;
        }
        // on foot a little short of the point, looking at it
        const double a = double(walk.angle) * Pi / 180.0;
        walk.orbit = false;
        walk.x = walk.fx - float(std::cos(a)) * 300.0f;
        walk.y = walk.fy - float(std::sin(a)) * 300.0f;
        walk.eye = 60;
        walk.pitch = 0;
    }

    void BattleMap::OrbitHome()
    {
        GlideFromHere();
        walk.angle = 270; walk.tilt = float(GameTilt); walk.dist = float(OriginalDist());
        OrbitPlace();
    }

    BattleMap::Walk::Pose BattleMap::ViewPose(int W, int H) const
    {
        // (round 547) the pose: the walk's or the view from above's, or a glide between it and the last one (or the
        // battle's own view); the glide eased in and out, the size blended by its ratio, the turn the short way
        Walk::Pose pose = walk.leaving ? OriginalPose(walk.entryX, walk.entryY, W) : CurrentPose(W, H);
        const bool gliding = walk.glideLeft > 0 && walk.glideTotal > 0;
        if (gliding)
        {
            const Walk::Pose from = walk.glideFromOriginal ? OriginalPose(walk.entryX, walk.entryY, W) : walk.glideFrom;
            double t = 1.0 - double(walk.glideLeft) / double(walk.glideTotal);
            t = t * t * (3 - 2 * t);
            Walk::Pose b = pose;
            auto mix = [&](double a, double c) { return a + (c - a) * t; };
            pose.tx = mix(from.tx, b.tx); pose.ty = mix(from.ty, b.ty); pose.tz = mix(from.tz, b.tz);
            double turn = std::fmod(b.yaw - from.yaw + 540.0, 360.0) - 180.0;
            pose.yaw = from.yaw + turn * t;
            pose.pitch = mix(from.pitch, b.pitch);
            pose.fov = std::atan(mix(std::tan(from.fov * Pi / 360.0), std::tan(b.fov * Pi / 360.0))) * 360.0 / Pi;
            pose.scale = std::exp(mix(std::log(from.scale), std::log(b.scale)));
        }
        return pose;
    }

    void BattleMap::GlideFromHere()
    {
        walk.glideFrom = ViewPose(walk.lastW > 0 ? walk.lastW : viewW, walk.lastH > 0 ? walk.lastH : viewH);
        walk.glideFromOriginal = false;
        walk.glideLeft = walk.glideTotal = Walk::GlideUpdates;
    }

    void BattleMap::OrbitPan(float forward, float side)
    {
        const double a = double(walk.angle) * Pi / 180.0;
        const float k = walk.dist / 700.0f * 24.0f;     // (farther out, faster)
        walk.fx += float((std::cos(a) * forward - std::sin(a) * side) * k);
        walk.fy += float((std::sin(a) * forward + std::cos(a) * side) * k);
        OrbitPlace();
    }

    void BattleMap::OrbitPlace()
    {
        const float w = float(walk.texW * Walk::Step), h = float(walk.texH * Walk::Step);
        walk.fx = std::clamp(walk.fx, 0.0f, std::max(0.0f, w - 1));
        walk.fy = std::clamp(walk.fy, 0.0f, std::max(0.0f, h - 1));
        walk.dist = std::clamp(walk.dist, 60.0f, 2400.0f);
        walk.tilt = std::clamp(walk.tilt, 10.0f, 70.0f);
        const double a = double(walk.angle) * Pi / 180.0;
        walk.x = walk.fx - float(std::cos(a)) * walk.dist;
        walk.y = walk.fy - float(std::sin(a)) * walk.dist;
        // the eye's height over the ground below it: the tilt's rise over the point looked at
        auto at = [&](float x, float y) {
            if (walk.texW <= 0 || walk.texH <= 0) return 0.0f;
            const int i = std::clamp(int(x) / Walk::Step, 0, walk.texW - 1), j = std::clamp(int(y) / Walk::Step, 0, walk.texH - 1);
            return float(walk.height[size_t(j) * size_t(walk.texW) + size_t(i)]);
        };
        const float camZ = at(walk.fx, walk.fy) + walk.dist * float(std::tan(double(walk.tilt) * Pi / 180.0));
        walk.eye = std::max(8.0f, camZ - at(walk.x, walk.y));
    }

    void BattleMap::WalkCapture()
    {
        const int pw = land.WorldWidth(), ph = land.WorldHeight();
        if (pw <= 0 || ph <= 0) return;
        std::vector<uint32_t> full(size_t(pw) * size_t(ph)), bare(full.size());
        const int keepX = scrollX, keepY = scrollY;
        // (update 341, the review) drawing steps the guns' beam and flash counters (their look only): kept, so the
        // battle looks after the pictures as it would have without them
        std::vector<std::pair<float, int>> gunLook;
        for (const Unit& u : units) for (const Gun& g : u.guns) gunLook.push_back({ g.beamPhase, g.flashFrame });
        const bool keepFog = fog.enabled;
        fog.enabled = false;            // (the whole field shown: walking is a look, not a scout)
        capturing = true;
        // the pictures drawn a view at a time, as the game draws them, and laid side by side
        const int tw = std::max(64, viewW), th = std::max(64, viewH);
        std::vector<uint32_t> tile(size_t(tw) * size_t(th));
        for (int pass = 0; pass < 2; pass++)
        {
            captureGroundOnly = pass == 0;
            std::vector<uint32_t>& into = pass == 0 ? bare : full;
            for (int y = 0; y < ph; y += th)
                for (int x = 0; x < pw; x += tw)
                {
                    scrollX = x; scrollY = y;
                    Canvas c(tile.data(), tw, th, res);
                    DrawLand(c);
                    for (int j = 0; j < th && y + j < ph; j++)
                        std::copy_n(&tile[size_t(j) * size_t(tw)], std::min(tw, pw - x), &into[size_t(y + j) * size_t(pw) + size_t(x)]);
                }
        }
        capturing = captureGroundOnly = false;
        // (update 337, a developer's) WOWENGINE_WALK_DUMP=<file.bmp>: the whole battlefield as drawn, saved, for checking
        // what stands at the map's edges (the retreat arrows) without scrolling to each
        if (const char* dump = std::getenv("WOWENGINE_WALK_DUMP"); dump && *dump)
        {
            std::vector<uint32_t> copy(full.size());
            for (size_t i = 0; i < full.size(); i++) copy[i] = full[i] | 0xFF000000u;
            WriteBmp(dump, copy.data(), pw, ph);
            SDL_Log("Walk about: the battlefield saved to %s", dump);
        }
        scrollX = keepX; scrollY = keepY;
        {
            size_t k = 0;
            for (const Unit& u : units) for (const Gun& g : u.guns) if (k < gunLook.size()) { g.beamPhase = gunLook[k].first; g.flashFrame = gunLook[k].second; k++; }
        }
        fog.enabled = keepFog;

        // the ground: each texel's height and its colour where the ground picture shows that point
        const int step = Walk::Step;
        const int depth = int((int64_t(land.Height() - 1) * land.Cell()) >> 16);
        walk.texW = pw / step;
        walk.texH = std::max(1, depth / step);
        const size_t n = size_t(walk.texW) * size_t(walk.texH);
        walk.ground.assign(n, 0xFF000000u);
        walk.height.assign(n, 0);
        walk.spanAt.assign(n, -1);
        walk.spans.clear();
        for (int j = 0; j < walk.texH; j++)
            for (int i = 0; i < walk.texW; i++)
            {
                const int wx = i * step, wy = j * step;
                const int h = land.HeightAt(wx, wy);
                const int sy = land.ProjectY(wy, h);
                const size_t k = size_t(j) * size_t(walk.texW) + size_t(i);
                walk.height[k] = int16_t(std::clamp(h, -32000, 32000));
                if (sy >= 0 && sy < ph && wx < pw) walk.ground[k] = bare[size_t(sy) * size_t(pw) + size_t(wx)] | 0xFF000000u;
            }
        // what stands: the pixels that differ from the ground picture, in connected pieces (an object, or objects
        // that touch); each piece stood up on one line of the ground, where its lowest pixel meets it, as a flat
        // cut-out (the sprite games' trick), each of its columns stacked bottom up from there
        const size_t total = size_t(pw) * size_t(ph);
        std::vector<int32_t> piece(total, -1);
        std::vector<int> pieceBottom;
        auto differs = [&](size_t at) { return ((full[at] ^ bare[at]) & 0xFFFFFF) != 0; };
        std::vector<size_t> stack;
        for (size_t at = 0; at < total; at++)
        {
            if (piece[at] >= 0 || !differs(at)) continue;
            const int32_t id = int32_t(pieceBottom.size());
            int bottom = 0;
            stack.push_back(at);
            piece[at] = id;
            while (!stack.empty())
            {
                const size_t p = stack.back();
                stack.pop_back();
                const int x = int(p % size_t(pw)), y = int(p / size_t(pw));
                bottom = std::max(bottom, y);
                const size_t next[4] = { x > 0 ? p - 1 : p, x + 1 < pw ? p + 1 : p, y > 0 ? p - size_t(pw) : p, y + 1 < ph ? p + size_t(pw) : p };
                for (size_t q : next)
                    if (q != p && piece[q] < 0 && differs(q)) { piece[q] = id; stack.push_back(q); }
            }
            pieceBottom.push_back(bottom);
        }
        for (int sx = 0; sx < pw; sx++)
        {
            int sy = ph - 1;
            while (sy >= 0)
            {
                const int32_t id = piece[size_t(sy) * size_t(pw) + size_t(sx)];
                if (id < 0) { sy--; continue; }
                const int bottom = sy;
                while (sy >= 0 && piece[size_t(sy) * size_t(pw) + size_t(sx)] == id) sy--;
                const int top = sy + 1;
                // (round 544) each column stands where it meets the ground, its own lowest pixel: a building's two
                // faces stand along its footprint's front edges, and things that touch (a base and its trees) no
                // longer stand together on the lowest line of them all (round 326 stood a piece on its lowest row)
                const int line = bottom;
                const int wy = land.ScreenYToWorldY(sx, line);
                const int i = sx / step, j = wy / step;
                if (i < 0 || j < 0 || i >= walk.texW || j >= walk.texH) continue;
                WalkSpan span;
                span.base = walk.height[size_t(j) * size_t(walk.texW) + size_t(i)];
                for (int y = line; y > bottom; y--) span.colours.push_back(0);     // (clear below this column's run)
                for (int y = bottom; y >= top; y--) span.colours.push_back(full[size_t(y) * size_t(pw) + size_t(sx)] | 0xFF000000u);
                for (int dj = 0; dj <= 1; dj++)
                {
                    if (j - dj < 0) continue;
                    const size_t k = size_t(j - dj) * size_t(walk.texW) + size_t(i);
                    int32_t& at = walk.spanAt[k];
                    if (at >= 0 && walk.spans[size_t(at)].colours.size() >= span.colours.size()) continue;
                    if (at < 0) { at = int32_t(walk.spans.size()); walk.spans.push_back(span); }
                    else walk.spans[size_t(at)] = span;
                }
            }
        }
        SDL_Log("Walk about: the field drawn (%d x %d), %d x %d texels, %zu standing columns", pw, ph, walk.texW, walk.texH, walk.spans.size());
        walk.sprites.clear();
        walk.faces.clear();
        walk.levels.clear();
        walk.iobMeshes.clear();
        walk.frame.clear();
        if (setup.walkDrawing >= 1) WalkSprites();
    }

    void BattleMap::CaptureAlone(int ux, int uy, int w, int h, std::vector<uint32_t>& full, std::vector<uint32_t>& bare)
    {
        const int keepX = scrollX, keepY = scrollY;
        const bool keepFog = fog.enabled;
        fog.enabled = false;
        capturing = true;
        const int sy = land.ProjectY(uy, land.HeightAt(ux, uy));
        // the object's point at (w / 2, h * 2 / 3) of the box, as CaptureBox puts it
        scrollX = ux - w / 2;
        scrollY = sy - h * 2 / 3;
        full.assign(size_t(w) * size_t(h), 0);
        bare.assign(full.size(), 0);
        for (int pass = 0; pass < 2; pass++)
        {
            captureGroundOnly = pass == 0;
            Canvas c((pass == 0 ? bare : full).data(), w, h, res);
            DrawLand(c);
        }
        capturing = captureGroundOnly = false;
        fog.enabled = keepFog;
        scrollX = keepX; scrollY = keepY;
    }

    // (round 545) each standing thing drawn alone, as the battle draws it, and kept as a picture: what differs from
    // the ground's own picture, less its shadow (a pixel the ground's own, only darker), cropped to what's left
    // a standing thing's picture: the pixels drawn alone that differ from the ground's (shadows left out), cropped,
    // its point at (BoxW / 2, BoxH * 2 / 3) of the box
    void BattleMap::WalkKeep(float x, float y, const std::vector<uint32_t>& full, const std::vector<uint32_t>& bare)
    {
        constexpr int BoxW = Walk::BoxW, BoxH = Walk::BoxH;
        Walk::Sprite sp;
        int x0 = BoxW, y0 = BoxH, x1 = -1, y1 = -1;
        std::vector<uint32_t> px(full.size(), 0);
        for (int j = 0; j < BoxH; j++)
            for (int i = 0; i < BoxW; i++)
            {
                const size_t at = size_t(j) * BoxW + size_t(i);
                const uint32_t f = full[at] & 0xFFFFFF, b = bare[at] & 0xFFFFFF;
                if (f == b) continue;
                // a shadow: each channel the ground's, scaled down alike
                const int fr = int(f >> 16), fg = int((f >> 8) & 255), fb = int(f & 255);
                const int br = int(b >> 16), bg = int((b >> 8) & 255), bb = int(b & 255);
                if (fr <= br && fg <= bg && fb <= bb && br + bg + bb > 30)
                {
                    const double k = double(fr + fg + fb) / double(br + bg + bb);
                    const bool alike = std::abs(fr - br * k) < 10 && std::abs(fg - bg * k) < 10 && std::abs(fb - bb * k) < 10;
                    if (alike && k > 0.25 && k < 0.97) continue;
                }
                px[at] = 0xFF000000u | f;
                x0 = std::min(x0, i); x1 = std::max(x1, i); y0 = std::min(y0, j); y1 = std::max(y1, j);
            }
        if (x1 < 0) return;
        sp.w = x1 - x0 + 1; sp.h = y1 - y0 + 1;
        sp.ax = BoxW / 2 - x0; sp.ay = BoxH * 2 / 3 - y0;
        sp.px.resize(size_t(sp.w) * size_t(sp.h));
        for (int j = 0; j < sp.h; j++)
            std::copy_n(&px[size_t(y0 + j) * BoxW + size_t(x0)], sp.w, &sp.px[size_t(j) * size_t(sp.w)]);
        sp.x = x; sp.y = y;
        sp.z = float(land.HeightAt(int(x), int(y)));
        walk.sprites.push_back(std::move(sp));
    }

    void BattleMap::WalkSprites()
    {
        std::vector<uint32_t> full, bare;
        walk.pictures.clear();
        // (round 548) the props first, kept while the battle runs; then the units, made again each update
        WalkProps(full, bare);
        walk.staticSprites = walk.sprites.size();
        walk.staticFaces = walk.faces.size();
        walk.propsAlive = 0;
        for (const Prop& p : props) walk.propsAlive += p.alive;
        WalkUnits(full, bare);
        int fitted = 0, given = 0;
        for (const auto& [k, m] : walk.iobMeshes) { fitted += m.ok && m.scale != 1; given += m.ok && m.scale == 1; }
        SDL_Log("Walk about: %zu standing things drawn as pictures for the 3D view, %zu model faces; "
                "%zu building models, %d as meshes fitted to their pictures, %d from the texture pack's OBJs",
                walk.sprites.size(), walk.faces.size(), walk.iobMeshes.size(), fitted, given);
    }

    void BattleMap::WalkUnits(std::vector<uint32_t>& full, std::vector<uint32_t>& bare)
    {
        for (size_t i = 0; i < units.size(); i++)
        {
            const Unit& u = units[i];
            if (!u.started || u.hidden || u.under) continue;
            if (setup.walkDrawing == 2 && u.wof) { WalkModels(int(i)); continue; }
            if (setup.walkDrawing >= 3)
            {
                // (round 547) every part a model (its WOF, or a building's mesh that fits), else its picture
                bool any = false, all = true;
                for (const ViewObject& o : objects)
                {
                    if (o.unit != int(i)) continue;
                    if (o.wof) any |= !o.wof->Shadow();
                    else if (o.model) { any = true; const IobMesh* m = WalkIobMesh(o.model); all = all && m && m->ok; }
                }
                if (any && all)
                {
                    WalkModels(int(i));
                    const size_t had = walk.faces.size();
                    for (const ViewObject& o : objects) if (o.unit == int(i) && o.model) WalkIob(o);
                    for (size_t k = had; k < walk.faces.size(); k++) walk.faces[k].unit = int(i);
                    continue;
                }
            }
            walk.pictures["unit type " + std::to_string(u.type)]++;
            captureUnit = int(i);
            CaptureAlone(int(u.x), int(u.y), Walk::BoxW, Walk::BoxH, full, bare);
            captureUnit = -1;
            const size_t had = walk.sprites.size();
            WalkKeep(u.x, u.y, full, bare);
            if (walk.sprites.size() > had) walk.sprites.back().unit = int(i);
        }
    }

    void BattleMap::WalkProps(std::vector<uint32_t>& full, std::vector<uint32_t>& bare)
    {
        std::vector<const ViewObject*> propObject(props.size(), nullptr);
        for (const ViewObject& o : objects)
            if (o.prop >= 0 && size_t(o.prop) < props.size() && o.model && !propObject[size_t(o.prop)]) propObject[size_t(o.prop)] = &o;
        for (size_t i = 0; i < props.size(); i++)
        {
            const Prop& p = props[i];
            if (!p.alive) continue;
            // (round 547) a building or a piece of scenery as its mesh, where its model has one
            if (setup.walkDrawing >= 3 && propObject[i] && WalkIob(*propObject[i])) continue;
            {
                std::string name = "scenery type " + std::to_string(p.type);
                if (propObject[i] && propObject[i]->model)
                    for (const auto& [k, m] : models) if (&m == propObject[i]->model) { if (const GType* gt = res.FindGType(k & ~OtherModelKey)) name = gt->file; break; }
                if (p.tree) name += " (a tree)";
                walk.pictures[name]++;
            }
            captureOneProp = int(i);
            CaptureAlone(int(p.x), int(p.y), Walk::BoxW, Walk::BoxH, full, bare);
            captureOneProp = -1;
            WalkKeep(p.x, p.y, full, bare);
        }
    }

    // (round 548) the flying objects (bursts, smoke, shells) as pictures standing in the air where they are, each its
    // sprite's frame through its colours as the battle draws it; the see-through ones (the bursts and smoke, the
    // battle's 50% blend) drawn half over what's behind them, after everything solid
    void BattleMap::WalkEffects()
    {
        for (const ViewObject& o : objects)
        {
            if (!o.sprite || o.effect < 0 || size_t(o.effect) >= effects.size()) continue;
            const Effect& e = effects[size_t(o.effect)];
            if (!e.alive) continue;
            const int frame = e.counter >> 8;
            const IndexedImage* image = res.GetFrame(o.sprite, frame);
            const GType* g = res.FindGType(o.sprite);
            const ShadeTable* shade = ShadeFor(o);
            if (!image || !g || !shade || image->width <= 0 || image->height <= 0) continue;
            int level = o.level >= 0 ? o.level : 0;
            if (o.level < 0)
                if (auto et = setup.units->find(e.type); et != setup.units->end()) level = (et->second.fieldA1 & 0xFFFF) >> 2;
            level = std::clamp(level, 0, std::max(0, shade->Levels() - 1));
            const uint32_t* colours = shade->Level(level);
            const bool seeThrough = e.kind == EffectKind::Animated || e.kind == EffectKind::Smoke;
            auto key = std::make_tuple(o.sprite, frame, colours, seeThrough);
            auto pic = walk.effectPics.find(key);
            if (pic == walk.effectPics.end())
            {
                Walk::Sprite sp;
                sp.w = image->width; sp.h = image->height;
                sp.ax = g->hotX; sp.ay = g->hotY;
                sp.px.assign(size_t(sp.w) * size_t(sp.h), 0);
                for (int y = 0; y < sp.h; y++)
                    for (int x = 0; x < sp.w; x++)
                    {
                        const uint8_t c = image->pixels[size_t(y) * size_t(sp.w) + size_t(x)];
                        if (c == 0) continue;
                        sp.px[size_t(y) * size_t(sp.w) + size_t(x)] = 0xFF000000u | (colours[c] & 0xFFFFFF);
                    }
                sp.half = seeThrough;
                pic = walk.effectPics.emplace(key, std::move(sp)).first;
            }
            Walk::Sprite sp = pic->second;
            sp.x = e.x; sp.y = e.y;
            sp.z = float(land.HeightAt(int(e.x), int(e.y))) + e.lift;
            walk.sprites.push_back(std::move(sp));
        }
    }

    // (round 548) the battle moved on an update: the units and effects made again, the props kept unless one went
    void BattleMap::WalkRefresh()
    {
        int alive = 0;
        for (const Prop& p : props) alive += p.alive;
        if (alive != walk.propsAlive)
        {
            walk.sprites.clear();
            walk.faces.clear();
            WalkSprites();
        }
        else
        {
            for (auto it = walk.pictures.begin(); it != walk.pictures.end();)
                it = it->first.rfind("unit type ", 0) == 0 ? walk.pictures.erase(it) : std::next(it);
            walk.sprites.resize(walk.staticSprites);
            walk.faces.resize(walk.staticFaces);
            std::vector<uint32_t> full, bare;
            WalkUnits(full, bare);
        }
        WalkEffects();
        walk.frame.clear();
    }

    void BattleMap::WalkRun(bool on)
    {
        if (walk.running == on) return;
        walk.running = on;
        if (on) WalkRefresh();
        SDL_Log(on ? "Walk about: the battle runs (P to pause it)" : "Walk about: the battle paused (P to run it)");
    }

    // (round 548, V034-PLAN.md 4.2) the level viewer's checklist: what the 3D view still draws as a picture tinted
    // red, the buildings' made-up backs blue (mirrored) and purple (walls), the texture pack's models green; the list of
    // what's a picture, by name, in WoWEngine.log
    void BattleMap::WalkMissing()
    {
        walk.missing = !walk.missing;
        walk.frame.clear();
        if (!walk.missing) { SDL_Log("Walk about: what's missing no longer shown"); return; }
        int sprites = 0, pack = 0, own = 0;
        for (const Walk::Sprite& sp : walk.sprites) sprites += !sp.half;
        for (const Walk::ModelFace& m : walk.faces) { own += m.kind == 0; pack += m.kind == 3; }
        SDL_Log("Walk about, what's missing (L): %d standing pictures (red), %d model faces, %d faces from the texture "
                "pack (green)", sprites, own, pack);
        for (const auto& [name, n] : walk.pictures) SDL_Log("  a picture: %s x %d", name.c_str(), n);
    }

    void BattleMap::WalkWatching(bool on)
    {
        walk.watching = on && walk.orbit;
        if (walk.watching) WalkRun(true);
        SDL_Log(walk.watching ? "Walk about: watching, the view following the fighting (C to stop, Home back)" : "Walk about: watching stopped");
    }

    bool BattleMap::WalkPick(int px, int py, double& wx, double& wy, int* unit, bool groundOnly) const
    {
        if (unit) *unit = -1;
        const int W = walk.lastW, H = walk.lastH;
        if (W <= 0 || H <= 0 || walk.texW <= 0) return false;
        // (round 550) the camera as it is now (riding, it moves with the unit between frames drawn)
        const r3d::Camera cam = PoseCamera(ViewPose(W, H), W);
        // a unit under the mouse: the nearest whose middle (its point, a little up) is within its size on the screen
        double r[3], u[3], f[3];
        cam.Axes(r, u, f);
        double best = 1e300;
        for (size_t i = 0; i < units.size() && !groundOnly; i++)
        {
            const Unit& un = units[i];
            if (!un.started || un.hidden || un.under || int(i) == walk.ride) continue;
            const double z = land.HeightAt(int(un.x), int(un.y));
            const double half = std::max(12, Selectable(un));
            double sx, sy, d, ex, ey, ed;
            if (!cam.Project(un.x, un.y, z + half * 0.5, W, H, sx, sy, d)) continue;
            if (!cam.Project(un.x + r[0] * half, un.y + r[1] * half, z + half * 0.5 + r[2] * half, W, H, ex, ey, ed)) continue;
            const double reach = std::max(6.0, std::hypot(ex - sx, ey - sy));
            const double off = std::hypot(px - sx, py - sy);
            if (off <= reach && off / reach < best) { best = off / reach; wx = un.x; wy = un.y; if (unit) *unit = int(i); }
        }
        if (best < 1e300) return true;
        // else along the ray from the eye through the pixel to the ground
        const double focal = Focal(cam.fov, W);
        const double ax = (px + 0.5 - W * 0.5) / focal, ay = -(py + 0.5 - H * 0.5) / focal;
        double dir[3] = { f[0] + r[0] * ax + u[0] * ay, f[1] + r[1] * ax + u[1] * ay, f[2] + r[2] * ax + u[2] * ay };
        const double len = std::sqrt(dir[0] * dir[0] + dir[1] * dir[1] + dir[2] * dir[2]);
        for (double& c : dir) c /= len;
        const double maxX = walk.texW * Walk::Step - 1, maxY = walk.texH * Walk::Step - 1;
        double prev = 0;
        for (double t = 4; t < 20000; t += 6)
        {
            const double x = cam.x + dir[0] * t, y = cam.y + dir[1] * t, z = cam.z + dir[2] * t;
            if (x < 0 || y < 0 || x > maxX || y > maxY) { if (dir[2] >= 0) break; prev = t; continue; }
            if (z <= land.HeightAt(int(x), int(y)))
            {
                // (the crossing found between the last two steps)
                double lo = prev, hi = t;
                for (int k = 0; k < 8; k++)
                {
                    const double m = (lo + hi) * 0.5;
                    const double mx = cam.x + dir[0] * m, my = cam.y + dir[1] * m, mz = cam.z + dir[2] * m;
                    (mz <= land.HeightAt(int(std::clamp(mx, 0.0, maxX)), int(std::clamp(my, 0.0, maxY))) ? hi : lo) = m;
                }
                wx = std::clamp(cam.x + dir[0] * hi, 0.0, maxX);
                wy = std::clamp(cam.y + dir[1] * hi, 0.0, maxY);
                return true;
            }
            prev = t;
        }
        return false;
    }

    bool BattleMap::WalkMouse(int& px, int& py, bool press, bool groundOnly)
    {
        double wx = 0, wy = 0;
        if (!WalkPick(px, py, wx, wy, nullptr, groundOnly)) return false;
        const int sy = land.ProjectY(int(wy), land.HeightAt(int(wx), int(wy)));
        if (press) ScrollTo(int(wx) - viewW / 2, sy - viewH / 2);
        const int vx = int(wx) - scrollX, vy = sy - scrollY;
        px = int(int64_t(vx) * picW / std::max(1, viewW));
        py = int(int64_t(vy) * picH / std::max(1, viewH));
        return true;
    }

    // (round 548) the player's selected units marked in the 3D view as the battle marks them: the four corners round
    // each (sized as it's seen there) and its health bar under them
    void BattleMap::DrawWalkMarks(Canvas& canvas) const
    {
        const int W = canvas.Width(), H = canvas.Height();
        // (round 549, 4.6) riding a Martian machine: the Martian HUD's frame round the view (HUD-UL ... BR.spr,
        // graphics 0x62-0x67: in the game's files, drawn by nothing in the PC game; docs/ARTWORK.md), and the ridden
        // unit's health under the sight
        if (walk.ride >= 0 && size_t(walk.ride) < units.size() && walk.glideLeft == 0)
        {
            const Unit& me = units[size_t(walk.ride)];
            const bool martian = Own(me.players) ? !setup.human : setup.human;
            if (martian)
            {
                // (round 549, the owner: "the corners are different as are the two mid way part ones, almost as if
                // the first person hud could have multiple arrangements") the corners are two pairs: the long sweeps
                // (UL 0x62, BR 0x67) and the hooks (UR 0x64, BL 0x65); H goes through the arrangements
                // (round 549, the owner, after: "you should use the same corner piece as all four corners for four
                // possible main variants as they are all unique so they mirror to some extent but there are more
                // possible variants such as rotation") 0 each piece where its name puts it; 1-4 one corner piece
                // (UL, UR, BL, BR) mirrored into all four corners; 5-8 the same turned a quarter (its long side down
                // the screen's side)
                enum { UL = 0x62, UM = 0x63, UR = 0x64, BL = 0x65, BM = 0x66, BR = 0x67 };
                static constexpr int corner[4] = { UL, UR, BL, BR };
                const int layout = walk.hudLayout;
                for (int c = 0; c < 4; c++)
                {
                    const int g = layout == 0 ? corner[c] : corner[(layout - 1) % 4];
                    DrawHudPiece(canvas, g, c & 1, c >> 1, layout >= 5, 1, W / 2, H / 2);
                }
                DrawHudPiece(canvas, UM, 2, 0, false, 1, W / 2, 0);
                DrawHudPiece(canvas, BM, 2, 1, false, 1, W / 2, H);
                // (the owner: "duplicate the ones in the middle of the screen as cursors at the centre by doubling
                // them", then: "you also have the reticle ones the wrong way around") the sight: the bottom middle
                // piece above the middle, the top one below it, at their size or doubled
                if (walk.hudSight > 0)
                {
                    const int k = walk.hudSight;
                    DrawHudPiece(canvas, BM, 2, 1, false, k, W / 2, H / 2 - 2);
                    DrawHudPiece(canvas, UM, 2, 0, false, k, W / 2, H / 2 + 2);
                }
            }
            if (const Sprite* bar = res.GetSprite(7))
            {
                const int frames = bar->FrameCount();
                const int max = MaxHealth(me.type, me.players);
                const float damage = 1.0f - (max > 0 ? float(me.health) / float(max) : 1.0f);
                canvas.DrawSprite(7, std::clamp(int(float(frames) * damage), 0, std::max(0, frames - 1)), W / 2, H - 72);
            }
            // (round 587) the seat as tuned (Ctrl with the riding keys), for a few seconds: what RideCameras.ini now holds
            if (SDL_GetTicks() < walk.tuneUntil)
                if (const Font* font = res.GetFont(0x72))
                {
                    const ridecam::Seat& s = walk.seat;
                    char line[256];
                    if (walk.rideThird)
                        std::snprintf(line, sizeof line, "%s 0x%X: behind %g, above %g%s", RideTypeName(me.type).c_str(), unsigned(me.type),
                                      std::round(double(walk.rideBack)), s.above, setup.rideCamerasOwn ? "  (RideCameras.ini)" : "  (a mod's: not kept)");
                    else
                        std::snprintf(line, sizeof line, "%s 0x%X: height %s (%g), forward %s (%g), side %g, pitch %g, model %d%s",
                                      RideTypeName(me.type).c_str(), unsigned(me.type), s.height.Text().c_str(), std::round(s.height.Resolve(walk.seatH)),
                                      s.forward.Text().c_str(), std::round(s.forward.Resolve(walk.seatF)), s.side, s.pitch, int(s.model),
                                      setup.rideCamerasOwn ? "  (RideCameras.ini)" : "  (a mod's: not kept)");
                    const int th = font->Height() + 4;
                    uint32_t* px = canvas.Pixels();
                    for (int y = 4; y < 4 + th && y < H; y++)
                        for (int x = 0; x < W; x++)
                        {
                            uint32_t& c = px[size_t(y) * size_t(W) + size_t(x)];
                            c = (c & 0xFF000000u) | (((c >> 16 & 0xFF) / 4) << 16) | (((c >> 8 & 0xFF) / 4) << 8) | ((c & 0xFF) / 4);
                        }
                    canvas.DrawString(0x72, line, { 4, 6, W - 8, th }, TextCentreX, 0);
                }
        }
        const r3d::Camera cam = PoseCamera(walk.lastPose, W);
        double r[3], u[3], f[3];
        cam.Axes(r, u, f);
        // (round 550, 4.3) the placement tool in the 3D view: its footprint on the ground, green where it can go and
        // red where not (a fence's or wall's line from its anchor), as the battle's outline
        if (tool)
        {
            uint32_t* out = canvas.Pixels();
            auto line3 = [&](double x0, double y0, double x1, double y1, uint32_t colour) {
                const int n = std::max(2, int(std::hypot(x1 - x0, y1 - y0) / 4));
                double lx = 0, ly = 0;
                bool have = false;
                for (int k = 0; k <= n; k++)
                {
                    const double t = double(k) / n, wx = x0 + (x1 - x0) * t, wy = y0 + (y1 - y0) * t;
                    double sx, sy, d;
                    if (!cam.Project(wx, wy, double(WalkGround(float(wx), float(wy))) + 1.5, W, H, sx, sy, d)) { have = false; continue; }
                    if (have)
                    {
                        const int m = std::max(1, int(std::max(std::abs(sx - lx), std::abs(sy - ly))));
                        for (int q = 0; q <= m; q++)
                        {
                            const int ix = int(lx + (sx - lx) * q / m), iy = int(ly + (sy - ly) * q / m);
                            for (int oy = 0; oy < 2; oy++)
                                if (ix >= 0 && ix < W && iy + oy >= 0 && iy + oy < H) out[size_t(iy + oy) * size_t(W) + size_t(ix)] = colour;
                        }
                    }
                    lx = sx; ly = sy; have = true;
                }
            };
            const PlaceTool& t = *tool;
            const uint32_t green = 0xFF20E020u, red = 0xFFE02020u;
            const double h = t.size * 0.5;
            const uint32_t c = (t.mode == 4 || t.scenery ? t.ok : t.endOk) ? green : red;
            line3(t.cx - h, t.cy - h, t.cx + h, t.cy - h, c);
            line3(t.cx + h, t.cy - h, t.cx + h, t.cy + h, c);
            line3(t.cx + h, t.cy + h, t.cx - h, t.cy + h, c);
            line3(t.cx - h, t.cy + h, t.cx - h, t.cy - h, c);
            if (t.mode != 4 && !t.scenery && t.presses % 2 == 1) line3(t.ax, t.ay, t.cx, t.cy, t.lineOk ? green : red);
        }
        for (const Unit& un : units)
        {
            if (!un.started || un.hidden || un.under) continue;
            if ((!Mine(un) && !setup.mat) || un.group < 0 || size_t(un.group) >= selected.size() || !selected[size_t(un.group)]) continue;
            const double z = land.HeightAt(int(un.x), int(un.y));
            const double half = std::max(12, Selectable(un));
            double sx, sy, d, ex, ey, ed;
            if (!cam.Project(un.x, un.y, z + half * 0.5, W, H, sx, sy, d)) continue;
            if (!cam.Project(un.x + r[0] * half, un.y + r[1] * half, z + half * 0.5 + r[2] * half, W, H, ex, ey, ed)) continue;
            const int h = std::max(10, int(std::hypot(ex - sx, ey - sy)));
            const int l = int(sx) - h, t = int(sy) - h, rr = int(sx) + h, b = int(sy) + h;
            canvas.DrawSprite(5, 0, l + 8, t + 8);
            canvas.DrawSprite(5, 1, rr - 8, t + 8);
            canvas.DrawSprite(5, 2, l + 8, b - 8);
            canvas.DrawSprite(5, 3, rr - 8, b - 8);
            if (const Sprite* bar = res.GetSprite(7))
            {
                const int frames = bar->FrameCount();
                const int max = MaxHealth(un.type, un.players);
                const float damage = 1.0f - (max > 0 ? float(un.health) / float(max) : 1.0f);
                canvas.DrawSprite(7, std::clamp(int(float(frames) * damage), 0, std::max(0, frames - 1)), (l + rr) / 2, b - 8);
            }
        }
    }

    // (round 549, V034-PLAN.md 4.6, the owner: "making it so that you can take control of individual or lead units in
    // a first person way, such as martian tripods") riding a unit: the camera in it at its model's top, the battle
    // running; the keys drive it (its group's move order given toward where the view looks) and fire (an attack on
    // the unit in the sight, else force fire on the ground there), all through the battle's own orders
    // (round 549) one of the Martian HUD's pieces (its first frame) into a corner of the screen: cx 0 left, 1 right, 2
    // its middle at x; cy 0 its top at y, 1 its bottom at y (a corner: x, y unused, the screen's own corner). Each
    // piece is drawn for its own corner (UL top left, BR bottom right ...): it's mirrored to the corner asked for,
    // turned a quarter first if `turn` (across its corner's diagonal), and drawn `scale` times its size
    void BattleMap::DrawHudPiece(Canvas& canvas, int gtype, int cx, int cy, bool turn, int scale, int x, int y) const
    {
        const Sprite* sp = res.GetSprite(gtype);
        if (!sp) return;
        const IndexedImage img = sp->Decode(0);
        const int w = img.width, h = img.height;
        if (w <= 0 || h <= 0) return;
        std::vector<uint32_t> pic(size_t(w) * size_t(h), 0);
        Canvas small(pic.data(), w, h, res);
        small.DrawSprite(gtype, 0, 0, 0);
        // its own corner: the middle ones (UM 0x63, BM 0x66) sit on the top and bottom edges
        const bool ownRight = gtype == 0x64 || gtype == 0x67;
        const bool ownBottom = gtype == 0x65 || gtype == 0x66 || gtype == 0x67;
        const int k = std::max(1, scale);
        const int nw = turn ? h : w, nh = turn ? w : h;        // its size as drawn, before the scale
        const int dw = nw * k, dh = nh * k;
        const int W = canvas.Width(), H = canvas.Height();
        const int left = cx == 2 ? x - dw / 2 : (cx == 1 ? W - dw : 0);
        const int top = cx == 2 ? (cy == 1 ? y - dh : y) : (cy == 1 ? H - dh : 0);
        const bool wantRight = cx == 1, wantBottom = cy == 1;
        uint32_t* out = canvas.Pixels();
        for (int j = 0; j < dh; j++)
        {
            const int py = top + j;
            if (py < 0 || py >= H) continue;
            for (int i = 0; i < dw; i++)
            {
                const int px = left + i;
                if (px < 0 || px >= W) continue;
                // the drawn place back to the piece's: the corner asked for undone, the turn undone, its own corner
                int a = i / k, b = j / k;
                if (cx != 2 && wantRight) a = nw - 1 - a;
                if (cx != 2 && wantBottom) b = nh - 1 - b;
                if (cx == 2) { if (wantBottom != ownBottom) b = nh - 1 - b; }
                if (turn) std::swap(a, b);
                if (cx != 2 && ownRight) a = w - 1 - a;
                if (cx != 2 && ownBottom) b = h - 1 - b;
                const size_t at = size_t(b) * size_t(w) + size_t(a);
                if (img.pixels[at] == 0) continue;
                out[size_t(py) * size_t(W) + size_t(px)] = pic[at];
            }
        }
    }

    void BattleMap::WalkRide()
    {
        if (walk.ride >= 0)
        {
            walk.ride = -1;
            walk.frame.clear();
            SDL_Log("Walk about: out of the unit");
            return;
        }
        int pick = -1;
        for (size_t i = 0; i < units.size(); i++)
        {
            const Unit& u = units[i];
            if (!u.started || u.hidden || u.under || !Mine(u) || u.group < 0 || size_t(u.group) >= selected.size()) continue;
            if (IsBuilding(u)) continue;            // (round 550) machines only: a building isn't ridden
            if (selected[size_t(u.group)]) { pick = int(i); break; }
        }
        if (pick < 0 && walk.lastW > 0)
        {
            double wx = 0, wy = 0;
            int at = -1;
            if (WalkPick(walk.lastW / 2, walk.lastH / 2, wx, wy, &at) && at >= 0 && Mine(units[size_t(at)]) && !IsBuilding(units[size_t(at)])) pick = at;
        }
        if (pick < 0) { SDL_Log("Walk about: select one of your units (or put the sight on one) to ride it"); return; }
        if (walk.hudLayout < 0)
        {
            walk.hudLayout = setup.hudLayout;
            walk.hudSight = setup.hudSight;
            walk.rideThird = setup.rideView == 1;
        }
        walk.rideBack = 0;
        walk.seatFresh = true;          // (round 587: the seat's pitch and distance taken at the next update)
        walk.pitch = walk.rideThird ? -84.0f : 0.0f;       // (third person: looking down on it a little)
        const Unit& u = units[size_t(pick)];
        GlideFromHere();                    // (into it by a glide from where the view was)
        walk.ride = pick;
        walk.rideId = u.id;
        walk.rideTick = 0;
        if (walk.orbit) { walk.orbit = false; walk.watching = false; }
        walk.glideLeft = 0;
        walk.pitch = walk.rideThird ? -84.0f : 0.0f;
        // facing the way the view did, so the ride starts looking where you were
        WalkRun(true);
        WalkRideUpdate();
        SDL_Log("Walk about: riding unit %d (type %d): Up / W drives on where you look, Down / S halts, Left / Right turn, "
                "Space fires at the sight, R gets out", u.id, u.type);
    }

    void BattleMap::WalkRideUpdate()
    {
        if (walk.ride < 0) return;
        const Unit* u = size_t(walk.ride) < units.size() ? &units[size_t(walk.ride)] : nullptr;
        if (!u || u->id != walk.rideId || !u->started || u->hidden || u->health <= 0)
        {
            walk.ride = -1;
            walk.frame.clear();
            SDL_Log("Walk about: the unit ridden is gone");
            return;
        }
        const double ground = land.HeightAt(int(u->x), int(u->y));
        // (round 587, V034-PLAN.md 4.6, the owner: "the viewer height won't be the same for every model ... make it so
        // that it is easily adjustable for each unit") the seat from RideCameras.ini, in the unit's own frame (along
        // its heading, across it, over the ground), auto from its model: the front of its topmost part
        const double h = double(u->heading) * 0.000244140625 * 2.0 * Pi;
        const double c = std::cos(h), s = std::sin(h);
        std::vector<ridecam::Point> points;
        for (const Walk::ModelFace& m : walk.faces)
            if (m.unit == walk.ride)
                for (const auto& v : m.v)
                {
                    const double dx = v.x - u->x, dy = v.y - u->y;
                    points.push_back({ dx * c + dy * s, -dx * s + dy * c, v.z - ground });
                }
        double autoF = 0, autoH = 0;
        bool fromModel = setup.rideCamerasOn && ridecam::FromModel(points, autoF, autoH);
        if (!fromModel)
        {
            // the round 549 eye: over its middle, a little over its model's (or picture's) top
            double top = -1e9;
            for (const ridecam::Point& p : points) top = std::max(top, p.up + ground);
            for (const Walk::Sprite& sp : walk.sprites)
                if (sp.unit == walk.ride) top = std::max(top, double(sp.z) + double(sp.ay));
            autoF = 0;
            autoH = top > -1e8 ? std::max(12.0, top - ground + 4.0) : 40.0;
        }
        walk.seatF = autoF;
        walk.seatH = autoH;
        walk.seatModel = fromModel;
        if (setup.rideCamerasOn)
        {
            RideCamsRead(false);
            if (walk.seatType != u->type) { walk.seatType = u->type; walk.seatFresh = true; }
            walk.seat = walk.cams.For(u->type);
            // the type's section written the first time it's ridden, what auto found beside it
            if (!walk.cams.Has(u->type) && setup.rideCamerasOwn && !setup.rideCameras.empty() && !walk.camsWritten.count(u->type))
                RideCamsWrite(u->type);
        }
        else walk.seat = ridecam::Seat{};
        const ridecam::Seat& seat = walk.seat;
        const double eyeH = std::max(2.0, seat.height.Resolve(autoH));
        const double fwd = setup.rideCamerasOn ? seat.forward.Resolve(autoF) : 0.0, side = setup.rideCamerasOn ? seat.side : 0.0;
        walk.rideEye = float(eyeH);
        const double maxX = double(walk.texW * Walk::Step - 8), maxY = double(walk.texH * Walk::Step - 8);
        const double ex = std::clamp(u->x + c * fwd - s * side, 8.0, std::max(8.0, maxX));
        const double ey = std::clamp(u->y + s * fwd + c * side, 8.0, std::max(8.0, maxY));
        walk.x = float(ex);
        walk.y = float(ey);
        walk.eye = float(std::max(2.0, ground + eyeH - double(WalkGround(walk.x, walk.y))));
        if (walk.seatFresh)
        {
            // the look: third person down on it a little; first person the seat's pitch (degrees to the view's rows)
            const double W = walk.lastW > 0 ? walk.lastW : 640, H = walk.lastH > 0 ? walk.lastH : 480;
            const double focal = W * 0.5 / std::tan(70.0 * Pi / 360.0);
            walk.pitch = walk.rideThird ? -84.0f : float(std::tan(seat.pitch * Pi / 180.0) * focal * 480.0 / H);
            if (walk.rideThird || walk.rideBack <= 0) walk.rideBack = float(seat.behind);
            walk.seatFresh = false;
        }
        if (walk.rideThird)
        {
            // (round 549, the owner: "first and third person vehicle controls") behind it the way the view faces and
            // above it, the unit in view; the camera kept over the ground and on the map
            if (walk.rideBack <= 0) walk.rideBack = std::clamp(walk.rideEye * 4.0f, 120.0f, 400.0f);
            const double a = double(walk.angle) * Pi / 180.0;
            walk.x = float(std::clamp(u->x - std::cos(a) * walk.rideBack, 8.0, std::max(8.0, maxX)));
            walk.y = float(std::clamp(u->y - std::sin(a) * walk.rideBack, 8.0, std::max(8.0, maxY)));
            const double eyeZ = ground + walk.rideEye + (seat.above > 0 ? seat.above : walk.rideBack * 0.45);
            walk.eye = float(std::max(16.0, eyeZ - double(WalkGround(walk.x, walk.y))));
        }
        walk.frame.clear();
    }

    // (round 587) RideCameras.ini read: the first time, then again when its time changes (looked at every 30 calls,
    // about a second of riding); no file is [Default]'s autos
    void BattleMap::RideCamsRead(bool force)
    {
        if (setup.rideCameras.empty()) return;
        if (!force && walk.camsRead && ++walk.camsCheck < 30) return;
        walk.camsCheck = 0;
        std::error_code ec;
        const std::filesystem::path path = std::filesystem::path(std::u8string(setup.rideCameras.begin(), setup.rideCameras.end()));
        const auto time = std::filesystem::last_write_time(path, ec);
        if (!force && walk.camsRead && !ec && time == walk.camsTime) return;
        if (!force && walk.camsRead && ec && walk.camsTime == std::filesystem::file_time_type{}) return;
        walk.camsTime = ec ? std::filesystem::file_time_type{} : time;
        const bool again = walk.camsRead;
        walk.camsRead = true;
        std::string text;
        if (!ec)
        {
            const std::vector<uint8_t> bytes = ReadFileBytes(path);
            text.assign(bytes.begin(), bytes.end());
        }
        walk.cams = ridecam::Parse(text);
        walk.seatFresh = true;
        if (again) SDL_Log("Walk about: RideCameras.ini read again (%zu unit types)", walk.cams.types.size());
    }

    std::string BattleMap::RideTypeName(int type) const
    {
        if (!setup.units) return {};
        auto t = setup.units->find(type);
        return t != setup.units->end() && t->second.nameText ? res.String(t->second.nameText) : std::string();
    }

    // the type's section as the seat is now (the file's other sections kept as they are), then read again
    void BattleMap::RideCamsWrite(int type)
    {
        if (setup.rideCameras.empty() || !setup.rideCamerasOwn) return;
        walk.camsWritten.insert(type);
        const std::filesystem::path path = std::filesystem::path(std::u8string(setup.rideCameras.begin(), setup.rideCameras.end()));
        std::string text;
        {
            std::error_code ec;
            if (std::filesystem::exists(path, ec))
            {
                const std::vector<uint8_t> bytes = ReadFileBytes(path);
                text.assign(bytes.begin(), bytes.end());
            }
            else text = ridecam::Header();
        }
        std::string section = ridecam::Section(type, RideTypeName(type), walk.seat, walk.seatF, walk.seatH, walk.seatModel);
        section.erase(0, section.find('['));
        text = menulayout::ReplaceSection(text, type, section);
        {
            std::ofstream out(path, std::ios::binary | std::ios::trunc);
            out << text;
        }
        SDL_Log("Walk about: unit type 0x%X's seat written to %s (height %s, forward %s, side %g, pitch %g)", unsigned(type),
                setup.rideCameras.c_str(), walk.seat.height.Text().c_str(), walk.seat.forward.Text().c_str(), walk.seat.side, walk.seat.pitch);
        RideCamsRead(true);
    }

    // (round 587) Ctrl with the riding keys: the seat moved a step (Shift: five), written for the type. In third person
    // Up / Down and PageUp / PageDown move the chase camera (Behind, Above) instead.
    bool BattleMap::WalkRideTune(int key)
    {
        if (walk.ride < 0 || size_t(walk.ride) >= units.size() || !setup.rideCamerasOn) return false;
        const Unit& u = units[size_t(walk.ride)];
        const double step = (SDL_GetModState() & SDL_KMOD_SHIFT) ? 10.0 : 2.0;
        ridecam::Seat seat = walk.seat;
        auto nudge = [&](ridecam::Value& v, double d) { v.amount += d; };
        if (walk.rideThird)
        {
            switch (key)
            {
            case SDLK_UP: seat.behind = std::max(20.0, (seat.behind > 0 ? seat.behind : walk.rideBack) - step * 5); break;
            case SDLK_DOWN: seat.behind = std::min(800.0, (seat.behind > 0 ? seat.behind : walk.rideBack) + step * 5); break;
            case SDLK_PAGEUP: seat.above = (seat.above > 0 ? seat.above : walk.rideBack * 0.45) + step * 2; break;
            case SDLK_PAGEDOWN: seat.above = std::max(1.0, (seat.above > 0 ? seat.above : walk.rideBack * 0.45) - step * 2); break;
            default: return false;
            }
            walk.rideBack = float(seat.behind);
        }
        else
        {
            switch (key)
            {
            case SDLK_UP: nudge(seat.forward, step); break;
            case SDLK_DOWN: nudge(seat.forward, -step); break;
            case SDLK_RIGHT: seat.side += step; break;
            case SDLK_LEFT: seat.side -= step; break;
            case SDLK_PAGEUP: nudge(seat.height, step); break;
            case SDLK_PAGEDOWN: nudge(seat.height, -step); break;
            case SDLK_HOME: seat.pitch = std::min(80.0, seat.pitch + step / 2); break;
            case SDLK_END: seat.pitch = std::max(-80.0, seat.pitch - step / 2); break;
            case SDLK_M: seat.model = !seat.model; break;
            case SDLK_BACKSPACE: seat = walk.cams.For(-1); break;     // ([Default]'s: auto again)
            default: return false;
            }
        }
        walk.seat = seat;
        walk.seatFresh = true;
        walk.tuneUntil = SDL_GetTicks() + 5000;
        if (setup.rideCamerasOwn) RideCamsWrite(u.type);
        else
        {
            // (a mod's file: the seat as moved for this ride, not kept)
            walk.cams.types[u.type].values["height"] = seat.height.Text();
            walk.cams.types[u.type].values["forward"] = seat.forward.Text();
            walk.cams.types[u.type].values["side"] = std::to_string(seat.side);
            walk.cams.types[u.type].values["pitch"] = std::to_string(seat.pitch);
            walk.cams.types[u.type].values["model"] = seat.model ? "1" : "0";
            walk.cams.types[u.type].values["behind"] = std::to_string(seat.behind);
            walk.cams.types[u.type].values["above"] = std::to_string(seat.above);
        }
        WalkRideUpdate();
        return true;
    }

    void BattleMap::WalkRideKey(int forward, int turn, bool fire)
    {
        if (walk.ride < 0 || size_t(walk.ride) >= units.size()) return;
        const Unit& u = units[size_t(walk.ride)];
        walk.angle = std::fmod(walk.angle + float(turn) * 8.0f + 360.0f, 360.0f);
        if (forward > 0)
        {
            const double a = double(walk.angle) * Pi / 180.0;
            const double reach = 240.0;
            const int maxX = walk.texW * Walk::Step - 8, maxY = walk.texH * Walk::Step - 8;
            const int tx = std::clamp(int(u.x + std::cos(a) * reach), 8, std::max(8, maxX));
            const int ty = std::clamp(int(u.y + std::sin(a) * reach), 8, std::max(8, maxY));
            Issue({ game::BattleMove, 0, { u.group }, { tx, ty } });
            walk.rideTick = 10;
        }
        else if (forward < 0) Issue({ game::BattleHalt, 0, { u.group }, {} });
        if (fire && walk.lastW > 0)
        {
            double wx = 0, wy = 0;
            int at = -1;
            if (WalkPick(walk.lastW / 2, walk.lastH / 2, wx, wy, &at))
            {
                if (at >= 0 && !Mine(units[size_t(at)])) Issue({ game::BattleAttack, 0, { u.group }, { units[size_t(at)].id } });
                else Issue({ game::BattleForceFire, 0, { u.group }, { int(wx), int(wy) } });
            }
        }
    }

    bool BattleMap::WalkOnPanels(int px, int py) const
    {
        if (!walk.running || walk.ride >= 0) return false;
        const int hx = HudX(px), hy = HudY(py);
        return GroupIconAt(hx, hy) >= 0 || InMinimap(hx, hy);
    }

    bool BattleMap::WalkRawMouse(int px, int py) const
    {
        if (!walk.on) return false;
        if (!popup.empty() || infoPage || endBox) return true;
        return setup.build && setup.build->WindowOpen() && setup.build->WindowHit(HudX(px), HudY(py)) >= 0;
    }

    void BattleMap::WalkRideAim()
    {
        if (walk.ride < 0 || !tool || walk.lastW <= 0 || !popup.empty()) return;
        int px = walk.lastW / 2, py = walk.lastH / 2;
        if (!WalkMouse(px, py, true, true)) return;        // (the ground under the sight, not a unit's point)
        mouseX = ViewX(px);
        mouseY = ViewY(py);
    }

    void BattleMap::WalkToMinimap(int hx, int hy)
    {
        MinimapScroll(hx, hy);
        const int cx = scrollX + viewW / 2;
        const int cy = land.ScreenYToWorldY(cx, scrollY + viewH / 2);
        walk.watching = false;
        if (walk.orbit) { walk.fx = float(cx); walk.fy = float(cy); OrbitPlace(); }
        else { walk.x = float(cx); walk.y = float(cy); }
        walk.frame.clear();
        SDL_Log("Walk about: to %d,%d from the minimap", cx, cy);
    }

    // (round 548, V034-PLAN.md 4.4) watching: the view from above drifts to where the fighting is (the flying
    // effects' middle, else the units') and slowly turns round it
    void BattleMap::WalkWatch()
    {
        double sx = 0, sy = 0, n = 0;
        for (const Effect& e : effects) if (e.alive) { sx += e.x; sy += e.y; n += 1; }
        if (n < 1)
            for (const Unit& u : units) if (u.started && !u.hidden && !u.under) { sx += u.x; sy += u.y; n += 1; }
        if (n >= 1)
        {
            walk.fx += float((sx / n - walk.fx) * 0.02);
            walk.fy += float((sy / n - walk.fy) * 0.02);
        }
        walk.angle = std::fmod(walk.angle + 0.15f + 360.0f, 360.0f);
        OrbitPlace();
    }

    // (round 546) each of the unit's WOF parts as it stands posed (the battle paused), shadows left out, through the
    // table the battle draws it with; fog and point lights as the walk's pictures have them (none)
    void BattleMap::WalkModels(int unit)
    {
        std::vector<WofInstance::Face> faces;
        for (const ViewObject& o : objects)
        {
            if (o.unit != unit || !o.wof || o.wof->Shadow()) continue;
            const ShadeTable* shade = ShadeFor(o);
            if (!shade || shade->Levels() <= 0) continue;
            auto lv = walk.levels.find(shade);
            if (lv == walk.levels.end())
            {
                std::vector<const uint32_t*> l;
                for (int k = 0; k < shade->Levels(); k++) l.push_back(shade->Level(k));
                lv = walk.levels.emplace(shade, std::move(l)).first;
            }
            faces.clear();
            o.wof->Faces(sun, faces, {}, setup.wofBrightness, 1.0f);
            for (const WofInstance::Face& f : faces)
            {
                Walk::ModelFace m;
                m.tex.px = f.tex;
                m.tex.size = f.texSize;
                m.tex.levels = lv->second.data();
                m.tex.levelCount = int(lv->second.size());
                m.tex.masked = f.masked;
                int u0 = 255, v0 = 255, u1 = 0, v1 = 0;
                for (int k = 0; k < 3; k++)
                {
                    m.v[k].x = f.p[k][0]; m.v[k].y = f.p[k][1]; m.v[k].z = f.p[k][2];
                    m.v[k].u = f.uv[k][0]; m.v[k].v = f.uv[k][1];
                    m.v[k].light = f.light[k];
                    u0 = std::min<int>(u0, f.uv[k][0]); u1 = std::max<int>(u1, f.uv[k][0]);
                    v0 = std::min<int>(v0, f.uv[k][1]); v1 = std::max<int>(v1, f.uv[k][1]);
                }
                // the texels the game's filler reaches: its far edges not drawn
                m.tex.u0 = u0; m.tex.u1 = std::max(u0, u1 - 1);
                m.tex.v0 = v0; m.tex.v1 = std::max(v0, v1 - 1);
                m.unit = unit;
                walk.faces.push_back(m);
            }
        }
    }

    // (round 547) a building's model as a mesh: the texture pack's OBJ / glTF / GLB for it where there is one (beside its
    // picture, docs/MODELS.md), else its points fitted to its picture (IobMesh); made once a walk, kept by model
    const IobMesh* BattleMap::WalkIobMesh(const IsoModel* im)
    {
        if (!im) return nullptr;
        if (auto f = walk.iobMeshes.find(im); f != walk.iobMeshes.end()) return &f->second;
        IobMesh mesh;
        bool fromPack = false;
        int key = -1;
        for (const auto& [k, m] : models) if (&m == im) { key = k; break; }
        if (key >= 0 && setup.textures)
        {
            const int gtype = key & ~OtherModelKey;
            const bool civilOther = (key & OtherModelKey) != 0;
            auto folder = setup.textureFolders.find(gtype);
            const GType* g = res.FindGType(gtype);
            if (folder != setup.textureFolders.end() && g)
                if (auto path = setup.textures->FindModel(folder->second, textures::Stem(g->file), civilOther))
                {
                    const std::vector<uint8_t> bytes = ReadFileBytes(*path);
                    std::string ext = path->extension().string();
                    for (char& c : ext) c = char(std::tolower(static_cast<unsigned char>(c)));
                    std::vector<std::string> warnings;
                    const auto pieces = ext == ".obj" ? ParseObj(std::string(bytes.begin(), bytes.end()), warnings) : ParseGltf(bytes, warnings);
                    mesh = IobMeshFromPieces(im->model, pieces, warnings);
                    fromPack = mesh.ok;
                    const std::string name = (civilOther ? "civilwar/" : "") + folder->second + "/" + path->filename().string();
                    if (packWarned.insert("iobmodel:" + name).second)
                    {
                        SDL_Log(mesh.ok ? "Texture pack: building model %s (Walk about)" : "Texture pack: building model %s not used", name.c_str());
                        for (const std::string& w : warnings) SDL_Log("  %s", w.c_str());
                    }
                }
        }
        // (round 606, core/Station.h) a made building's own mesh, every face (the backs too) in a texture of its own
        if (!fromPack && key >= 0)
            if (const int heading = station::HeadingOf(key & ~OtherModelKey); heading >= 0)
            {
                mesh = station::Make(heading).mesh;
                fromPack = mesh.ok;
            }
        if (!fromPack)
        {
            // (round 550, the owner: "get rid of the mirroring as well in general": round 548's mirrored backs made
            // a second roof on buildings that aren't the same front and back, so the picture's own faces only)
            mesh = BuildIobMesh(im->model, IsoObject::HalfWidth(im->model), IsoObject::OffsetY(im->model));
        }
        return &walk.iobMeshes.emplace(im, std::move(mesh)).first->second;
    }

    bool BattleMap::WalkIob(const ViewObject& o)
    {
        const IobMesh* mesh = WalkIobMesh(o.model);
        if (!mesh || !mesh->ok) return false;
        const ShadeTable* shade = ShadeFor(o);
        if (!shade || shade->Levels() <= 0) return false;
        auto lv = walk.levels.find(shade);
        if (lv == walk.levels.end())
        {
            std::vector<const uint32_t*> l;
            for (int k = 0; k < shade->Levels(); k++) l.push_back(shade->Level(k));
            lv = walk.levels.emplace(shade, std::move(l)).first;
        }
        // the ground point under the object's screen point, which the mesh stands from
        const double fx = o.x, fy = land.ScreenYToWorldY(o.x, o.y);
        const double fz = land.HeightAt(int(fx), int(fy));
        const IsoModel& im = *o.model;
        // a replacement's faces lit as the game lights a patch (IsoObject::BaseLights), from their own slope
        const double scale = double(float(std::min(255, int(255.0 * double(sun.shade)))));
        auto slopeLight = [&](const IobMesh::Face& f) {
            const auto &a = f.c[0], &b = f.c[1], &c = f.c[2];
            const double ux = b.x - a.x, uy = b.y - a.y, uz = b.z - a.z, vx = c.x - a.x, vy = c.y - a.y, vz = c.z - a.z;
            // (OBJ's winding, its y up turned to our z up: the other hand)
            double nx = -(uy * vz - uz * vy), ny = -(uz * vx - ux * vz), nz = -(ux * vy - uy * vx);
            const double len = std::sqrt(nx * nx + ny * ny + nz * nz);
            if (len <= 0) return 8.0;
            nx *= 127.0 / len; ny *= 127.0 / len; nz *= 127.0 / len;
            const int v = int(Landscape::SlopeLight(int(nx), int(ny), int(nz), sun.strength, sun.ambient, sun) * scale);
            const uint8_t bb = uint8_t(std::clamp(v, 0, 255));
            return double(std::max<uint8_t>(levels.size() == 256 ? levels[bb] : uint8_t(bb >> 2), 8));
        };
        for (const IobMesh::Face& f : mesh->faces)
        {
            Walk::ModelFace m;
            m.tex.px = mesh->picture.pixels.data();
            m.tex.size = mesh->picture.pixels.size();
            m.tex.width = mesh->picture.width;
            m.tex.wrap = false;
            m.tex.levels = lv->second.data();
            m.tex.levelCount = int(lv->second.size());
            m.tex.masked = true;
            double u0 = 1e9, v0 = 1e9, u1 = -1e9, v1 = -1e9;
            const double flatLight = f.patch < 0 ? slopeLight(f) : 0;
            for (int k = 0; k < 3; k++)
            {
                const IobMesh::Corner& c = f.c[size_t(k)];
                m.v[k].x = fx + c.x; m.v[k].y = fy + c.y; m.v[k].z = fz + c.z;
                m.v[k].u = c.u; m.v[k].v = c.v;
                const size_t li = size_t(f.patch) * 3 + size_t(k);
                m.v[k].light = 4.0 * (f.patch >= 0 ? (li < im.lights.size() ? double(im.lights[li]) : 32.0) : flatLight);
                u0 = std::min(u0, c.u); u1 = std::max(u1, c.u); v0 = std::min(v0, c.v); v1 = std::max(v1, c.v);
            }
            // (round 548) the closing faces behind the picture's own where they meet
            m.kind = f.patch < 0 ? 3 : 0;
            const int pw = mesh->picture.width, ph = mesh->picture.height;
            m.tex.u0 = std::clamp(int(std::floor(u0)), 0, pw - 1); m.tex.u1 = std::clamp(int(std::ceil(u1)) - 1, m.tex.u0, pw - 1);
            m.tex.v0 = std::clamp(int(std::floor(v0)), 0, ph - 1); m.tex.v1 = std::clamp(int(std::ceil(v1)) - 1, m.tex.v0, ph - 1);
            walk.faces.push_back(m);
        }
        return true;
    }

    void BattleMap::WalkStep(int forward, int side, int turn, int rise, int look)
    {
        if (walk.orbit)
        {
            // (round 544) from above: forward and side pan, turn goes round, rise tilts, look comes closer
            walk.angle = std::fmod(walk.angle + float(turn) * 5.0f + 360.0f, 360.0f);
            walk.tilt += float(rise) * 3.0f;
            walk.dist *= look > 0 ? std::pow(0.9f, float(look)) : std::pow(1.0f / 0.9f, float(-look));
            OrbitPan(float(forward), float(side));
            return;
        }
        const double a = double(walk.angle) * Pi / 180.0;
        walk.x += float((std::cos(a) * forward - std::sin(a) * side) * 24.0);
        walk.y += float((std::sin(a) * forward + std::cos(a) * side) * 24.0);
        walk.angle = std::fmod(walk.angle + float(turn) * 5.0f + 360.0f, 360.0f);
        walk.eye = std::clamp(walk.eye + float(rise) * 16.0f, 8.0f, 4000.0f);
        walk.pitch = std::clamp(walk.pitch + float(look) * 12.0f, -400.0f, 400.0f);
        const float w = float(walk.texW * Walk::Step), h = float(walk.texH * Walk::Step);
        walk.x = std::clamp(walk.x, 0.0f, std::max(0.0f, w - 1));
        walk.y = std::clamp(walk.y, 0.0f, std::max(0.0f, h - 1));
    }

    void BattleMap::WalkUpdate()
    {
        // (round 547) a glide plays out, the keys left till it ends; leaving, the battle back at the view's point
        if (walk.glideLeft > 0)
        {
            if (--walk.glideLeft > 0 || !walk.leaving) return;
            walk.leaving = false;
            walk.on = false; walk.fly = false; walk.orbit = false;
            const int x = int(walk.entryX), y = int(walk.entryY);
            ScrollTo(x - viewW / 2, land.ProjectY(y, land.HeightAt(x, y)) - viewH / 2);
            SDL_Log("Walk about: back to the battle, round %d,%d", x, y);
            walk.running = walk.watching = false; walk.ride = -1;
            return;
        }
        // (round 548) the battle running: the view made again from where it's got to; watching, the camera moves itself
        if (walk.running) WalkRefresh();
        if (walk.watching && walk.orbit) WalkWatch();
        // (round 632) a game key held, or the key [Keys] gives its walk about action
        auto held = [&](int k) {
            if (setup.walkKeyHeld) return setup.walkKeyHeld(k);
            const bool* down = SDL_GetKeyboardState(nullptr);
            const SDL_Scancode sc = SDL_GetScancodeFromKey(SDL_Keycode(k), nullptr);
            return down && sc != SDL_SCANCODE_UNKNOWN && down[sc];
        };
        if (walk.ride >= 0)
        {
            WalkRideUpdate();
            WalkRideAim();          // (round 550) the placement tool at the sight
            // held keys: the drive given again every 10 updates while Up / W is down, the view turned smoothly
            if (const bool* keys = SDL_GetKeyboardState(nullptr); keys && walk.ride >= 0)
            {
                const float turn = (held(SDLK_RIGHT) || held(SDLK_D) ? 1.0f : 0.0f) - (held(SDLK_LEFT) || held(SDLK_A) ? 1.0f : 0.0f);
                walk.angle = std::fmod(walk.angle + turn * 2.5f + 360.0f, 360.0f);
                if (walk.rideTick > 0) walk.rideTick--;
                if ((held(SDLK_UP) || held(SDLK_W)) && walk.rideTick == 0) WalkRideKey(1, 0, false);
            }
            return;
        }
        // held keys move smoothly with a window to read them from (a script's keys come one at a time to OnKey)
        if (const bool* keys = SDL_GetKeyboardState(nullptr); keys && walk.orbit)
        {
            const bool fast = (SDL_GetModState() & SDL_KMOD_SHIFT) != 0;      // (round 633: the mod state, so a key moved to Shift counts)
            const bool ctrl = (SDL_GetModState() & SDL_KMOD_CTRL) != 0;
            const float s = fast ? 0.6f : 0.15f;
            float f = 0, side = 0, turn = 0, tilt = 0, zoom = 0;
            if (held(SDLK_UP)) (ctrl ? tilt : f) += ctrl ? 0.4f : s;
            if (held(SDLK_DOWN)) (ctrl ? tilt : f) -= ctrl ? 0.4f : s;
            if (held(SDLK_W)) f += s;
            if (held(SDLK_S)) f -= s;
            if (held(SDLK_LEFT)) (ctrl ? turn : side) -= ctrl ? 0.4f : s;
            if (held(SDLK_RIGHT)) (ctrl ? turn : side) += ctrl ? 0.4f : s;
            if (held(SDLK_A)) side -= s;
            if (held(SDLK_D)) side += s;
            if (held(SDLK_Q)) turn -= 0.4f;
            if (held(SDLK_E)) turn += 0.4f;
            if (held(SDLK_PAGEUP)) zoom += 0.15f;
            if (held(SDLK_PAGEDOWN)) zoom -= 0.15f;
            if (f != 0 || side != 0 || turn != 0 || tilt != 0 || zoom != 0)
            {
                walk.angle = std::fmod(walk.angle + turn * 5.0f + 360.0f, 360.0f);
                walk.tilt += tilt * 3.0f;
                walk.dist *= std::pow(0.9f, zoom);
                OrbitPan(f, side);
            }
            return;
        }
        if (const bool* keys = SDL_GetKeyboardState(nullptr))
        {
            const bool fast = (SDL_GetModState() & SDL_KMOD_SHIFT) != 0;      // (round 633: the mod state, so a key moved to Shift counts)
            const float s = fast ? 0.6f : 0.15f;
            float f = 0, side = 0, turn = 0, rise = 0;
            if (held(SDLK_UP) || held(SDLK_W)) f += s;
            if (held(SDLK_DOWN) || held(SDLK_S)) f -= s;
            if (held(SDLK_A)) side -= s;
            if (held(SDLK_D)) side += s;
            if (held(SDLK_LEFT)) turn -= 0.4f;
            if (held(SDLK_RIGHT)) turn += 0.4f;
            if (held(SDLK_PAGEUP)) rise += s;
            if (held(SDLK_PAGEDOWN)) rise -= s;
            if (f != 0 || side != 0 || turn != 0 || rise != 0)
            {
                const double a = double(walk.angle) * Pi / 180.0;
                walk.x += float((std::cos(a) * f - std::sin(a) * side) * 24.0);
                walk.y += float((std::sin(a) * f + std::cos(a) * side) * 24.0);
                walk.angle = std::fmod(walk.angle + turn * 5.0f + 360.0f, 360.0f);
                walk.eye = std::clamp(walk.eye + rise * 16.0f, 8.0f, 4000.0f);
            }
        }
        // flying: on and round, a slow circle (for a film: --frames records each update's picture)
        if (walk.fly)
        {
            const double a = double(walk.angle) * Pi / 180.0;
            walk.x += float(std::cos(a) * 3.0);
            walk.y += float(std::sin(a) * 3.0);
            walk.angle = std::fmod(walk.angle + 0.25f, 360.0f);
        }
        const float w = float(walk.texW * Walk::Step), h = float(walk.texH * Walk::Step);
        walk.x = std::clamp(walk.x, 0.0f, std::max(0.0f, w - 1));
        walk.y = std::clamp(walk.y, 0.0f, std::max(0.0f, h - 1));
    }

    void BattleMap::DrawWalk(Canvas& canvas) const
    {
        if (setup.walkDrawing >= 1) { DrawWalk3D(canvas); return; }
        uint32_t* px = canvas.Pixels();
        const int W = canvas.Width(), H = canvas.Height();
        if (walk.texW <= 0 || walk.texH <= 0) { canvas.Clear(0); return; }
        // the sky: the time of day's ambient light from the landscape's sun, a pale haze at the horizon
        const float light = std::clamp(sun.ambient + sun.strength * 0.5f, 0.15f, 1.0f);
        const uint32_t skyTop = Mix(0xFF0A0F1Eu, 0xFF5A82B4u, light), haze = Mix(0xFF1E1E28u, 0xFFB4C3CDu, light);
        float horizon = float(H) * 0.5f + walk.pitch * float(H) / 480.0f;
        const float focalH = float(W) * 0.5f / float(std::tan(70.0 * Pi / 180.0 * 0.5));
        if (walk.orbit)
        {
            // (round 544) the point looked at in the middle: the horizon as far above it as the eye is over it
            const int i = std::clamp(int(walk.fx) / Walk::Step, 0, walk.texW - 1), j = std::clamp(int(walk.fy) / Walk::Step, 0, walk.texH - 1);
            const int ci = std::clamp(int(walk.x) / Walk::Step, 0, walk.texW - 1), cj = std::clamp(int(walk.y) / Walk::Step, 0, walk.texH - 1);
            const float camZ = float(walk.height[size_t(cj) * size_t(walk.texW) + size_t(ci)]) + walk.eye;
            const float fz = float(walk.height[size_t(j) * size_t(walk.texW) + size_t(i)]);
            horizon = float(H) * 0.5f - (camZ - fz) * focalH / std::max(1.0f, walk.dist);
        }
        for (int y = 0; y < H; y++)
        {
            const float t = horizon <= 0 ? 1.0f : std::clamp(float(y) / horizon, 0.0f, 1.0f);
            const uint32_t c = Mix(skyTop, haze, t);
            std::fill_n(px + size_t(y) * size_t(W), W, c);
        }
        const int step = Walk::Step;
        auto groundHeight = [&](float x, float y) {
            const int i = std::clamp(int(x) / step, 0, walk.texW - 1), j = std::clamp(int(y) / step, 0, walk.texH - 1);
            return float(walk.height[size_t(j) * size_t(walk.texW) + size_t(i)]);
        };
        const float camZ = groundHeight(walk.x, walk.y) + walk.eye;
        const double fov = 70.0 * Pi / 180.0;
        const float focal = float(W) * 0.5f / float(std::tan(fov * 0.5));
        const float maxDist = walk.orbit ? walk.dist + 3000.0f : 3000.0f;
        const double a0 = double(walk.angle) * Pi / 180.0;
        // (round 544) the rows of the column already drawn by something nearer: ground further back never paints
        // over a standing piece's lower part (from eye height it never got the chance; from above it would)
        std::vector<uint8_t> drawn(static_cast<size_t>(H));
        for (int c = 0; c < W; c++)
        {
            std::fill(drawn.begin(), drawn.end(), uint8_t(0));
            const double a = a0 + std::atan((double(c) - W * 0.5) / focal);
            // (the column's ray, its distance measured along the view so the land doesn't bow)
            const float dx = float(std::cos(a)), dy = float(std::sin(a));
            const float along = float(std::cos(a - a0));
            float yb = float(H);
            for (float d = 2.0f; d < maxDist && yb > 0; d += walk.orbit ? 1.5f : 1.0f + d * 0.006f)
            {
                const float x = walk.x + dx * d, y = walk.y + dy * d;
                if (x < 0 || y < 0 || x >= float(walk.texW * step) || y >= float(walk.texH * step)) continue;
                const size_t k = size_t(int(y) / step) * size_t(walk.texW) + size_t(int(x) / step);
                const float depth = d * along;
                const float scale = focal / depth;
                const float fogT = std::clamp((d - maxDist * 0.45f) / (maxDist * 0.55f), 0.0f, 1.0f);
                const float gh = float(walk.height[k]);
                const float yg = horizon + (camZ - gh) * scale;
                if (yg < yb)
                {
                    const uint32_t col = fogT > 0 ? Mix(walk.ground[k], haze, fogT) : walk.ground[k];
                    for (int y2 = std::max(0, int(yg)); y2 < int(yb); y2++)
                        if (!drawn[size_t(y2)]) { px[size_t(y2) * size_t(W) + size_t(c)] = col; drawn[size_t(y2)] = 1; }
                    yb = std::max(0.0f, yg);
                }
                const int32_t s = walk.spanAt[k];
                if (s < 0) continue;
                const WalkSpan& span = walk.spans[size_t(s)];
                const float top = float(span.base) + float(span.colours.size()) * HeightPerRow;
                const float yt = horizon + (camZ - top) * scale;
                if (yt >= yb) continue;
                for (int y2 = std::min(int(yb), H) - 1; y2 >= std::max(0, int(yt)); y2--)
                {
                    const float z = camZ - (float(y2) - horizon) / scale;
                    const int idx = int((z - float(span.base)) / HeightPerRow);
                    if (idx < 0 || idx >= int(span.colours.size())) continue;
                    const uint32_t col = span.colours[size_t(idx)];
                    if (col == 0 || drawn[size_t(y2)]) continue;     // (see-through: below this column's part of its piece)
                    px[size_t(y2) * size_t(W) + size_t(c)] = fogT > 0 ? Mix(col, haze, fogT) : col;
                    drawn[size_t(y2)] = 1;
                }
                // (the rows under a see-through stretch stay open for what's behind)
                int firstSolid = int(span.colours.size());
                for (int q = 0; q < int(span.colours.size()); q++) if (span.colours[size_t(q)] != 0) { firstSolid = q; break; }
                const float solidBase = float(span.base) + float(firstSolid) * HeightPerRow;
                const float ys = horizon + (camZ - solidBase) * scale;
                if (ys >= yb - 1) yb = std::max(0.0f, yt);
            }
        }
        // a small sight in the middle (on foot; from above, the middle of the screen)
        const int mx = W / 2, my = walk.orbit ? H / 2 : int(horizon);
        for (int k = -4; k <= 4; k++)
        {
            if (my >= 0 && my < H && mx + k >= 0 && mx + k < W) px[size_t(my) * size_t(W) + size_t(mx + k)] = 0xFFE0E0E0u;
            if (my + k >= 0 && my + k < H) px[size_t(my + k) * size_t(W) + size_t(mx)] = 0xFFE0E0E0u;
        }
    }
}

namespace wow
{
    // (round 545) the 3D drawing: the ground as triangles from its heights, its own picture on them; each standing
    // thing its own picture upright on its point, facing the camera; drawn at twice the size and averaged down
    void BattleMap::DrawWalk3D(Canvas& canvas) const
    {
        uint32_t* out = canvas.Pixels();
        const int W = canvas.Width(), H = canvas.Height();
        if (walk.texW <= 0 || walk.texH <= 0) { canvas.Clear(0); return; }
        const int step = Walk::Step;
        const bool gliding = walk.glideLeft > 0 && walk.glideTotal > 0;
        walk.lastW = W; walk.lastH = H;
        const Walk::Pose pose = ViewPose(W, H);
        walk.lastPose = pose;
        r3d::Camera cam = PoseCamera(pose, W);
        // the picture kept while nothing moves
        const float key[7] = { float(cam.x), float(cam.y), float(cam.z), float(cam.yaw), float(cam.pitch), float(W), float(H) };
        // (round 549) riding a Martian with the HUD's own sight: no cross
        const bool hudSight = walk.ride >= 0 && size_t(walk.ride) < units.size() && walk.hudSight > 0 &&
            (Own(units[size_t(walk.ride)].players) ? !setup.human : setup.human);
        auto sight = [&] {
            if (hudSight) return;
            const int mx = W / 2, my = H / 2;
            for (int k = -4; k <= 4; k++)
            {
                if (mx + k >= 0 && mx + k < W) out[size_t(my) * size_t(W) + size_t(mx + k)] = 0xFFE0E0E0u;
                if (my + k >= 0 && my + k < H) out[size_t(my + k) * size_t(W) + size_t(mx)] = 0xFFE0E0E0u;
            }
        };
        if (walk.frame.size() == size_t(W) * size_t(H) && std::equal(key, key + 7, walk.frameKey))
        {
            std::copy(walk.frame.begin(), walk.frame.end(), out);
            sight();
            DrawWalkMarks(canvas);
            return;
        }
        const uint64_t started = SDL_GetTicksNS();
        r3d::Target target(W, H, gliding || walk.running ? 1 : 2);     // (the glide's and the running battle's frames quicker)
        const float light = std::clamp(sun.ambient + sun.strength * 0.5f, 0.15f, 1.0f);
        target.Sky(cam, Mix(0xFF0A0F1Eu, 0xFF5A82B4u, light), Mix(0xFF1E1E28u, 0xFFB4C3CDu, light));
        // the ground: a vertex every 8 texels (16 world units), the picture's texel at each point
        const r3d::Texture ground{ walk.ground.data(), walk.texW, walk.texH, true };
        constexpr int Stride = 8;
        const double reach = std::hypot(cam.x - pose.tx, cam.y - pose.ty) + 3500.0;
        for (int j = 0; j + Stride < walk.texH; j += Stride)
            for (int i = 0; i + Stride < walk.texW; i += Stride)
            {
                const double cx = (i + Stride / 2) * step, cy = (j + Stride / 2) * step;
                if (std::hypot(cx - cam.x, cy - cam.y) > reach) continue;
                auto vert = [&](int ii, int jj) {
                    r3d::Vertex v;
                    v.x = ii * step; v.y = jj * step;
                    v.z = walk.height[size_t(jj) * size_t(walk.texW) + size_t(ii)];
                    v.u = ii + 0.5; v.v = jj + 0.5;
                    return v;
                };
                const r3d::Vertex a = vert(i, j), b = vert(i + Stride, j), c = vert(i + Stride, j + Stride), d = vert(i, j + Stride);
                const r3d::Vertex t1[3] = { a, b, c }, t2[3] = { a, c, d };
                target.Triangle(cam, t1, &ground);
                target.Triangle(cam, t2, &ground);
            }
        // the standing things: upright on their point, square to the view, a picture's pixel a world unit
        double r[3], u[3], f[3];
        cam.Axes(r, u, f);
        auto standing = [&](const Walk::Sprite& sp) {
            const r3d::Texture tex{ sp.px.data(), sp.w, sp.h, false, sp.half, walk.missing && !sp.half ? 0xFFFF2020u : 0u };
            auto corner = [&](double px, double py) {
                const double dx = px - sp.ax, dy = sp.ay - py;
                r3d::Vertex v;
                v.x = sp.x + r[0] * dx + u[0] * dy;
                v.y = sp.y + r[1] * dx + u[1] * dy;
                v.z = sp.z + r[2] * dx + u[2] * dy;
                v.u = px; v.v = py;
                return v;
            };
            const r3d::Vertex a = corner(0, 0), b = corner(sp.w, 0), c = corner(sp.w, sp.h), d = corner(0, sp.h);
            const r3d::Vertex t1[3] = { a, b, c }, t2[3] = { a, c, d };
            // (pulled toward the camera by what of it hangs below its point, so its foot isn't lost in the ground)
            const double bias = 24.0 + double(sp.h - sp.ay);
            target.Triangle(cam, t1, &tex, 0, bias);
            target.Triangle(cam, t2, &tex, 0, bias);
        };
        for (const Walk::Sprite& sp : walk.sprites)
            if (!sp.half && (walk.ride < 0 || walk.rideThird || sp.unit != walk.ride || walk.seat.model) && std::hypot(double(sp.x) - cam.x, double(sp.y) - cam.y) <= reach) standing(sp);
        // (round 546) the machines and tripods: their models' faces, both sides
        for (const Walk::ModelFace& m : walk.faces)
        {
            if (std::hypot(m.v[0].x - cam.x, m.v[0].y - cam.y) > reach) continue;
            if (walk.ride >= 0 && !walk.rideThird && m.unit == walk.ride && !walk.seat.model) continue;        // (round 549: the one ridden, seen from inside; round 587: Model = 1 draws it)
            if (walk.missing && m.kind != 0)
            {
                r3d::Indexed t = m.tex;
                t.tint = 0xFF30E040u;
                target.Triangle(cam, m.v, t, m.bias);
            }
            else target.Triangle(cam, m.v, m.tex, m.bias);
        }
        // (round 548) the see-through effects last, half over what's drawn
        for (const Walk::Sprite& sp : walk.sprites)
            if (sp.half && std::hypot(double(sp.x) - cam.x, double(sp.y) - cam.y) <= reach) standing(sp);
        target.Resolve(out);
        walk.frame.assign(out, out + size_t(W) * size_t(H));
        std::copy(key, key + 7, walk.frameKey);
        // (how long a new picture takes: logged when WOWENGINE_WALK_TIME is set)
        if (std::getenv("WOWENGINE_WALK_TIME")) SDL_Log("Walk about: drawn in %.1f ms", double(SDL_GetTicksNS() - started) / 1e6);
        sight();
        DrawWalkMarks(canvas);
    }

    // (round 364, the Colours menu's model page) the first started unit of `type` drawn as the battle draws it, cut
    // out of the ground: the view centred on it, drawn once with the ground alone and once with everything (as walk
    // about's capture), the w x h box round it keeping the pixels that differ (0 where nothing stands)
    bool BattleMap::CutOut(int type, int w, int h, std::vector<uint32_t>& out)
    {
        const Unit* found = nullptr;
        for (const Unit& u : units)
            if (u.type == type && u.started) { found = &u; break; }
        if (!found) return false;
        captureUnit = int(found - units.data());
        const bool ok = CaptureBox(int(found->x), int(found->y), w, h, out);
        captureUnit = -1;
        return ok;
    }

    bool BattleMap::CaptureBox(int ux, int uy, int w, int h, std::vector<uint32_t>& out)
    {
        const int keepX = scrollX, keepY = scrollY;
        const bool keepFog = fog.enabled;
        fog.enabled = false;
        capturing = true;
        const int sy = land.ProjectY(uy, land.HeightAt(ux, uy));
        const int tw = std::max({ 64, viewW, w + 32 }), th = std::max({ 64, viewH, h * 2 });
        scrollX = ux - tw / 2;
        scrollY = sy - th / 2;
        std::vector<uint32_t> bare(size_t(tw) * size_t(th)), full(bare.size());
        for (int pass = 0; pass < 2; pass++)
        {
            captureGroundOnly = pass == 0;
            Canvas c((pass == 0 ? bare : full).data(), tw, th, res);
            DrawLand(c);
        }
        capturing = captureGroundOnly = false;
        fog.enabled = keepFog;
        scrollX = keepX; scrollY = keepY;
        // the box: the object's point a little below the middle (buildings and machines rise above their point)
        out.assign(size_t(w) * size_t(h), 0);
        const int x0 = tw / 2 - w / 2, y0 = th / 2 - h * 2 / 3;
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++)
            {
                const int px = x0 + x, py = y0 + y;
                if (px < 0 || py < 0 || px >= tw || py >= th) continue;
                const size_t at = size_t(py) * size_t(tw) + size_t(px);
                if (((full[at] ^ bare[at]) & 0xFFFFFF) != 0) out[size_t(y) * size_t(w) + size_t(x)] = full[at] | 0xFF000000u;
            }
        return true;
    }

    // (round 512, V034-PLAN.md 2.20, the owner: "for units that dont exist or have a proper icon ... say for example a
    // street lamp, could just render as icon + the street lamp") the scenery's picture for a made icon: set down where
    // the first started unit stands (its ground the battle's own, open), drawn alone, then taken away
    bool BattleMap::CutOutScenery(int type, int w, int h, std::vector<uint32_t>& out, int heading)
    {
        if (!setup.units || setup.units->find(type) == setup.units->end()) return false;
        const Unit* at = nullptr;
        for (const Unit& u : units)
            if (u.started) { at = &u; break; }
        PlacedObject o;
        o.type = type;
        o.x = at ? at->x : float(land.WorldWidth() / 2);
        o.y = at ? at->y : float((land.Height() * land.Cell() >> 16) / 2);
        o.roll = 100;                   // (no lamp's light: lights aren't drawn in a capture anyway)
        o.extra[0] = heading;           // (round 607) a railway station's heading, as the placement tool snapped it
        const size_t before = props.size();
        PlaceSceneryObject(o);
        if (props.size() == before) return false;
        RekeyViews();
        captureProps = int(before);
        const bool ok = CaptureBox(int(o.x), int(o.y), w, h, out);
        captureProps = -1;
        for (size_t i = before; i < props.size(); i++) if (props[i].alive) RemoveProp(i);
        bool any = false;
        for (uint32_t px : out) any |= px != 0;
        return ok && any;
    }
}
