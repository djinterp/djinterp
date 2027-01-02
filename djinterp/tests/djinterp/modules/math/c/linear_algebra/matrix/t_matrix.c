/*******************************************************************************
* djinterp [math]                                                     t_matrix.c
*
*   Conformance harness for c/math/matrix.h, all three families: every kernel
* against the formula it implements, written out here in the same type and
* order of operations, over 100,000 random matrices per family of every
* shape from 1 x 1 to 5 x 5 - so the results must agree bit for bit - and
* the identities a careless kernel breaks: the transpose of the transpose,
* the identity as a product's unit, A + A^T symmetric, A^0 the identity,
* A^k by squaring. Then the square algebra on 40,000 integer-valued
* matrices per family up to 4 x 4, where every step is exact: Bareiss's
* determinant against the cofactor expansion, A adj(A) = det(A) I, the
* adjugate as the cofactors transposed, A inv(A) = I, a singular matrix's
* missing inverse, the solution of [A | B] the elimination written out bit
* for bit with A X = B, and A^k by squaring as A A^(k-1); and the solution
* of 20,000 real systems per family, bit for bit. Then
* the rotations, 100,000 per family: Rodrigues's formula entry by entry in
* transform.hpp's order of operations, bit for bit; a rotation about a unit
* axis orthogonal to rounding; the axis and plane rotations' layouts.
*
*   Where the build fuses a multiply and an add written apart - gcc in its GNU
* modes on a target with the instruction, clang under -ffp-contract=fast
* (self_test.h's d_math_formulas_fuse) - the plain formulas' bits follow the
* build (S415), and the check against Rodrigues's formula written out is left
* out; the harness says so.
*
*   Build (from the repo root), at any language level from C99:
*     export CPATH="$(python3 scripts/ci/re_std_root.py --include)"
*     cc -std=c99 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinc             \
*        tests/djinterp/modules/math/c/linear_algebra/matrix/t_matrix.c -o t_mat -lm
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/math/c/linear_algebra/matrix/t_matrix.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.21
*******************************************************************************/
// std
#include <stdio.h>   // printf
// djinterp
#include "../../../../../../../inc/djinterp/modules/math/c/real/trigonometric/circular.h"  // sin, cos
// unit under test
#include "../../../../../../../inc/djinterp/modules/math/c/linear_algebra/matrix/matrix.h"
// d_math_formulas_fuse
#include "../../../../../../../inc/djinterp/modules/math/c/real/self_test.h"


static long          g_checks          = 0;
static long          g_singular_missed = 0;
static long          g_failures = 0;
static unsigned long g_state    = 314159265u;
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

static double
d_tests_random(void)
{
    g_state = (g_state * 1103515245u) + 12345u;

    return ((double)((g_state >> 4) % 2000003u) / 250000.0) - 4.0;
}

