#include "core/Station.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <initializer_list>

namespace wow::station
{
    int GTypeFor(int heading)
    {
        heading = ((heading % 360) + 360) % 360;
        return GTypeBase + ((heading + HeadingStep / 2) / HeadingStep) % Headings;
    }

    int HeadingOf(int gtype)
    {
        return gtype >= GTypeBase && gtype < GTypeBase + Headings ? (gtype - GTypeBase) * HeadingStep : -1;
    }

    std::string FileFor(int heading)
    {
        char name[32];
        std::snprintf(name, sizeof name, "dat\\station_%03d.iob", ((heading % 360) + 360) % 360);
        return name;
    }

    namespace
    {
        using V3 = std::array<double, 3>;
        using Paint = std::function<uint8_t(double, double)>;

        // the scenery palette's colours (slot 1), as the game's own houses, terraces and shops use them
        namespace col
        {
            constexpr uint8_t BrickA = 4, BrickB = 12, BrickC = 21, BrickD = 15, BrickDark = 47, BrickDeep = 8;
            constexpr uint8_t Lintel = 8, LintelB = 7, Mortar = 193;
            constexpr uint8_t Stone = 148, StoneB = 83, StoneC = 84, StoneShade = 149;
            constexpr uint8_t SlateA = 193, SlateB = 31, SlateC = 190, SlateD = 28, SlateLine = 190, SlateDark = 48, SlateLight = 167;
            constexpr uint8_t Ridge = 64, RidgeB = 65;
            constexpr uint8_t GlassA = 169, GlassB = 244, GlassC = 169, GlassDark = 49;
            constexpr uint8_t Green = 206, GreenDark = 49, Iron = 43, IronB = 40;
            constexpr uint8_t PaveA = 177, PaveB = 193, PaveC = 176, PaveD = 173, PaveLine = 190;
            constexpr uint8_t CanopyA = 242, CanopyB = 168, CanopyLine = 241, CanopyDark = 237;
            constexpr uint8_t Lamp = 252, LampB = 253, BoardBlue = 238, BoardDark = 37, Letter = 252;
            constexpr uint8_t Pot = 64, PotB = 65;
        }

        uint32_t Hash(int a, int b, int c)
        {
            uint32_t h = uint32_t(a) * 73856093u ^ uint32_t(b) * 19349663u ^ uint32_t(c) * 83492791u;
            h ^= h >> 13; h *= 0x5BD1E995u; h ^= h >> 15;
            return h;
        }

        uint8_t Pick(std::initializer_list<uint8_t> from, uint32_t h)
        {
            return *(from.begin() + h % from.size());
        }

        int F(double v) { return int(std::floor(v)); }

        // brick in courses a unit high, a brick three long, laid in stretcher bond; now and then a darker one
        uint8_t Brick(double s, double t, int salt)
        {
            const int row = F(t);
            if (t - row < 0.25 && (row % 3) == 0) return col::Mortar;
            const int brick = F((s + (row & 1) * 1.5) / 3.0);
            const uint32_t h = Hash(brick, row, salt);
            if (h % 11 == 0) return Pick({ col::BrickDark, col::BrickD }, h >> 8);
            return Pick({ col::BrickA, col::BrickB, col::BrickC, col::BrickA, col::BrickB, col::BrickD }, h >> 4);
        }

        struct Opening { double s0, s1, t0, t1; bool door; };

