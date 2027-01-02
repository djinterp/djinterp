/*******************************************************************************
* djinterp [math]                                                      t_plane.c
*
*   Conformance harness for c/math/plane.h, all three families. The _exact
* forms: against math_tests_geometry_refs.h's exact values, to the bit; against
* whole numbers on a grid, which shifted as far as the family holds it gives the
* same sides, areas and centroids; a square cut into four triangles, where each
* point lies in just one of them; and the ends of the range. With the last phase
* left out (D_CFG_MATH_LAST_PHASE at never) those are not run. The plain names:
* the form that D_CFG_MATH_GEOMETRY picks.
*   The _fast forms: each against the 2D shape header's former formulas,
* written out here in the same order with every step stored, on 100,000 random
* polygons and points per family - the same answers, bit for bit - and the
* geometry: a square contains its interior and not its outside, a rectangle's
* area and a triangle's centroid are what they are, a polygon's area does not
* depend on where its vertex list starts, and a degenerate polygon has no
* centroid.
*
*   Where the build fuses a multiply and an add written apart - gcc in its GNU
* modes on a target with the instruction, clang under -ffp-contract=fast
* (self_test.h's d_math_formulas_fuse) - the plain formulas' bits follow the
* build (S415), and the checks against the former formulas written out are left
* out; the harness says so.
*
*   Build (from the repo root), at any language level from C99, and with
* -mlong-double-64 or -mlong-double-128 on x86-64, for another long double,
* -DD_CFG_MATH_LAST_PHASE=1 or 3 for another last phase, or
* -DD_CFG_MATH_GEOMETRY=2 for the fast forms by the plain names:
*     cc -std=c99 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinc             \
*        tests/djinterp/modules/math/c/geometry/t_plane.c -o t_plane -lm
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/math/c/geometry/t_plane.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.06
*                                                            revised: 2026.12.31
*******************************************************************************/
// std
#include <float.h>   // LDBL_MANT_DIG, FLT_EPSILON, FLT_MAX
#include <math.h>    // HUGE_VAL
#include <stdio.h>   // printf
#include <string.h>  // strlen
// djinterp
// d_math_decimal_to_f
#include "../../../../../../inc/djinterp/modules/math/c/number/decimal.h"
// unit under test
#include "../../../../../../inc/djinterp/modules/math/c/geometry/plane.h"
// d_math_formulas_fuse
#include "../../../../../../inc/djinterp/modules/math/c/real/self_test.h"
// g_geometry_ref_polygon
#include "../math_tests_geometry_refs.h"

static long          g_checks   = 0;
static long          g_failures = 0;
static unsigned long g_state    = 1732050u;
// whether this build fuses a multiply and an add written apart: then the
// plain formulas' bits follow the build (S415), and the checks that a
// function's bits are another computation's are left out
static bool          g_fuses    = false;

static void
d_tests_expect(
    bool        _ok,
    const char* _what,
    int         _line
)
{
    ++g_checks;

    // report the first few failures with what was checked, and where
    if (!_ok)
    {
        ++g_failures;

        if (g_failures <= 40)
        {
            printf("  FAIL line %d: %s\n", _line, _what);
        }
    }

    return;
}

#define D_TESTS_EXPECT(ok, what)                                               \
    d_tests_expect((ok), (what), __LINE__)

static double
d_tests_random(void)
{
    g_state = (g_state * 1103515245u) + 12345u;

    return ((double)((g_state >> 4) % 2000003u) / 250000.0) - 4.0;
}

// one family's test: T its type, S its tag (f, dbl or ldbl), the end of its
// kernels' names
#define D_TESTS_PLANE_FAMILY(T, S)                                             \
/* the former formulas, every step stored */                                   \
static bool                                                                    \
d_tests_crosses_##S(const T* p, const T* a, const T* b)                        \
{                                                                              \
    if ((a[1] > p[1]) != (b[1] > p[1]))                                        \
    {                                                                          \
        volatile T dx = b[0] - a[0], dy = p[1] - a[1], den = b[1] - a[1];      \
        volatile T run = dx * dy;                                              \
        volatile T off = run / den;                                            \
        volatile T x = off + a[0];                                             \
        return (p[0] < x);                                                     \
    }                                                                          \
    return false;                                                              \
}                                                                              \
                                                                               \
