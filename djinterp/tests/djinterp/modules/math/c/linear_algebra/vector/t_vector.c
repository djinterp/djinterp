/*******************************************************************************
* djinterp [math]                                                     t_vector.c
*
*   Conformance harness for c/math/vector.h, all three families: every kernel
* against the formula it implements, written out here in the same type and
* the same order of operations, over 200,000 random vectors of 1 to 8
* components per family - so the results must agree bit for bit - with the
* two bodies of each root required to agree bit for bit with each other, the
* angle's two bodies within two ulps, and the cases a careless kernel gets
* wrong: the zero vector, parallel vectors (an angle of 0, not NaN), and an
* output that is also an input; and the ends of the range, where the norms,
* the distance, the unit vector and the cosine scale past the squares'
* overflow and underflow (S256), exactly where the result is exact; and
* project and reject past the range's ends (S301), and where the dot alone
* lies below the least subnormal, each pair moved by powers of two whose
* results, where normal, are the pair's in range moved. Values are compared
* as stored, read back through volatile: on an x87 a result kept in a
* register holds 64 bits, which it loses when it is stored.
*
*   One test body serves the three families, stamped out by
* D_TESTS_VECTOR_FAMILY: the families are one text, and so is their test.
*
*   Where the build fuses a multiply and an add written apart - gcc in its GNU
* modes on a target with the instruction, clang under -ffp-contract=fast
* (self_test.h's d_math_formulas_fuse) - the plain formulas' bits follow the
* build (S415), and the check that project and reject, moved past the range,
* give the results in range, moved, is left out; the harness says so.
*
*   Build (from the repo root), at any language level from C99:
*     export CPATH="$(python3 scripts/ci/re_std_root.py --include)"
*     cc -std=c99 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinc             \
*        tests/djinterp/modules/math/c/linear_algebra/vector/t_vector.c -o t_vec -lm
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/math/c/linear_algebra/vector/t_vector.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.26
*******************************************************************************/
// std
#include <float.h>   // FLT_EPSILON ...
#include <math.h>    // HUGE_VAL
#include <stdio.h>   // printf
#include <string.h>  // memcpy
// djinterp
// unit under test
#include "../../../../../../../inc/djinterp/modules/math/c/linear_algebra/vector/vector.h"
// d_math_formulas_fuse
#include "../../../../../../../inc/djinterp/modules/math/c/real/self_test.h"

static long          g_checks   = 0;
static long          g_failures = 0;
static unsigned long g_state    = 88172645u;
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

#define D_TESTS_EXPECT(ok, what)                                              \
    d_tests_expect((ok), (what), __LINE__)

// a value in [-4, 4) with a random fraction, stored, so that it is a
// double: clang on x87 hands inlined code the quotient's 64-bit register
// value otherwise
static double
d_tests_random(void)
{
    volatile double value = 0.0;

    g_state = (g_state * 1103515245u) + 12345u;
    value   = ((double)((g_state >> 4) % 2000003u) / 250000.0) - 4.0;

    return value;
}

// one family's test: T its type, S its tag (f, dbl or ldbl), the end of its
// kernels' names, ROOT and ACOS the C library's, EPSILON, MAXEXP and MINV its
// epsilon, largest exponent and least normal. (Values are compared with ==, not
// memcmp: a long double's padding bytes are not part of its value. They are
// read through volatile, so that each is the value stored, not a register's
// wider one.)
#define D_TESTS_VECTOR_FAMILY(T, S, ROOT, ACOS, EPSILON, MAXEXP, MINV)         \
static bool                                                                    \
d_tests_same_##S(const volatile T* _x, const volatile T* _y, size_t _n)        \
{                                                                              \
    size_t k = 0u;                                                             \
                                                                               \
    for (k = 0u; k < _n; ++k)                                                  \
    {                                                                          \
        if (!(_x[k] == _y[k]))                                                 \
        {                                                                      \
            return false;                                                      \
        }                                                                      \
    }                                                                          \
                                                                               \
    return true;                                                               \
}                                                                              \
                                                                               \
