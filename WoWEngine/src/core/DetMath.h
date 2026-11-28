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

    inline double Tan(double x) { return Sin(x) / Cos(x); }

    // (update 282) fdlibm's arctangent (s_atan.c): the argument cut to one of four ranges about 7/16, 11/16, 19/16
    // and 39/16, and an odd polynomial of degree 11 on what's left
    inline double Atan(double x)
    {
        static constexpr double AtanHi[4] = { 4.63647609000806093515e-01, 7.85398163397448278999e-01,
                                              9.82793723247329054082e-01, 1.57079632679489655800e+00 };
        static constexpr double AtanLo[4] = { 2.26987774529616870924e-17, 3.06161699786838301793e-17,
                                              1.39033110312309984516e-17, 6.12323399573676603587e-17 };
        static constexpr double AT[11] = { 3.33333333333329318027e-01, -1.99999999998764832476e-01,
                                           1.42857142725034663711e-01, -1.11111104054623557880e-01,
                                           9.09088713343650656196e-02, -7.69187620504482999495e-02,
                                           6.66107313738753120669e-02, -5.83357013379057348645e-02,
                                           4.97687799461593236017e-02, -3.65315727442169155270e-02,
                                           1.62858201153657823623e-02 };
        if (x != x) return x;
        const bool negative = x < 0.0;
        double a = negative ? -x : x;
        if (a >= 7.3786976294838206464e19) return negative ? -(AtanHi[3] + AtanLo[3]) : AtanHi[3] + AtanLo[3];   // 2^66
        int id;
        if (a < 0.4375)
        {
            if (a < 3.7252902984e-09) return x;     // 2^-28
            id = -1;
        }
        else if (a < 1.1875)
        {
            if (a < 0.6875) { id = 0; a = (2.0 * a - 1.0) / (2.0 + a); }
            else { id = 1; a = (a - 1.0) / (a + 1.0); }
        }
        else if (a < 2.4375) { id = 2; a = (a - 1.5) / (1.0 + 1.5 * a); }
        else { id = 3; a = -1.0 / a; }
        const double z = a * a, w = z * z;
        const double s1 = z * (AT[0] + w * (AT[2] + w * (AT[4] + w * (AT[6] + w * (AT[8] + w * AT[10])))));
        const double s2 = w * (AT[1] + w * (AT[3] + w * (AT[5] + w * (AT[7] + w * AT[9]))));
        double r;
        if (id < 0) r = a - a * (s1 + s2);
        else r = AtanHi[id] - ((a * (s1 + s2) - AtanLo[id]) - a);
        return negative ? -r : r;
    }

    // fdlibm's e_atan2.c for finite arguments: the quadrant from the signs, the angle from Atan(|y / x|)
    inline double Atan2(double y, double x)
    {
        constexpr double Pi = 3.1415926535897931160E+00, PiLo = 1.2246467991473531772E-16, PiO2 = 1.5707963267948965580E+00;
        if (x != x || y != y) return x + y;
        if (y == 0.0) return x >= 0.0 && !std::signbit(x) ? y : (std::signbit(y) ? -Pi : Pi);
        if (x == 0.0) return y < 0.0 ? -PiO2 : PiO2;
        const double z = Atan(std::fabs(y / x));
        if (x > 0.0) return y < 0.0 ? -z : z;
        const double r = Pi - (z - PiLo);
        return y < 0.0 ? -r : r;
    }

    // the arcsine as the angle of (sqrt(1 - x^2), x); |x| above 1 taken as 1
    inline double Asin(double x)
    {
        if (x > 1.0) x = 1.0;
        if (x < -1.0) x = -1.0;
        return Atan2(x, std::sqrt((1.0 - x) * (1.0 + x)));
    }

    // the length of (x, y): a square root is the same everywhere (IEEE), the library's hypot isn't
    inline double Hypot(double x, double y) { return std::sqrt(x * x + y * y); }

    // a whole power by repeated multiplying (the library's pow can differ in the last place)
    inline double PowInt(double base, int n)
    {
        double r = 1.0;
        for (int i = 0; i < n; i++) r *= base;
        return r;
    }
}
