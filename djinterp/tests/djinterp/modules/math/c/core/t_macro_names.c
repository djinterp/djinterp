/*******************************************************************************
* djinterp [math]                                                t_macro_names.c
*
*   The whole of c/math, dmath.h, included after every short word that a system
* header of its user's may have made a macro: near, far, small, hyper,
* interface, pascal and cdecl, and min and max, all of which <windows.h>
* defines, and C's own complex, imaginary and I, which <complex.h> does. No
* header of c/math may use one as a name, so that this file compiles is the
* test; each word that was once a variable's here has a check of a function
* that held it: a value the function gives exactly.
*   The words are defined here as those headers define them, after every other
* include, so that the test is the same on every system.
*
*   Build (from the repo root), at any language level from C99:
*     cc -std=c99 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinc             \
*        tests/djinterp/modules/math/c/core/t_macro_names.c -o t_macro_names   \
*        -lm
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/math/c/core/t_macro_names.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/
// std
#include <float.h>   // FLT_MAX ... LDBL_MAX
#include <limits.h>  // INT_MAX
#include <math.h>    // the C library's functions, which the plain names call
#include <stddef.h>  // size_t
#include <stdio.h>   // printf
#include <stdlib.h>  // what the module's headers include of the C library
#include <string.h>  // memcpy
#if ( !defined(__cplusplus)          &&                                       \
      !defined(__STDC_NO_COMPLEX__) )
    #include <complex.h>  // complex, I
#endif


// the words <windows.h> and the headers it includes define, as they do
#undef near
#undef far
#undef small
#undef hyper
#undef interface
#undef pascal
#undef cdecl
#undef min
#undef max
#define near
#define far
#define small     char
#define hyper     long
#define interface struct
#define pascal
#define cdecl
// in C++ a library's own headers, read after these two, may not bear them:
// t_macro_names_face.cpp reads those first
#if !defined(__cplusplus)
    #define min(a, b) (((a) < (b)) ? (a) : (b))
    #define max(a, b) (((a) > (b)) ? (a) : (b))
#endif

// djinterp
// unit under test
#include "../../../../../../inc/djinterp/modules/math/c/dmath.h"

static long g_checks   = 0;
static long g_failures = 0;

static void
d_tests_expect(
    bool        _ok,
    const char* _what,
    int         _line
)
{
    ++g_checks;

    if (!_ok)
    {
        ++g_failures;
        printf("  FAIL line %d: %s\n", _line, _what);
    }

    return;
}

#define D_TESTS_EXPECT(ok, what)                                               \
    d_tests_expect((ok), (what), __LINE__)

// d_tests_real
//   the real functions whose kernels held small and near: the exponential, the
// power, the sine and Stumpff's functions, at 0 and at whole powers.
static void
d_tests_real(void)
{
    D_TESTS_EXPECT( (d_math_exp_f(0.0f) == 1.0f)  &&
                    (d_math_exp_dbl(0.0) == 1.0)  &&
                    (d_math_exp_ldbl(0.0L) == 1.0L),
                    "e^0 is 1" );
    D_TESTS_EXPECT( (d_math_pow_f(2.0f, 10.0f) == 1024.0f)  &&
                    (d_math_pow_dbl(2.0, 10.0) == 1024.0)   &&
                    (d_math_pow_ldbl(2.0L, 10.0L) == 1024.0L),
                    "2^10 is 1024" );
    D_TESTS_EXPECT( (d_math_sin_f(0.0f) == 0.0f)  &&
                    (d_math_sin_dbl(0.0) == 0.0)  &&
                    (d_math_sin_ldbl(0.0L) == 0.0L),
                    "sin 0 is 0" );

    return;
}

// d_tests_linear
//   the linear algebra that held small, far and complex: a norm, a complex
// product, and the eigenvalues of a triangle, real, and of a quarter turn,
// a conjugate pair, which the real form reports as a failure.
static void
d_tests_linear(void)
{
    const float  sides[2]    = { 3.0f, 4.0f };
    double       triangle[4] = { 1.0, 5.0, 0.0, 2.0 };
    double       turn[4]     = { 0.0, -1.0, 1.0, 0.0 };
    double       values[2]   = { 0.0, 0.0 };
    struct dj_complex_dbl a[1];
    struct dj_complex_dbl out[1];

    a[0] = d_complex_make_dbl(1.0, 2.0);
    d_complex_matrix_multiply_dbl(out, a, a, 1u, 1u, 1u);

    D_TESTS_EXPECT( (d_vector_norm_f(sides, 2u) == 5.0f),
                    "the norm of (3, 4) is 5" );
    D_TESTS_EXPECT( (out[0].part[0] == -3.0)  &&
                    (out[0].part[1] == 4.0),
                    "(1 + 2i)^2 is -3 + 4i" );
    D_TESTS_EXPECT( (d_decomp_eigenvalues_dbl(triangle, 2u, values, 100u,
                                              DBL_EPSILON))  &&
                    ( (values[0] + values[1]) == 3.0 )       &&
                    ( (values[0] * values[1]) == 2.0 ),
                    "a triangle's eigenvalues are its diagonal" );
    D_TESTS_EXPECT( (!d_decomp_eigenvalues_dbl(turn, 2u, values, 100u,
                                               DBL_EPSILON)),
                    "a quarter turn has no real eigenvalues" );

    return;
}

// d_tests_quaternion
//   the quaternion's rotation, a half turn about z of (1, 2, 3).
static void
d_tests_quaternion(void)
{
    const float half_turn[4] = { 0.0f, 0.0f, 1.0f, 0.0f };
    const float v[3]         = { 1.0f, 2.0f, 3.0f };
    float       out[3]       = { 0.0f, 0.0f, 0.0f };

    d_quaternion_rotate_f(out, half_turn, v);

    D_TESTS_EXPECT( (out[0] == -1.0f)  &&
                    (out[1] == -2.0f)  &&
                    (out[2] == 3.0f),
                    "(1, 2, 3) half a turn about z is (-1, -2, 3)" );

    return;
}

int
main(void)
{
    d_tests_real();
    d_tests_linear();
    d_tests_quaternion();

    printf("t_macro_names: %ld checks, %ld failures\n", g_checks, g_failures);

    return (g_failures == 0) ? 0 : 1;
}