        // a brick wall with stone corners and plinth, a stone band under the eaves and its windows and doors
        Paint Wall(double length, double height, std::vector<Opening> openings, int salt)
        {
            return [=](double s, double t) -> uint8_t {
                for (const Opening& o : openings)
                {
                    // the sill under a window, a course of dark headers over it
                    if (!o.door && t >= o.t0 - 1 && t < o.t0 && s >= o.s0 - 1 && s < o.s1 + 1) return col::StoneB;
                    if (t >= o.t1 && t < o.t1 + 1.5 && s >= o.s0 - 0.5 && s < o.s1 + 0.5) return F(s) & 1 ? col::Lintel : col::LintelB;
                    if (s < o.s0 || s >= o.s1 || t < o.t0 || t >= o.t1) continue;
                    const bool frame = s < o.s0 + 0.75 || s >= o.s1 - 0.75 || t >= o.t1 - 0.75 || (!o.door && t < o.t0 + 0.5);
                    if (frame) return col::Stone;
                    if (o.door)
                    {
                        // a fanlight over a panelled door, painted green
                        if (t >= o.t1 - 3) return std::fmod(s - o.s0, 2.0) < 0.6 ? col::Stone : col::GlassB;
                        const double ds = s - o.s0, w = o.s1 - o.s0;
                        if (std::fabs(ds - w * 0.5) < 0.4) return col::GreenDark;
                        return std::fmod(t - o.t0, 4.0) < 0.6 ? col::GreenDark : col::Green;
                    }
                    // sash windows: two panes over two, the upper darker
                    const double mid = (o.t0 + o.t1) * 0.5, cs = (o.s0 + o.s1) * 0.5;
                    if (std::fabs(t - mid) < 0.4 || std::fabs(s - cs) < 0.35) return col::Stone;
                    return t > mid ? (Hash(F(s), F(t), salt) & 3 ? col::GlassDark : col::GlassB) : (Hash(F(s), F(t), salt) & 3 ? col::GlassA : col::GlassC);
                }
                if (s < 1.5 || s > length - 1.5) return (F(t / 2) & 1) ? col::StoneB : col::Stone;       // quoins
                if (t < 1.5) return Hash(F(s / 4), 0, salt) & 1 ? col::BrickDeep : col::BrickDark;         // plinth
                if (t > height - 1.5 && t <= height) return col::StoneC;                                   // eaves band
                return Brick(s, t, salt);
            };
        }

        // a gable end: brick up to the roof's line, a cream bargeboard under it
        Paint Gable(double length, double eaves, double ridge, std::vector<Opening> openings, int salt)
        {
            const Paint wall = Wall(length, eaves, std::move(openings), salt);
            return [=](double s, double t) -> uint8_t {
                if (t <= eaves) return wall(s, t);
                const double line = eaves + (ridge - eaves) * (1.0 - std::fabs(2.0 * s / length - 1.0));
                if (t > line - 1.2) return col::Stone;
                return Brick(s, t, salt);
            };
        }

        // slates in courses, streaked along them light and dark as the game's own roofs are, a darker ridge, a gutter
        Paint Slate(double slope, int salt)
        {
            return [=](double s, double t) -> uint8_t {
                if (t > slope - 1.2) return col::SlateD;
                if (t < 0.8) return col::SlateDark;
                const int course = F(t / 2.0);
                const uint32_t streak = Hash(F(s / 7.0 + course * 0.37), course, salt);
                const uint32_t h = Hash(F(s / 2.0), F(t), salt + 1);
                if (t - course * 2.0 < 0.45 && (h & 3) != 0) return col::SlateLine;
                if (streak % 5 == 0) return h % 3 ? col::SlateLight : col::PaveA;
                if (streak % 5 == 1) return h % 3 ? col::SlateC : col::SlateD;
                return Pick({ col::SlateA, col::SlateA, col::SlateA, col::SlateB, col::SlateA, col::SlateC }, h >> 4);
            };
        }

        // the canopy's roof: ribs down the slope on grey sheeting
        Paint CanopyRoof()
        {
            return [](double s, double t) -> uint8_t {
                const double r = std::fmod(std::fabs(s), 4.0);
                if (r < 0.7) return col::CanopyLine;
                if (t < 0.8) return col::CanopyDark;
                return Hash(F(s), F(t / 3), 7) % 5 ? col::CanopyA : col::CanopyB;
            };
        }

        Paint Under() { return [](double, double) -> uint8_t { return col::CanopyDark; }; }

        // the valance: boards a unit and a half wide, their ends cut to points (see-through between)
        Paint Valance(double depth)
        {
            return [=](double s, double t) -> uint8_t {
                const double f = std::fmod(std::fabs(s), 3.0) / 3.0;
                if (t < 1.8 * std::fabs(2.0 * f - 1.0)) return 0;
                if (t > depth - 0.6) return col::Green;
                return f < 0.15 ? col::StoneShade : col::Stone;
            };
        }

        Paint Solid(std::initializer_list<uint8_t> from, int salt)
        {
            std::vector<uint8_t> c(from);
            return [=](double s, double t) -> uint8_t { return c[Hash(F(s), F(t), salt) % c.size()]; };
        }

