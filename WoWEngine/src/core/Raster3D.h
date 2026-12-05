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
        bool Project(double wx, double wy, double wz, int w, int h, double& sx, double& sy, double& depth, double near = 4) const;
        // the camera's axes: right, up and forward, each three numbers
        void Axes(double r[3], double u[3], double f[3]) const;
    };

    // a picture as a texture: 0xAARRGGBB, alpha 0 see-through
    struct Texture { const uint32_t* px = nullptr; int w = 0, h = 0; bool clampEdges = true; };

    struct Vertex { double x = 0, y = 0, z = 0; double u = 0, v = 0; };    // world point; its texture place in texels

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
        int w, h, super, sw, sh;
        std::vector<uint32_t> colour;
        std::vector<float> depth;       // 1 / distance ahead: larger is nearer, 0 empty
    };

    // the texel at (u, v), bilinear: false where the texels round it are mostly see-through
    bool Sample(const Texture& t, double u, double v, uint32_t& out);
}
