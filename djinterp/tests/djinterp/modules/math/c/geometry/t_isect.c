/*******************************************************************************
* djinterp [math]                                                      t_isect.c
*
*   Conformance harness for c/math/isect.h, all three families. The _exact
* forms: against math_tests_geometry_refs.h's exact values, to the bit; against
* whole numbers on a grid, shifted and scaled; a closed body, from inside which
* no ray leaves unmet, at its corners and edges too; a solid cut into four,
* where each point lies in just one by the count of crossings; boxes that are
* flat, infinite or turned about; and the ends of the range. With the last phase
* left out (D_CFG_MATH_LAST_PHASE at never) those are not run. The plain names:
* the form that D_CFG_MATH_GEOMETRY picks.
*   The _fast forms: each test against the geometry headers' former formulas,
* written out here in the same order, on 200,000 random rays per family - the
* same answer and the same parameters, bit for bit - and the geometry the tests
* must keep: a hit's parameter lands the ray on the box's surface or in the
* triangle's plane, inside it; a ray from inside a box enters behind its
* origin; a box behind the ray, a ray parallel to a slab outside it, and a ray
* parallel to a triangle all miss.
*
*   Build (from the repo root), at any language level from C99, and with
* -mlong-double-64 or -mlong-double-128 on x86-64, for another long double,
* -DD_CFG_MATH_LAST_PHASE=1 or 3 for another last phase, or
* -DD_CFG_MATH_GEOMETRY=2 for the fast forms by the plain names:
*     cc -std=c99 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinc             \
*        tests/djinterp/modules/math/c/geometry/t_isect.c -o t_isect -lm
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/math/c/geometry/t_isect.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.06
*                                                            revised: 2026.12.31
*******************************************************************************/
// std
#include <float.h>   // LDBL_MANT_DIG, DBL_MANT_DIG, FLT_MAX
#include <math.h>    // HUGE_VAL
#include <stdio.h>   // printf
#include <string.h>  // strlen
// djinterp
// d_math_decimal_to_f
#include "../../../../../../inc/djinterp/modules/math/c/number/decimal.h"
// unit under test
#include "../../../../../../inc/djinterp/modules/math/c/geometry/isect.h"
// g_geometry_ref_triangle, g_geometry_ref_box
#include "../math_tests_geometry_refs.h"

static long          g_checks   = 0;
static long          g_failures = 0;
static unsigned long g_state    = 1618033u;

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
// kernels' names, E a tolerance
#define D_TESTS_ISECT_FAMILY(T, S, E)                                          \
/* the slab test as ray.hpp wrote it */                                        \
static bool                                                                    \
d_tests_slab_##S(const T* o, const T* d, const T* lo, const T* hi,             \
                 T* tn, T* tf)                                                 \
{                                                                              \
    T t_min = -(T)HUGE_VAL, t_max = (T)HUGE_VAL;                               \
    int i = 0;                                                                 \
    for (i = 0; i < 3; ++i)                                                    \
    {                                                                          \
        if ((d[i] > -(T)1e-12) && (d[i] < (T)1e-12))                           \
        {                                                                      \
            if ((o[i] < lo[i]) || (o[i] > hi[i])) { return false; }            \
            continue;                                                          \
        }                                                                      \
        {                                                                      \
            /* (one operation per statement: an x87 rounds each only    */     \
            /* when it is stored)                                       */     \
            const T inv = (T)1 / d[i];                                         \
            const T to_lo = lo[i] - o[i], to_hi = hi[i] - o[i];                \
            T t1 = to_lo * inv, t2 = to_hi * inv;                              \
            if (t1 > t2) { const T x = t1; t1 = t2; t2 = x; }                  \
            if (t1 > t_min) { t_min = t1; }                                    \
            if (t2 < t_max) { t_max = t2; }                                    \
            if (t_min > t_max) { return false; }                               \
        }                                                                      \
    }                                                                          \
    if (t_max < (T)0) { return false; }                                        \
    *tn = t_min; *tf = t_max;                                                  \
    return true;                                                               \
}                                                                              \
                                                                               \