        // the platform: flagstones, the edge along the line in white stone
        Paint Paving(double edgeAt, int salt)
        {
            return [=](double s, double t) -> uint8_t {
                if (std::fabs(t - edgeAt) < 2.0) return std::fmod(std::fabs(s), 4.0) < 0.5 ? col::StoneShade : col::Stone;
                const int row = F(t / 4.0);
                const double ss = s + (row & 1) * 2.5;
                if (t - row * 4.0 < 0.5 || std::fmod(std::fabs(ss), 5.0) < 0.5) return col::PaveLine;
                return Pick({ col::PaveA, col::PaveB, col::PaveC, col::PaveA, col::PaveD }, Hash(F(ss / 5), row, salt));
            };
        }

        // a white paling fence: pales a unit wide with gaps, two rails
        Paint Paling()
        {
            return [](double s, double t) -> uint8_t {
                const bool rail = std::fabs(t - 1.5) < 0.5 || std::fabs(t - 4.5) < 0.5;
                if (std::fmod(std::fabs(s), 2.0) >= 1.0 && !rail) return 0;
                return rail ? col::StoneShade : col::Stone;
            };
        }

        // the name board: a white border round dark blue, a line of white letters
        Paint Board(double length, double height)
        {
            return [=](double s, double t) -> uint8_t {
                if (s < 0.6 || s > length - 0.6 || t < 0.6 || t > height - 0.6) return col::Letter;
                if (t > height * 0.3 && t < height * 0.7 && s > 1.5 && s < length - 1.5)
                    if (Hash(F(s * 1.5), F(t * 2), 3) % 3 == 0 || F(s * 1.5) % 3 == 0) return col::Letter;
                return col::BoardBlue;
            };
        }

        // the model is drawn up in units of two thirds of the world's (the game's railways are wide: two tracks and their
        // ballast about 110 world units across), its paint scaled with it
        constexpr double Scale = 1.5;

        struct Builder
        {
            double c = 1, s = 0, uc = 0, vc = 0;
            std::vector<MadeFace> faces;

            V3 W(double u, double v, double z) const
            {
                const double uu = (u - uc) * Scale, vv = (v - vc) * Scale;
                return { uu * c - vv * s, uu * s + vv * c, z * Scale };
            }
            void Poly(std::initializer_list<V3> local, V3 inside, Paint paint)
            {
                MadeFace f;
                for (const V3& p : local) f.corners.push_back(W(p[0], p[1], p[2]));
                f.inside = W(inside[0], inside[1], inside[2]);
                f.paint = [paint = std::move(paint)](double s, double t) { return paint(s / Scale, t / Scale); };
                faces.push_back(std::move(f));
            }
            // a box's sides (each painted with s along it from its lower u or v end, t up) and top
            void Box(double u0, double u1, double v0, double v1, double z0, double z1, const Paint& side, const Paint& top, bool bottom = false)
            {
                const V3 in{ (u0 + u1) / 2, (v0 + v1) / 2, (z0 + z1) / 2 };
                Poly({ { u0, v0, z0 }, { u1, v0, z0 }, { u1, v0, z1 }, { u0, v0, z1 } }, in, side);
                Poly({ { u0, v1, z0 }, { u1, v1, z0 }, { u1, v1, z1 }, { u0, v1, z1 } }, in, side);
                Poly({ { u0, v0, z0 }, { u0, v1, z0 }, { u0, v1, z1 }, { u0, v0, z1 } }, in, side);
                Poly({ { u1, v0, z0 }, { u1, v1, z0 }, { u1, v1, z1 }, { u1, v0, z1 } }, in, side);
                Poly({ { u0, v0, z1 }, { u1, v0, z1 }, { u1, v1, z1 }, { u0, v1, z1 } }, in, top);
                if (bottom) Poly({ { u0, v0, z0 }, { u1, v0, z0 }, { u1, v1, z0 }, { u0, v1, z0 } }, in, top);
            }
            // a thin sheet seen from both sides
            void Sheet(std::initializer_list<V3> local, V3 normalSide, Paint paint)
            {
                V3 m{ 0, 0, 0 };
                for (const V3& p : local) { m[0] += p[0] / double(local.size()); m[1] += p[1] / double(local.size()); m[2] += p[2] / double(local.size()); }
                Poly(local, { m[0] - normalSide[0], m[1] - normalSide[1], m[2] - normalSide[2] }, paint);
                Poly(local, { m[0] + normalSide[0], m[1] + normalSide[1], m[2] + normalSide[2] }, paint);
            }
        };
    }

