// MODERN (round 545, V034-PLAN.md Phase 4): a small 3D rasteriser, for the battle map seen from any side (Walk about
// and its view from above, docs/WALKABOUT.md). Triangles with a depth buffer, textured and sampled smoothly (bilinear,
// see-through texels left out by their coverage), drawn at twice the size and averaged down so every edge is smooth.
// No SDL, no battle: a camera, a target and triangles (tests/CoreTests.cpp checks it alone).
//
// World axes as the battle map's: x east, y down the map (south), z up (the landscape's height).
#pragma once
#include <cstdint>
#include <vector>

namespace wow::r3d
{
    struct Camera
    {
        double x = 0, y = 0, z = 0;     // where it is
        double yaw = 270;               // degrees, the way it looks across the map (270: up the map, the game's own way)
        double pitch = 0;               // degrees down from level
        double fov = 70;                // degrees across
        // a world point into the view: its screen place (in a w x h picture) and its distance ahead; false if it's
        // behind the camera (or nearer than `near`)
        bool Project(double wx, double wy, double wz, int w, int h, double& sx, double& sy, double& depth, double nearPlane = 4) const;
        // the camera's axes: right, up and forward, each three numbers
        void Axes(double r[3], double u[3], double f[3]) const;
    };

    // a picture as a texture: 0xAARRGGBB, alpha 0 see-through
    // (round 548) half: drawn at 50% over what's there (the battle's see-through bursts and smoke), its depth not
    // kept, so it's drawn after everything solid
    // (round 548) tint: when not 0, each texel half its own colour and half the tint's (the 3D view's "what's missing")
    struct Texture { const uint32_t* px = nullptr; int w = 0, h = 0; bool clampEdges = true; bool half = false; uint32_t tint = 0; };

    // world point; its texture place in texels; (round 546) its light, for an Indexed texture (0-255, 4 a level)
    struct Vertex { double x = 0, y = 0, z = 0; double u = 0, v = 0; double light = 0; };

    // (round 546) an 8-bit texture in rows of 256 (a WOF's atlas from a material's place: texel (u, v) at
    // px[v * 256 + u], u and v each kept to 0-255 as the game keeps them), coloured through a shade table's levels
    // (levels[n]: 256 colours, 0xRRGGBB), the light between two levels blended; colour 0 see-through when masked.
    // Sampling stays inside the texels box (u0..u1, v0..v1), so a face never takes its neighbours' texels.
    struct Indexed
    {
        const uint8_t* px = nullptr;
        size_t size = 0;
        const uint32_t* const* levels = nullptr;
        int levelCount = 0;
        bool masked = false;
        int u0 = 0, v0 = 0, u1 = 255, v1 = 255;
        // (round 547) a picture of any width (a building's): rows of `width`, u and v kept inside it, not wrapped
        int width = 256;
        bool wrap = true;
        uint32_t tint = 0;      // (round 548) as Texture's
    };

    class Target
    {
    public:
        // a picture of w x h, drawn at `super` times each way (2: four samples a pixel)
        Target(int w, int h, int super = 2);
        void Clear(uint32_t colour);
        // the sky: from `top` at the picture's top to `horizonColour` at the row the level ground's horizon is on
        void Sky(const Camera& cam, uint32_t top, uint32_t horizonColour);
        // one triangle: textured (tex) or flat (colour); depthBias pulls it toward the camera (world units: a
        // picture standing on the ground drawn over the ground it stands in)
        void Triangle(const Camera& cam, const Vertex v[3], const Texture* tex, uint32_t colour = 0xFF808080u, double depthBias = 0);
        // (round 546) the same through an 8-bit texture and a shade table, lit by the corners' light
        void Triangle(const Camera& cam, const Vertex v[3], const Indexed& tex, double depthBias = 0);
        // averaged down into a w x h picture
        void Resolve(uint32_t* out) const;
        int Width() const { return w; }
        int Height() const { return h; }
        int Super() const { return super; }
        // (for tests) a sample's colour and depth (1 / distance; 0 nothing drawn)
        uint32_t At(int x, int y) const { return colour[size_t(y) * size_t(sw) + size_t(x)]; }
        float DepthAt(int x, int y) const { return depth[size_t(y) * size_t(sw) + size_t(x)]; }
        int SampleWidth() const { return sw; }
        int SampleHeight() const { return sh; }

    private:
        // the rasteriser: each covered sample's texture place and light to a colour (false: see-through)
        using Shader = bool (*)(const void* ctx, double u, double v, double light, uint32_t& out);
        void Raster(const Camera& cam, const Vertex v[3], double depthBias, Shader shader, const void* ctx);
        int w, h, super, sw, sh;
        std::vector<uint32_t> colour;
        std::vector<float> depth;       // 1 / distance ahead: larger is nearer, 0 empty
    };

    // the texel at (u, v), bilinear: false where the texels round it are mostly see-through
    bool Sample(const Texture& t, double u, double v, uint32_t& out);
    // (round 546) an Indexed texel at (u, v) lit by `light`, bilinear: false where it's mostly see-through
    bool Sample(const Indexed& t, double u, double v, double light, uint32_t& out);
}
