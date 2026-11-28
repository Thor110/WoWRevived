// MODERN (update 279, the network game, docs/NETWORK.md N0.8): sine and cosine in plain IEEE double arithmetic,
// so every build on every system gets the same bits (a C library's sin and cos may differ in the last place, and in
// a lockstep game a difference grows until the two games disagree). Built with the sums kept as written (CMake:
// no fused multiply-add). The range reduction is Cody and Waite's with two constants (good to about 10^5 radians,
// far past the turns the game uses) and the polynomials are fdlibm's kernels (Sun, freely usable), within an ulp or
// so of the library's. Used for what the game computes (the steering, the shells, the placing, the units' parts);
// what's only drawn keeps the library's.
#pragma once
#include <cmath>
#include <cstdint>

namespace wow::detmath
{
    namespace detail
    {
        inline double KernelSin(double x)
        {
            constexpr double S1 = -1.66666666666666324348e-01, S2 = 8.33333333332248946124e-03,
                             S3 = -1.98412698298579493134e-04, S4 = 2.75573137070700676789e-06,
                             S5 = -2.50507602534068634195e-08, S6 = 1.58969099521155010221e-10;
            const double z = x * x, v = z * x;
            const double r = S2 + z * (S3 + z * (S4 + z * (S5 + z * S6)));
            return x + v * (S1 + z * r);
        }
        inline double KernelCos(double x)
        {
            constexpr double C1 = 4.16666666666666019037e-02, C2 = -1.38888888888741095749e-03,
                             C3 = 2.48015872894767294178e-05, C4 = -2.75573143513906633035e-07,
                             C5 = 2.08757232129817482790e-09, C6 = -1.13596475577881948265e-11;
            const double z = x * x;
            const double r = z * (C1 + z * (C2 + z * (C3 + z * (C4 + z * (C5 + z * C6)))));
            return 1.0 - (0.5 * z - z * r);
        }
        // x as k quarter turns and a remainder in [-pi/4, pi/4]
        inline double Reduce(double x, int64_t& k)
        {
            constexpr double InvPio2 = 6.36619772367581382433e-01, Pio2_1 = 1.57079632673412561417e+00,
                             Pio2_1t = 6.07710050650619224932e-11;
            const double n = std::floor(x * InvPio2 + 0.5);
            k = int64_t(n);
            return (x - n * Pio2_1) - n * Pio2_1t;
        }
    }

    inline double Sin(double x)
    {
        int64_t k = 0;
        const double r = detail::Reduce(x, k);
        switch (k & 3)
        {
        case 0: return detail::KernelSin(r);
        case 1: return detail::KernelCos(r);
        case 2: return -detail::KernelSin(r);
        default: return -detail::KernelCos(r);
        }
    }

    inline double Cos(double x)
    {
        int64_t k = 0;
        const double r = detail::Reduce(x, k);
        switch (k & 3)
        {
        case 0: return detail::KernelCos(r);
        case 1: return -detail::KernelSin(r);
        case 2: return -detail::KernelCos(r);
        default: return detail::KernelSin(r);
        }
    }

    // a whole power by repeated multiplying (the library's pow can differ in the last place)
    inline double PowInt(double base, int n)
    {
        double r = 1.0;
        for (int i = 0; i < n; i++) r *= base;
        return r;
    }
}