    std::vector<MadeFace> Faces(double heading)
    {
        Builder b;
        const double a = heading * 3.14159265358979323846 / 180.0;
        b.c = std::cos(a); b.s = std::sin(a);

        // Along the line u, across it v (the line at v < -20, the building at v > 4), z up; the point in the middle
        constexpr double PlatU = 66, Ramp = 10, Edge = -20, Back = 4, PlatZ = 4;
        constexpr double BU0 = -40, BU1 = 20, BV0 = Back, BV1 = 32, Eaves = 24, RidgeZ = 38;
        constexpr double RidgeV = (BV0 + BV1) / 2, Over = 2;
        b.uc = (BU0 + BU1) / 2;
        b.vc = (BV0 + BV1) / 2;

        // the platform, a ramp down at each end
        const Paint paving = Paving(1.0, 11), face = Solid({ col::BrickD, col::BrickDark, col::BrickA, col::BrickDeep }, 12);
        b.Poly({ { -PlatU, Edge, PlatZ }, { PlatU, Edge, PlatZ }, { PlatU, Back, PlatZ }, { -PlatU, Back, PlatZ } }, { 0, -8, 0 }, paving);
        b.Poly({ { -PlatU, Edge, 0 }, { PlatU, Edge, 0 }, { PlatU, Edge, PlatZ }, { -PlatU, Edge, PlatZ } }, { 0, -8, 2 }, face);
        b.Poly({ { -PlatU, Back, 0 }, { PlatU, Back, 0 }, { PlatU, Back, PlatZ }, { -PlatU, Back, PlatZ } }, { 0, -8, 2 }, face);
        for (int end : { -1, 1 })
        {
            const double u0 = end * PlatU, u1 = end * (PlatU + Ramp);
            b.Poly({ { u0, Edge, PlatZ }, { u1, Edge, 0 }, { u1, Back, 0 }, { u0, Back, PlatZ } }, { u0, -8, 0 }, Solid({ col::PaveA, col::PaveC, col::PaveD }, 13));
            b.Poly({ { u0, Edge, 0 }, { u1, Edge, 0 }, { u0, Edge, PlatZ } }, { u0, -8, 1 }, face);
            b.Poly({ { u0, Back, 0 }, { u1, Back, 0 }, { u0, Back, PlatZ } }, { u0, -8, 1 }, face);
        }

        // the booking office
        const double len = BU1 - BU0, depth = BV1 - BV0;
        const V3 in{ (BU0 + BU1) / 2, RidgeV, 10 };
        // its platform side: windows either side of the door
        b.Poly({ { BU0, BV0, 0 }, { BU1, BV0, 0 }, { BU1, BV0, Eaves }, { BU0, BV0, Eaves } }, in,
               Wall(len, Eaves, { { 6, 11, PlatZ + 5, PlatZ + 14, false }, { 16, 21, PlatZ + 5, PlatZ + 14, false },
                                  { 27, 34, PlatZ, PlatZ + 15, true }, { 40, 45, PlatZ + 5, PlatZ + 14, false },
                                  { 50, 55, PlatZ + 5, PlatZ + 14, false } }, 1));
        // the road side: the way in, and two windows
        b.Poly({ { BU0, BV1, 0 }, { BU1, BV1, 0 }, { BU1, BV1, Eaves }, { BU0, BV1, Eaves } }, in,
               Wall(len, Eaves, { { 7, 13, 6, 16, false }, { 25, 33, 0, 16, true }, { 45, 51, 6, 16, false } }, 2));
        // the gable ends, a window in each
        for (int end = 0; end < 2; end++)
        {
            const double u = end ? BU1 : BU0;
            b.Poly({ { u, BV0, 0 }, { u, BV1, 0 }, { u, BV1, Eaves }, { u, RidgeV, RidgeZ }, { u, BV0, Eaves } }, in,
                   Gable(depth, Eaves, RidgeZ, { { depth / 2 - 3, depth / 2 + 3, 8, 17, false } }, 3 + end));
        }
        // the roof, over the walls all round
        const double run = RidgeV - BV0, rise = RidgeZ - Eaves, drop = rise * Over / run;
        const double slope = std::hypot(run + Over, rise + drop);
        b.Poly({ { BU0 - Over, BV0 - Over, Eaves - drop }, { BU1 + Over, BV0 - Over, Eaves - drop }, { BU1 + Over, RidgeV, RidgeZ }, { BU0 - Over, RidgeV, RidgeZ } },
               in, Slate(slope, 5));
        b.Poly({ { BU0 - Over, BV1 + Over, Eaves - drop }, { BU1 + Over, BV1 + Over, Eaves - drop }, { BU1 + Over, RidgeV, RidgeZ }, { BU0 - Over, RidgeV, RidgeZ } },
               in, Slate(slope, 6));
        // (its underside, for Walk about)
        b.Poly({ { BU0 - Over, BV0 - Over, Eaves - drop }, { BU1 + Over, BV0 - Over, Eaves - drop }, { BU1 + Over, BV1 + Over, Eaves - drop }, { BU0 - Over, BV1 + Over, Eaves - drop } },
               { in[0], in[1], RidgeZ + 10 }, Under());
        // the chimney stack and its pots
        const Paint chimney = [](double s, double t) -> uint8_t { return t > 41 ? col::SlateLine : Brick(s, t, 9); };
        b.Box(BU1 - 14, BU1 - 8, RidgeV + 2, RidgeV + 7, 0, 44, chimney, Solid({ col::SlateLine, col::SlateDark }, 10));
        for (int k = 0; k < 2; k++)
            b.Box(BU1 - 13 + k * 2.6, BU1 - 11.5 + k * 2.6, RidgeV + 3.5, RidgeV + 5, 44, 47, Solid({ col::Pot, col::PotB }, 14 + k), Solid({ col::SlateDark }, 16));

        // the canopy over the platform, from the office's wall on iron posts, its edge fretted
        constexpr double CU0 = -50, CU1 = 34, CV = -15, CZWall = 19, CZEdge = 16, Fret = 3.5, PostV = -13;
        b.Poly({ { CU0, CV, CZEdge }, { CU1, CV, CZEdge }, { CU1, BV0, CZWall }, { CU0, BV0, CZWall } }, { 0, -5, 0 }, CanopyRoof());
        b.Poly({ { CU0, CV, CZEdge - 0.4 }, { CU1, CV, CZEdge - 0.4 }, { CU1, BV0, CZWall - 0.4 }, { CU0, BV0, CZWall - 0.4 } }, { 0, -5, 30 }, Under());
        b.Sheet({ { CU0, CV, CZEdge - Fret }, { CU1, CV, CZEdge - Fret }, { CU1, CV, CZEdge }, { CU0, CV, CZEdge } }, { 0, 1, 0 }, Valance(Fret));
        for (double u : { CU0, CU1 })
            b.Sheet({ { u, CV, CZEdge - Fret }, { u, BV0, CZWall - Fret }, { u, BV0, CZWall }, { u, CV, CZEdge } }, { 1, 0, 0 }, Valance(Fret));
        const Paint iron = Solid({ col::Green, col::GreenDark }, 17);
        for (double u : { CU0 + 4.0, CU0 + 30.0, CU0 + 56.0, CU1 - 4.0 })
            b.Box(u - 0.75, u + 0.75, PostV - 0.75, PostV + 0.75, PlatZ, CZEdge, iron, iron);

        // a paling fence along the back of the platform where the office isn't
        b.Sheet({ { -PlatU, Back - 0.5, PlatZ }, { BU0, Back - 0.5, PlatZ }, { BU0, Back - 0.5, PlatZ + 6 }, { -PlatU, Back - 0.5, PlatZ + 6 } }, { 0, 1, 0 }, Paling());
        b.Sheet({ { BU1, Back - 0.5, PlatZ }, { PlatU, Back - 0.5, PlatZ }, { PlatU, Back - 0.5, PlatZ + 6 }, { BU1, Back - 0.5, PlatZ + 6 } }, { 0, 1, 0 }, Paling());

        // two lamps near the ends, the name board between the canopy and the far ramp
        for (double u : { -PlatU + 6, PlatU - 6 })
        {
            b.Box(u - 0.5, u + 0.5, Edge + 4.5, Edge + 5.5, PlatZ, PlatZ + 14, iron, iron);
            b.Box(u - 1.5, u + 1.5, Edge + 3.5, Edge + 6.5, PlatZ + 14, PlatZ + 17,
                  [](double, double t) -> uint8_t { return t < 0.5 ? col::Iron : col::Lamp; }, Solid({ col::Iron, col::IronB }, 18));
        }
        const double bu0 = CU1 + 8, bu1 = CU1 + 22, bv = Edge + 8;
        for (double u : { bu0 + 1, bu1 - 1 }) b.Box(u - 0.5, u + 0.5, bv - 0.5, bv + 0.5, PlatZ, PlatZ + 11, iron, iron);
        b.Sheet({ { bu0, bv, PlatZ + 6 }, { bu1, bv, PlatZ + 6 }, { bu1, bv, PlatZ + 11 }, { bu0, bv, PlatZ + 11 } }, { 0, 1, 0 }, Board(bu1 - bu0, 5));
        return std::move(b.faces);
    }

