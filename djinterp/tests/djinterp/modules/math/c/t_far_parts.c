/*******************************************************************************
* djinterp [math]                                                  t_far_parts.c
*
*   Conformance harness for the math core's sums of products where one part of
* an operand lies far from another - near the type's largest value and near its
* least - in all three families: complex_number.h's product and quotient,
* quaternion.h's product and quotients, vector.h's dot and cross products, and
* the products of matrix.h and complex_matrix.h.
*   Each is checked where its answer is exact and needs no reference: an operand
* times or over one, times i, and times the identity is itself, whatever its
* parts' reach, bit for bit; and a zero times any finite operand is zero. The
* operands' exponents run over the family's whole range, the great part's down
* from the top as the small part's go up from the bottom, both ways round and
* of both signs. And a quotient whose divisor's lesser part is lost to the
* greater's scale has the value that part gives it.
*
*   Build (from the repo root), at any language level from C99:
*     export CPATH="$(python3 scripts/ci/re_std_root.py --include)"
*     cc -std=c99 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinc             \
*        tests/djinterp/modules/math/c/t_far_parts.c -o t_far_parts -lm
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/math/c/t_far_parts.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/
// std
#include <float.h>  // the families' exponents
#include <stdio.h>  // printf
// djinterp
// units under test
#include "../../../../../inc/djinterp/modules/math/c/complex/complex_number.h"
#include "../../../../../inc/djinterp/modules/math/c/linear_algebra/linear_algebra.h"
#include "../../../../../inc/djinterp/modules/math/c/quaternion/quaternion.h"

static long g_checks   = 0;
static long g_failures = 0;

static void
d_tests_expect(
    bool        _ok,
    const char* _what,
    int         _step
)
{
    ++g_checks;

    // report the first few failures with what was checked, and where
    if (!_ok)
    {
        ++g_failures;

        if (g_failures <= 40)
        {
            printf("  FAIL at step %d: %s\n", _step, _what);
        }
    }

    return;
}

// D_TESTS_FAR_STEPS
//   constant: the operands each family is tried with, their exponents spread
// evenly over its range.
#define D_TESTS_FAR_STEPS 64

// one family's operands: T its type, S its tag (f, dbl or ldbl), the end of
// its kernels' names, LOW and HIGH its least and largest exponents
#define D_TESTS_FAR_OPERANDS(T, S, LOW, HIGH)                                  \
/* _x 2^_k, by doubling or halving */                                          \
static T                                                                       \
d_tests_scaled_##S(T _x, int _k)                                               \
{                                                                              \
    volatile T value = _x;                                                     \
    int        left  = _k;                                                     \
                                                                               \
    for (; left > 0; --left)                                                   \
    {                                                                          \
        value = value * (T)2;                                                  \
    }                                                                          \
    for (; left < 0; ++left)                                                   \
    {                                                                          \
        value = value / (T)2;                                                  \
    }                                                                          \
                                                                               \
    return value;                                                              \
}                                                                              \
                                                                               \
/* step _i's great part: from the top down, a few bits, negative by turns */   \
static T                                                                       \
d_tests_great_##S(int _i)                                                      \
{                                                                              \
    const int span = ((HIGH) - 4) / D_TESTS_FAR_STEPS;                         \
    const T   x    = d_tests_scaled_##S((T)1.625, (HIGH) - 4 - (_i * span));   \
                                                                               \
    return ((_i % 2) == 1) ? -x : x;                                           \
}                                                                              \
                                                                               \
/* step _i's small part: from the bottom up, a few bits, negative by turns */  \
static T                                                                       \
d_tests_small_##S(int _i)                                                      \
{                                                                              \
    const int span = -(LOW) / D_TESTS_FAR_STEPS;                               \
    const T   x    = d_tests_scaled_##S((T)1.375, (LOW) + (_i * span));        \
                                                                               \
    return ((_i % 4) >= 2) ? -x : x;                                           \
}                                                                              \
                                                                               \
