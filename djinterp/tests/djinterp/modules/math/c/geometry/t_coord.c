/*******************************************************************************
* djinterp [math]                                                      t_coord.c
*
*   Conformance harness for c/math/coord.h, all three families.
*
*   Every function against math_tests_coord_refs.h's references, computed by
* mpmath: each part's distance in steps (float_order.h) from the correctly
* rounded one, 0 for every pure body and every canonical form, whatever long
* double is, and 3 at most for the library bodies, beside what the C library's
* own sine and cosine are off by; the largest of each printed.
* The references have points that lie close together, down to a step apart,
* angles of many turns, each family's ends and values on a midpoint or a tail
* away from one. The library bodies then against the pure ones, whose parts are
* the correctly rounded ones, at any radius and any angle.
*
*   The library conversions, where the names call them, are the former formulas
* bit for bit, for a point whose squares are normal numbers. Identities: the round trips, a canonical
* form's ranges, the same point's cartesian form and its own canonical form, a
* point of negative radius too; distances the same both ways, 0 of a point to
* itself, and in polar coordinates the plane's. The ends of a turn: the family's
* values nearest pi and 2 pi and beside them, zeros of either sign, and angles
* below 0 too small to see beside a turn. The origin, infinities and NaNs, as
* each function's comment has them. In C++, each overload the family's function,
* bit for bit.
*
*   Build (from the repo root), at any language level from C99:
*     cc -std=c99 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinc             \
*        tests/djinterp/modules/math/c/geometry/t_coord.c -o t_coord -lm
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/math/c/geometry/t_coord.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.05
*                                                            revised: 2026.12.31
*******************************************************************************/
// std
#include <float.h>   // LDBL_MANT_DIG, FLT_MIN_EXP
#include <math.h>    // HUGE_VAL
#include <stddef.h>  // size_t
#include <stdio.h>   // printf
#include <string.h>  // strlen
// djinterp
// d_math_decimal_to_f
#include "../../../../../../inc/djinterp/modules/math/c/number/decimal.h"
// unit under test
#include "../../../../../../inc/djinterp/modules/math/c/geometry/coord.h"
// tests
#include "../math_tests_coord_refs.h"  // g_coord_ref_polar_to_cartesian ...
                                       // g_coord_ref_spherical_gradient_scale

#define D_TESTS_FAR  1000000ul

static long          g_checks   = 0;
static long          g_failures = 0;
static unsigned long g_state    = 1234567u;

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

// a whole number in [0, _n), _n at most 2^16
static int
d_tests_pick(
    int _n
)
{
    g_state = (g_state * 1103515245u) + 12345u;

    return (int)((g_state >> 12) % (unsigned long)_n);
}


//==============================================================================
// 1.  THE REFERENCES
//==============================================================================

// the functions of the reference tables, in their order
enum
{
    D_TESTS_POLAR_TO_CARTESIAN,
    D_TESTS_SPHERICAL_TO_CARTESIAN,
    D_TESTS_SPHERICAL_FROM_CARTESIAN,
    D_TESTS_POLAR_DISTANCE,
    D_TESTS_CYLINDRICAL_DISTANCE,
    D_TESTS_SPHERICAL_DISTANCE,
    D_TESTS_ANGULAR_DISTANCE,
    D_TESTS_SPHERICAL_CANONICALIZE,
    D_TESTS_NORMALIZE_ANGLE,
    D_TESTS_SPHERICAL_JACOBIAN,
    D_TESTS_GRADIENT_SCALE,
    D_TESTS_FUNCTIONS
};

// dj_tests_table
//   one function's references: its name, rows, inputs and parts, and how many
// bodies it has, 1 for a canonical form.
struct dj_tests_table
{
    const char*                      name;
    const struct dj_tests_coord_ref* rows;
    size_t                           count;
    int                              n_in;
    int                              n_out;
    int                              forms;
};