    MadeIob Make(double heading)
    {
        return MakeIob(Faces(heading));
    }

    void ApplyType(std::map<int, ObjOjd::UnitData>& units)
    {
        auto t = units.find(Type);
        if (t == units.end()) return;
        ObjOjd::UnitData& u = t->second;
        if (auto cottage = units.find(238); cottage != units.end())
        {
            u.armourRaw = cottage->second.armourRaw;
            u.armourFaction = cottage->second.armourFaction;
            u.armourMuls = cottage->second.armourMuls;
            u.parts = cottage->second.parts;            // its shadow
            u.size40 = cottage->second.size40;
        }
        u.category = 0;
        u.field28 = GTypeFor(0);
        // the scenery's +0x44 and +0x46 are radii (the game writes its model's over +0x44): the office's
        u.hitPoints = u.currentHitPoints = Radius;
    }

    Spot Snap(const std::vector<railways::Line>& lines, const Landscape& land, double x, double y, bool flip)
    {
        Spot spot{ false, int(x), int(y), 0 };
        const railways::Near near = railways::Nearest(lines, x, y);
        if (!near.found || near.distance > SnapReach) return spot;
        const railways::Line& line = lines[near.line];
        double dx = 1, dy = 0;
        // the track's way here: its chord over the platform's length, else (where it bends or ends) its own segment's
        const bool straight = railways::Straight(line, near.along, 130, 10, dx, dy);
        if (!straight)
        {
            const auto a = railways::At(line, near.along - 20), b = railways::At(line, near.along + 20);
            const double len = std::hypot(b[0] - a[0], b[1] - a[1]);
            if (len > 0) { dx = (b[0] - a[0]) / len; dy = (b[1] - a[1]) / len; }
        }
        double side = (x - near.x) * -dy + (y - near.y) * dx >= 0 ? 1.0 : -1.0;
        if (flip) side = -side;
        const double vx = -dy * side, vy = dx * side;       // away from the track
        const double px = near.x + vx * CentreOffset, py = near.y + vy * CentreOffset;
        double heading = std::atan2(dy, dx) * 180.0 / 3.14159265358979323846;
        if (side < 0) heading += 180;
        spot.x = int(std::lround(px));
        spot.y = int(std::lround(py));
        spot.heading = int(std::lround(std::fmod(heading + 720.0, 360.0))) % 360;
        if (!straight) return spot;
        // the ground it takes: the platform (from its edge, beside the track, a little in) to the office's back, its
        // whole length; along u (the track's way, the heading's) and v (away from the track)
        const double ux = vy, uy = -vx;     // (the heading's own way: v turned back a quarter)
        const double cell = double(land.Cell()) / 65536.0;
        const int worldH = int((int64_t(land.Height()) * land.Cell()) >> 16);
        for (double u = -100; u <= 130; u += 10)
            for (double v = -40; v <= 22; v += 10)
            {
                const double wx = px + ux * u + vx * v, wy = py + uy * u + vy * v;
                if (wx < cell || wy < cell || wx >= land.WorldWidth() - cell || wy >= worldH - cell) return spot;
                const int tx = int(wx / cell), ty = int(wy / cell);
                const int kind = land.At(tx, ty).atm & 15;
                if (Landscape::IsWater(kind) || kind == Landscape::Impassable || kind == Landscape::NoBuild || kind == 12) return spot;
                // nothing nearer than this line's middle would be (another railway under it, or a bend of this one)
                if (railways::Nearest(lines, wx, wy).distance < CentreOffset + v - 12) return spot;
            }
        spot.ok = true;
        return spot;
    }