/* whether _n parts are another's, equal and none a NaN */                     \
static bool                                                                    \
d_tests_same_##S(const T* _a, const T* _b, size_t _n)                          \
{                                                                              \
    size_t i = 0;                                                              \
                                                                               \
    for (i = 0; i < _n; ++i)                                                   \
    {                                                                          \
        if (!(_a[i] == _b[i]))                                                 \
        {                                                                      \
            return false;                                                      \
        }                                                                      \
    }                                                                          \
                                                                               \
    return true;                                                               \
}

// one family's complex numbers
#define D_TESTS_FAR_COMPLEX(T, S, HIGH)                                        \
static void                                                                    \
d_tests_far_complex_##S(int _step, T _a, T _b)                                 \
{                                                                              \
    const struct dj_complex_##S z    = { { _a, _b } };                         \
    const struct dj_complex_##S one  = { { (T)1, (T)0 } };                     \
    const struct dj_complex_##S i    = { { (T)0, (T)1 } };                     \
    const struct dj_complex_##S none = { { (T)0, (T)0 } };                     \
    const T turned[2] = { -_b, _a };                                           \
    const T back[2]   = { _b, -_a };                                           \
                                                                               \
    d_tests_expect(                                                            \
        d_tests_same_##S(d_complex_mul_##S(z, one).part, z.part, 2u) &&        \
        d_tests_same_##S(d_complex_mul_##S(one, z).part, z.part, 2u),          \
        #S " a complex number times one", _step);                              \
    d_tests_expect(                                                            \
        d_tests_same_##S(d_complex_mul_##S(z, i).part, turned, 2u) &&          \
        d_tests_same_##S(d_complex_mul_##S(i, z).part, turned, 2u),            \
        #S " a complex number times i", _step);                                \
    d_tests_expect(                                                            \
        d_tests_same_##S(d_complex_div_##S(z, one).part, z.part, 2u) &&        \
        d_tests_same_##S(d_complex_div_##S(z, i).part, back, 2u),              \
        #S " a complex number over one and over i", _step);                    \
    d_tests_expect(                                                            \
        d_tests_same_##S(d_complex_mul_##S(none, z).part, none.part, 2u)  &&   \
        d_tests_same_##S(d_complex_mul_##S(z, none).part, none.part, 2u)  &&   \
        d_tests_same_##S(d_complex_div_##S(none, z).part, none.part, 2u),      \
        #S " zero times, and over, a complex number", _step);                  \
                                                                               \
    return;                                                                    \
}                                                                              \
                                                                               \
/* b i over c + d i, d far below c: b d / c^2, and b / c */                    \
static void                                                                    \
d_tests_far_divisor_##S(void)                                                  \
{                                                                              \
    const int                   b = ((HIGH) * 15) / 16;                        \
    const int                   c = ((HIGH) * 35) / 64;                        \
    const int                   d = -((HIGH) * 5) / 8;                         \
    const struct dj_complex_##S z = {                                          \
        { (T)0, d_tests_scaled_##S((T)1, b) }                                  \
    };                                                                         \
    const struct dj_complex_##S w = {                                          \
        { d_tests_scaled_##S((T)1, c), d_tests_scaled_##S((T)1, d) }           \
    };                                                                         \
    const T want[2] = { d_tests_scaled_##S((T)1, (b + d) - (2 * c)),           \
                        d_tests_scaled_##S((T)1, b - c) };                     \
                                                                               \
    d_tests_expect(                                                            \
        d_tests_same_##S(d_complex_div_##S(z, w).part, want, 2u),              \
        #S " a quotient that the divisor's small part gives", 0);              \
                                                                               \
    return;                                                                    \
}

// one family's quaternions, [x, y, z, w]
#define D_TESTS_FAR_QUATERNION(T, S)                                           \
static void                                                                    \
d_tests_far_quaternion_##S(int _step, T _a, T _b)                              \
{                                                                              \
    const T q[4]    = { _a, _b, _b, _a };                                      \
    const T one[4]  = { (T)0, (T)0, (T)0, (T)1 };                              \
    const T none[4] = { (T)0, (T)0, (T)0, (T)0 };                              \
    T       r[4]    = { (T)7, (T)7, (T)7, (T)7 };                              \
    T       s[4]    = { (T)7, (T)7, (T)7, (T)7 };                              \
                                                                               \
    d_quaternion_multiply_##S(r, q, one);                                      \
    d_quaternion_multiply_##S(s, one, q);                                      \
    d_tests_expect(d_tests_same_##S(r, q, 4u) && d_tests_same_##S(s, q, 4u),   \
                   #S " a quaternion times one", _step);                       \
    d_quaternion_divide_##S(r, q, one);                                        \
    d_quaternion_left_divide_##S(s, one, q);                                   \
    d_tests_expect(d_tests_same_##S(r, q, 4u) && d_tests_same_##S(s, q, 4u),   \
                   #S " a quaternion over one", _step);                        \
    d_quaternion_multiply_##S(r, q, none);                                     \
    d_quaternion_multiply_##S(s, none, q);                                     \
    d_tests_expect(                                                            \
        d_tests_same_##S(r, none, 4u) && d_tests_same_##S(s, none, 4u),        \
        #S " a quaternion times zero", _step);                                 \
                                                                               \
    return;                                                                    \
}

// one family's vectors and matrices
#define D_TESTS_FAR_LINEAR(T, S)                                               \
static void                                                                    \
d_tests_far_linear_##S(int _step, T _a, T _b)                                  \
{                                                                              \
    const T m[9]    = { _a, _b, (T)0, _b, _b, _a, _a, (T)0, _b };              \
    const T one[9]  = { (T)1, (T)0, (T)0, (T)0, (T)1, (T)0,                    \
                        (T)0, (T)0, (T)1 };                                    \
    const T none[9] = { (T)0, (T)0, (T)0, (T)0, (T)0, (T)0,                    \
                        (T)0, (T)0, (T)0 };                                    \
    const T up[3]   = { (T)0, (T)0, (T)1 };                                    \
    const T want[3] = { -_b, _a, (T)0 };                                       \
    T       r[9]    = { (T)7, (T)7, (T)7, (T)7, (T)7, (T)7,                    \
                        (T)7, (T)7, (T)7 };                                    \
    T       s[9]    = { (T)7, (T)7, (T)7, (T)7, (T)7, (T)7,                    \
                        (T)7, (T)7, (T)7 };                                    \
                                                                               \
    d_tests_expect( (d_vector_dot_##S(m, one, 3u) == _a)      &&               \
                    (d_vector_dot_##S(m, one + 3, 3u) == _b)  &&               \
                    (d_vector_dot_##S(m, none, 3u) == (T)0),                   \
                    #S " a dot product with an axis", _step);                  \
    d_vector_cross_##S(r, up, m);                                              \
    d_vector_cross_##S(s, none, m);                                            \
    d_tests_expect(d_tests_same_##S(r, want, 3u) &&                            \
                   d_tests_same_##S(s, none, 3u),                              \
                   #S " a cross product with an axis", _step);                 \
    d_matrix_multiply_##S(r, m, one, 3u, 3u, 3u);                              \
    d_matrix_multiply_##S(s, one, m, 3u, 3u, 3u);                              \
    d_tests_expect(d_tests_same_##S(r, m, 9u) && d_tests_same_##S(s, m, 9u),   \
                   #S " a matrix times the identity", _step);                  \
    d_matrix_multiply_##S(r, m, none, 3u, 3u, 3u);                             \
    d_matrix_multiply_vector_##S(s, m, one + 3, 3u, 3u);                       \
    d_tests_expect( d_tests_same_##S(r, none, 9u) &&                           \
                    (s[0] == _b) && (s[1] == _b) && (s[2] == (T)0),            \
                    #S " a matrix times zero, and times an axis", _step);      \
                                                                               \
    return;                                                                    \
}                                                                              \
                                                                               \
static void                                                                    \
d_tests_far_complex_matrix_##S(int _step, T _a, T _b)                          \
{                                                                              \
    const struct dj_complex_##S m[4]   = { { { _a, _b } }, { { _b, (T)0 } },   \
                                           { { (T)0, _a } }, { { _b, _a } } }; \
    const struct dj_complex_##S one[4] = { { { (T)1, (T)0 } },                 \
                                           { { (T)0, (T)0 } },                 \
                                           { { (T)0, (T)0 } },                 \
                                           { { (T)1, (T)0 } } };               \
    struct dj_complex_##S       r[4]   = { { { (T)7, (T)7 } },                 \
                                           { { (T)7, (T)7 } },                 \
                                           { { (T)7, (T)7 } },                 \
                                           { { (T)7, (T)7 } } };               \
    struct dj_complex_##S       s[4]   = { { { (T)7, (T)7 } },                 \
                                           { { (T)7, (T)7 } },                 \
                                           { { (T)7, (T)7 } },                 \
                                           { { (T)7, (T)7 } } };               \
    bool                        same   = true;                                 \
    int                         i      = 0;                                    \
                                                                               \
    d_complex_matrix_multiply_##S(r, m, one, 2u, 2u, 2u);                      \
    d_complex_matrix_multiply_##S(s, one, m, 2u, 2u, 2u);                      \
                                                                               \
    for (i = 0; i < 4; ++i)                                                    \
    {                                                                          \
        same = ( (same)                                        &&              \
                 (d_tests_same_##S(r[i].part, m[i].part, 2u))  &&              \
                 (d_tests_same_##S(s[i].part, m[i].part, 2u)) );               \
    }                                                                          \
                                                                               \
    d_tests_expect(same, #S " a complex matrix times the identity", _step);    \
                                                                               \
    return;                                                                    \
}

// one family: each step's two parts, both ways round, and beside themselves
#define D_TESTS_FAR_FAMILY(T, S, LOW, HIGH)                                    \
D_TESTS_FAR_OPERANDS(T, S, LOW, HIGH)                                          \
D_TESTS_FAR_COMPLEX(T, S, HIGH)                                                \
D_TESTS_FAR_QUATERNION(T, S)                                                   \
D_TESTS_FAR_LINEAR(T, S)                                                       \
                                                                               \
static void                                                                    \
d_tests_far_##S(void)                                                          \
{                                                                              \
    int step = 0;                                                              \
                                                                               \
    d_tests_far_divisor_##S();                                                 \
                                                                               \
    for (step = 0; step < (3 * D_TESTS_FAR_STEPS); ++step)                     \
    {                                                                          \
        const int k = step / 3;                                                \
        const T   g = d_tests_great_##S(k);                                    \
        const T   s = d_tests_small_##S(k);                                    \
        const T   a = ((step % 3) == 1) ? s : g;                               \
        const T   b = ((step % 3) == 0) ? s : g;                               \
                                                                               \
        d_tests_far_complex_##S(step, a, b);                                   \
        d_tests_far_quaternion_##S(step, a, b);                                \
        d_tests_far_linear_##S(step, a, b);                                    \
        d_tests_far_complex_matrix_##S(step, a, b);                            \
    }                                                                          \
                                                                               \
    return;                                                                    \
}

D_TESTS_FAR_FAMILY(float,       f,    FLT_MIN_EXP,  FLT_MAX_EXP)
D_TESTS_FAR_FAMILY(double,      dbl,  DBL_MIN_EXP,  DBL_MAX_EXP)
D_TESTS_FAR_FAMILY(long double, ldbl, LDBL_MIN_EXP, LDBL_MAX_EXP)

int
main(void)
{
    d_tests_far_f();
    d_tests_far_dbl();
    d_tests_far_ldbl();

    printf("t_far_parts: %ld checks, %ld failures\n", g_checks, g_failures);

    return (g_failures == 0) ? 0 : 1;
}