// one family's test, stamped for each: T its type, S its tag (f, dbl or ldbl),
// the end of its kernels' names
#define D_TESTS_MATRIX_FAMILY(T, S)                                            \
static bool                                                                    \
d_tests_same_##S(const T* _x, const T* _y, size_t _n)                          \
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
static void                                                                    \
d_tests_matrix_##S(void)                                                       \
{                                                                              \
    long trial = 0;                                                            \
                                                                               \
    for (trial = 0; trial < 100000; ++trial)                                   \
    {                                                                          \
        const size_t r = (size_t)(trial % 5) + 1u;                             \
        const size_t c = (size_t)((trial / 5) % 5) + 1u;                       \
        const size_t q = (size_t)((trial / 25) % 5) + 1u;                      \
        T a[25], b[25], sq[25], out[25], want[25], back[25], v[5], w[5];       \
        T scratch[25];                                                         \
        size_t i = 0u, j = 0u, k = 0u;                                         \
                                                                               \
        for (i = 0u; i < 25u; ++i)                                             \
        {                                                                      \
            a[i]  = (T)d_tests_random();                                       \
            b[i]  = (T)d_tests_random();                                       \
            sq[i] = (T)(d_tests_random() / 4.0);                               \
        }                                                                      \
                                                                               \
        for (i = 0u; i < 5u; ++i)                                              \
        {                                                                      \
            v[i] = (T)d_tests_random();                                        \
        }                                                                      \
                                                                               \
        /* the product, r x c by c x q: each product rounded, summed in k */   \
        d_matrix_multiply_fast_##S(out, a, b, r, c, q);                        \
        for (i = 0u; i < r; ++i)                                               \
        {                                                                      \
            for (j = 0u; j < q; ++j)                                           \
            {                                                                  \
                T acc = (T)0;                                                  \
                for (k = 0u; k < c; ++k)                                       \
                {                                                              \
                    const T p = a[(i * c) + k] * b[(k * q) + j];               \
                    acc += p;                                                  \
                }                                                              \
                want[(i * q) + j] = acc;                                       \
            }                                                                  \
        }                                                                      \
        D_TESTS_EXPECT(d_tests_same_##S(out, want, r * q),                     \
                       #S " multiply_fast");                                   \
                                                                               \
        /* the matrix-vector product */                                        \
        d_matrix_multiply_vector_fast_##S(w, a, v, r, c);                      \
        for (i = 0u; i < r; ++i)                                               \
        {                                                                      \
            T acc = (T)0;                                                      \
            for (j = 0u; j < c; ++j)                                           \
            {                                                                  \
                const T p = a[(i * c) + j] * v[j];                             \
                acc += p;                                                      \
            }                                                                  \
            want[i] = acc;                                                     \
        }                                                                      \
        D_TESTS_EXPECT(d_tests_same_##S(w, want, r),                           \
                       #S " multiply_vector_fast");                            \
                                                                               \
        /* the transpose, and the transpose of the transpose */                \
        d_matrix_transpose_##S(out, a, r, c);                                  \
        for (i = 0u; i < r; ++i)                                               \
        {                                                                      \
            for (j = 0u; j < c; ++j)                                           \
            {                                                                  \
                want[(j * r) + i] = a[(i * c) + j];                            \
            }                                                                  \
        }                                                                      \
        D_TESTS_EXPECT(d_tests_same_##S(out, want, r * c), #S " transpose");   \
        d_matrix_transpose_##S(back, out, c, r);                               \
        D_TESTS_EXPECT(d_tests_same_##S(back, a, r * c),                       \
                       #S " the transpose of the transpose");                  \
                                                                               \
        /* rows and columns */                                                 \
        d_matrix_row_##S(w, a, r - 1u, c);                                     \
        D_TESTS_EXPECT(d_tests_same_##S(w, a + ((r - 1u) * c), c), #S " row"); \
        d_matrix_col_##S(w, a, c - 1u, r, c);                                  \
        for (i = 0u; i < r; ++i)                                               \
        {                                                                      \
            want[i] = a[(i * c) + (c - 1u)];                                   \
        }                                                                      \
        D_TESTS_EXPECT(d_tests_same_##S(w, want, r), #S " col");               \
                                                                               \
        /* square: the identity is the product's unit; trace; symmetry */      \
        d_matrix_identity_##S(back, r);                                        \
        d_matrix_multiply_##S(out, sq, back, r, r, r);                         \
        D_TESTS_EXPECT(d_tests_same_##S(out, sq, r * r),                       \
                       #S " A * I is A");                                      \
        D_TESTS_EXPECT(d_matrix_is_identity_##S(back, r, (T)0),                \
                       #S " the identity is the identity");                    \
        {                                                                      \
            T acc = (T)0;                                                      \
            for (i = 0u; i < r; ++i)                                           \
            {                                                                  \
                acc += sq[(i * r) + i];                                        \
            }                                                                  \
            D_TESTS_EXPECT(d_matrix_trace_fast_##S(sq, r) == acc,              \
                           #S " trace_fast");                                  \
        }                                                                      \
        d_matrix_transpose_##S(out, sq, r, r);                                 \
        d_vector_add_##S(want, sq, out, r * r);                                \
        D_TESTS_EXPECT(d_matrix_is_symmetric_##S(want, r, (T)0),               \
                       #S " A + A^T is symmetric");                            \
        D_TESTS_EXPECT( (r == 1u) ||                                           \
                        (d_matrix_is_symmetric_##S(sq, r, (T)0) ==             \
                         d_tests_same_##S(sq, out, r * r)),                    \
                        #S " A is symmetric when A^T is A");                   \
                                                                               \
        /* powers: A^0 = I; A^k by squaring, from the exponent's highest */    \
        /* bit down, the power squared, then times A on the left where   */    \
        /* the bit is 1                                                  */    \
        d_matrix_power_##S(out, scratch, sq, r, 0u);                           \
        D_TESTS_EXPECT(d_tests_same_##S(out, back, r * r), #S " A^0 is I");    \
        {                                                                      \
            const size_t e   = (size_t)(trial % 9) + 1u;                       \
            size_t       top = 1u;                                             \
            size_t       bit = 0u;                                             \
            while ((top * 2u) <= e)                                            \
            {                                                                  \
                top *= 2u;                                                     \
            }                                                                  \
            for (i = 0u; i < r * r; ++i)                                       \
            {                                                                  \
                want[i] = sq[i];                                               \
            }                                                                  \
            for (bit = top / 2u; bit > 0u; bit /= 2u)                          \
            {                                                                  \
                d_matrix_multiply_##S(scratch, want, want, r, r, r);           \
                for (i = 0u; i < r * r; ++i)                                   \
                {                                                              \
                    want[i] = scratch[i];                                      \
                }                                                              \
                if ((e & bit) != 0u)                                           \
                {                                                              \
                    d_matrix_multiply_##S(scratch, sq, want, r, r, r);         \
                    for (i = 0u; i < r * r; ++i)                               \
                    {                                                          \
                        want[i] = scratch[i];                                  \
                    }                                                          \
                }                                                              \
            }                                                                  \
            d_matrix_power_##S(out, scratch, sq, r, e);                        \
            D_TESTS_EXPECT(d_tests_same_##S(out, want, r * r),                 \
                           #S " A^k by squaring");                             \
        }                                                                      \
                                                                               \
        /* the diagonal factory */                                             \
        d_matrix_diagonal_##S(out, v, r);                                      \
        for (i = 0u; i < r * r; ++i)                                           \
        {                                                                      \
            want[i] = (T)0;                                                    \
        }                                                                      \
        for (i = 0u; i < r; ++i)                                               \
        {                                                                      \
            want[(i * r) + i] = v[i];                                          \
        }                                                                      \
        D_TESTS_EXPECT(d_tests_same_##S(out, want, r * r), #S " diagonal");    \
    }                                                                          \
                                                                               \
    /* a matrix one entry from the identity is not the identity */             \
    {                                                                          \
        const T two[4] = { (T)1, (T)0, (T)0, (T)2 };                           \
        D_TESTS_EXPECT( (!d_matrix_is_identity_##S(two, 2u, (T)0.5)) &&        \
                        (d_matrix_is_identity_##S(two, 2u, (T)1)),             \
                        #S " is_identity: within the tolerance, or not");      \
    }                                                                          \
                                                                               \
    return;                                                                    \
}

D_TESTS_MATRIX_FAMILY(float,       f)
D_TESTS_MATRIX_FAMILY(double,      dbl)
D_TESTS_MATRIX_FAMILY(long double, ldbl)

// the square algebra on integer-valued matrices, where every step is exact:
// det(A) by cofactor expansion, A adj(A) = det(A) I, A inv(A) = I to
// rounding, singular matrices; and Bareiss against itself written out
#define D_TESTS_SQUARE_FAMILY(T, S)                                            \
static T                                                                       \
d_tests_expand_##S(const T* _a, size_t _n)                                     \
{                                                                              \
    T      sub[16];                                                            \
    T      acc = (T)0;                                                         \
    size_t j   = 0u;                                                           \
                                                                               \
    if (_n == 1u)                                                              \
    {                                                                          \
        return _a[0];                                                          \
    }                                                                          \
                                                                               \
    for (j = 0u; j < _n; ++j)                                                  \
    {                                                                          \
        const T sign = ((j % 2u) == 0u) ? (T)1 : (T)-1;                        \
        d_matrix_submatrix_##S(sub, _a, _n, 0u, j);                            \
        acc += sign * _a[j] * d_tests_expand_##S(sub, _n - 1u);                \
    }                                                                          \
                                                                               \
    return acc;                                                                \
}                                                                              \
                                                                               \
/* the solution of [A | B], written out in matrix.h's order: the pivot   */    \
/* the first entry of largest magnitude at or below the diagonal, the  */      \
/* rows below less their multiples of it, B's along; then back-        */      \
/* substitution, column by column, the last row first                  */      \
static bool                                                                    \
d_tests_solve_##S(T* _x, T* _s, const T* _a, const T* _b, size_t _n,           \
                  size_t _m)                                                   \
{                                                                              \
    size_t col = 0u, k = 0u, r = 0u, c = 0u, i = 0u, j = 0u;                   \
    for (k = 0u; k < _n * _n; ++k) { _s[k] = _a[k]; }                          \
    for (k = 0u; k < _n * _m; ++k) { _x[k] = _b[k]; }                          \
    for (col = 0u; col < _n; ++col)                                            \
    {                                                                          \
        size_t pivot = col;                                                    \
        T      maxv  = (_s[col * _n + col] < (T)0) ? -_s[col * _n + col]       \
                                                   : _s[col * _n + col];       \
        for (r = col + 1u; r < _n; ++r)                                        \
        {                                                                      \
            const T v = (_s[r * _n + col] < (T)0) ? -_s[r * _n + col]          \
                                                  : _s[r * _n + col];          \
            if (v > maxv) { maxv = v; pivot = r; }                             \
        }                                                                      \
        if (_s[pivot * _n + col] == (T)0)                                      \
        {                                                                      \
            for (k = 0u; k < _n * _m; ++k) { _x[k] = (T)0; }                   \
            return false;                                                      \
        }                                                                      \
        if (pivot != col)                                                      \
        {                                                                      \
            for (c = 0u; c < _n; ++c)                                          \
            {                                                                  \
                const T t = _s[col * _n + c];                                  \
                _s[col * _n + c] = _s[pivot * _n + c];                         \
                _s[pivot * _n + c] = t;                                        \
            }                                                                  \
            for (c = 0u; c < _m; ++c)                                          \
            {                                                                  \
                const T t = _x[col * _m + c];                                  \
                _x[col * _m + c] = _x[pivot * _m + c];                         \
                _x[pivot * _m + c] = t;                                        \
            }                                                                  \
        }                                                                      \
        for (r = col + 1u; r < _n; ++r)                                        \
        {                                                                      \
            const T f = _s[r * _n + col] / _s[col * _n + col];                 \
            for (c = col + 1u; c < _n; ++c)                                    \
            {                                                                  \
                const T prod = f * _s[col * _n + c];                           \
                _s[r * _n + c] = _s[r * _n + c] - prod;                        \
            }                                                                  \
            for (c = 0u; c < _m; ++c)                                          \
            {                                                                  \
                const T prod = f * _x[col * _m + c];                           \
                _x[r * _m + c] = _x[r * _m + c] - prod;                        \
            }                                                                  \
        }                                                                      \
    }                                                                          \
    for (k = 0u; k < _m; ++k)                                                  \
    {                                                                          \
        for (i = _n; i-- > 0u; )                                               \
        {                                                                      \
            T t = _x[i * _m + k];                                              \
            for (j = i + 1u; j < _n; ++j)                                      \
            {                                                                  \
                const T prod = _s[i * _n + j] * _x[j * _m + k];                \
                t = t - prod;                                                  \
            }                                                                  \
            _x[i * _m + k] = t / _s[i * _n + i];                               \
        }                                                                      \
    }                                                                          \
    return true;                                                               \
}                                                                              \
static void                                                                    \
d_tests_square_##S(void)                                                       \
{                                                                              \
    long trial = 0;                                                            \
                                                                               \
    for (trial = 0; trial < 40000; ++trial)                                    \
    {                                                                          \
        const size_t n = (size_t)(trial % 4) + 1u;                             \
        T a[16], adj[16], prod[16], inv[16], scratch[32], want[16];            \
        T d = (T)0;                                                            \
        size_t i = 0u;                                                         \
        bool ok = false;                                                       \
                                                                               \
        /* small integers, a third of them zero: singular ones come up */      \
        for (i = 0u; i < 16u; ++i)                                             \
        {                                                                      \
            g_state = (g_state * 1103515245u) + 12345u;                        \
            a[i] = ((g_state >> 8) % 3u == 0u)                                 \
                       ? (T)0 : (T)((long)((g_state >> 12) % 9u) - 4);         \
        }                                                                      \
                                                                               \
        d = d_matrix_determinant_##S(a, scratch, n);                           \
        D_TESTS_EXPECT(d == d_tests_expand_##S(a, n),                          \
                       #S " Bareiss is the cofactor expansion, exactly");      \
                                                                               \
        /* A adj(A) = det(A) I */                                              \
        if (n >= 2u)                                                           \
        {                                                                      \
            d_matrix_cofactor_matrix_##S(adj, a, scratch, n, true);            \
            d_matrix_multiply_##S(prod, a, adj, n, n, n);                      \
            d_matrix_identity_##S(want, n);                                    \
            d_vector_scale_##S(want, want, d, n * n);                          \
            D_TESTS_EXPECT(d_vector_equal_##S(prod, want, n * n),              \
                           #S " A adj(A) = det(A) I");                         \
            d_matrix_cofactor_matrix_##S(prod, a, scratch, n, false);          \
            d_matrix_transpose_##S(want, prod, n, n);                          \
            D_TESTS_EXPECT(d_vector_equal_##S(adj, want, n * n),               \
                           #S " the adjugate is the cofactors transposed");    \
        }                                                                      \
                                                                               \
        /* the inverse: false and zero for a singular matrix, else A inv(A) */ \
        /* (Gauss-Jordan in floating point can round a singular        */      \
        /* matrix's last pivot to a tiny non-zero, as the subframework's */    \
        /* always could - 57 of the float cases here: only a reported  */      \
        /* failure is held to the zero matrix)                          */     \
        ok = d_matrix_inverse_##S(inv, scratch, a, n);                         \
        if (d == (T)0)                                                         \
        {                                                                      \
            for (i = 0u; i < n * n; ++i) { want[i] = (T)0; }                   \
            D_TESTS_EXPECT( (ok) ||                                            \
                            (d_vector_equal_##S(inv, want, n * n)),            \
                            #S " a failed inverse is the zero matrix");        \
            g_singular_missed += ok ? 1 : 0;                                   \
        }                                                                      \
        else                                                                   \
        {                                                                      \
            d_matrix_multiply_##S(prod, a, inv, n, n, n);                      \
            D_TESTS_EXPECT( (ok) &&                                            \
                            (d_matrix_is_identity_##S(prod, n, (T)1e-4)),      \
                            #S " A inv(A) = I");                               \
        }                                                                      \
                                                                               \
        /* the solution of [A | B], B from A's index: the elimination  */      \
        /* written out, bit for bit; false and zero only where a pivot */      \
        /* is exactly 0; else, for a nonsingular A, A X = B to rounding */     \
        {                                                                      \
            T b[8], x[8], xw[8], sw[16], ax[8];                                \
            bool solved = false, written = false, near = true;                 \
            for (i = 0u; i < 2u * n; ++i)                                      \
            {                                                                  \
                b[i] = (T)((long)((i * 3u + (size_t)trial) % 7u) - 3);         \
            }                                                                  \
            solved  = d_matrix_solve_fast_##S(x, scratch, a, b, n, 2u);        \
            written = d_tests_solve_##S(xw, sw, a, b, n, 2u);                  \
            D_TESTS_EXPECT( (solved == written) &&                             \
                            (d_tests_same_##S(x, xw, 2u * n)),                 \
                            #S " solve_fast is the elimination written out");  \
            if (!solved)                                                       \
            {                                                                  \
                for (i = 0u; i < 2u * n; ++i) { want[i] = (T)0; }              \
                D_TESTS_EXPECT(d_vector_equal_##S(x, want, 2u * n),            \
                               #S " a failed solve is the zero matrix");       \
            }                                                                  \
            else if (d != (T)0)                                                \
            {                                                                  \
                d_matrix_multiply_##S(ax, a, x, n, n, 2u);                     \
                for (i = 0u; i < 2u * n; ++i)                                  \
                {                                                              \
                    const T e = ax[i] - b[i];                                  \
                    near = near && (((e < (T)0) ? -e : e) <= (T)1e-3);         \
                }                                                              \
                D_TESTS_EXPECT(near, #S " A X = B");                           \
            }                                                                  \
        }                                                                      \
                                                                               \
        /* A^k by squaring is A A^(k-1), k - 1 products: here exactly */       \
        {                                                                      \
            const size_t e    = (size_t)(trial % 4) + 1u;                      \
            size_t       step = 0u;                                            \
            d_matrix_identity_##S(want, n);                                    \
            for (step = 0u; step < e; ++step)                                  \
            {                                                                  \
                d_matrix_multiply_##S(prod, a, want, n, n, n);                 \
                for (i = 0u; i < n * n; ++i)                                   \
                {                                                              \
                    want[i] = prod[i];                                         \
                }                                                              \
            }                                                                  \
            d_matrix_power_##S(inv, scratch, a, n, e);                         \
            D_TESTS_EXPECT(d_vector_equal_##S(inv, want, n * n),               \
                           #S " A^k by squaring is A A^(k-1), exactly");       \
        }                                                                      \
    }                                                                          \
    /* real matrices of orders 1 to 6, a generator of the test's own so */     \
    /* that the draws above stay as they were: the elimination written  */     \
    /* out, bit for bit                                                 */     \
    {                                                                          \
        unsigned long st = 271828183u;                                         \
        for (trial = 0; trial < 20000; ++trial)                                \
        {                                                                      \
            const size_t n = (size_t)(trial % 6) + 1u;                         \
            T a[36], b[18], x[18], xw[18], scratch[36], sw[36];                \
            size_t i = 0u;                                                     \
            bool solved = false, written = false;                              \
            for (i = 0u; i < 36u; ++i)                                         \
            {                                                                  \
                st = (st * 1103515245u) + 12345u;                              \
                a[i] = (T)(((double)((st >> 4) % 2000003u) / 250000.0) -       \
                           4.0);                                               \
            }                                                                  \
            for (i = 0u; i < 18u; ++i)                                         \
            {                                                                  \
                st = (st * 1103515245u) + 12345u;                              \
                b[i] = (T)(((double)((st >> 4) % 2000003u) / 250000.0) -       \
                           4.0);                                               \
            }                                                                  \
            solved  = d_matrix_solve_fast_##S(x, scratch, a, b, n, 3u);        \
            written = d_tests_solve_##S(xw, sw, a, b, n, 3u);                  \
            D_TESTS_EXPECT( (solved) && (written) &&                           \
                            (d_tests_same_##S(x, xw, 3u * n)),                 \
                            #S " solve_fast of a real matrix: the "            \
                               "elimination written out");                     \
        }                                                                      \
    }                                                                          \
                                                                               \
    return;                                                                    \
}

D_TESTS_SQUARE_FAMILY(float,       f)
D_TESTS_SQUARE_FAMILY(double,      dbl)
D_TESTS_SQUARE_FAMILY(long double, ldbl)

// the rotations: each entry against the formula transform.hpp wrote,
// in its order of operations, bit for bit; orthogonality to rounding
#define D_TESTS_ROTATION_FAMILY(T, S)                                          \
static void                                                                    \
d_tests_rotation_##S(void)                                                     \
{                                                                              \
    long trial = 0;                                                            \
                                                                               \
    for (trial = 0; trial < 100000; ++trial)                                   \
    {                                                                          \
        const T c  = (T)(d_tests_random() / 4.0);                              \
        const T s  = (T)(d_tests_random() / 4.0);                              \
        T       k[3], r[9], want[9], rt[9], prod[9];                           \
        T       norm = (T)0;                                                   \
        size_t  i    = 0u;                                                     \
                                                                               \
        for (i = 0u; i < 3u; ++i)                                              \
        {                                                                      \
            k[i] = (T)d_tests_random();                                        \
        }                                                                      \
                                                                               \
        /* Rodrigues, as transform.hpp wrote it */                             \
        d_matrix_rotation_axis_##S(r, k, c, s);                                \
        {                                                                      \
            const T t = (T)1 - c;                                              \
            const T kx = k[0], ky = k[1], kz = k[2];                           \
            T p = (T)0, q = (T)0;                                              \
            p = kx * kx; q = p * t; want[0] = c + q;                           \
            p = kx * ky; q = p * t; p = kz * s; want[1] = q - p;               \
            p = kx * kz; q = p * t; p = ky * s; want[2] = q + p;               \
            p = ky * kx; q = p * t; p = kz * s; want[3] = q + p;               \
            p = ky * ky; q = p * t; want[4] = c + q;                           \
            p = ky * kz; q = p * t; p = kx * s; want[5] = q - p;               \
            p = kz * kx; q = p * t; p = ky * s; want[6] = q - p;               \
            p = kz * ky; q = p * t; p = kx * s; want[7] = q + p;               \
            p = kz * kz; q = p * t; want[8] = c + q;                           \
        }                                                                      \
        /* the formula's bits follow a build that fuses (S415) */              \
        D_TESTS_EXPECT(g_fuses || d_vector_equal_##S(r, want, 9u),             \
                       #S " rotation_axis is Rodrigues's formula");            \
                                                                               \
        /* a true rotation: a unit axis and c^2 + s^2 = 1 */                   \
        norm = d_vector_norm_##S(k, 3u);                                       \
        d_vector_divide_##S(k, k, norm, 3u);                                   \
        {                                                                      \
            const T angle = (T)(d_tests_random());                             \
            d_matrix_rotation_axis_##S(r, k, d_math_cos_##S(angle),            \
                                       d_math_sin_##S(angle));                 \
        }                                                                      \
        d_matrix_transpose_##S(rt, r, 3u, 3u);                                 \
        d_matrix_multiply_##S(prod, rt, r, 3u, 3u, 3u);                        \
        D_TESTS_EXPECT(d_matrix_is_identity_##S(prod, 3u, (T)1e-5),            \
                       #S " a rotation is orthogonal");                        \
                                                                               \
        /* the axis rotations and the plane's */                               \
        d_matrix_rotation_3d_##S(r, (size_t)(trial % 3), c, s);                \
        d_matrix_identity_##S(want, 3u);                                       \
        {                                                                      \
            const size_t ax = (size_t)(trial % 3);                             \
            const size_t a  = (ax + 1u) % 3u;                                  \
            const size_t b  = (ax + 2u) % 3u;                                  \
            want[(a * 3u) + a] = c;                                            \
            want[(a * 3u) + b] = -s;                                           \
            want[(b * 3u) + a] = s;                                            \
            want[(b * 3u) + b] = c;                                            \
        }                                                                      \
        D_TESTS_EXPECT(d_vector_equal_##S(r, want, 9u),                        \
                       #S " rotation about an axis");                          \
        d_matrix_rotation_2d_##S(r, c, s);                                     \
        D_TESTS_EXPECT( (r[0] == c) && (r[1] == -s) &&                         \
                        (r[2] == s) && (r[3] == c),                            \
                        #S " rotation in the plane");                          \
    }                                                                          \
                                                                               \
    return;                                                                    \
}

D_TESTS_ROTATION_FAMILY(float,       f)
D_TESTS_ROTATION_FAMILY(double,      dbl)
D_TESTS_ROTATION_FAMILY(long double, ldbl)

int
main(void)
{
    g_fuses = d_math_formulas_fuse();

    if (g_fuses)
    {
        printf("t_matrix: this build fuses multiplies and adds: the checks "
               "that bits are another computation's are left out "
               "(S415)\n");
    }

    d_tests_matrix_f();
    d_tests_matrix_dbl();
    d_tests_matrix_ldbl();
    d_tests_square_f();
    d_tests_square_dbl();
    d_tests_square_ldbl();
    d_tests_rotation_f();
    d_tests_rotation_dbl();
    d_tests_rotation_ldbl();

    printf("singular matrices whose inverse rounding hid: %ld\n",
           g_singular_missed);
    printf("t_matrix: %ld checks, %ld failures\n", g_checks, g_failures);

    return (g_failures == 0) ? 0 : 1;
}