#define D_TESTS_TABLE(name, n_in, n_out, forms)                                \
    { #name, g_coord_ref_##name,                                               \
      sizeof(g_coord_ref_##name) / sizeof(g_coord_ref_##name[0]),              \
      (n_in), (n_out), (forms) }

static const struct dj_tests_table g_tables[D_TESTS_FUNCTIONS] =
{
    D_TESTS_TABLE(polar_to_cartesian,         2, 2, 2),
    D_TESTS_TABLE(spherical_to_cartesian,     3, 3, 2),
    D_TESTS_TABLE(spherical_from_cartesian,   3, 3, 2),
    D_TESTS_TABLE(polar_distance,             4, 1, 2),
    D_TESTS_TABLE(cylindrical_distance,       6, 1, 2),
    D_TESTS_TABLE(spherical_distance,         6, 1, 2),
    D_TESTS_TABLE(spherical_angular_distance, 4, 1, 2),
    D_TESTS_TABLE(spherical_canonicalize,     3, 3, 1),
    D_TESTS_TABLE(normalize_angle,            1, 1, 1),
    D_TESTS_TABLE(spherical_jacobian,         2, 1, 2),
    D_TESTS_TABLE(spherical_gradient_scale,   2, 2, 2)
};

// the bounds coord.h states, in steps: a pure body's and a library one's
static const unsigned long g_bounds[2] = { 0ul, 3ul };

// the largest distance measured, and the rows: [function][form][family]
static unsigned long g_worst[D_TESTS_FUNCTIONS][2][3];
static unsigned long g_rows[D_TESTS_FUNCTIONS][2][3];

// D_TESTS_POWER_STEP
//   constant: the power of two that a part is scaled by at a time: half of long
// double's exponents, 8192 on the x87 and 512 where long double is double, as
// with MSVC.
#define D_TESTS_POWER_STEP  (LDBL_MAX_EXP / 2)

// d_tests_part
//   an input part, exactly: (m[0] 2^48 + m[1] 2^24 + m[2]) 2^e, the scaling
// in steps, each a power that pow2 reaches, so that only an exact last product
// can be subnormal.
static long double
d_tests_part(
    const struct dj_tests_coord_part* _p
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

// D_TESTS_BODY
//   function-like macro: coord.h's function name of the family S, its pure body
// where the caller's _form is 0 and its library one otherwise; a macro, as it
// builds both names.
#define D_TESTS_BODY(name, S)                                                  \
    ((_form == 0) ? d_internal_coord_##name##_pure_##S                         \
                  : d_coord_##name##_##S)

// d_tests_clamp
//   a count of steps as an unsigned long, D_TESTS_FAR past it.
static unsigned long
d_tests_clamp(
    dj_math_umax _steps
)
{
    return (_steps >= (dj_math_umax)D_TESTS_FAR) ? D_TESTS_FAR
                                                 : (unsigned long)_steps;
}

// one family: T its type, S its tag (f, dbl or ldbl), READ its reading of a
// decimal, one of decimal.h's
#define D_TESTS_COORD_FAMILY(T, S, READ)                                       \
/* how many of the family's values lie between _a and _b: 0 for two NaNs,  */  \
/* D_TESTS_FAR for a NaN and a number                                      */  \
static unsigned long                                                           \
d_tests_steps_##S(                                                             \
    T _a,                                                                      \
    T _b                                                                       \
)                                                                              \
{                                                                              \
    const volatile T a = _a;                                                   \
    const volatile T b = _b;                                                   \
                                                                               \
    if ( (a != a) ||                                                           \
         (b != b) )                                                            \
    {                                                                          \
        return ( (a != a) &&                                                   \
                 (b != b) ) ? 0ul : D_TESTS_FAR;                               \
    }                                                                          \
                                                                               \
    return d_tests_clamp((a <= b) ? d_math_steps_##S(a, b)                     \
                                  : d_math_steps_##S(b, a));                   \
}                                                                              \
                                                                               \
/* the function _fn in the form _form (0 the pure body, 1 the library one) */  \
/* of a row's inputs, the parts of its table into _out                     */  \
static void                                                                    \
d_tests_call_##S(                                                              \
    int      _fn,                                                              \
    int      _form,                                                            \
    const T* _in,                                                              \
    T*       _out                                                              \
)                                                                              \
{                                                                              \
    const T one_a[3] = { (T)1, _in[0], _in[1] };                               \
    const T one_b[3] = { (T)1, _in[2], _in[3] };                               \
    T       scale[3] = { (T)0, (T)0, (T)0 };                                   \
                                                                               \
    switch (_fn)                                                               \
    {                                                                          \
        case D_TESTS_POLAR_TO_CARTESIAN:                                       \
            D_TESTS_BODY(polar_to_cartesian, S)(_out, _in);                    \
            break;                                                             \
        case D_TESTS_SPHERICAL_TO_CARTESIAN:                                   \
            D_TESTS_BODY(spherical_to_cartesian, S)(_out, _in);                \
            break;                                                             \
        case D_TESTS_SPHERICAL_FROM_CARTESIAN:                                 \
            D_TESTS_BODY(spherical_from_cartesian, S)(_out, _in);              \
            break;                                                             \
        case D_TESTS_POLAR_DISTANCE:                                           \
            _out[0] = D_TESTS_BODY(polar_distance, S)(_in, _in + 2);           \
            break;                                                             \
        case D_TESTS_CYLINDRICAL_DISTANCE:                                     \
            _out[0] = D_TESTS_BODY(cylindrical_distance, S)(_in, _in + 3);     \
            break;                                                             \
        case D_TESTS_SPHERICAL_DISTANCE:                                       \
            _out[0] = D_TESTS_BODY(spherical_distance, S)(_in, _in + 3);       \
            break;                                                             \
        case D_TESTS_ANGULAR_DISTANCE:                                         \
            _out[0] = D_TESTS_BODY(spherical_angular_distance, S)(one_a,       \
                                                                  one_b);      \
            break;                                                             \
        case D_TESTS_SPHERICAL_CANONICALIZE:                                   \
            d_coord_spherical_canonicalize_##S(_out, _in);                     \
            break;                                                             \
        case D_TESTS_NORMALIZE_ANGLE:                                          \
            _out[0] = d_coord_normalize_angle_##S(_in[0]);                     \
            break;                                                             \
        case D_TESTS_SPHERICAL_JACOBIAN:                                       \
            _out[0] = D_TESTS_BODY(spherical_jacobian, S)(_in);                \
            break;                                                             \
        default:                                                               \
            D_TESTS_BODY(spherical_gradient_scale, S)(scale, _in);             \
            _out[0] = scale[1];                                                \
            _out[1] = scale[2];                                                \
            break;                                                             \
    }                                                                          \
                                                                               \
    return;                                                                    \
}                                                                              \
                                                                               \
/* what a library body may be off by of the inputs _in: its bound, and     */  \
/* twice what the C library's own sine or cosine of an angle among them is */  \
static unsigned long                                                           \
d_tests_allowed_##S(                                                           \
    int      _fn,                                                              \
    const T* _in                                                               \
)                                                                              \
{                                                                              \
    unsigned long most = 0ul;                                                  \
    int           i    = 0;                                                    \
                                                                               \
    for (i = 0; i < g_tables[_fn].n_in; ++i)                                   \
    {                                                                          \
        const unsigned long s =                                                \
            d_tests_steps_##S(d_math_sin_##S(_in[i]),                          \
                              d_internal_math_sin_pure_##S(_in[i]));           \
        const unsigned long c =                                                \
            d_tests_steps_##S(d_math_cos_##S(_in[i]),                          \
                              d_internal_math_cos_pure_##S(_in[i]));           \
                                                                               \
        most = (s > most) ? s : most;                                          \
        most = (c > most) ? c : most;                                          \
    }                                                                          \
                                                                               \
    return g_bounds[1] + (2ul * most);                                         \
}                                                                              \
                                                                               \
/* the table _fn's rows that the family holds, _mask its bit, _family its  */  \
/* number in the counts: each part within its body's bound of the reference */ \
static void                                                                    \
d_tests_references_##S(                                                        \
    int _fn,                                                                   \
    int _mask,                                                                 \
    int _family                                                                \
)                                                                              \
{                                                                              \
    const struct dj_tests_table* t = &g_tables[_fn];                           \
    size_t r = 0u;                                                             \
    int    i = 0;                                                              \
    int    k = 0;                                                              \
                                                                               \
    for (r = 0u; r < t->count; ++r)                                            \
    {                                                                          \
        const struct dj_tests_coord_ref* row = &t->rows[r];                    \
        T in[6] = { (T)0, (T)0, (T)0, (T)0, (T)0, (T)0 };                      \
                                                                               \
        /* a row the family does not hold, or long double's own where long */  \
        /* double is not the x87's                                        */   \
        if ( ((row->mask & _mask) == 0)  ||                                    \
             ( (_mask == 4)           &&                                       \
               (LDBL_MANT_DIG != 64)  &&                                       \
               ((row->mask & 2) == 0) ) )                                      \
        {                                                                      \
            continue;                                                          \
        }                                                                      \
                                                                               \
        for (i = 0; i < t->n_in; ++i)                                          \
        {                                                                      \
            in[i] = (T)d_tests_part(&row->in[i]);                              \
        }                                                                      \
                                                                               \
        for (k = 0; k < t->forms; ++k)                                         \
        {                                                                      \
            const unsigned long bound =                                        \
                (k == 0) ? g_bounds[0] : d_tests_allowed_##S(_fn, in);         \
            T out[3] = { (T)0, (T)0, (T)0 };                                   \
                                                                               \
            d_tests_call_##S(_fn, k, in, out);                                 \
                                                                               \
            for (i = 0; i < t->n_out; ++i)                                     \
            {                                                                  \
                T             want  = (T)0;                                    \
                unsigned long steps = 0ul;                                     \
                                                                               \
                (void)READ(&want, row->want[i], strlen(row->want[i]));         \
                steps = d_tests_steps_##S(out[i], want);                       \
                g_worst[_fn][k][_family] =                                     \
                    (steps > g_worst[_fn][k][_family])                         \
                        ? steps : g_worst[_fn][k][_family];                    \
                                                                               \
                if (steps > bound)                                             \
                {                                                              \
                    printf("  %s, %s body, " #S ", row %lu part %d: %lu"       \
                           " steps\n", t->name,                                \
                           (k == 0) ? "pure" : "library", (unsigned long)r,    \
                           i, steps);                                          \
                }                                                              \
                                                                               \
                D_TESTS_EXPECT(steps <= bound, "a reference's steps");         \
            }                                                                  \
                                                                               \
            ++g_rows[_fn][k][_family];                                         \
        }                                                                      \
    }                                                                          \
                                                                               \
    return;                                                                    \
}