static T                                                                       \
d_tests_cross_##S(const T* a, const T* b)                                      \
{                                                                              \
    volatile T first = a[0] * b[1], second = b[0] * a[1];                      \
    volatile T d = first - second;                                             \
    return d;                                                                  \
}                                                                              \
                                                                               \
static void                                                                    \
d_tests_plane_##S(void)                                                        \
{                                                                              \
    long trial = 0;                                                            \
                                                                               \
    for (trial = 0; trial < 100000; ++trial)                                   \
    {                                                                          \
        T      xy[16], p[2], c[2] = { (T)0, (T)0 };                            \
        size_t n = (size_t)(3 + (trial % 6)), i = 0, j = 0;                    \
        size_t crossings = 0;                                                  \
        T      sum = (T)0, cx = (T)0, cy = (T)0;                               \
                                                                               \
        for (i = 0; i < 2 * n; ++i)                                            \
        {                                                                      \
            xy[i] = (T)d_tests_random();                                       \
        }                                                                      \
        p[0] = (T)d_tests_random();                                            \
        p[1] = (T)d_tests_random();                                            \
                                                                               \
        /* the former loops */                                                 \
        for (i = 0, j = n - 1; i < n; j = i++)                                 \
        {                                                                      \
            crossings += d_tests_crosses_##S(p, xy + 2 * i, xy + 2 * j)        \
                             ? 1 : 0;                                          \
        }                                                                      \
        for (i = 0; i < n; ++i)                                                \
        {                                                                      \
            const size_t k = (i + 1) % n;                                      \
            const T      cr = d_tests_cross_##S(xy + 2 * i, xy + 2 * k);       \
            volatile T   sx = xy[2 * i] + xy[2 * k];                           \
            volatile T   sy = xy[2 * i + 1] + xy[2 * k + 1];                   \
            volatile T   tx = sx * cr, ty = sy * cr;                           \
            sum += cr;                                                         \
            cx  += tx;                                                         \
            cy  += ty;                                                         \
        }                                                                      \
                                                                               \
        D_TESTS_EXPECT(d_plane_polygon_contains_fast_##S(xy, n, p) ==          \
                       ((crossings % 2) == 1),                                 \
                       #S " polygon_contains is the former loop");             \
        {                                                                      \
            volatile T half = sum / (T)2;                                      \
            const T    area = (half < (T)0) ? -half : half;                    \
            /* the formula's bits follow a build that fuses (S415) */          \
            D_TESTS_EXPECT(g_fuses ||                                          \
                           (d_plane_polygon_area_fast_##S(xy, n) == area),     \
                           #S " polygon_area is the former shoelace sum");     \
        }                                                                      \
        if (d_plane_polygon_centroid_fast_##S(c, xy, n))                       \
        {                                                                      \
            volatile T den = (T)3 * sum;                                       \
            volatile T wx = cx / den, wy = cy / den;                           \
            D_TESTS_EXPECT( g_fuses || ((c[0] == wx) && (c[1] == wy)),         \
                            #S " polygon_centroid is the former formula");     \
        }                                                                      \
                                                                               \
        /* the area does not depend on where the list starts (to rounding) */  \
        {                                                                      \
            T      rot[16];                                                    \
            const T a0 = d_plane_polygon_area_fast_##S(xy, n);                 \
            for (i = 0; i < 2 * n; ++i)                                        \
            {                                                                  \
                rot[i] = xy[(i + 2) % (2 * n)];                                \
            }                                                                  \
            D_TESTS_EXPECT(                                                    \
                ((d_plane_polygon_area_fast_##S(rot, n) - a0) <                \
                 (T)1e-3 * ((T)1 + a0)) &&                                     \
                ((d_plane_polygon_area_fast_##S(rot, n) - a0) >                \
                 -(T)1e-3 * ((T)1 + a0)),                                      \
                #S " the area of a rotated vertex list");                      \
        }                                                                      \
    }                                                                          \
                                                                               \
    /* the cases */                                                            \
    {                                                                          \
        const T sq[8]  = { (T)0, (T)0, (T)2, (T)0, (T)2, (T)2, (T)0, (T)2 };   \
        const T in[2]  = { (T)1, (T)1 };                                       \
        const T out[2] = { (T)3, (T)1 };                                       \
        const T tri[6] = { (T)0, (T)0, (T)3, (T)0, (T)0, (T)3 };               \
        const T line[6] = { (T)0, (T)0, (T)1, (T)1, (T)2, (T)2 };              \
        T       c[2] = { (T)7, (T)7 };                                         \
                                                                               \
        D_TESTS_EXPECT( (d_plane_polygon_contains_fast_##S(sq, 4u, in))    &&  \
                        (!d_plane_polygon_contains_fast_##S(sq, 4u, out))  &&  \
                        (d_plane_polygon_area_fast_##S(sq, 4u) == (T)4),       \
                        #S " a square");                                       \
        D_TESTS_EXPECT( (d_plane_polygon_centroid_fast_##S(c, tri, 3u)) &&     \
                        (c[0] == (T)1) && (c[1] == (T)1),                      \
                        #S " a triangle's centroid");                          \
        c[0] = (T)7;                                                           \
        D_TESTS_EXPECT( (!d_plane_polygon_centroid_fast_##S(c, line, 3u)) &&   \
                        (c[0] == (T)7),                                        \
                        #S " a degenerate polygon: no centroid");              \
    }                                                                          \
                                                                               \
    return;                                                                    \
}

D_TESTS_PLANE_FAMILY(float,       f)
D_TESTS_PLANE_FAMILY(double,      dbl)
D_TESTS_PLANE_FAMILY(long double, ldbl)

// d_tests_part
//   an input, exactly: (m[0] 2^48 + m[1] 2^24 + m[2]) 2^e, the scaling in
// steps, each a power that pow2 reaches, so that only an exact last product can
// be subnormal.
#define D_TESTS_POWER_STEP (LDBL_MAX_EXP / 2)
static long double
d_tests_part(
    const struct dj_tests_geometry_part* _p
)
{
    const long double limb  = 16777216.0L;
    long double       value = ((((long double)_p->m[0] * limb) +
                                (long double)_p->m[1]) * limb) +
                              (long double)_p->m[2];
    int               e     = _p->e;

    while (e > D_TESTS_POWER_STEP)
    {
        value = value * d_internal_math_pow2_ldbl(D_TESTS_POWER_STEP);
        e     = e - D_TESTS_POWER_STEP;
    }

    while (e < -D_TESTS_POWER_STEP)
    {
        value = value * d_internal_math_pow2_ldbl(-D_TESTS_POWER_STEP);
        e     = e + D_TESTS_POWER_STEP;
    }

    return value * d_internal_math_pow2_ldbl(e);
}

// d_tests_grid
//   a whole number from -_most to _most.
static int
d_tests_grid(
    int _most
)
{
    g_state = (g_state * 1103515245u) + 12345u;

    return (int)((g_state >> 8) % (unsigned long)((2 * _most) + 1)) - _most;
}

// with no last phase these are what the pairs make of them
#define D_TESTS_SETTLED (D_CFG_MATH_LAST_PHASE != D_CFG_MATH_LAST_PHASE_NEVER)

// how many draws each of them takes: fewer where every sum is exact
#if (D_CFG_MATH_LAST_PHASE == D_CFG_MATH_LAST_PHASE_ALWAYS)
    #define D_TESTS_DRAWS 5000
#else
    #define D_TESTS_DRAWS 60000
#endif

// the families that hold a row: 1, 2 or 4, and a long double that is no x87's
// those that double does
#define D_TESTS_HOLDS(mask, family)                                            \
    ( (((mask) & (family)) != 0)  &&                                           \
      ( ((family) != 4)         ||                                             \
        (LDBL_MANT_DIG == 64)   ||                                             \
        (LDBL_MANT_DIG == 113)  ||                                             \
        (((mask) & 2) != 0) ) )

// D_TESTS_CHOSEN
//   function-like macro: a function's form that D_CFG_MATH_GEOMETRY picks; a
// macro, as it builds a name.
#if (D_CFG_MATH_GEOMETRY == D_CFG_MATH_GEOMETRY_FAST)
    #define D_TESTS_CHOSEN(name, S) d_plane_##name##_fast_##S
#else
    #define D_TESTS_CHOSEN(name, S) d_plane_##name##_exact_##S
#endif

// the exact forms: T the type, S its tag, READ its reading of a decimal, FAMILY
// its bit in a row's mask, and <float.h>'s names of it
#define D_TESTS_PLANE_EXACT(T, S, READ, FAMILY, EPS, MIN, MAX)                 \
/* the table: each answer and each value, to the bit */                        \
static void                                                                    \
d_tests_table_##S(void)                                                        \
{                                                                              \
    size_t r = 0u;                                                             \
                                                                               \
    for (r = 0u; r < (sizeof(g_geometry_ref_polygon) /                         \
                      sizeof(g_geometry_ref_polygon[0])); ++r)                 \
    {                                                                          \
        const struct dj_tests_geometry_ref* row = &g_geometry_ref_polygon[r];  \
        const size_t n = (size_t)row->corners;                                 \
        T            in[16]  = { (T)0 };                                       \
        T            want[4] = { (T)0 };                                       \
        T            c[2]    = { (T)0, (T)0 };                                 \
        size_t       i       = 0u;                                             \
        int          said    = 0;                                              \
                                                                               \
        if (!D_TESTS_HOLDS(row->mask, FAMILY))                                 \
        {                                                                      \
            continue;                                                          \
        }                                                                      \
                                                                               \
        for (i = 0u; i < ((2u * n) + 2u); ++i)                                 \
        {                                                                      \
            in[i] = (T)d_tests_part(&row->in[i]);                              \
        }                                                                      \
                                                                               \
        for (i = 0u; i < 4u; ++i)                                              \
        {                                                                      \
            (void)READ(&want[i], row->want[i], strlen(row->want[i]));          \
        }                                                                      \
                                                                               \
        said = (d_plane_polygon_contains_exact_##S(in, n, in + (2u * n))       \
                    ? 1 : 0) +                                                 \
               (d_plane_ray_crosses_exact_##S(in + (2u * n), in, in + 2)       \
                    ? 2 : 0) +                                                 \
               (d_plane_polygon_centroid_exact_##S(c, in, n) ? 4 : 0);         \
        D_TESTS_EXPECT(said == row->said,                                      \
                       #S " the table: inside, a side, a centroid");           \
        D_TESTS_EXPECT(d_plane_polygon_area_exact_##S(in, n) == want[0],       \
                       #S " the table: an area");                              \
        D_TESTS_EXPECT( (c[0] == want[1]) &&                                   \
                        (c[1] == want[2]),                                     \
                        #S " the table: a centroid");                          \
        D_TESTS_EXPECT(d_plane_cross_exact_##S(in, in + 2) == want[3],         \
                       #S " the table: a cross product");                      \
    }                                                                          \
                                                                               \
    return;                                                                    \
}                                                                              \
                                                                               \
/* points of a grid, against whole numbers; the same grid shifted as far */    \
/* as the family holds it, and scaled, gives the same answers            */    \
static void                                                                    \
d_tests_grids_##S(void)                                                        \
{                                                                              \
    const T far_off = (T)1 / (EPS * (T)64);                                    \
    long    trial   = 0;                                                       \
                                                                               \
    for (trial = 0; trial < D_TESTS_DRAWS; ++trial)                            \
    {                                                                          \
        const size_t n     = (size_t)(3 + (trial % 4));                        \
        const T      shift = ((trial % 3) == 0) ? (T)0 : far_off;              \
        const T      scale = ((trial % 5) == 0) ? (T)0.0009765625 : (T)1;      \
        int          at[14] = { 0 };                                           \
        T            xy[14] = { (T)0 };                                        \
        T            c[2]   = { (T)0, (T)0 };                                  \
        size_t       i      = 0u;                                              \
        size_t       j      = n - 1u;                                          \
        long         twice  = 0;                                               \
        int          inside = 0;                                               \
        const int*   p      = at + 12;                                         \
                                                                               \
        for (i = 0u; i < 14u; ++i)                                             \
        {                                                                      \
            at[i] = d_tests_grid(4);                                           \
            xy[i] = ((T)at[i] + shift) * scale;                                \
        }                                                                      \
                                                                               \
        for (i = 0u; i < n; j = i++)                                           \
        {                                                                      \
            const int* a     = at + (2u * i);                                  \
            const int* b     = at + (2u * j);                                  \
            const int  side  = ((b[0] - a[0]) * (p[1] - a[1])) -               \
                               ((p[0] - a[0]) * (b[1] - a[1]));                \
            const bool meets = ((a[1] > p[1]) != (b[1] > p[1])) &&             \
                               ((b[1] > p[1]) ? (side > 0) : (side < 0));      \
                                                                               \
            inside += meets ? 1 : 0;                                           \
            twice  += (long)((b[0] * a[1]) - (a[0] * b[1]));                   \
            D_TESTS_EXPECT(                                                    \
                d_plane_ray_crosses_exact_##S(xy + 12, xy + (2u * i),          \
                                              xy + (2u * j)) == meets,         \
                #S " a side of a grid's polygon");                             \
        }                                                                      \
                                                                               \
        D_TESTS_EXPECT(d_plane_polygon_contains_exact_##S(xy, n, xy + 12) ==   \
                       ((inside % 2) == 1),                                    \
                       #S " a grid's point in its polygon");                   \
        D_TESTS_EXPECT(                                                        \
            d_plane_polygon_area_exact_##S(xy, n) ==                           \
            (((T)((twice < 0) ? -twice : twice) / (T)2) * (scale * scale)),    \
            #S " a grid's area, wherever it lies");                            \
        D_TESTS_EXPECT(d_plane_polygon_centroid_exact_##S(c, xy, n) ==         \
                       (twice != 0),                                           \
                       #S " a centroid where there is an area");               \
    }                                                                          \
                                                                               \
    return;                                                                    \
}                                                                              \
                                                                               \
/* four triangles about a point of a square: every other point of it     */    \
/* lies in one of them, on a side that two of them share too             */    \
static void                                                                    \
d_tests_parts_##S(void)                                                        \
{                                                                              \
    long trial = 0;                                                            \
                                                                               \
    for (trial = 0; trial < D_TESTS_DRAWS; ++trial)                            \
    {                                                                          \
        const T sq[10] = { (T)-4, (T)-4, (T)4, (T)-4, (T)4, (T)4, (T)-4,       \
                           (T)4, (T)-4, (T)-4 };                               \
        T       p[2]   = { (T)0, (T)0 };                                       \
        T       m[2]   = { (T)0, (T)0 };                                       \
        int     in     = 0;                                                    \
        int     i      = 0;                                                    \
        const int k    = (int)(trial % 4);                                     \
        const T t      = (T)((d_tests_random() + 4.0) / 8.0);                  \
                                                                               \
        m[0] = (T)(d_tests_random() * 0.9);                                    \
        m[1] = (T)(d_tests_random() * 0.9);                                    \
                                                                               \
        if ((trial % 2) == 0)                                                  \
        {                                                                      \
            /* on a shared side, as near as the type has it */                 \
            p[0] = m[0] + (T)((sq[2 * k] - m[0]) * t);                         \
            p[1] = m[1] + (T)((sq[(2 * k) + 1] - m[1]) * t);                   \
        }                                                                      \
        else                                                                   \
        {                                                                      \
            p[0] = (T)d_tests_random();                                        \
            p[1] = (T)d_tests_random();                                        \
        }                                                                      \
                                                                               \
        for (i = 0; i < 4; ++i)                                                \
        {                                                                      \
            T tri[6] = { (T)0 };                                               \
                                                                               \
            tri[0] = m[0];                                                     \
            tri[1] = m[1];                                                     \
            tri[2] = sq[2 * i];                                                \
            tri[3] = sq[(2 * i) + 1];                                          \
            tri[4] = sq[(2 * i) + 2];                                          \
            tri[5] = sq[(2 * i) + 3];                                          \
            in    += d_plane_polygon_contains_exact_##S(tri, 3u, p) ? 1 : 0;   \
        }                                                                      \
                                                                               \
        D_TESTS_EXPECT(in == (d_plane_polygon_contains_exact_##S(sq, 4u, p)    \
                                  ? 1 : 0),                                    \
                       #S " a point lies in one of four parts");               \
    }                                                                          \
                                                                               \
    return;                                                                    \
}                                                                              \
                                                                               \
/* the ends of the range, and what is no number */                             \
static void                                                                    \
d_tests_plane_ends_##S(void)                                                   \
{                                                                              \
    const T most   = MAX;                                                      \
    const T least  = MIN * EPS;                                                \
    const T none   = (T)HUGE_VAL - (T)HUGE_VAL;                                \
    const T big[6] = { -most, -most, most, -most, (T)0, most };                \
    const T low[6] = { (T)0, (T)0, least, (T)0, (T)0, least };                 \
    const T odd[6] = { (T)0, (T)0, (T)HUGE_VAL, (T)0, (T)0, (T)1 };            \
    const T nan[6] = { (T)0, (T)0, none, (T)0, (T)0, (T)1 };                   \
    const T in[2]  = { (T)0, (T)0 };                                           \
    const T by[2]  = { least, least };                                         \
    T       c[2]   = { (T)7, (T)7 };                                           \
                                                                               \
    D_TESTS_EXPECT( (d_plane_polygon_contains_exact_##S(big, 3u, in))  &&      \
                    (d_plane_polygon_area_exact_##S(big, 3u) > most)   &&      \
                    (d_plane_polygon_centroid_exact_##S(c, big, 3u))   &&      \
                    (c[0] == (T)0)                                     &&      \
                    (c[1] < (T)0)                                      &&      \
                    (c[1] > -most),                                            \
                    #S " a triangle as large as there is");                    \
    D_TESTS_EXPECT( (!d_plane_polygon_contains_exact_##S(low, 3u, by))  &&     \
                    (d_plane_polygon_area_exact_##S(low, 3u) == (T)0)   &&     \
                    (d_plane_polygon_centroid_exact_##S(c, low, 3u))    &&     \
                    (c[0] == (T)0)                                      &&     \
                    (c[1] == (T)0),                                            \
                    #S " a triangle as small as there is");                    \
    D_TESTS_EXPECT( (!(d_plane_polygon_area_exact_##S(odd, 3u) < most)) &&     \
                    (!(d_plane_polygon_area_exact_##S(nan, 3u) < most)),       \
                    #S " a corner at infinity, and one nowhere");              \
    c[0] = (T)7;                                                               \
    D_TESTS_EXPECT( (d_plane_polygon_area_exact_##S(big, 2u) == (T)0)  &&      \
                    (!d_plane_polygon_centroid_exact_##S(c, big, 2u))  &&      \
                    (c[0] == (T)7),                                            \
                    #S " no polygon of two corners");                          \
                                                                               \
    return;                                                                    \
}                                                                              \
                                                                               \
/* the plain names, as the knob has them */                                    \
static void                                                                    \
d_tests_plain_##S(void)                                                        \
{                                                                              \
    long trial = 0;                                                            \
                                                                               \
    for (trial = 0; trial < 20000; ++trial)                                    \
    {                                                                          \
        T    xy[10] = { (T)0 };                                                \
        T    c[2]   = { (T)0, (T)0 };                                          \
        T    e[2]   = { (T)0, (T)0 };                                          \
        int  i      = 0;                                                       \
        bool same   = true;                                                    \
                                                                               \
        for (i = 0; i < 10; ++i)                                               \
        {                                                                      \
            xy[i] = (T)((trial % 2) ? d_tests_random()                         \
                                    : (double)d_tests_grid(3));                \
        }                                                                      \
                                                                               \
        same = (d_plane_cross_##S(xy, xy + 2) ==                               \
                D_TESTS_CHOSEN(cross, S)(xy, xy + 2))                 &&       \
               (d_plane_ray_crosses_##S(xy, xy + 2, xy + 4) ==                 \
                D_TESTS_CHOSEN(ray_crosses, S)(xy, xy + 2, xy + 4))   &&       \
               (d_plane_polygon_contains_##S(xy, 4u, xy + 8) ==                \
                D_TESTS_CHOSEN(polygon_contains, S)(xy, 4u, xy + 8))  &&       \
               (d_plane_polygon_area_##S(xy, 4u) ==                            \
                D_TESTS_CHOSEN(polygon_area, S)(xy, 4u))              &&       \
               (d_plane_polygon_centroid_##S(c, xy, 4u) ==                     \
                D_TESTS_CHOSEN(polygon_centroid, S)(e, xy, 4u))       &&       \
               (c[0] == e[0])                                         &&       \
               (c[1] == e[1]);                                                 \
        D_TESTS_EXPECT(same, #S " a plain name is the knob's form");           \
    }                                                                          \
                                                                               \
    return;                                                                    \
}

D_TESTS_PLANE_EXACT(float, f, d_math_decimal_to_f, 1, FLT_EPSILON, FLT_MIN,
                    FLT_MAX)
D_TESTS_PLANE_EXACT(double, dbl, d_math_decimal_to_d, 2, DBL_EPSILON, DBL_MIN,
                    DBL_MAX)
D_TESTS_PLANE_EXACT(long double, ldbl, d_math_decimal_to_ld, 4, LDBL_EPSILON,
                    LDBL_MIN, LDBL_MAX)

int
main(void)
{
    g_fuses = d_math_formulas_fuse();

    if (g_fuses)
    {
        printf("t_plane: this build fuses multiplies and adds: the checks "
               "that bits are another computation's are left out "
               "(S415)\n");
    }

    d_tests_plane_f();
    d_tests_plane_dbl();
    d_tests_plane_ldbl();

    // with no last phase a side is what the pairs make of it
#if D_TESTS_SETTLED
    d_tests_table_f();
    d_tests_grids_f();
    d_tests_parts_f();
    d_tests_plane_ends_f();
    d_tests_table_dbl();
    d_tests_grids_dbl();
    d_tests_parts_dbl();
    d_tests_plane_ends_dbl();
    d_tests_table_ldbl();
    d_tests_grids_ldbl();
    d_tests_parts_ldbl();
    d_tests_plane_ends_ldbl();
#else
    (void)d_tests_table_f;
    (void)d_tests_grids_f;
    (void)d_tests_parts_f;
    (void)d_tests_plane_ends_f;
    (void)d_tests_table_dbl;
    (void)d_tests_grids_dbl;
    (void)d_tests_parts_dbl;
    (void)d_tests_plane_ends_dbl;
    (void)d_tests_table_ldbl;
    (void)d_tests_grids_ldbl;
    (void)d_tests_parts_ldbl;
    (void)d_tests_plane_ends_ldbl;
#endif
    d_tests_plain_f();
    d_tests_plain_dbl();
    d_tests_plain_ldbl();

    printf("t_plane: %ld checks, %ld failures\n", g_checks, g_failures);

    return (g_failures == 0) ? 0 : 1;
}