static void                                                                    \
d_tests_isect_##S(void)                                                        \
{                                                                              \
    long trial = 0;                                                            \
                                                                               \
    for (trial = 0; trial < 200000; ++trial)                                   \
    {                                                                          \
        T o[3], d[3], lo[3], hi[3], v0[3], v1[3], v2[3];                       \
        T tn = (T)0, tf = (T)0, wn = (T)0, wf = (T)0, t = (T)0;                \
        bool hit = false, want = false;                                        \
        int i = 0;                                                             \
                                                                               \
        for (i = 0; i < 3; ++i)                                                \
        {                                                                      \
            const T a = (T)d_tests_random(), b = (T)d_tests_random();          \
            o[i]  = (T)(d_tests_random() * 2.0);                               \
            d[i]  = (trial % 7 == i) ? (T)0 : (T)d_tests_random();             \
            lo[i] = (a < b) ? a : b;                                           \
            hi[i] = (a < b) ? b : a;                                           \
            v0[i] = (T)d_tests_random();                                       \
            v1[i] = (T)d_tests_random();                                       \
            v2[i] = (T)d_tests_random();                                       \
        }                                                                      \
                                                                               \
        /* the box: the former formula's answer and parameters */              \
        hit  = d_isect_ray_aabb_fast_##S(o, d, lo, hi, &tn, &tf);              \
        want = d_tests_slab_##S(o, d, lo, hi, &wn, &wf);                       \
        D_TESTS_EXPECT( (hit == want) &&                                       \
                        ((!hit) || ((tn == wn) && (tf == wf))),                \
                        #S " ray_aabb is the former slab test");               \
                                                                               \
        /* a hit lands the ray on the box, between the slabs */                \
        if (hit && (tf >= (T)0))                                               \
        {                                                                      \
            const T s = (tn > (T)0) ? tn : tf;                                 \
            bool    inside = true;                                             \
            for (i = 0; i < 3; ++i)                                            \
            {                                                                  \
                const T p = o[i] + (d[i] * s);                                 \
                inside = inside && (p >= lo[i] - (T)E) && (p <= hi[i] + (T)E); \
            }                                                                  \
            D_TESTS_EXPECT(inside, #S " a box hit lands on the box");          \
        }                                                                      \
                                                                               \
        /* the triangle: a hit lies in its plane, inside it */                 \
        if (d_isect_ray_triangle_fast_##S(o, d, v0, v1, v2, (T)1e-9, &t))      \
        {                                                                      \
            T p[3], e1[3], e2[3], n[3], w[3];                                  \
            for (i = 0; i < 3; ++i)                                            \
            {                                                                  \
                p[i]  = o[i] + (d[i] * t);                                     \
                e1[i] = v1[i] - v0[i];                                         \
                e2[i] = v2[i] - v0[i];                                         \
                w[i]  = p[i] - v0[i];                                          \
            }                                                                  \
            d_vector_cross_##S(n, e1, e2);                                     \
            D_TESTS_EXPECT( (t > (T)1e-9)                        &&            \
                            (d_vector_dot_##S(n, w, 3u) <                      \
                             (T)E * (T)256 * d_vector_norm_##S(n, 3u) *        \
                             ((T)1 + d_vector_norm_##S(w, 3u)))  &&            \
                            (d_vector_dot_##S(n, w, 3u) >                      \
                             -(T)E * (T)256 * d_vector_norm_##S(n, 3u) *       \
                             ((T)1 + d_vector_norm_##S(w, 3u))),               \
                            #S " a triangle hit lies in its plane");           \
        }                                                                      \
    }                                                                          \
                                                                               \
    /* the cases: inside, behind, parallel */                                  \
    {                                                                          \
        const T lo[3] = { (T)-1, (T)-1, (T)-1 };                               \
        const T hi[3] = { (T)1, (T)1, (T)1 };                                  \
        const T in[3] = { (T)0, (T)0, (T)0 };                                  \
        const T ahead[3] = { (T)-5, (T)0, (T)0 };                              \
        const T x[3] = { (T)1, (T)0, (T)0 };                                   \
        const T nx[3] = { (T)-1, (T)0, (T)0 };                                 \
        const T up[3] = { (T)0, (T)5, (T)0 };                                  \
        const T t0[3] = { (T)0, (T)0, (T)0 };                                  \
        const T t1[3] = { (T)0, (T)1, (T)0 };                                  \
        const T t2[3] = { (T)0, (T)0, (T)1 };                                  \
        const T yz[3] = { (T)0, (T)0.25, (T)0.25 };                            \
        T tn = (T)0, tf = (T)0, t = (T)0;                                      \
                                                                               \
        D_TESTS_EXPECT( (d_isect_ray_aabb_fast_##S(in, x, lo, hi, &tn, &tf)) &&\
                        (tn == (T)-1) && (tf == (T)1),                         \
                        #S " from inside, the box entered behind");            \
        D_TESTS_EXPECT( (d_isect_ray_aabb_fast_##S(ahead, x, lo, hi, &tn,      \
                                                   &tf)) &&                    \
                        (tn == (T)4) && (tf == (T)6),                          \
                        #S " a box ahead");                                    \
        D_TESTS_EXPECT(!d_isect_ray_aabb_fast_##S(ahead, nx, lo, hi, &tn, &tf),\
                       #S " a box behind");                                    \
        D_TESTS_EXPECT(!d_isect_ray_aabb_fast_##S(up, x, lo, hi, &tn, &tf),    \
                       #S " parallel to a slab, outside it");                  \
        /* through a vertex: a hit (the edges are inclusive); in the plane: */ \
        /* parallel, a miss                                                 */ \
        D_TESTS_EXPECT( (d_isect_ray_triangle_fast_##S(ahead, x, t0, t1, t2,   \
                                                    (T)1e-9, &t))  &&          \
                        (t == (T)5)                                &&          \
                        (d_isect_ray_triangle_fast_##S(t1, t1, t0, t1, t2,     \
                                                    (T)1e-9, &t) == false),    \
                        #S " through a vertex, and in the plane");             \
        {                                                                      \
            const T from[3] = { (T)-2, (T)0.25, (T)0.25 };                     \
            D_TESTS_EXPECT( (d_isect_ray_triangle_fast_##S(from, x, t0, t1, t2,\
                                                        (T)1e-9, &t)) &&       \
                            (t == (T)2),                                       \
                            #S " a triangle straight ahead");                  \
            (void)yz;                                                          \
        }                                                                      \
    }                                                                          \
                                                                               \
    return;                                                                    \
}

D_TESTS_ISECT_FAMILY(float,       f,    1e-5)
D_TESTS_ISECT_FAMILY(double,      dbl,  1e-13)
// double's tolerance where long double is double, as with MSVC
D_TESTS_ISECT_FAMILY(long double, ldbl,
                     ((LDBL_MANT_DIG > DBL_MANT_DIG) ? 1e-16 : 1e-13))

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
    #define D_TESTS_CHOSEN(name, S) d_isect_##name##_fast_##S
#else
    #define D_TESTS_CHOSEN(name, S) d_isect_##name##_exact_##S
#endif

// the exact forms: T the type, S its tag, READ its reading of a decimal, FAMILY
// its bit in a row's mask, and <float.h>'s names of it
#define D_TESTS_ISECT_EXACT(T, S, READ, FAMILY, EPS, MIN, MAX)                 \
/* the table: each answer and each parameter, to the bit */                    \
static void                                                                    \
d_tests_table_##S(void)                                                        \
{                                                                              \
    size_t r = 0u;                                                             \
    int    i = 0;                                                              \
                                                                               \
    for (r = 0u; r < (sizeof(g_geometry_ref_triangle) /                        \
                      sizeof(g_geometry_ref_triangle[0])); ++r)                \
    {                                                                          \
        const struct dj_tests_geometry_ref* row = &g_geometry_ref_triangle[r]; \
        T    in[16] = { (T)0 };                                                \
        T    want   = (T)0;                                                    \
        T    t      = (T)0;                                                    \
        bool met    = false;                                                   \
                                                                               \
        if (!D_TESTS_HOLDS(row->mask, FAMILY))                                 \
        {                                                                      \
            continue;                                                          \
        }                                                                      \
                                                                               \
        for (i = 0; i < 16; ++i)                                               \
        {                                                                      \
            in[i] = (T)d_tests_part(&row->in[i]);                              \
        }                                                                      \
                                                                               \
        (void)READ(&want, row->want[0], strlen(row->want[0]));                 \
        met = d_isect_ray_triangle_exact_##S(in, in + 3, in + 6, in + 9,       \
                                             in + 12, in[15], &t);             \
        D_TESTS_EXPECT( (met == (row->said == 1)) &&                           \
                        (t == want),                                           \
                        #S " the table: a triangle");                          \
    }                                                                          \
                                                                               \
    for (r = 0u; r < (sizeof(g_geometry_ref_box) /                             \
                      sizeof(g_geometry_ref_box[0])); ++r)                     \
    {                                                                          \
        const struct dj_tests_geometry_ref* row = &g_geometry_ref_box[r];      \
        T    in[12]  = { (T)0 };                                               \
        T    want[2] = { (T)0, (T)0 };                                         \
        T    t[2]    = { (T)0, (T)0 };                                         \
        bool met     = false;                                                  \
                                                                               \
        if (!D_TESTS_HOLDS(row->mask, FAMILY))                                 \
        {                                                                      \
            continue;                                                          \
        }                                                                      \
                                                                               \
        for (i = 0; i < 12; ++i)                                               \
        {                                                                      \
            in[i] = (T)d_tests_part(&row->in[i]);                              \
        }                                                                      \
                                                                               \
        (void)READ(&want[0], row->want[0], strlen(row->want[0]));              \
        (void)READ(&want[1], row->want[1], strlen(row->want[1]));              \
        met = d_isect_ray_aabb_exact_##S(in, in + 3, in + 6, in + 9, &t[0],    \
                                         &t[1]);                               \
        D_TESTS_EXPECT( (met == (row->said == 1))  &&                          \
                        (t[0] == want[0])          &&                          \
                        (t[1] == want[1]),                                     \
                        #S " the table: a box");                               \
    }                                                                          \
                                                                               \
    return;                                                                    \
}                                                                              \
                                                                               \
/* rays and triangles of a grid, against whole numbers, and the grid     */    \
/* shifted and scaled                                                    */    \
static void                                                                    \
d_tests_grids_##S(void)                                                        \
{                                                                              \
    const T far_off = (T)1 / (EPS * (T)64);                                    \
    long    trial   = 0;                                                       \
                                                                               \
    for (trial = 0; trial < D_TESTS_DRAWS; ++trial)                            \
    {                                                                          \
        const T shift = ((trial % 3) == 0) ? (T)0 : far_off;                   \
        const T scale = ((trial % 5) == 0) ? (T)0.0009765625 : (T)1;           \
        int     at[5][3] = { { 0 } };                                          \
        T       in[5][3] = { { (T)0 } };                                       \
        long    side[3]  = { 0, 0, 0 };                                        \
        long    down     = 0;                                                  \
        long    rise     = 0;                                                  \
        bool    want     = false;                                              \
        T       t        = (T)0;                                               \
        int     i        = 0;                                                  \
        int     k        = 0;                                                  \
                                                                               \
        for (i = 0; i < 5; ++i)                                                \
        {                                                                      \
            for (k = 0; k < 3; ++k)                                            \
            {                                                                  \
                at[i][k] = d_tests_grid(3);                                    \
                in[i][k] = (T)at[i][k];                                        \
                in[i][k] = (i == 1) ? in[i][k] : ((in[i][k] + shift) * scale); \
            }                                                                  \
        }                                                                      \
                                                                               \
        for (i = 0; i < 3; ++i)                                                \
        {                                                                      \
            const int* p = at[2 + i];                                          \
            const int* q = at[2 + ((i + 1) % 3)];                              \
                                                                               \
            for (k = 0; k < 3; ++k)                                            \
            {                                                                  \
                const int m = (k + 1) % 3;                                     \
                const int n = (k + 2) % 3;                                     \
                const long c =                                                 \
                    (long)((p[m] - at[0][m]) * (q[n] - at[0][n])) -            \
                    (long)((p[n] - at[0][n]) * (q[m] - at[0][m]));             \
                                                                               \
                side[i] += (long)at[1][k] * c;                                 \
                rise    += (i == 0) ? ((long)(at[4][k] - at[0][k]) * c) : 0;   \
            }                                                                  \
                                                                               \
            down += side[i];                                                   \
        }                                                                      \
                                                                               \
        want = ( (down != 0)                &&                                 \
                 (((side[0] * down) >= 0))  &&                                 \
                 (((side[1] * down) >= 0))  &&                                 \
                 (((side[2] * down) >= 0))  &&                                 \
                 ((rise * ((down < 0) ? -1 : 1)) > 0) );                       \
        D_TESTS_EXPECT(                                                        \
            d_isect_ray_triangle_exact_##S(in[0], in[1], in[2], in[3], in[4],  \
                                           (T)0, &t) == want,                  \
            #S " a grid's ray and triangle");                                  \
                                                                               \
        if (want)                                                              \
        {                                                                      \
            /* (stored, as an x87 rounds it only then) */                      \
            volatile T at_t = (T)rise / (T)down;                               \
                                                                               \
            at_t = at_t * scale;                                               \
            D_TESTS_EXPECT(t == at_t,                                          \
                           #S " where a grid's ray meets a triangle");         \
        }                                                                      \
    }                                                                          \
                                                                               \
    return;                                                                    \
}                                                                              \
                                                                               \
/* from inside a closed body of eight triangles: a ray at a corner, at a */    \
/* side or anywhere meets one of them at the least                       */    \
static void                                                                    \
d_tests_closed_##S(void)                                                       \
{                                                                              \
    long trial = 0;                                                            \
                                                                               \
    for (trial = 0; trial < D_TESTS_DRAWS; ++trial)                            \
    {                                                                          \
        T   at[6][3] = { { (T)0 } };                                           \
        T   o[3]     = { (T)0, (T)0, (T)0 };                                   \
        T   d[3]     = { (T)0, (T)0, (T)0 };                                   \
        int i        = 0;                                                      \
        int k        = 0;                                                      \
        int met      = 0;                                                      \
        int met_fast = 0;                                                      \
        const int a  = (int)(trial % 3);                                       \
        const int b  = 3 + ((a + 1) % 3);                                      \
        const T   w  = (T)((d_tests_random() + 4.0) / 8.0);                    \
                                                                               \
        /* a corner on each half axis, moved about it */                       \
        for (i = 0; i < 6; ++i)                                                \
        {                                                                      \
            for (k = 0; k < 3; ++k)                                            \
            {                                                                  \
                at[i][k] = (T)(d_tests_random() * 0.1);                        \
            }                                                                  \
                                                                               \
            at[i][i % 3] = (T)((i < 3) ? 3.0 : -3.0) +                         \
                           (T)(d_tests_random() * 0.2);                        \
        }                                                                      \
                                                                               \
        for (k = 0; k < 3; ++k)                                                \
        {                                                                      \
            o[k] = (T)(d_tests_random() * 0.05);                               \
            d[k] = ((trial % 4) == 0)                                          \
                       ? (T)(at[a][k] - o[k])                                  \
                       : (((trial % 4) == 3)                                   \
                              ? (T)d_tests_random()                            \
                              : (T)((at[a][k] + (w * (at[b][k] - at[a][k]))) - \
                                    o[k]));                                    \
        }                                                                      \
                                                                               \
        for (i = 0; i < 8; ++i)                                                \
        {                                                                      \
            const T* x = at[(i & 1) ? 3 : 0];                                  \
            const T* y = at[(i & 2) ? 4 : 1];                                  \
            const T* z = at[(i & 4) ? 5 : 2];                                  \
            T        t = (T)0;                                                 \
                                                                               \
            if (d_isect_ray_triangle_exact_##S(o, d, x, y, z, (T)0, &t))       \
            {                                                                  \
                ++met;                                                         \
            }                                                                  \
                                                                               \
            if (d_isect_ray_triangle_fast_##S(o, d, x, y, z, (T)0, &t))        \
            {                                                                  \
                ++met_fast;                                                    \
            }                                                                  \
        }                                                                      \
                                                                               \
        D_TESTS_EXPECT(met >= 1, #S " no ray leaves a closed body unmet");     \
        D_TESTS_EXPECT( ((trial % 4) != 3) ||                                  \
                        (met == met_fast),                                     \
                        #S " a ray that is near no side: both forms alike");   \
    }                                                                          \
                                                                               \
    return;                                                                    \
}                                                                              \
                                                                               \
/* whether a point lies in a solid of four corners, by the count */            \
static int                                                                     \
d_tests_inside_##S(const T* p, const T* a, const T* b, const T* c,             \
                   const T* d)                                                 \
{                                                                              \
    int count = 0;                                                             \
                                                                               \
    count += d_isect_ray_crosses_triangle_exact_##S(p, a, b, c) ? 1 : 0;       \
    count += d_isect_ray_crosses_triangle_exact_##S(p, d, b, a) ? 1 : 0;       \
    count += d_isect_ray_crosses_triangle_exact_##S(p, c, d, a) ? 1 : 0;       \
    count += d_isect_ray_crosses_triangle_exact_##S(p, b, c, d) ? 1 : 0;       \
                                                                               \
    return (count % 2);                                                        \
}                                                                              \
                                                                               \
/* a solid of four corners cut into four by a fifth point: every point   */    \
/* of it lies in one of them, on a face, an edge or a corner of the cut  */    \
/* too; and of a grid, where the ray meets those, the cube's own points  */    \
static void                                                                    \
d_tests_solids_##S(void)                                                       \
{                                                                              \
    long trial = 0;                                                            \
                                                                               \
    for (trial = 0; trial < D_TESTS_DRAWS; ++trial)                            \
    {                                                                          \
        T   at[5][3] = { { (T)0 } };                                           \
        T   p[3]     = { (T)0, (T)0, (T)0 };                                   \
        int parts    = 0;                                                      \
        int i        = 0;                                                      \
        int k        = 0;                                                      \
        const int far_from = (int)(trial % 3);                                 \
                                                                               \
        for (i = 0; i < 5; ++i)                                                \
        {                                                                      \
            for (k = 0; k < 3; ++k)                                            \
            {                                                                  \
                at[i][k] = ((trial % 2) == 0)                                  \
                               ? (T)d_tests_grid(2)                            \
                               : (T)d_tests_random();                          \
            }                                                                  \
        }                                                                      \
                                                                               \
        /* the point: of the grid, or anywhere, or on a side of the cut */     \
        for (k = 0; k < 3; ++k)                                                \
        {                                                                      \
            p[k] = ((trial % 2) == 0)                                          \
                       ? (T)d_tests_grid(2)                                    \
                       : ((far_from == 0)                                      \
                              ? (T)d_tests_random()                            \
                              : (T)((at[4][k] * (T)0.25) +                     \
                                    (at[far_from][k] * (T)0.75)));             \
        }                                                                      \
                                                                               \
        parts = d_tests_inside_##S(p, at[4], at[1], at[2], at[3]) +            \
                d_tests_inside_##S(p, at[0], at[4], at[2], at[3]) +            \
                d_tests_inside_##S(p, at[0], at[1], at[4], at[3]) +            \
                d_tests_inside_##S(p, at[0], at[1], at[2], at[4]);             \
        D_TESTS_EXPECT(                                                        \
            (parts % 2) ==                                                     \
            d_tests_inside_##S(p, at[0], at[1], at[2], at[3]),                 \
            #S " a point of a solid lies in one of its four parts");           \
    }                                                                          \
                                                                               \
    return;                                                                    \
}                                                                              \
                                                                               \
/* what a box may be, and the ends of the range */                             \
static void                                                                    \
d_tests_boxes_##S(void)                                                        \
{                                                                              \
    const T none    = (T)HUGE_VAL - (T)HUGE_VAL;                               \
    const T lo[3]   = { (T)-1, (T)-1, (T)-1 };                                 \
    const T hi[3]   = { (T)1, (T)1, (T)1 };                                    \
    const T o[3]    = { (T)-3, (T)0, (T)0 };                                   \
    const T slow[3] = { MIN, (T)0, (T)0 };                                     \
    const T still[3] = { (T)0, (T)0, (T)0 };                                   \
    const T x[3]    = { (T)1, (T)0, (T)0 };                                    \
    const T edge[3] = { (T)-3, (T)1, (T)-1 };                                  \
    const T over[3] = { (T)-3, (T)1 + EPS, (T)0 };                             \
    const T ends[3] = { (T)HUGE_VAL, (T)1, (T)1 };                             \
    const T odd[3]  = { none, (T)1, (T)1 };                                    \
    const T flat[3] = { (T)-1, (T)1, (T)1 };                                   \
    const T most[3] = { MAX, MAX, MAX };                                       \
    const T less[3] = { -MAX, -MAX, -MAX };                                    \
    const T along[3] = { MAX, MAX, MAX };                                      \
    const T tiny[3][3] = { { (T)0, (T)-1e-15, (T)-1e-15 },                     \
                           { (T)0, (T)3e-15, (T)-1e-15 },                      \
                           { (T)0, (T)0, (T)2e-15 } };                         \
    T       t[2]    = { (T)0, (T)0 };                                          \
    /* (stored, as an x87 rounds them only then) */                            \
    volatile T first = (T)2;                                                   \
    volatile T last  = (T)4;                                                   \
                                                                               \
    first = first / MIN;                                                       \
    last  = last / MIN;                                                        \
                                                                               \
    D_TESTS_EXPECT( (d_isect_ray_aabb_exact_##S(o, slow, lo, hi, &t[0],        \
                                                &t[1]))  &&                    \
                    (t[0] == first)                      &&                    \
                    (t[1] == last),                                            \
                    #S " a direction however small");                          \
    D_TESTS_EXPECT( (d_isect_ray_aabb_exact_##S(edge, x, lo, hi, &t[0],        \
                                                &t[1]))  &&                    \
                    (t[0] == (T)2)                       &&                    \
                    (t[1] == (T)4)                       &&                    \
                    (!d_isect_ray_aabb_exact_##S(over, x, lo, hi, &t[0],       \
                                                 &t[1])),                      \
                    #S " along an edge, and a step past it");                  \
    D_TESTS_EXPECT( (d_isect_ray_aabb_exact_##S(o, x, lo, ends, &t[0],         \
                                                &t[1]))  &&                    \
                    (t[0] == (T)2)                       &&                    \
                    (t[1] > MAX)                         &&                    \
                    (!d_isect_ray_aabb_exact_##S(o, x, lo, odd, &t[0],         \
                                                 &t[1])),                      \
                    #S " a face at infinity, and one nowhere");                \
    D_TESTS_EXPECT( (d_isect_ray_aabb_exact_##S(o, x, lo, flat, &t[0],         \
                                                &t[1]))  &&                    \
                    (t[0] == (T)2)                       &&                    \
                    (t[1] == (T)2)                       &&                    \
                    (d_isect_ray_aabb_exact_##S(o, x, hi, lo, &t[0],           \
                                                &t[1]))  &&                    \
                    (t[0] == (T)2)                       &&                    \
                    (t[1] == (T)4),                                            \
                    #S " a flat box, and corners the other way about");        \
    D_TESTS_EXPECT( (d_isect_ray_aabb_exact_##S(still, still, lo, hi, &t[0],   \
                                                &t[1]))  &&                    \
                    (t[0] < -MAX)                        &&                    \
                    (t[1] > MAX)                         &&                    \
                    (!d_isect_ray_aabb_exact_##S(o, still, lo, hi, &t[0],      \
                                                 &t[1])),                      \
                    #S " no direction: inside or not");                        \
    D_TESTS_EXPECT( (d_isect_ray_aabb_exact_##S(less, along, less, most,       \
                                                &t[0], &t[1]))  &&             \
                    (t[0] == (T)0)                              &&             \
                    (t[1] == (T)2),                                            \
                    #S " a box as large as there is");                         \
    D_TESTS_EXPECT( (d_isect_ray_triangle_exact_##S(o, x, tiny[0], tiny[1],    \
                                                    tiny[2], (T)1e-9,          \
                                                    &t[0]))  &&                \
                    (t[0] == (T)3)                           &&                \
                    (!d_isect_ray_triangle_exact_##S(o, x, still, tiny[1],     \
                                                     hi, (T)3, &t[0])),        \
                    #S " a triangle however small, and the least parameter");  \
    D_TESTS_EXPECT( (!d_isect_ray_triangle_exact_##S(still, flat, lo, ends,    \
                                                     hi, (T)0, &t[0]))  &&     \
                    (!d_isect_ray_triangle_exact_##S(still, flat, ends, lo,    \
                                                     hi, (T)0, &t[0]))  &&     \
                    (!d_isect_ray_triangle_exact_##S(still, flat, lo, hi,      \
                                                     ends, (T)0, &t[0])),      \
                    #S " a corner at infinity is no triangle's");              \
    D_TESTS_EXPECT( (!d_isect_ray_aabb_exact_##S(odd, x, lo, hi, &t[0],        \
                                                 &t[1]))  &&                   \
                    (!d_isect_ray_triangle_exact_##S(o, x, lo, odd, hi, (T)0,  \
                                                     &t[0])),                  \
                    #S " what is no number is met nowhere");                   \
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
        T    in[5][3] = { { (T)0 } };                                          \
        T    t[4]     = { (T)0, (T)0, (T)0, (T)0 };                            \
        int  i        = 0;                                                     \
        bool same     = true;                                                  \
                                                                               \
        for (i = 0; i < 15; ++i)                                               \
        {                                                                      \
            in[i / 3][i % 3] = (T)((trial % 2) ? d_tests_random()              \
                                               : (double)d_tests_grid(3));     \
        }                                                                      \
                                                                               \
        same = (d_isect_ray_triangle_##S(in[0], in[1], in[2], in[3], in[4],    \
                                         (T)1e-9, &t[0]) ==                    \
                D_TESTS_CHOSEN(ray_triangle, S)(in[0], in[1], in[2], in[3],    \
                                                in[4], (T)1e-9, &t[2]))  &&    \
               (t[0] == t[2])                                            &&    \
               (d_isect_ray_aabb_##S(in[0], in[1], in[2], in[3], &t[0],        \
                                     &t[1]) ==                                 \
                D_TESTS_CHOSEN(ray_aabb, S)(in[0], in[1], in[2], in[3],        \
                                            &t[2], &t[3]))               &&    \
               (t[0] == t[2])                                            &&    \
               (t[1] == t[3])                                            &&    \
               (d_isect_ray_crosses_triangle_##S(in[0], in[2], in[3],          \
                                                 in[4]) ==                     \
                D_TESTS_CHOSEN(ray_crosses_triangle, S)(in[0], in[2],          \
                                                        in[3], in[4]));        \
        D_TESTS_EXPECT(same, #S " a plain name is the knob's form");           \
    }                                                                          \
                                                                               \
    return;                                                                    \
}

D_TESTS_ISECT_EXACT(float, f, d_math_decimal_to_f, 1, FLT_EPSILON, FLT_MIN,
                    FLT_MAX)
D_TESTS_ISECT_EXACT(double, dbl, d_math_decimal_to_d, 2, DBL_EPSILON, DBL_MIN,
                    DBL_MAX)
D_TESTS_ISECT_EXACT(long double, ldbl, d_math_decimal_to_ld, 4, LDBL_EPSILON,
                    LDBL_MIN, LDBL_MAX)

int
main(void)
{
    d_tests_isect_f();
    d_tests_isect_dbl();
    d_tests_isect_ldbl();

    // with no last phase a side is what the pairs make of it
#if D_TESTS_SETTLED
    d_tests_table_f();
    d_tests_grids_f();
    d_tests_closed_f();
    d_tests_solids_f();
    d_tests_boxes_f();
    d_tests_table_dbl();
    d_tests_grids_dbl();
    d_tests_closed_dbl();
    d_tests_solids_dbl();
    d_tests_boxes_dbl();
    d_tests_table_ldbl();
    d_tests_grids_ldbl();
    d_tests_closed_ldbl();
    d_tests_solids_ldbl();
    d_tests_boxes_ldbl();
#else
    (void)d_tests_table_f;
    (void)d_tests_grids_f;
    (void)d_tests_closed_f;
    (void)d_tests_solids_f;
    (void)d_tests_boxes_f;
    (void)d_tests_table_dbl;
    (void)d_tests_grids_dbl;
    (void)d_tests_closed_dbl;
    (void)d_tests_solids_dbl;
    (void)d_tests_boxes_dbl;
    (void)d_tests_table_ldbl;
    (void)d_tests_grids_ldbl;
    (void)d_tests_closed_ldbl;
    (void)d_tests_solids_ldbl;
    (void)d_tests_boxes_ldbl;
#endif
    d_tests_plain_f();
    d_tests_plain_dbl();
    d_tests_plain_ldbl();

    printf("t_isect: %ld checks, %ld failures\n", g_checks, g_failures);

    return (g_failures == 0) ? 0 : 1;
}