D_TESTS_COORD_FAMILY(float,       f,    d_math_decimal_to_f)
D_TESTS_COORD_FAMILY(double,      dbl,  d_math_decimal_to_d)
D_TESTS_COORD_FAMILY(long double, ldbl, d_math_decimal_to_ld)

static void
d_tests_references(void)
{
    int fn = 0;
    int k  = 0;

    for (fn = 0; fn < D_TESTS_FUNCTIONS; ++fn)
    {
        d_tests_references_f(fn, 1, 0);
        d_tests_references_dbl(fn, 2, 1);
        d_tests_references_ldbl(fn, 4, 2);

        for (k = 0; k < g_tables[fn].forms; ++k)
        {
            printf("  %-27s %-8s", g_tables[fn].name,
                   (g_tables[fn].forms == 1) ? ""
                                             : ((k == 0) ? "pure"
                                                         : "library"));
            printf(" steps %lu %lu %lu of %lu %lu %lu rows\n",
                   g_worst[fn][k][0], g_worst[fn][k][1], g_worst[fn][k][2],
                   g_rows[fn][k][0], g_rows[fn][k][1], g_rows[fn][k][2]);
        }
    }

    return;
}


//==============================================================================
// 2.  THE LIBRARY BODIES AT ANY POINT, AND IDENTITIES
//==============================================================================

// d_tests_is_length
//   whether the input _at of a point that the function _fn takes is a length, a
// radius, a height or a cartesian part, and not an angle.
static bool
d_tests_is_length(
    int _fn,
    int _at
)
{
    if (_fn == D_TESTS_ANGULAR_DISTANCE)
    {
        return false;
    }

    return ( (_at == 0)                                 ||
             (_fn == D_TESTS_SPHERICAL_FROM_CARTESIAN)  ||
             ( (_fn == D_TESTS_CYLINDRICAL_DISTANCE)  &&
               (_at == 2) ) );
}

// one family at any point: L and M the least and the largest exponent of a
// normal value, SQRT to ATAN2 what the former formulas call
#define D_TESTS_COORD_ANY(T, S, L, M, SQRT, SIN, COS, ATAN2, E)                \
static bool                                                                    \
d_tests_near_##S(                                                              \
    T _a,                                                                      \
    T _b,                                                                      \
    T _tol                                                                     \
)                                                                              \
{                                                                              \
    const T d = _a - _b;                                                       \
                                                                               \
    return ( (d <= _tol) &&                                                    \
             (d >= -_tol) );                                                   \
}                                                                              \
                                                                               \