    std::vector<SceneryObject> SectorStations(int sector, const std::vector<railways::Line>& lines, const Landscape& land)
    {
        // (round 606, placed again in 607 by snapping) a point on the side each station stands, by a straight stretch
        // of each of these sectors' lines clear of roads, rivers and towns
        struct Row { int sector; int x, y; };
        static const Row Rows[] = {
            { 8, 1150, 1827 },      // beside the town's line, south of it
            { 10, 2137, 2431 },     // north of the river, east of the line
            { 16, 2164, 3924 },     // south of the river, west of the line
            { 19, 1379, 1667 },     // the north-west line, west of it
        };
        std::vector<SceneryObject> out;
        for (const Row& r : Rows)
            if (r.sector == sector)
            {
                const Spot s = Snap(lines, land, r.x, r.y);
                if (!s.ok) continue;
                SceneryObject o;
                o.type = Type;
                o.x = s.x;
                o.y = s.y;
                o.extra[0] = s.heading;
                out.push_back(o);
            }
        return out;
    }

    std::vector<SceneryObject> RuleStations(const std::vector<railways::Line>& lines, const Landscape& land, int w, int h, int inside)
    {
        std::vector<SceneryObject> out;
        for (const railways::Line& l : lines)
        {
            const double len = railways::Length(l);
            if (len < RuleLength) continue;
            bool placed = false;
            for (double off = 0; !placed && off <= len / 2 - 300; off += 100)
                for (double along : { len / 2 + off, len / 2 - off })
                {
                    if (placed) break;
                    const auto p = railways::At(l, along);
                    const auto q = railways::At(l, std::min(len, along + 50));
                    const auto r = railways::At(l, std::max(0.0, along - 50));
                    double dx = q[0] - r[0], dy = q[1] - r[1];
                    const double d = std::hypot(dx, dy);
                    if (d < 1) continue;
                    dx /= d; dy /= d;
                    for (int side : { 1, -1 })
                    {
                        const Spot s = Snap(lines, land, p[0] - dy * CentreOffset * side, p[1] + dx * CentreOffset * side);
                        if (!s.ok || s.x < inside || s.y < inside || s.x > w - inside || s.y > h - inside) continue;
                        bool clear = true;
                        for (const SceneryObject& o : out) if (std::hypot(double(o.x - s.x), double(o.y - s.y)) < RuleApart) clear = false;
                        if (!clear) continue;
                        SceneryObject o;
                        o.type = Type;
                        o.x = s.x;
                        o.y = s.y;
                        o.extra[0] = s.heading;
                        out.push_back(o);
                        placed = true;
                        break;
                    }
                }
        }
        return out;
    }