/* _x stored, and read back */                                                 \
static T                                                                       \
d_tests_stored_##S(T _x)                                                       \
{                                                                              \
    volatile T stored = _x;                                                    \
                                                                               \
    return stored;                                                             \
}                                                                              \
                                                                               \
static void                                                                    \
d_tests_vector_##S(void)                                                       \
{                                                                              \
    long trial = 0;                                                            \
                                                                               \
    for (trial = 0; trial < 200000; ++trial)                                   \
    {                                                                          \
        const size_t n = (size_t)(trial % 8) + 1u;                             \
        T a[8];                                                                \
        T b[8];                                                                \
        T out[8];                                                              \
        T want[8];                                                             \
        T s = (T)d_tests_random();                                             \
        size_t i = 0u;                                                         \
        T acc = (T)0;                                                          \
                                                                               \
        for (i = 0u; i < 8u; ++i)                                              \
        {                                                                      \
            a[i] = (T)d_tests_random();                                        \
            b[i] = (T)d_tests_random();                                        \
        }                                                                      \
                                                                               \
        /* element-wise: exactly the formula */                                \
        d_vector_add_##S(out, a, b, n);                                        \
        for (i = 0u; i < n; ++i) { want[i] = a[i] + b[i]; }                    \
        D_TESTS_EXPECT(d_tests_same_##S(out, want, n), #S " add");             \
        d_vector_sub_##S(out, a, b, n);                                        \
        for (i = 0u; i < n; ++i) { want[i] = a[i] - b[i]; }                    \
        D_TESTS_EXPECT(d_tests_same_##S(out, want, n), #S " sub");             \
        d_vector_scale_##S(out, a, s, n);                                      \
        for (i = 0u; i < n; ++i) { want[i] = a[i] * s; }                       \
        D_TESTS_EXPECT(d_tests_same_##S(out, want, n), #S " scale");           \
        d_vector_hadamard_##S(out, a, b, n);                                   \
        for (i = 0u; i < n; ++i) { want[i] = a[i] * b[i]; }                    \
        D_TESTS_EXPECT(d_tests_same_##S(out, want, n),                         \
                       #S " hadamard");                                        \
        d_vector_lerp_##S(out, a, b, s, n);                                    \
        for (i = 0u; i < n; ++i)                                               \
        {                                                                      \
            const T keep = (T)1 - s;                                           \
            const T l    = a[i] * keep;                                        \
            const T r    = b[i] * s;                                           \
            want[i] = l + r;                                                   \
        }                                                                      \
        D_TESTS_EXPECT(d_tests_same_##S(out, want, n), #S " lerp");            \
                                                                               \
        /* the dot product: each product rounded, summed in order */           \
        acc = (T)0;                                                            \
        for (i = 0u; i < n; ++i) { const T p = a[i] * b[i]; acc += p; }        \
        D_TESTS_EXPECT(d_tests_stored_##S(d_vector_dot_fast_##S(a, b, n)) ==   \
                       d_tests_stored_##S(acc),                                \
                       #S " dot_fast");                                        \
                                                                               \
        /* the two roots agree bit for bit, and are the library's */           \
        {                                                                      \
            const T sq = d_tests_stored_##S(d_vector_norm_squared_##S(a, n));  \
            const T nc =                                                       \
                d_tests_stored_##S(d_internal_vector_norm_pure_##S(a, n));     \
            const T nr = d_tests_stored_##S(d_vector_norm_##S(a, n));          \
            const T dc = d_tests_stored_##S(                                   \
                d_internal_vector_distance_pure_##S(a, b, n));                 \
            const T dr = d_tests_stored_##S(d_vector_distance_##S(a, b, n));   \
            D_TESTS_EXPECT(nc == nr,                                           \
                           #S " norm_pure is norm");                           \
            D_TESTS_EXPECT(nr == d_tests_stored_##S(ROOT(sq)),                 \
                           #S " norm is the library root");                    \
            D_TESTS_EXPECT(dc == dr, #S " distance_pure is distance");         \
        }                                                                      \
                                                                               \
        /* normalization: divided by the root */                               \
        {                                                                      \
            const T nr = d_tests_stored_##S(d_vector_norm_##S(a, n));          \
            T       nc_out[8];                                                 \
            d_vector_normalize_##S(out, a, n);                                 \
            d_internal_vector_normalize_pure_##S(nc_out, a, n);                \
            for (i = 0u; i < n; ++i) { want[i] = a[i] / nr; }                  \
            D_TESTS_EXPECT( (d_tests_same_##S(out, want, n)) &&                \
                            (d_tests_same_##S(nc_out, want, n)),               \
                            #S " normalize");                                  \
        }                                                                      \
                                                                               \
        /* projection and rejection, by their formulas */                      \
        {                                                                      \
            const T dot   = d_tests_stored_##S(d_vector_dot_##S(a, b, n));     \
            const T d     = d_tests_stored_##S(                                \
                                d_vector_norm_squared_##S(b, n));              \
            const T ratio = d_tests_stored_##S(dot / d);                       \
            d_vector_project_##S(out, a, b, n);                                \
            for (i = 0u; i < n; ++i) { want[i] = b[i] * ratio; }               \
            D_TESTS_EXPECT(d_tests_same_##S(out, want, n),                     \
                           #S " project");                                     \
            d_vector_reject_##S(out, a, b, n);                                 \
            for (i = 0u; i < n; ++i)                                           \
            {                                                                  \
                const T along = b[i] * ratio;                                  \
                want[i] = a[i] - along;                                        \
            }                                                                  \
            D_TESTS_EXPECT(d_tests_same_##S(out, want, n),                     \
                           #S " reject");                                      \
        }                                                                      \
                                                                               \
        /* the angle: the two cosines agree; the angles within two ulps */     \
        {                                                                      \
            const T ca = d_tests_stored_##S(d_vector_cos_angle_##S(a, b, n));  \
            const T cc = d_tests_stored_##S(                                   \
                d_internal_vector_cos_angle_pure_##S(a, b, n));                \
            const T ar = d_tests_stored_##S(d_vector_angle_##S(a, b, n));      \
            const T ac =                                                       \
                d_tests_stored_##S(d_internal_vector_angle_pure_##S(a, b, n)); \
            const T diff = (ar > ac) ? (ar - ac) : (ac - ar);                  \
            D_TESTS_EXPECT(ca == cc, #S " cos_angle_pure is cos_angle");       \
            D_TESTS_EXPECT(diff <= (T)4 * EPSILON * (ar > (T)1 ? ar : (T)1),   \
                           #S " angle_pure near angle");                       \
            D_TESTS_EXPECT(ar == d_tests_stored_##S(                           \
                                     ACOS(ca > (T)1 ? (T)1                     \
                                          : (ca < (T)-1 ? (T)-1 : ca))),       \
                           #S " angle is the library's");                      \
        }                                                                      \
                                                                               \
        /* an output that is also an input */                                  \
        memcpy(out, a, sizeof(a));                                             \
        d_vector_add_##S(out, out, b, n);                                      \
        for (i = 0u; i < n; ++i) { want[i] = a[i] + b[i]; }                    \
        D_TESTS_EXPECT(d_tests_same_##S(out, want, n),                         \
                       #S " add in place");                                    \
                                                                               \
        /* the reductions */                                                   \
        {                                                                      \
            T sum = (T)0, prod = (T)1, lo = a[0], hi = a[0];                   \
            for (i = 0u; i < n; ++i)                                           \
            {                                                                  \
                sum += a[i];                                                   \
                prod *= a[i];                                                  \
                lo = (a[i] < lo) ? a[i] : lo;                                  \
                hi = (a[i] > hi) ? a[i] : hi;                                  \
            }                                                                  \
            D_TESTS_EXPECT(                                                    \
                (d_tests_stored_##S(d_vector_sum_fast_##S(a, n)) ==            \
                             d_tests_stored_##S(sum))   &&                     \
                (d_tests_stored_##S(d_vector_product_##S(a, n)) ==             \
                             d_tests_stored_##S(prod))  &&                     \
                (d_vector_min_##S(a, n) == lo)          &&                     \
                (d_vector_max_##S(a, n) == hi),                                \
                            #S " reductions");                                 \
        }                                                                      \
                                                                               \
        D_TESTS_EXPECT( (d_vector_equal_##S(a, a, n)) &&                       \
                        (d_vector_equals_##S(a, a, (T)0, n)),                  \
                        #S " a vector equals itself");                         \
    }                                                                          \
                                                                               \
    /* the cases a careless kernel gets wrong */                               \
    {                                                                          \
        const T zero[3] = { (T)0, (T)0, (T)0 };                                \
        const T x[3]    = { (T)3, (T)0, (T)0 };                                \
        const T x2[3]   = { (T)7, (T)0, (T)0 };                                \
        const T y[3]    = { (T)0, (T)2, (T)0 };                                \
        T       out[3]  = { (T)1, (T)1, (T)1 };                                \
        T       inout[3] = { (T)1, (T)2, (T)3 };                               \
                                                                               \
        d_vector_normalize_##S(out, zero, 3u);                                 \
        D_TESTS_EXPECT(d_vector_equal_##S(out, zero, 3u),                      \
                       #S " the zero vector normalizes to zero");              \
        d_vector_project_##S(out, x, zero, 3u);                                \
        D_TESTS_EXPECT(d_vector_equal_##S(out, zero, 3u),                      \
                       #S " projecting onto zero gives zero");                 \
        D_TESTS_EXPECT( (d_vector_angle_##S(x, x2, 3u) == (T)0) &&             \
                        (d_internal_vector_angle_pure_##S(x, x2, 3u) == (T)0), \
                        #S " parallel vectors are at angle 0");                \
        D_TESTS_EXPECT(d_vector_cos_angle_##S(x, zero, 3u) == (T)0,            \
                       #S " the zero vector's cosine is 0");                   \
        D_TESTS_EXPECT( (!d_vector_equal_##S(x, y, 3u)) &&                     \
                        (!d_vector_equals_##S(x, x2, (T)1, 3u)),               \
                        #S " unequal vectors are not equal");                  \
        d_vector_cross_##S(out, x, y);                                         \
        D_TESTS_EXPECT( (out[0] == (T)0) && (out[1] == (T)0) &&                \
                        (out[2] == (T)6),                                      \
                        #S " cross");                                          \
        d_vector_cross_##S(inout, inout, x);                                   \
        D_TESTS_EXPECT( (inout[0] == (T)0) && (inout[1] == (T)9) &&            \
                        (inout[2] == (T)-6),                                   \
                        #S " cross in place");                                 \
    }                                                                          \
                                                                               \
    /* the ends of the range: the norms, the distance, the unit vector */      \
    /* and the cosine scaled where the squares would overflow or underflow  */ \
    /* (S256), exact where the result is; in range, the root of the sum of  */ \
    /* squares as above                                                     */ \
    {                                                                          \
        const T big     = d_internal_math_pow2_##S(MAXEXP - 4);                \
        const T top     = d_internal_math_pow2_##S(MAXEXP - 1);                \
        const T tiny    = MINV * EPSILON;                                      \
        const T hb[2]   = { (T)3 * big, (T)4 * big };                          \
        const T hbt[2]  = { (T)4 * big, (T)3 * big };                          \
        const T ha[2]   = { (T)3 * big, (T)0 };                                \
        const T hc[2]   = { (T)0, (T)-4 * big };                               \
        const T tt[2]   = { (T)3 * tiny, (T)4 * tiny };                        \
        const T tops[2] = { top, top };                                        \
        const T five_b  = (T)5 * big;                                          \
        const T five_t  = (T)5 * tiny;                                         \
        const T rt2     = d_tests_stored_##S(top * ROOT((T)2));                \
        const T c       = d_tests_stored_##S(d_vector_cos_angle_##S(hb, hbt,   \
                                                                    2u));      \
        const T cc      =                                                      \
            d_tests_stored_##S(d_internal_vector_cos_angle_pure_##S(hb, hbt,   \
                                                                    2u));      \
        T       u[2];                                                          \
        T       uc[2];                                                         \
        T       ut[2];                                                         \
        T       utc[2];                                                        \
                                                                               \
        D_TESTS_EXPECT( (d_tests_stored_##S(d_vector_norm_##S(hb, 2u)) ==      \
                         five_b) &&                                            \
                        (d_tests_stored_##S(                                   \
                             d_internal_vector_norm_pure_##S(hb, 2u)) ==       \
                         five_b),                                              \
                        #S " norm past the squares' overflow, exactly");       \
        D_TESTS_EXPECT( (d_tests_stored_##S(d_vector_norm_##S(tt, 2u)) ==      \
                         five_t) &&                                            \
                        (d_tests_stored_##S(                                   \
                             d_internal_vector_norm_pure_##S(tt, 2u)) ==       \
                         five_t),                                              \
                        #S " norm of subnormals, exactly");                    \
        D_TESTS_EXPECT( (d_tests_stored_##S(d_vector_norm_##S(tops, 2u)) ==    \
                         rt2) &&                                               \
                        (d_tests_stored_##S(                                   \
                             d_internal_vector_norm_pure_##S(tops, 2u)) ==     \
                         rt2),                                                 \
                        #S " norm of the largest powers of two: sqrt 2 "       \
                           "times one");                                       \
        D_TESTS_EXPECT( (d_tests_stored_##S(d_vector_distance_##S(ha, hc,      \
                                                                  2u)) ==      \
                         five_b) &&                                            \
                        (d_tests_stored_##S(                                   \
                             d_internal_vector_distance_pure_##S(ha, hc,       \
                                                                   2u)) ==     \
                         five_b),                                              \
                        #S " distance past the squares' overflow, exactly");   \
        d_vector_normalize_##S(u, hb, 2u);                                     \
        d_internal_vector_normalize_pure_##S(uc, hb, 2u);                      \
        d_vector_normalize_##S(ut, tt, 2u);                                    \
        d_internal_vector_normalize_pure_##S(utc, tt, 2u);                     \
        D_TESTS_EXPECT( (d_tests_stored_##S(u[0]) ==                           \
                         d_tests_stored_##S((T)3 / (T)5))  &&                  \
                        (d_tests_stored_##S(u[1]) ==                           \
                         d_tests_stored_##S((T)4 / (T)5))  &&                  \
                        (d_tests_same_##S(u, uc, 2u))      &&                  \
                        (d_tests_same_##S(u, ut, 2u))      &&                  \
                        (d_tests_same_##S(u, utc, 2u)),                        \
                        #S " normalize at either end: (3/5, 4/5)");            \
        D_TESTS_EXPECT( (c == cc) &&                                           \
                        (((c > (T)24 / (T)25) ? (c - (T)24 / (T)25)            \
                                              : ((T)24 / (T)25 - c)) <=        \
                         (T)4 * EPSILON),                                      \
                        #S " cos_angle past the squares' overflow: 24/25");    \
                                                                               \
        /* a NaN or an infinity: the cosine as ever, (d > 0) ? dot / d */      \
        /* : 0, both bodies; a zero vector's 0 in the pure body too        */  \
        {                                                                      \
            const T ones[2] = { (T)1, (T)1 };                                  \
            const T zv[2]   = { (T)0, (T)0 };                                  \
            T       nanv[2];                                                   \
            T       infv[2];                                                   \
            T       cn;                                                        \
            T       cnc;                                                       \
            T       ci;                                                        \
            T       cic;                                                       \
                                                                               \
            nanv[0] = (T)HUGE_VAL - (T)HUGE_VAL;                               \
            nanv[1] = (T)1;                                                    \
            infv[0] = (T)HUGE_VAL;                                             \
            infv[1] = (T)1;                                                    \
            cn  = d_tests_stored_##S(d_vector_cos_angle_##S(nanv, ones, 2u));  \
            cnc = d_tests_stored_##S(                                          \
                d_internal_vector_cos_angle_pure_##S(nanv, ones,               \
                                                     2u));                     \
            ci  = d_tests_stored_##S(d_vector_cos_angle_##S(infv, ones, 2u));  \
            cic = d_tests_stored_##S(                                          \
                d_internal_vector_cos_angle_pure_##S(infv, ones,               \
                                                     2u));                     \
            D_TESTS_EXPECT( (cn == (T)0) && (cnc == (T)0) &&                   \
                            (ci != ci) && (cic != cic),                        \
                            #S " cos_angle of a NaN or an infinity, as "       \
                               "ever");                                        \
            D_TESTS_EXPECT(                                                    \
                (d_internal_vector_cos_angle_pure_##S(zv, ones, 2u) ==         \
                             (T)0) &&                                          \
                (d_internal_vector_cos_angle_pure_##S(ones, zv, 2u) ==         \
                             (T)0),                                            \
                            #S " cos_angle_pure of the zero vector, 0");       \
        }                                                                      \
    }                                                                          \
                                                                               \
    return;                                                                    \
}

D_TESTS_VECTOR_FAMILY(float,       f,    d_math_sqrt_f,    d_math_acos_f,
                      FLT_EPSILON,  FLT_MAX_EXP,  FLT_MIN)
D_TESTS_VECTOR_FAMILY(double,      dbl,  d_math_sqrt_dbl,  d_math_acos_dbl,
                      DBL_EPSILON,  DBL_MAX_EXP,  DBL_MIN)
D_TESTS_VECTOR_FAMILY(long double, ldbl, d_math_sqrt_ldbl, d_math_acos_ldbl,
                      LDBL_EPSILON, LDBL_MAX_EXP, LDBL_MIN)

// D_TESTS_PROJECTION_FAMILY
//   stamps, for one family, project's and reject's checks at the range's
// ends (S301), on D_TESTS_VECTOR_FAMILY's helpers; MAXV the largest value.
#define D_TESTS_PROJECTION_FAMILY(T, S, P, EPSILON, MINEXP, MAXEXP, MINV,      \
                                  MAXV)                                        \
/* whether _x is 0 or a finite normal value */                                 \
static bool                                                                    \
d_tests_normal_##S(T _x)                                                       \
{                                                                              \
    const T a = (_x < (T)0) ? -_x : _x;                                        \
    return (a == (T)0) || ((a >= MINV) && (a <= MAXV));                        \
}                                                                              \
                                                                               \
/* project and reject at the range's ends (S301): 2,000 random pairs of */     \
/* 1 to 8 components, each moved by powers of two, 2^s and 2^t, that    */     \
/* take the squared norm, the dot or both past the range, or the dot    */     \
/* alone below the least subnormal - each result 2^s times the pair's   */     \
/* in range, bit for bit, where it is 0 or normal; and a vector of two  */     \
/* components onto itself at either end, itself and the zero vector,    */     \
/* which the formula's overflow made NaN                                */     \
static void                                                                    \
d_tests_projection_##S(long* _moved)                                           \
{                                                                              \
    const int h        = (MAXEXP / 2) + 4;                                     \
    const int low      = ((MINEXP + P) / 2) + 2;                               \
    const int moves[9][2] = { { h, 0 }, { -h, 0 }, { 0, h }, { 0, -h },        \
                              { h, h }, { -h, -h }, { h, -h }, { -h, h },      \
                              { (MINEXP - P - 9) - low, low } };               \
    long      trial    = 0;                                                    \
    for (trial = 0; trial < 2000; ++trial)                                     \
    {                                                                          \
        const size_t n  = (size_t)(trial % 8) + 1u;                            \
        const int    s  = moves[(trial / 8) % 9][0];                           \
        const int    t  = moves[(trial / 8) % 9][1];                           \
        const T      ps = d_internal_math_pow2_##S(s);                         \
        const T      pt = d_internal_math_pow2_##S(t);                         \
        T            a[8], b[8], ma[8], mb[8], p[8], r[8], mp[8], mr[8];       \
        size_t       i  = 0u;                                                  \
        bool         normal = true, same = true;                               \
        for (i = 0u; i < n; ++i)                                               \
        {                                                                      \
            a[i]  = (T)d_tests_random();                                       \
            b[i]  = (T)d_tests_random();                                       \
            ma[i] = a[i] * ps;                                                 \
            mb[i] = b[i] * pt;                                                 \
        }                                                                      \
        d_vector_project_##S(p, a, b, n);                                      \
        d_vector_reject_##S(r, a, b, n);                                       \
        d_vector_project_##S(mp, ma, mb, n);                                   \
        d_vector_reject_##S(mr, ma, mb, n);                                    \
        for (i = 0u; i < n; ++i)                                               \
        {                                                                      \
            const T wp = d_tests_stored_##S(p[i] * ps);                        \
            const T wr = d_tests_stored_##S(r[i] * ps);                        \
            normal = normal && d_tests_normal_##S(wp)                    &&    \
                     d_tests_normal_##S(wr) && d_tests_normal_##S(p[i])  &&    \
                     d_tests_normal_##S(r[i]);                                 \
            same = same && (d_tests_stored_##S(mp[i]) == wp)             &&    \
                   (d_tests_stored_##S(mr[i]) == wr);                          \
        }                                                                      \
        *_moved   += normal ? 1 : 0;                                           \
        /* the two paths' bits follow a build that fuses (S415) */             \
        D_TESTS_EXPECT(g_fuses || (!normal) || (same),                         \
                       #S " project and reject moved past the range: the "     \
                          "results in range, moved");                          \
    }                                                                          \
    {                                                                          \
        const T big  = d_internal_math_pow2_##S(MAXEXP - 4);                   \
        const T tiny = MINV * EPSILON;                                         \
        const T hb[2] = { (T)3 * big, (T)4 * big };                            \
        const T tt[2] = { (T)3 * tiny, (T)4 * tiny };                          \
        T       out[2], rej[2], tout[2], trej[2];                              \
        d_vector_project_##S(out, hb, hb, 2u);                                 \
        d_vector_reject_##S(rej, hb, hb, 2u);                                  \
        d_vector_project_##S(tout, tt, tt, 2u);                                \
        d_vector_reject_##S(trej, tt, tt, 2u);                                 \
        D_TESTS_EXPECT( (out[0] == hb[0]) && (out[1] == hb[1])    &&           \
                        (rej[0] == (T)0) && (rej[1] == (T)0)      &&           \
                        (tout[0] == tt[0]) && (tout[1] == tt[1])  &&           \
                        (trej[0] == (T)0) && (trej[1] == (T)0),                \
                        #S " a vector onto itself at either end: itself, "     \
                           "and nothing rejected");                            \
    }                                                                          \
    return;                                                                    \
}

D_TESTS_PROJECTION_FAMILY(float,       f,    FLT_MANT_DIG,  FLT_EPSILON,
                          FLT_MIN_EXP,  FLT_MAX_EXP,  FLT_MIN,  FLT_MAX)
D_TESTS_PROJECTION_FAMILY(double,      dbl,  DBL_MANT_DIG,  DBL_EPSILON,
                          DBL_MIN_EXP,  DBL_MAX_EXP,  DBL_MIN,  DBL_MAX)
D_TESTS_PROJECTION_FAMILY(long double, ldbl, LDBL_MANT_DIG, LDBL_EPSILON,
                          LDBL_MIN_EXP, LDBL_MAX_EXP, LDBL_MIN, LDBL_MAX)

int
main(void)
{
    long moved[3]   = { 0, 0, 0 };

    g_fuses = d_math_formulas_fuse();

    if (g_fuses)
    {
        printf("t_vector: this build fuses multiplies and adds: the checks "
               "that bits are another computation's are left out "
               "(S415)\n");
    }

    d_tests_vector_f();
    d_tests_vector_dbl();
    d_tests_vector_ldbl();
    d_tests_projection_f(&moved[0]);
    d_tests_projection_dbl(&moved[1]);
    d_tests_projection_ldbl(&moved[2]);

    printf("t_vector: project and reject moved past the range, f d ld: %ld %ld "
           "%ld pairs of 2000 checked, the rest a result not normal\n",
           moved[0], moved[1], moved[2]);

    printf("t_vector: %ld checks, %ld failures\n", g_checks, g_failures);

    return (g_failures == 0) ? 0 : 1;
}