/* a radius: an ordinary one, any normal one, one below them, or 0 */          \
static T                                                                       \
d_tests_radius_##S(void)                                                       \
{                                                                              \
    const T   x    = (T)(d_tests_random() + 4.5);                              \
    const int kind = d_tests_pick(8);                                          \
    const T   s    = (d_tests_pick(4) == 0) ? (T)-1 : (T)1;                    \
                                                                               \
    if (kind < 4)                                                              \
    {                                                                          \
        return s * x;                                                          \
    }                                                                          \
                                                                               \
    if (kind == 7)                                                             \
    {                                                                          \
        return (d_tests_pick(2) == 0)                                          \
                   ? (T)0                                                      \
                   : (s * (x * d_internal_math_pow2_##S(L)) *                  \
                          d_internal_math_pow2_##S(-d_tests_pick(12)));        \
    }                                                                          \
                                                                               \
    return s * (x * d_internal_math_pow2_##S(                                  \
                        (L + 4) + d_tests_pick((M - L) - 8)));                 \
}                                                                              \
                                                                               \
/* an angle: an ordinary one, one of many turns, a small one or 0 */           \
static T                                                                       \
d_tests_angle_##S(void)                                                        \
{                                                                              \
    const T   x    = (T)d_tests_random();                                      \
    const int kind = d_tests_pick(8);                                          \
                                                                               \
    if (kind < 5)                                                              \
    {                                                                          \
        return x;                                                              \
    }                                                                          \
                                                                               \
    if (kind == 5)                                                             \
    {                                                                          \
        return x * d_internal_math_pow2_##S(d_tests_pick(M - 4));              \
    }                                                                          \
                                                                               \
    return (kind == 6) ? (x * d_internal_math_pow2_##S(-d_tests_pick(-L)))     \
                       : (T)0;                                                 \
}                                                                              \
                                                                               \
/* _x, or a few steps from it, or about 2^-k of itself */                      \
static T                                                                       \
d_tests_beside_##S(                                                            \
    T _x                                                                       \
)                                                                              \
{                                                                              \
    const int kind = d_tests_pick(4);                                          \
    int       i    = 0;                                                        \
                                                                               \
    if (kind == 0)                                                             \
    {                                                                          \
        return _x;                                                             \
    }                                                                          \
                                                                               \
    if (kind == 1)                                                             \
    {                                                                          \
        return _x + (_x * ((T)d_tests_random() *                               \
                           d_internal_math_pow2_##S(-d_tests_pick(50))));      \
    }                                                                          \
                                                                               \
    for (i = d_tests_pick(4); i >= 0; --i)                                     \
    {                                                                          \
        _x = (kind == 2) ? d_math_next_up_##S(_x)                              \
                         : d_math_next_down_##S(_x);                           \
    }                                                                          \
                                                                               \
    return _x;                                                                 \
}                                                                              \
                                                                               \
static void                                                                    \
d_tests_any_##S(void)                                                          \
{                                                                              \
    unsigned long bound = 0ul;                                                 \
    int           trial = 0;                                                   \
    int           fn    = 0;                                                   \
    int           i     = 0;                                                   \
                                                                               \
    for (trial = 0; trial < 4000; ++trial)                                     \
    {                                                                          \
        T in[6]   = { (T)0, (T)0, (T)0, (T)0, (T)0, (T)0 };                    \
        T pure[3] = { (T)0, (T)0, (T)0 };                                      \
        T lib[3]  = { (T)0, (T)0, (T)0 };                                      \
                                                                               \
        for (fn = 0; fn < D_TESTS_FUNCTIONS; ++fn)                             \
        {                                                                      \
            const int  half = g_tables[fn].n_in / 2;                           \
            const bool two  = ( (fn >= D_TESTS_POLAR_DISTANCE) &&              \
                                (fn <= D_TESTS_ANGULAR_DISTANCE) );            \
                                                                               \
            if (g_tables[fn].forms != 2)                                       \
            {                                                                  \
                continue;                                                      \
            }                                                                  \
                                                                               \
            /* a point's radius and angles, a cylindrical one's height, and */ \
            /* for two points often one beside the other                   */  \
            for (i = 0; i < g_tables[fn].n_in; ++i)                            \
            {                                                                  \
                in[i] = d_tests_is_length(fn, two ? (i % half) : i)            \
                            ? d_tests_radius_##S()                             \
                            : d_tests_angle_##S();                             \
                                                                               \
                if ( (two)        &&                                           \
                     (i >= half)  &&                                           \
                     (d_tests_pick(3) != 0) )                                  \
                {                                                              \
                    in[i] = d_tests_beside_##S(in[i - half]);                  \
                }                                                              \
            }                                                                  \
                                                                               \
            bound = d_tests_allowed_##S(fn, in);                               \
            d_tests_call_##S(fn, 0, in, pure);                                 \
            d_tests_call_##S(fn, 1, in, lib);                                  \
                                                                               \
            for (i = 0; i < g_tables[fn].n_out; ++i)                           \
            {                                                                  \
                if (d_tests_steps_##S(lib[i], pure[i]) > bound)                \
                {                                                              \
                    printf("  %s, " #S ", part %d of %.21Lg %.21Lg %.21Lg"     \
                           " %.21Lg %.21Lg %.21Lg: %.21Lg for %.21Lg\n",       \
                           g_tables[fn].name, i, (long double)in[0],           \
                           (long double)in[1], (long double)in[2],             \
                           (long double)in[3], (long double)in[4],             \
                           (long double)in[5], (long double)lib[i],            \
                           (long double)pure[i]);                              \
                }                                                              \
                                                                               \
                D_TESTS_EXPECT(d_tests_steps_##S(lib[i], pure[i]) <= bound,    \
                               #S " a library body beside the pure one");      \
            }                                                                  \
        }                                                                      \
    }                                                                          \
                                                                               \
    return;                                                                    \
}                                                                              \
                                                                               \
static void                                                                    \
d_tests_identities_##S(void)                                                   \
{                                                                              \
    const T pi    = (T)3.14159265358979323846L;                                \
    int     trial = 0;                                                         \
                                                                               \
    for (trial = 0; trial < 20000; ++trial)                                    \
    {                                                                          \
        T p[3], c[3], q[3], b[3], w[3], v[3];                                  \
                                                                               \
        p[0] = (T)(d_tests_random() + 4.5);                                    \
        p[1] = (T)(d_tests_random() * 0.75);                                   \
        p[2] = (T)d_tests_random();                                            \
        b[0] = (T)(d_tests_random() + 4.5);                                    \
        b[1] = (T)(d_tests_random() * 0.75);                                   \
        b[2] = (T)d_tests_random();                                            \
                                                                               \
        /* the library conversions are the former formulas, in their order, */ \
        /* where the names call them                                        */ \
        /* (every step of a reference stored: an x87 rounds a whole        */  \
        /* expression once, at the end)                                    */  \
        d_coord_polar_to_cartesian_##S(c, p);                                  \
        {                                                                      \
            volatile T c0 = COS(p[1]), s0 = SIN(p[1]);                         \
            volatile T x0 = p[0] * c0, y0 = p[0] * s0;                         \
            D_TESTS_EXPECT( (D_MATH_OURS) ||                                   \
                            ( (c[0] == x0) && (c[1] == y0) ),                  \
                            #S " polar to cartesian");                         \
        }                                                                      \
        d_coord_polar_from_cartesian_##S(q, c);                                \
        {                                                                      \
            volatile T xx = c[0] * c[0], yy = c[1] * c[1];                     \
            volatile T sum = xx + yy;                                          \
            volatile T r0 = SQRT(sum), a0 = ATAN2(c[1], c[0]);                 \
            D_TESTS_EXPECT( (D_MATH_OURS) ||                                   \
                            ( (q[0] == r0) && (q[1] == a0) ),                  \
                            #S " polar from cartesian");                       \
        }                                                                      \
        d_coord_spherical_to_cartesian_##S(c, p);                              \
        {                                                                      \
            volatile T st = SIN(p[1]), ct = COS(p[1]);                         \
            volatile T cp = COS(p[2]), sp = SIN(p[2]);                         \
            volatile T rst = p[0] * st;                                        \
            volatile T x0 = rst * cp, y0 = rst * sp, z0 = p[0] * ct;           \
            D_TESTS_EXPECT( (D_MATH_OURS) ||                                   \
                            ( (c[0] == x0) && (c[1] == y0) && (c[2] == z0) ),  \
                            #S " spherical to cartesian");                     \
        }                                                                      \
        d_coord_spherical_from_cartesian_##S(q, c);                            \
        {                                                                      \
            volatile T xx = c[0] * c[0], yy = c[1] * c[1], zz = c[2] * c[2];   \
            volatile T xy = xx + yy;                                           \
            volatile T sum = xy + zz;                                          \
            volatile T r = SQRT(sum), rho = SQRT(xy);                          \
            volatile T t0 = ATAN2(rho, c[2]), f0 = ATAN2(c[1], c[0]);          \
            D_TESTS_EXPECT( (D_MATH_OURS) ||                                   \
                            ( (q[0] == r) && (q[1] == t0) && (q[2] == f0) ),   \
                            #S " spherical from cartesian");                   \
        }                                                                      \
                                                                               \
        /* round trips, once canonical */                                      \
        d_coord_spherical_canonicalize_##S(w, p);                              \
        d_coord_spherical_to_cartesian_##S(c, w);                              \
        d_coord_spherical_from_cartesian_##S(q, c);                            \
        d_coord_spherical_canonicalize_##S(q, q);                              \
        /* (phi only away from the poles, where it is ill-conditioned: its */  \
        /* error grows as 1 / sin(theta))                                  */  \
        D_TESTS_EXPECT( (d_tests_near_##S(q[0], w[0], (T)(E * 16)))  &&        \
                        (d_tests_near_##S(q[1], w[1], (T)(E * 16)))  &&        \
                        ( (SIN(w[1]) < (T)0.01)                          ||    \
                          (d_tests_near_##S(q[2], w[2], (T)(E * 1600)))  ||    \
                          (d_tests_near_##S(q[2] + (T)2 * pi, w[2],            \
                                            (T)(E * 1600)))              ||    \
                          (d_tests_near_##S(q[2], w[2] + (T)2 * pi,            \
                                            (T)(E * 1600))) ),                 \
                        #S " spherical round trip");                           \
        /* a canonical form, of either sign of the radius: its ranges, the */  \
        /* same point, and its own canonical form                          */  \
        q[0] = ((trial % 2) == 0) ? -p[0] : p[0];                              \
        q[1] = p[1] * (T)3;                                                    \
        q[2] = p[2] * (T)5;                                                    \
        d_coord_spherical_canonicalize_##S(w, q);                              \
        d_coord_spherical_canonicalize_##S(v, w);                              \
        D_TESTS_EXPECT( (w[0] == p[0])                  &&                     \
                        (w[1] >= (T)0) && (w[1] <= pi)  &&                     \
                        (w[2] >= (T)0) && (w[2] < (T)2 * pi),                  \
                        #S " the spherical canonical ranges");                 \
        D_TESTS_EXPECT( (v[0] == w[0]) && (v[1] == w[1]) && (v[2] == w[2]),    \
                        #S " a canonical form's own is itself");               \
        d_internal_coord_spherical_to_cartesian_pure_##S(c, q);                \
        d_internal_coord_spherical_to_cartesian_pure_##S(v, w);                \
        D_TESTS_EXPECT( (d_tests_near_##S(v[0], c[0], (T)(E * 16)))  &&        \
                        (d_tests_near_##S(v[1], c[1], (T)(E * 16)))  &&        \
                        (d_tests_near_##S(v[2], c[2], (T)(E * 16))),           \
                        #S " a canonical form is the same point");             \
        d_coord_cylindrical_canonicalize_##S(w, q);                            \
        d_coord_polar_canonicalize_##S(v, q);                                  \
        D_TESTS_EXPECT( (v[0] == w[0]) && (v[1] == w[1]) && (w[2] == q[2])  && \
                        (w[0] == p[0]) && (w[1] >= (T)0)                    && \
                        (w[1] < (T)2 * pi),                                    \
                        #S " the cylindrical canonical form");                 \
        d_coord_polar_to_cartesian_##S(c, q);                                  \
        d_coord_polar_to_cartesian_##S(v, w);                                  \
        D_TESTS_EXPECT( (d_tests_near_##S(v[0], c[0], (T)(E * 16)))  &&        \
                        (d_tests_near_##S(v[1], c[1], (T)(E * 16))),           \
                        #S " which is the same point");                        \
                                                                               \
        /* cylindrical and spherical and back; the polar kernel's bits */      \
        d_coord_cylindrical_to_spherical_##S(q, p);                            \
        d_coord_spherical_to_cylindrical_##S(w, q);                            \
        D_TESTS_EXPECT( (d_tests_near_##S(w[0], p[0], (T)(E * 16)))  &&        \
                        (w[1] == p[1])                               &&        \
                        (d_tests_near_##S(w[2], p[2], (T)(E * 16))),           \
                        #S " cylindrical to spherical and back");              \
        d_internal_coord_spherical_to_cylindrical_pure_##S(w, q);              \
        d_internal_coord_polar_to_cartesian_pure_##S(c, q);                    \
        d_internal_coord_spherical_scale_factors_pure_##S(v, q);               \
        D_TESTS_EXPECT( (w[0] == c[1]) && (w[2] == c[0]) && (w[1] == q[2])  && \
                        (v[0] == (T)1) && (v[1] == q[0]) && (v[2] == c[1]),    \
                        #S " r sin theta the same in each");                   \
        d_internal_coord_cylindrical_to_cartesian_pure_##S(v, q);              \
        D_TESTS_EXPECT( (v[0] == c[0]) && (v[1] == c[1]) && (v[2] == q[2]),    \
                        #S " cylindrical to cartesian, the plane's");          \
        d_internal_coord_cylindrical_from_cartesian_pure_##S(v, p);            \
        d_internal_coord_polar_from_cartesian_pure_##S(c, p);                  \
        D_TESTS_EXPECT( (v[0] == c[0]) && (v[1] == c[1]) && (v[2] == p[2]),    \
                        #S " cylindrical from cartesian, the plane's");        \
        d_internal_coord_cylindrical_to_spherical_pure_##S(q, p);              \
        D_TESTS_EXPECT(q[0] == d_internal_coord_cylindrical_norm_pure_##S(p),  \
                       #S " the cylindrical norm is the spherical radius");    \
        D_TESTS_EXPECT(d_tests_steps_##S(d_coord_cylindrical_norm_##S(p),      \
                                         q[0]) <= g_bounds[1],                 \
                       #S " the library's norm");                              \
                                                                               \
        /* distances: the same both ways, the plane's, the cartesian one */    \
        q[0] = d_internal_coord_spherical_distance_pure_##S(p, b);             \
        q[1] = d_internal_coord_cylindrical_distance_pure_##S(p, b);           \
        q[2] = d_internal_coord_spherical_angular_distance_pure_##S(p, b);     \
        w[0] = d_internal_coord_spherical_distance_pure_##S(b, p);             \
        w[1] = d_internal_coord_cylindrical_distance_pure_##S(b, p);           \
        w[2] = d_internal_coord_spherical_angular_distance_pure_##S(b, p);     \
        D_TESTS_EXPECT( (q[0] == w[0]) && (q[1] == w[1]) && (q[2] == w[2]),    \
                        #S " a distance is the same both ways");               \
        D_TESTS_EXPECT( (d_coord_spherical_distance_##S(p, p) == (T)0)    &&   \
                        (d_coord_cylindrical_distance_##S(p, p) == (T)0)  &&   \
                        (d_coord_polar_distance_##S(p, p) == (T)0)        &&   \
                        (d_coord_spherical_angular_distance_##S(p, p) ==       \
                         (T)0),                                                \
                        #S " a point is no distance from itself");             \
        {                                                                      \
            const T pa[3] = { p[0], p[1], b[2] };                              \
            const T pb[3] = { b[0], b[1], b[2] };                              \
            D_TESTS_EXPECT(                                                    \
                (d_internal_coord_polar_distance_pure_##S(p, b) ==             \
                 d_internal_coord_cylindrical_distance_pure_##S(pa, pb)),      \
                #S " polar distance is the plane's");                          \
        }                                                                      \
        d_coord_cylindrical_to_cartesian_##S(c, p);                            \
        d_coord_cylindrical_to_cartesian_##S(q, b);                            \
        {                                                                      \
            const T dx = c[0] - q[0], dy = c[1] - q[1], dz = c[2] - q[2];      \
            D_TESTS_EXPECT(d_tests_near_##S(d_coord_cylindrical_distance_##S(  \
                                                p, b),                         \
                                            SQRT(dx * dx + dy * dy + dz * dz), \
                                            (T)(E * 64)),                      \
                           #S " the cylindrical distance is the cartesian");   \
        }                                                                      \
        d_coord_spherical_to_cartesian_##S(c, p);                              \
        d_coord_spherical_to_cartesian_##S(q, b);                              \
        {                                                                      \
            const T dx = c[0] - q[0], dy = c[1] - q[1], dz = c[2] - q[2];      \
            D_TESTS_EXPECT(d_tests_near_##S(d_coord_spherical_distance_##S(    \
                                                p, b),                         \
                                            SQRT(dx * dx + dy * dy + dz * dz), \
                                            (T)(E * 64)),                      \
                           #S " the spherical distance is the cartesian");     \
        }                                                                      \
    }                                                                          \
                                                                               \
    return;                                                                    \
}

D_TESTS_COORD_ANY(float,       f,    (FLT_MIN_EXP - 1), (FLT_MAX_EXP - 1),
                  d_math_sqrt_f,    d_math_sin_f,    d_math_cos_f,
                  d_math_atan2_f,    1e-5)
D_TESTS_COORD_ANY(double,      dbl,  (DBL_MIN_EXP - 1), (DBL_MAX_EXP - 1),
                  d_math_sqrt_dbl,  d_math_sin_dbl,  d_math_cos_dbl,
                  d_math_atan2_dbl,  1e-13)
// double's tolerance where long double is double, as with MSVC
D_TESTS_COORD_ANY(long double, ldbl, (LDBL_MIN_EXP - 1), (LDBL_MAX_EXP - 1),
                  d_math_sqrt_ldbl, d_math_sin_ldbl, d_math_cos_ldbl,
                  d_math_atan2_ldbl,
                  ((LDBL_MANT_DIG > DBL_MANT_DIG) ? 1e-16 : 1e-13))


//==============================================================================
// 3.  THE ENDS OF A TURN, THE ORIGIN, INFINITIES AND NANS
//==============================================================================

// d_tests_last_ldbl
//   the greatest long double below 2 pi: the nearest, or the one before it
// where that lies above.
static long double
d_tests_last_ldbl(void)
{
    const struct dj_internal_math_pair_ldbl turn =
        d_internal_complex_quarter_turns_ldbl(4);

    return (turn.low > 0.0L) ? turn.high
                             : d_math_next_down_ldbl(turn.high);
}

// one family's: LAST the family's greatest value below 2 pi, PI that nearest
// pi, MAX its largest value and LEAST its least, INF an infinity
#define D_TESTS_COORD_ENDS(T, S, LAST, PI, MAX, LEAST, INF)                    \
static void                                                                    \
d_tests_ends_##S(void)                                                         \
{                                                                              \
    const T last    = LAST;                                                    \
    const T pi      = PI;                                                      \
    const T inf     = INF;                                                     \
    const T none    = inf - inf;                                               \
    const T zero[3] = { (T)0, (T)0, (T)0 };                                    \
    T       p[3]    = { (T)1, (T)0, (T)0 };                                    \
    T       q[3]    = { (T)1, (T)0, (T)0 };                                    \
    T       v[3]    = { (T)9, (T)9, (T)9 };                                    \
    T       w[3]    = { (T)9, (T)9, (T)9 };                                    \
                                                                               \
    /* the last value of a turn is itself, and the next one past it */         \
    D_TESTS_EXPECT( (d_coord_normalize_angle_##S(last) == last)  &&            \
                    (d_coord_normalize_angle_##S(                              \
                         d_math_next_up_##S(last)) < (T)1e-6)    &&            \
                    (d_coord_normalize_angle_##S(                              \
                         d_math_next_up_##S(last)) > (T)0),                    \
                    #S " the end of a turn");                                  \
    /* below 0 by less than a turn shows: the value below 2 pi */              \
    D_TESTS_EXPECT( (d_coord_normalize_angle_##S(-LEAST) == last)  &&          \
                    (d_coord_normalize_angle_##S((T)-1e-30) == last),          \
                    #S " just below 0");                                       \
    D_TESTS_EXPECT( (d_coord_normalize_angle_##S((T)0) == (T)0)  &&            \
                    ((T)1 / d_coord_normalize_angle_##S(-(T)0) == -inf),       \
                    #S " a zero keeps its sign");                              \
    v[0] = d_coord_normalize_angle_##S(inf);                                   \
    v[1] = d_coord_normalize_angle_##S(none);                                  \
    D_TESTS_EXPECT( (v[0] != v[0]) && (v[1] != v[1]),                          \
                    #S " no angle of an infinity or a NaN");                   \
                                                                               \
    /* the family's own pi is a theta; the next value is past the pole */      \
    p[1] = pi;                                                                 \
    p[2] = (T)1;                                                               \
    d_coord_spherical_canonicalize_##S(v, p);                                  \
    D_TESTS_EXPECT( (v[0] == (T)1) && (v[1] == pi) && (v[2] == (T)1),          \
                    #S " the south pole");                                     \
    p[1] = d_math_next_up_##S(d_math_next_up_##S(pi));                         \
    d_coord_spherical_canonicalize_##S(v, p);                                  \
    D_TESTS_EXPECT( (v[1] < pi) && (v[2] > (T)4) && (v[2] < (T)4.2),           \
                    #S " past the south pole");                                \
    p[1] = -LEAST;                                                             \
    d_coord_spherical_canonicalize_##S(v, p);                                  \
    D_TESTS_EXPECT( (v[1] == LEAST) && (v[2] > (T)4) && (v[2] < (T)4.2),       \
                    #S " past the north pole");                                \
    p[0] = (T)-2;                                                              \
    p[1] = (T)0;                                                               \
    d_coord_spherical_canonicalize_##S(v, p);                                  \
    D_TESTS_EXPECT( (v[0] == (T)2) && (v[1] == pi)  &&                         \
                    (v[2] > (T)4) && (v[2] < (T)4.2),                          \
                    #S " the pole of a negative radius");                      \
    p[1] = inf;                                                                \
    d_coord_spherical_canonicalize_##S(v, p);                                  \
    p[1] = (T)1;                                                               \
    p[2] = none;                                                               \
    d_coord_spherical_canonicalize_##S(w, p);                                  \
    D_TESTS_EXPECT( (v[0] == (T)2) && (v[1] != v[1]) && (v[2] == v[2])  &&     \
                    (w[0] == (T)2) && (w[1] == w[1]) && (w[2] != w[2]),        \
                    #S " a canonical form of no angle");                       \
                                                                               \
    /* the origin */                                                           \
    d_coord_spherical_from_cartesian_##S(v, zero);                             \
    d_internal_coord_spherical_from_cartesian_pure_##S(w, zero);               \
    D_TESTS_EXPECT( (v[0] == (T)0) && (v[1] == (T)0) && (v[2] == (T)0)  &&     \
                    (w[0] == (T)0) && (w[1] == (T)0) && (w[2] == (T)0),        \
                    #S " the origin converts to the origin");                  \
    v[0] = (T)9;                                                               \
    v[1] = (T)9;                                                               \
    d_coord_polar_from_cartesian_##S(v, zero);                                 \
    d_internal_coord_polar_from_cartesian_pure_##S(w, zero);                   \
    D_TESTS_EXPECT( (v[0] == (T)0) && (v[1] == (T)0)  &&                       \
                    (w[0] == (T)0) && (w[1] == (T)0),                          \
                    #S " in the plane too");                                   \
    d_coord_spherical_gradient_scale_##S(v, zero);                             \
    d_internal_coord_spherical_gradient_scale_pure_##S(w, zero);               \
    D_TESTS_EXPECT( (v[0] == (T)1) && (v[1] == (T)0) && (v[2] == (T)0)  &&     \
                    (w[0] == (T)1) && (w[1] == (T)0) && (w[2] == (T)0),        \
                    #S " the gradient's scales at the origin");                \
                                                                               \
    /* an infinite radius or height beside a finite one: infinitely far; no */ \
    /* angle, or two infinite radii: a NaN                                  */ \
    p[0] = inf;                                                                \
    p[1] = (T)1;                                                               \
    p[2] = (T)0.5;                                                             \
    q[0] = (T)-3;                                                              \
    q[1] = (T)2;                                                               \
    q[2] = (T)0.25;                                                            \
    D_TESTS_EXPECT( (d_coord_polar_distance_##S(p, q) == inf)              &&  \
                    (d_coord_cylindrical_distance_##S(q, p) == inf)        &&  \
                    (d_coord_spherical_distance_##S(p, q) == inf)          &&  \
                    (d_internal_coord_polar_distance_pure_##S(p, q) == inf) && \
                    (d_internal_coord_cylindrical_distance_pure_##S(q, p) ==   \
                     inf)                                                  &&  \
                    (d_internal_coord_spherical_distance_pure_##S(p, q) ==     \
                     inf),                                                     \
                    #S " infinitely far");                                     \
    v[0] = d_coord_polar_distance_##S(p, p);                                   \
    v[1] = d_coord_cylindrical_distance_##S(p, p);                             \
    v[2] = d_coord_spherical_distance_##S(p, p);                               \
    D_TESTS_EXPECT( (v[0] != v[0]) && (v[1] != v[1]) && (v[2] != v[2]),        \
                    #S " no distance between two infinite radii");             \
    p[0] = (T)1;                                                               \
    p[1] = inf;                                                                \
    v[0] = d_coord_polar_distance_##S(p, q);                                   \
    v[1] = d_coord_spherical_distance_##S(p, q);                               \
    v[2] = d_coord_spherical_angular_distance_##S(p, q);                       \
    D_TESTS_EXPECT( (v[0] != v[0]) && (v[1] != v[1]) && (v[2] != v[2]),        \
                    #S " no distance of no angle");                            \
    p[1] = (T)1;                                                               \
    p[2] = inf;                                                                \
    D_TESTS_EXPECT(d_coord_cylindrical_distance_##S(p, q) == inf,              \
                   #S " an infinite height");                                  \
                                                                               \
    /* radii whose sum passes the range: an infinity; under it, the sum */     \
    p[0] = MAX;                                                                \
    p[1] = (T)0;                                                               \
    p[2] = (T)0;                                                               \
    q[0] = -MAX;                                                               \
    q[1] = (T)0;                                                               \
    q[2] = (T)0;                                                               \
    D_TESTS_EXPECT( (d_coord_polar_distance_##S(p, q) == inf)      &&          \
                    (d_coord_spherical_distance_##S(p, q) == inf)  &&          \
                    (d_internal_coord_spherical_distance_pure_##S(p, q) ==     \
                     inf),                                                     \
                    #S " a distance past the range");                          \
    p[0] = MAX / (T)2;                                                         \
    q[0] = -p[0];                                                              \
    D_TESTS_EXPECT( (d_coord_polar_distance_##S(p, q) == MAX)      &&          \
                    (d_coord_spherical_distance_##S(p, q) == MAX)  &&          \
                    (d_coord_cylindrical_distance_##S(p, q) == MAX),           \
                    #S " and one at its end");                                 \
    p[0] = LEAST;                                                              \
    q[0] = (T)0;                                                               \
    D_TESTS_EXPECT( (d_coord_polar_distance_##S(p, q) == LEAST)      &&        \
                    (d_coord_spherical_distance_##S(p, q) == LEAST)  &&        \
                    (d_coord_cylindrical_distance_##S(p, q) == LEAST),         \
                    #S " the least distance");                                 \
                                                                               \
    /* the canonical form may be written over its point */                     \
    p[0] = (T)-2;                                                              \
    p[1] = (T)0.5;                                                             \
    p[2] = (T)1;                                                               \
    d_coord_spherical_canonicalize_##S(v, p);                                  \
    d_coord_spherical_canonicalize_##S(p, p);                                  \
    D_TESTS_EXPECT( (v[0] == p[0]) && (v[1] == p[1]) && (v[2] == p[2])    &&   \
                    (v[0] == (T)2) && (v[1] > (T)2.6) && (v[1] < (T)2.7)  &&   \
                    (v[2] > (T)4.1) && (v[2] < (T)4.2),                        \
                    #S " a negative radius, both angles round");               \
                                                                               \
    return;                                                                    \
}

// the greatest float below 2 pi is 13176794 2^-21, one step below that nearest
// it; the double and the x87's long double nearest it lie below it
D_TESTS_COORD_ENDS(float, f, 6.28318500518798828125f, 3.14159274101257324219f,
                   FLT_MAX, d_math_next_up_f(0.0f), (float)HUGE_VAL)
D_TESTS_COORD_ENDS(double, dbl, (884279719003555.0 / 140737488355328.0),
                   (884279719003555.0 / 281474976710656.0), DBL_MAX,
                   d_math_next_up_dbl(0.0), (double)HUGE_VAL)
D_TESTS_COORD_ENDS(long double, ldbl, d_tests_last_ldbl(),
                   3.14159265358979323846264338327950288L, LDBL_MAX,
                   d_math_next_up_ldbl(0.0L), (long double)HUGE_VAL)

#ifdef __cplusplus
//==============================================================================
// 4.  THE OVERLOADS (C++)
//==============================================================================

// each name without its family the family's own function
#define D_TESTS_COORD_OVERLOADS(T, S)                                          \
static void                                                                    \
d_tests_overloads_##S(void)                                                    \
{                                                                              \
    const T a[3] = { (T)2, (T)0.5, (T)1 };                                     \
    const T b[3] = { (T)1.5, (T)0.75, (T)-2 };                                 \
    T       v[3] = { (T)0, (T)0, (T)0 };                                       \
    T       w[3] = { (T)0, (T)0, (T)0 };                                       \
                                                                               \
    d_coord_polar_to_cartesian(v, a);                                          \
    d_coord_polar_to_cartesian_##S(w, a);                                      \
    D_TESTS_EXPECT( (v[0] == w[0]) && (v[1] == w[1]),                          \
                    #S " the overload of polar_to_cartesian");                 \
    d_coord_spherical_from_cartesian(v, a);                                    \
    d_coord_spherical_from_cartesian_##S(w, a);                                \
    D_TESTS_EXPECT( (v[0] == w[0]) && (v[1] == w[1]) && (v[2] == w[2]),        \
                    #S " the overload of spherical_from_cartesian");           \
    d_coord_spherical_canonicalize(v, b);                                      \
    d_coord_spherical_canonicalize_##S(w, b);                                  \
    D_TESTS_EXPECT( (v[0] == w[0]) && (v[1] == w[1]) && (v[2] == w[2]),        \
                    #S " the overload of spherical_canonicalize");             \
    D_TESTS_EXPECT( (d_coord_spherical_distance(a, b) ==                       \
                     d_coord_spherical_distance_##S(a, b))    &&               \
                    (d_coord_cylindrical_distance(a, b) ==                     \
                     d_coord_cylindrical_distance_##S(a, b))  &&               \
                    (d_coord_polar_distance(a, b) ==                           \
                     d_coord_polar_distance_##S(a, b))        &&               \
                    (d_coord_normalize_angle(b[2]) ==                          \
                     d_coord_normalize_angle_##S(b[2])),                       \
                    #S " the overloads of the distances");                     \
                                                                               \
    return;                                                                    \
}

D_TESTS_COORD_OVERLOADS(float,       f)
D_TESTS_COORD_OVERLOADS(double,      dbl)
D_TESTS_COORD_OVERLOADS(long double, ldbl)
#endif  // __cplusplus

int
main(void)
{
    d_tests_references();

    d_tests_any_f();
    d_tests_any_dbl();
    d_tests_any_ldbl();

    d_tests_identities_f();
    d_tests_identities_dbl();
    d_tests_identities_ldbl();

    d_tests_ends_f();
    d_tests_ends_dbl();
    d_tests_ends_ldbl();

#ifdef __cplusplus
    d_tests_overloads_f();
    d_tests_overloads_dbl();
    d_tests_overloads_ldbl();
#endif  // __cplusplus

    printf("t_coord: %ld checks, %ld failures\n", g_checks, g_failures);

    return (g_failures == 0) ? 0 : 1;
}