    int SectorStationCount(int landSector)
    {
        // (the rows of SectorStations; kept in step with it)
        return landSector == 8 || landSector == 10 || landSector == 16 || landSector == 19 ? 1 : 0;
    }

    Tally Count(const std::vector<Standing>& standing)
    {
        // a pair: two stations turned half a turn from each other (one each side of the line), their offices
        // within 320 world units (2 x CentreOffset across the line, and a little along it); each counted once
        Tally t;
        t.stations = int(standing.size());
        std::vector<bool> used(standing.size(), false);
        for (size_t i = 0; i < standing.size(); i++)
        {
            if (used[i]) continue;
            for (size_t j = i + 1; j < standing.size(); j++)
            {
                if (used[j]) continue;
                const int turn = ((standing[i].heading - standing[j].heading) % 360 + 360) % 360;
                if (std::abs(turn - 180) > 15) continue;
                const double dx = standing[i].x - standing[j].x, dy = standing[i].y - standing[j].y;
                if (dx * dx + dy * dy > 320.0 * 320.0) continue;
                used[i] = used[j] = true;
                t.pairs++;
                break;
            }
        }
        return t;
    }

    double ProductionFactor(const Tally& t)
    {
        return 1.0 + ProductionPerStation * std::max(0, t.stations) + ProductionPerPair * std::max(0, t.pairs);
    }

    double RailFactor(bool fromServed, bool toServed)
    {
        return 1.0 + RailPerEnd * (fromServed ? 1 : 0) + RailPerEnd * (toServed ? 1 : 0);
    }
}
