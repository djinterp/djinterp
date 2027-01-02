"""gen_c_math.complex - the text of complex_number.h (S439).

One module of scripts/gen_c_math_float.py, which runs them all; see it."""

from .common import (FAMILIES, banner, instantiate, overload_section, re)
from .elementary import (TWO_OVER_PI_DIGITS)
from .complex_big import CPLX_BIG
from .in_double import (in_double, where_narrow, wide_by_kernel)
from .complex_pairs import (CPLX_LONG_OF, CPLX_PARTS, CPLX_PARTS_BASE,
                            CPLX_PARTS_FIVE,
                            CPLX_PARTS_FUNCTIONS, CPLX_PARTS_POWERS,
                            CPLX_PARTS_PURE, CPLX_PARTS_ROUNDED)
from .complex_text import (CPLX_ARITH, CPLX_COMPOSED, CPLX_INVERSE,
                        CPLX_KERNELS, CPLX_STRUCT, CPLX_TURNS, CPLX_TYPES)

# the family's functions, each with two bodies: the pure one on the long
# double kernel, its parts rounded once to the family, and the library one on
# the family's own kernel
CPLX_FUNCTIONS_HEAD = r"""
// @SECTION@.@SUB@    The @NAME@ family (_@TAG@)
//------------------------------------------------------------------------------
// Each function has two bodies, as every real function in the core: the pure
// body a constant expression from C++14, the kernel of pure arithmetic (section
// 3.1), whose parts are pairs, each rounded once to the family, and worked out
// again in 256 bits (section 2.4) where its pair leaves a doubt: the part
// correctly rounded, the same bits whatever the target's long double is (S816);
// and on an axis, where a part is a real function's, that function's own value,
// as near. The library body is the
// family's own kernel on the C library's real functions (sections 3.2 to 3.4),
// within a few ulps of each part and fast. abs and arg are hypot and atan2 of
// the family themselves.

// d_internal_cplx_@S@_widen
//   _z's parts as long doubles, exactly.
D_CONSTEXPR_CPP14_INLINE struct dj_complex_ldbl
d_internal_cplx_@S@_widen(
    struct dj_cplx_@S@ _z
)
{
    return d_internal_complex_make_ldbl((long double)_z.part[0],
                                   (long double)_z.part[1]);
}

// @SECTION@.@SUB@.1
// d_cplx_@S@_abs_c, d_cplx_@S@_abs, d_cplx_@S@_arg_c, d_cplx_@S@_arg
//   function: the modulus, hypot(x, y), and the argument, atan2(y, x), in
// (-pi, pi], the family's own (C99's cabs and carg): +inf for an infinite
// part, the other a NaN or not.
D_MATH_FN_KERNEL @T@
d_cplx_@S@_abs_c(
    struct dj_cplx_@S@ _z
)
{
    return d_math_@S@_hypot_c(_z.part[0],
                              _z.part[1]);
}

D_INLINE @T@
d_cplx_@S@_abs(
    struct dj_cplx_@S@ _z
)
{
    return d_math_@S@_hypot(_z.part[0],
                            _z.part[1]);
}

D_MATH_FN_KERNEL @T@
d_cplx_@S@_arg_c(
    struct dj_cplx_@S@ _z
)
{
    return d_math_@S@_atan2_c(_z.part[1],
                              _z.part[0]);
}

D_INLINE @T@
d_cplx_@S@_arg(
    struct dj_cplx_@S@ _z
)
{
    return d_math_@S@_atan2(_z.part[1],
                            _z.part[0]);
}
"""

CPLX_UNARY_DOC = {
    "exp": ("e^z, e^x (cos y + i sin y) (C99's cexp)", 2),
    "log": ("the principal logarithm, log |z| + i arg z, its imaginary part in\n// (-pi, pi] (C99's clog)", 3),
    "sqrt": ("the principal square root, its real part nonnegative (C99's\n// csqrt)", 4),
    "sin": ("the sine, -i sinh(iz) (C99's csin)", 6),
    "cos": ("the cosine, cosh(iz) (C99's ccos)", 6),
    "tan": ("the tangent, -i tanh(iz) (C99's ctan)", 6),
    "asin": ("the principal arc-sine, -i asinh(iz) (C99's casin)", 8),
    "acos": ("the principal arc-cosine, its real part in [0, pi] (C99's\n// cacos)", 8),
    "atan": ("the principal arc-tangent, -i atanh(iz) (C99's catan)", 8),
    "sinh": ("the hyperbolic sine (C99's csinh)", 7),
    "cosh": ("the hyperbolic cosine (C99's ccosh)", 7),
    "tanh": ("the hyperbolic tangent (C99's ctanh)", 7),
    "asinh": ("the principal inverse hyperbolic sine (C99's casinh)", 9),
    "acosh": ("the principal inverse hyperbolic cosine, its real part\n// nonnegative (C99's cacosh)", 9),
    "atanh": ("the principal inverse hyperbolic tangent (C99's catanh)", 9),
}

# where on an axis each part is a real function's value or a zero, by function:
# on the real axis, then on the imaginary one, the bound on the other
# coordinate and the two parts, x and y _z's; a pure body takes the family's own
# real functions there
CPLX_AXES = {
    "exp":   (("", "exp(x)", "y"), ("", "cos(y)", "sin(y)")),
    "log":   (("x != 0", "log(|x|)", "atan2(y, x)"),
              ("y != 0", "log(|y|)", "atan2(y, x)")),
    "sqrt":  (("x > 0", "sqrt(x)", "y"),
              None),
    "sin":   (("", "sin(x)", "cos(x) * y"), ("", "x", "sinh(y)")),
    "cos":   (("", "cos(x)", "-(sin(x) * y)"), ("", "cosh(y)", "-(x * y)")),
    "tan":   (("", "tan(x)", "y"), ("", "x", "tanh(y)")),
    "asin":  (("|x| <= 1", "asin(x)", "y"), ("", "x", "asinh(y)")),
    "acos":  (("|x| <= 1", "acos(x)", "-y"), ("", "acos(x)", "-asinh(y)")),
    "atan":  (("", "atan(x)", "y"), ("|y| < 1", "x", "atanh(y)")),
    "sinh":  (("", "sinh(x)", "y"), ("", "x * cos(y)", "sin(y)")),
    "cosh":  (("", "cosh(x)", "x * y"), ("", "cos(y)", "x * sin(y)")),
    "tanh":  (("", "tanh(x)", "y"), ("", "x", "tan(y)")),
    "asinh": (("", "asinh(x)", "y"), ("|y| <= 1", "x", "asin(y)")),
    "acosh": (("x >= 1", "acosh(x)", "y"),
              ("y != 0", "asinh(|y|)", "atan2(y, 0)")),
    "atanh": (("|x| < 1", "atanh(x)", "y"), ("", "x", "atan(y)")),
}


def cplx_axis(rule, other, axis):
    """one axis's branch of a pure body: <rule> of CPLX_AXES, <other> the
    coordinate that is 0 there."""
    bound, re_part, im_part = rule

    def text(e):
        """an expression of a rule in the templates' C"""
        e = re.sub(r"\|(\w)\|", r"d_internal_cplx_@S@_abs(\1)", e)
        e = re.sub(r"\b(\d)\b", r"(@T@)\1", e)
        return re.sub(r"\b(sqrt|exp|log|sin|cos|tan|asin|acos|atan|atan2|sinh|"
                      r"cosh|tanh|asinh|acosh|atanh)\(",
                      r"d_math_@S@_\1_c(", e)

    terms = ["(%s == (@T@)0)" % other]
    if bound:
        terms.append("(%s)" % text(bound))
    # |x| at most 1 is finite
    if not bound.startswith("|"):
        terms.append("(d_internal_cplx_@S@_finite(_z))")
    test = " &&\n         ".join(terms)
    return ("\n    // on the %s axis: the real functions' own values\n"
            "    if ( %s )\n"
            "    {\n"
            "        return d_internal_cplx_@S@_make(%s,\n"
            "                                        %s);\n"
            "    }\n" % (axis, test, text(re_part), text(im_part)))


def cplx_axes(f, suffix):
    """both axes' branches of the pure body of <f>, with the parts they read;
    double's left out where double is evaluated wider than its type, whose
    real functions refuse to compile there (math_common.h's section 4.2)"""
    on_real, on_imaginary = CPLX_AXES[f]
    out = ("    const @T@ x = _z.part[0];\n"
           "    const @T@ y = _z.part[1];\n") + cplx_axis(on_real, "y", "real")
    if on_imaginary:
        out += cplx_axis(on_imaginary, "x", "imaginary")
    if suffix == "d":
        out = ("#if !D_MATH_DBL_EVAL_WIDE\n" + out +
               "#endif  // !D_MATH_DBL_EVAL_WIDE\n")
    return out


CPLX_UNARY = r"""
// d_cplx_@S@_@F@_c, d_cplx_@S@_@F@
//   function: @DOC@.
D_MATH_FN_KERNEL struct dj_cplx_@S@
d_cplx_@S@_@F@_c(
    struct dj_cplx_@S@ _z
)
{
@AXES@
    {
        const struct dj_complex_ldbl z = d_internal_cplx_@S@_widen(_z);
        const struct dj_internal_complex_parts_ldbl p =
            d_internal_complex_@F@_parts_ldbl(z);

        return d_internal_complex_parts_settled_@TAG@(
            p, @SPARE@,
            d_internal_math_spare_ldbl(), D_INTERNAL_COMPLEX_BIG_@BIG@, z, z);
    }
}

D_INLINE struct dj_cplx_@S@
d_cplx_@S@_@F@(
    struct dj_cplx_@S@ _z
)
{
    return d_internal_cplx_@S@_@F@(_z);
}
"""

CPLX_POW = r"""
// d_cplx_@S@_pow_c, d_cplx_@S@_pow
//   function: the principal power, exp(w log z) (C99's cpow), with z^0 = 1,
// whole powers by repeated squaring, and the real and imaginary cases exact
// where their value is (section 3's pow).
D_MATH_FN_KERNEL struct dj_cplx_@S@
d_cplx_@S@_pow_c(
    struct dj_cplx_@S@ _z,
    struct dj_cplx_@S@ _w
)
{
    const struct dj_complex_ldbl z = d_internal_cplx_@S@_widen(_z);
    const struct dj_complex_ldbl w = d_internal_cplx_@S@_widen(_w);

    // a positive real number to a real power: the real function's own value
    if (d_internal_complex_pow_is_real_ldbl(z, w))
    {
        return d_internal_cplx_@S@_make(d_math_@S@_pow_c(_z.part[0],
                                                         _w.part[0]),
                                        _w.part[0] * _z.part[1]);
    }

    {
        const struct dj_internal_complex_parts_ldbl p =
            d_internal_complex_pow_parts_ldbl(z, w);

        return d_internal_complex_parts_settled_@TAG@(
            p, d_internal_complex_pow_spare_ldbl(p, 0, z, w),
            d_internal_complex_pow_spare_ldbl(p, 1, z, w),
            D_INTERNAL_COMPLEX_BIG_POW, z, w);
    }
}

D_INLINE struct dj_cplx_@S@
d_cplx_@S@_pow(
    struct dj_cplx_@S@ _z,
    struct dj_cplx_@S@ _w
)
{
    return d_internal_cplx_@S@_pow(_z,
                                   _w);
}
"""

CPLX_COMPLEX = r"""
// @SECTION@.@SUB@    The @NAME@ family (_@TAG@)
//------------------------------------------------------------------------------
// d_cplx_@S@_from_complex, d_cplx_@S@_to_complex
//   function: a @T@ _Complex as a struct dj_cplx_@S@ and back, by a copy of
// its bytes: the two have one layout (C99 6.2.5).
D_INLINE struct dj_cplx_@S@
d_cplx_@S@_from_complex(
    @T@ _Complex _z
)
{
    struct dj_cplx_@S@ result = { { (@T@)0, (@T@)0 } };

    memcpy(result.part,
           &_z,
           sizeof(result.part));

    return result;
}

D_INLINE @T@ _Complex
d_cplx_@S@_to_complex(
    struct dj_cplx_@S@ _z
)
{
    @T@ _Complex result = (@T@)0;

    memcpy(&result,
           _z.part,
           sizeof(_z.part));

    return result;
}
"""

# the five's docs, whole, and where on the real axis each is the real
# function's: everywhere, x positive, or x past -1
CPLX_FIVE_DOC = {
    "exp2": ("2^z, 2^x (cos(y ln 2) + i sin(y ln 2)), y ln 2 reduced\n"
             "// by pi/2 exactly for every y. On the real axis, the real "
             "function's value\n"
             "// and y's zero, each body from the real function's body of its kind; "
             "else, in both\n"
             "// bodies, the pure kernel (section 3.1) rounded once to the "
             "family.", ""),
    "log2": ("the principal base-2 logarithm, log z / ln 2. On the\n"
             "// real axis, x positive, the real function's value and y's "
             "zero, each body\n"
             "// from the real function's body of its kind; else, in both bodies, "
             "the pure\n"
             "// kernel (section 3.1) rounded once to the family.",
             "positive"),
    "log10": ("the principal base-10 logarithm, log z / ln 10. On the\n"
              "// real axis, x positive, the real function's value and y's "
              "zero, each body\n"
              "// from the real function's body of its kind; else, in both "
              "bodies, the pure\n"
              "// kernel (section 3.1) rounded once to the family.",
              "positive"),
    "log1p": ("the principal logarithm of 1 + z, 1 + z never rounded.\n"
              "// On the real axis, x past -1, the real function's value "
              "and y's zero, each\n"
              "// body from the real function's body of its kind; else, in both "
              "bodies, the\n"
              "// pure kernel (section 3.1) rounded once to the family.",
              "past -1"),
    "expm1": ("e^z - 1, without the cancellation of e^z less 1. On\n"
              "// the real axis, the real function's value and y's zero, "
              "each body from the\n"
              "// real function's body of its kind; else, in both bodies, the "
              "pure kernel\n"
              "// (section 3.1) rounded once to the family.", ""),
}

CPLX_FIVE = r"""
// d_cplx_@S@_@F@_c, d_cplx_@S@_@F@
//   function: @DOC@
D_MATH_FN_KERNEL struct dj_cplx_@S@
d_cplx_@S@_@F@_c(
    struct dj_cplx_@S@ _z
)
{
    // on the real axis@WHERE@: the real function's own value
    if @AXIS@
    {
        return d_internal_cplx_@S@_make(d_math_@S@_@F@_c(_z.part[0]),
                                        _z.part[1]);
    }

    {
        const struct dj_complex_ldbl z = d_internal_cplx_@S@_widen(_z);
        const struct dj_internal_complex_parts_ldbl p =
            d_internal_complex_@F@_parts_ldbl(z);

        return d_internal_complex_parts_settled_@TAG@(
            p, @SPARE@,
            d_internal_math_spare_ldbl(), D_INTERNAL_COMPLEX_BIG_@BIG@, z, z);
    }
}

D_INLINE struct dj_cplx_@S@
d_cplx_@S@_@F@(
    struct dj_cplx_@S@ _z
)
{
    // on the real axis@WHERE@: the real function's own value
    if @AXIS@
    {
        return d_internal_cplx_@S@_make(d_math_@S@_@F@(_z.part[0]),
                                        _z.part[1]);
    }

    {
        const struct dj_complex_ldbl z = d_internal_cplx_@S@_widen(_z);
        const struct dj_internal_complex_parts_ldbl p =
            d_internal_complex_@F@_parts_ldbl(z);

        return d_internal_complex_parts_settled_@TAG@(
            p, @SPARE@,
            d_internal_math_spare_ldbl(), D_INTERNAL_COMPLEX_BIG_@BIG@, z, z);
    }
}
"""

CPLX_HEAD = r"""
/*
TABLE OF CONTENTS
=================
1.  THE TYPES
    ---------
    1.  The complex types
         1.  dj_complex_f
         2.  dj_complex_dbl
         3.  dj_complex_ldbl
2.  THE ARITHMETIC
    --------------
    1.  The float family (_f)
    2.  The double family (_dbl)
    3.  The long double family (_ldbl)
    4.  The functions in 256 bits
3.  THE KERNELS
    -----------
    1.  Pure arithmetic, in pairs
    2.  On the C library, in float
    3.  On the C library, in double
    4.  On the C library, in long double
4.  THE FUNCTIONS
    -------------
    1.  The float family (_f)
    2.  The double family (_dbl)
    3.  The long double family (_ldbl)
5.  C99'S _Complex (C ONLY)
    -----------------------
    1.  The float family (_f)
    2.  The double family (_dbl)
    3.  The long double family (_ldbl)
6.  ONE NAME FOR EVERY FAMILY (C++)
    -------------------------------
*/

#ifndef DJINTERP_C_MATH_COMPLEX_NUMBER_H
#define DJINTERP_C_MATH_COMPLEX_NUMBER_H 1

// std
#include <float.h>               // FLT_MAX ... LDBL_MAX, LDBL_MANT_DIG
#include <string.h>              // memcpy, for _Complex's conversions
// djinterp
#include "./big_functions.h"     // the functions in 256 bits
#include "./circular.h"          // ours of double's sin and cos
#include "./elementary.h"        // ours of sqrt, sin and asin; NaN
#include "./exponential.h"       // ours of exp and log1p; the infinities
#include "./float_order.h"       // d_internal_math_pow2_*, _binade_of_*,
                                 // _negative_*
#include "./hyperbolic.h"        // ours of sinh and atanh
#include "./math_common.h"       // D_CONSTEXPR_CPP14_INLINE
#include "./nearest_integer.h"   // ours of floor
#include "./power.h"             // ours of hypot and pow
#include "./scalar.h"            // ours of ldexp
#include "./tangent.h"           // ours of atan2
"""

CPLX_TAIL = r"""

#endif  // DJINTERP_C_MATH_COMPLEX_NUMBER_H
"""

CPLX_UNARIES = ["exp", "log", "sqrt", "sin", "cos", "tan", "asin", "acos",
                "atan", "sinh", "cosh", "tanh", "asinh", "acosh", "atanh"]

# the five C99 has only for real arguments, of a complex one
CPLX_FIVE_UNARIES = ["exp2", "log2", "log10", "log1p", "expm1"]

_CZ = ("struct dj_cplx_@S@", "_z")
_CW = ("struct dj_cplx_@S@", "_w")
_CX = ("@T@", "_x")
_CY = ("@T@", "_y")
CPLX_OVERLOADS = (
    [("D_CONSTEXPR_CPP14_INLINE", "struct dj_cplx_@S@", "d_complex_make_dbl", [_CX, _CY]),
     ("D_CONSTEXPR_CPP14_INLINE", "@T@", "d_complex_real_dbl", [_CZ]),
     ("D_CONSTEXPR_CPP14_INLINE", "@T@", "d_complex_imag_dbl", [_CZ]),
     ("D_CONSTEXPR_CPP14_INLINE", "struct dj_cplx_@S@", "d_complex_conj_dbl", [_CZ]),
     ("D_CONSTEXPR_CPP14_INLINE", "struct dj_cplx_@S@", "d_complex_proj_dbl", [_CZ]),
     ("D_CONSTEXPR_CPP14_INLINE", "struct dj_cplx_@S@", "d_complex_neg_dbl", [_CZ]),
     ("D_CONSTEXPR_CPP14_INLINE", "struct dj_cplx_@S@", "d_complex_add_dbl", [_CZ, _CW]),
     ("D_CONSTEXPR_CPP14_INLINE", "struct dj_cplx_@S@", "d_complex_sub_dbl", [_CZ, _CW]),
     ("D_CONSTEXPR_CPP14_INLINE", "struct dj_cplx_@S@", "d_complex_mul_dbl", [_CZ, _CW]),
     ("D_CONSTEXPR_CPP14_INLINE", "struct dj_cplx_@S@", "d_complex_div_dbl", [_CZ, _CW]),
     ("D_CONSTEXPR_CPP14_INLINE", "struct dj_cplx_@S@", "d_complex_add_real_dbl", [_CZ, _CX]),
     ("D_CONSTEXPR_CPP14_INLINE", "struct dj_cplx_@S@", "d_complex_sub_real_dbl", [_CZ, _CX]),
     ("D_CONSTEXPR_CPP14_INLINE", "struct dj_cplx_@S@", "d_complex_real_sub_dbl", [_CX, _CZ]),
     ("D_CONSTEXPR_CPP14_INLINE", "struct dj_cplx_@S@", "d_complex_mul_real_dbl", [_CZ, _CX]),
     ("D_CONSTEXPR_CPP14_INLINE", "struct dj_cplx_@S@", "d_complex_div_real_dbl", [_CZ, _CX]),
     ("D_CONSTEXPR_CPP14_INLINE", "struct dj_cplx_@S@", "d_complex_real_div_dbl", [_CX, _CZ]),
     ("D_CONSTEXPR_CPP14_INLINE", "bool", "d_complex_equal_dbl", [_CZ, _CW]),
     ("D_CONSTEXPR_CPP14_INLINE", "@T@", "d_complex_abs_c_dbl", [_CZ]),
     ("D_INLINE", "@T@", "d_complex_abs_dbl", [_CZ]),
     ("D_CONSTEXPR_CPP14_INLINE", "@T@", "d_complex_arg_c_dbl", [_CZ]),
     ("D_INLINE", "@T@", "d_complex_arg_dbl", [_CZ])]
    + [entry
       for f in CPLX_UNARIES
       for entry in (("D_CONSTEXPR_CPP14_INLINE", "struct dj_cplx_@S@", "d_complex_" + f + "_c_dbl", [_CZ]),
                     ("D_INLINE", "struct dj_cplx_@S@", "d_complex_" + f + "_dbl", [_CZ]))]
    + [("D_CONSTEXPR_CPP14_INLINE", "struct dj_cplx_@S@", "d_complex_pow_c_dbl", [_CZ, _CW]),
       ("D_INLINE", "struct dj_cplx_@S@", "d_complex_pow_dbl", [_CZ, _CW])]
    + [entry
       for f in CPLX_FIVE_UNARIES
       for entry in (("D_CONSTEXPR_CPP14_INLINE", "struct dj_cplx_@S@", "d_complex_" + f + "_c_dbl", [_CZ]),
                     ("D_INLINE", "struct dj_cplx_@S@", "d_complex_" + f + "_dbl", [_CZ]))]
)


CPLX_POW_GENERAL_PLAIN = r"""@WORK{@
// d_internal_cplx_@S@_pow_general@KS@
//   _z^_w = exp(w log z) by the pure kernel's general case (section 3.1),
// rounded once to the family. C99's formula in the family's own type would
// carry the error exp magnifies, |w log z| times log's - hundreds of steps
// at |w log z| near 16 - and no C library function forms w log z any
// closer; each operation is as accurate as the best algorithm for it
// (S266), so the library pow is fast only where section 3's pow takes a case
// of its own first, on the family's real functions.
@KQ@ struct dj_cplx_@S@
d_internal_cplx_@S@_pow_general@KS@(
    struct dj_cplx_@S@ _z,
    struct dj_cplx_@S@ _w
)
{
    const struct dj_complex_ldbl z = d_internal_complex_make_ldbl(
        (long double)_z.part[0], (long double)_z.part[1]);
    const struct dj_complex_ldbl w = d_internal_complex_make_ldbl(
        (long double)_w.part[0], (long double)_w.part[1]);
    const struct dj_internal_complex_parts_ldbl p =
        d_internal_complex_pow_general_parts_ldbl(z, w);

    return d_internal_complex_parts_settled_@TAG@(
        p, d_internal_complex_pow_spare_ldbl(p, 0, z, w),
        d_internal_complex_pow_spare_ldbl(p, 1, z, w),
        D_INTERNAL_COMPLEX_BIG_POW, z, w);
}
@}WORK@

"""


CPLX_POW_INT_PLAIN = r"""@WORK{@
// d_internal_cplx_@S@_pow_int@KS@
//   _z^_n, _z finite and not 0, _n an int not 0: the pure kernel's (section
// 3.1), its repeated squaring carried in pairs, rounded once to the family, as
// the pure body's is (S370): no faster in the family's own type to the same
// precision, so the library body's whole power is the pure body's, bit for bit.
@KQ@ struct dj_cplx_@S@
d_internal_cplx_@S@_pow_int@KS@(
    struct dj_cplx_@S@ _z,
    int                _n
)
{
    const struct dj_complex_ldbl z = d_internal_complex_make_ldbl(
        (long double)_z.part[0], (long double)_z.part[1]);
    const struct dj_complex_ldbl w = d_internal_complex_make_ldbl(
        (long double)_n, 0.0L);
    const struct dj_internal_complex_parts_ldbl p =
        d_internal_complex_pow_int_parts_ldbl(z, _n);

    return d_internal_complex_parts_settled_@TAG@(
        p, d_internal_complex_pow_spare_ldbl(p, 0, z, w),
        d_internal_complex_pow_spare_ldbl(p, 1, z, w),
        D_INTERNAL_COMPLEX_BIG_POW, z, w);
}
@}WORK@

"""


# 2 ln 2 / pi to 704 digits of 24 bits, exp2's reduction's table: y ln 2 is
# reduced by pi/2 as elementary.h reduces x, with 2 ln 2 / pi's digits in
# 2/pi's place, computed here as 2/pi's are
def ln2_turns_bits(count):
    """floor(2 ln 2 / pi 2^count), from pi by Machin's formula and ln 2 =
    2 atanh(1/3), each series summed in integers with 64 guard bits, to count
    + 64 bits; the floor is taken at both ends of their errors, which must
    agree."""
    bits = count + 64
    guard = 64
    one = 1 << (bits + guard)

    def atan_inv(n):
        total = term = one // n
        k, sign = 1, 1
        while term:
            term //= n * n
            k += 2
            sign = -sign
            total += sign * (term // k)
        return total

    def atanh_inv(n):
        total = term = one // n
        k = 1
        while term:
            term //= n * n
            k += 2
            total += term // k
        return total

    pi = (16 * atan_inv(5) - 4 * atan_inv(239)) >> guard
    ln2 = (2 * atanh_inv(3)) >> guard
    low = (2 * (ln2 - 2) << count) // (pi + 2)
    high = (2 * (ln2 + 2) << count) // (pi - 2)
    assert low == high, "2 ln 2 / pi: a run of equal bits at the cut"
    return low


def ln2_turns_literal():
    """the table as a C string literal, three bytes a digit, 16 bytes a
    line, highest first."""
    data = ln2_turns_bits(24 * TWO_OVER_PI_DIGITS).to_bytes(
        3 * TWO_OVER_PI_DIGITS, "big")
    rows = []
    for i in range(0, len(data), 16):
        rows.append('        "' +
                    "".join("\\x%02X" % b for b in data[i:i + 16]) + '"')
    return "\n".join(rows)


# the families a target may evaluate wider than their type, and the test of
# it (math_common.h's section 4)
CPLX_WIDE = {"f": "D_MATH_FLT_EVAL_WIDE", "d": "D_MATH_DBL_EVAL_WIDE"}


def cplx_wide(text, suffix, keep):
    """text with each block "#if @WIDE@ ... [#else  // @WIDE@ ...] #endif  //
    @WIDE@" made the family's test of its width where keep and the family is
    float or double, which a 32-bit x87 evaluates in long double; for long
    double, and for the pure kernels, which are long double's, the block's
    first part left out and its #else part kept. A block "#if !@WIDE@ ...
    #endif  // !@WIDE@" is the other way about, and has no #else."""
    macro = CPLX_WIDE.get(suffix) if keep else None
    out = []
    state = None
    for line in text.split("\n"):
        if line in ("#if !@WIDE@", "#endif  // !@WIDE@"):
            if macro:
                out.append(line.replace("@WIDE@", macro))
            continue
        if line == "#if @WIDE@":
            state = "wide"
            if macro:
                out.append("#if " + macro)
            continue
        if line == "#else  // @WIDE@":
            state = "else"
            if macro:
                out.append("#else  // " + macro)
            continue
        if line == "#endif  // @WIDE@":
            state = None
            if macro:
                out.append("#endif  // " + macro)
            continue
        if (state == "wide") and (not macro):
            continue
        out.append(line)
    return "\n".join(out)


# what section 3.1 says before its kernels
CPLX_PARTS_INTRO = r"""// Each function in long double, for the long double family, and by the same text
// in double, for float and double where the target evaluates double in double
// (math_common.h, section 4.3; S833); P bits that type's precision. Each of its
// parts is a pair and a power of 2, which a family rounds once, into the
// subnormals and past its largest finite value too. The real functions the parts
// are made of are pairs good to some 2^-(P + 26) of themselves; where that does
// not tell which of two values is the nearer, one part in some 2^15 where the
// family is as wide as that type and far fewer where it is narrower, section
// 2.4's 256 bits do, so that each part is the value correctly rounded, and has
// the same bits whatever long double is (S811, S816). Annex G's values at the
// zeros, infinities and NaNs (G.6).

"""


def cplx_pure_kernels(section, sub, title):
    """the pure bodies' kernels (complex_pairs.py), once, in long double: the
    parts, the rounding of each family's, and every function's."""
    heading = CPLX_KERNELS[:CPLX_KERNELS.index("//" + "-" * 78 + "\n")]
    body = heading + "//" + "-" * 78 + "\n" + CPLX_PARTS_INTRO + CPLX_PARTS
    body += CPLX_PARTS_BASE
    text = body.replace("@TITLE@", title).replace("@SECTION@", str(section))
    text = text.replace("@SUB@", str(sub))
    # each kernel in double too, after those in long double that go with it
    # (S833)
    text += (where_narrow(in_double(CPLX_PARTS + CPLX_PARTS_BASE)) + "\n" +
             CPLX_LONG_OF)
    for fam in FAMILIES:
        text += instantiate(CPLX_PARTS_ROUNDED.replace("_@S@", "_@TAG@"),
                            *fam, True)
    powers = CPLX_PARTS_POWERS + CPLX_PARTS_PURE
    text += powers + where_narrow(in_double(powers))
    functions = CPLX_PARTS_FUNCTIONS + CPLX_PARTS_FIVE
    return text + functions + where_narrow(in_double(functions))


def cplx_kernels(suffix, ctype, prefix, prose, section, sub, title):
    """the library bodies' kernels in one working type, on the C library's
    real functions."""
    body = CPLX_KERNELS + CPLX_INVERSE + CPLX_COMPOSED
    body = body.replace("@POW_GENERAL@", CPLX_POW_GENERAL_PLAIN)
    body = body.replace("@POW_INT@", CPLX_POW_INT_PLAIN)
    body = body.replace("@TITLE@", title)
    body = body.replace("@SECTION@", str(section)).replace("@SUB@", str(sub))
    body = body.replace("@KS@", "").replace("@R@", "")
    body = body.replace("@KQ@", "D_INLINE")
    return cplx_wide(instantiate(wide_by_kernel(body), suffix, ctype, prefix,
                                 prose), suffix, True)


def complex_number():
    lines = [
        "Complex numbers: the C core's complex type and C99's complex functions,",
        "for float, double and long double.",
        "  GENERATED by scripts/gen_c_math_float.py from one text for the three",
        "families: edit the generator, not this file.",
        "",
        "  A complex number is struct dj_complex_f, _d or _ld, one member,",
        "part[2], the real part first: the layout of T[2], which C99's _Complex T",
        "and C++'s std::complex<T> share, so a value converts to either by a copy",
        "(S267). No _Complex is needed, as C11 makes it optional, MSVC has none",
        "and C++ no such type; where the C compiler has it, section 5 converts.",
        "The arithmetic is pure and comes once: a product's parts by exact",
        "products, a quotient by the conjugate over the squared modulus with its",
        "residual's step, each rounded once, and Annex G's infinities where an",
        "operand is infinite. The operands are scaled by powers of 2 so that",
        "nothing overflows on the way, and where an operand's parts lie far apart",
        "each factor by its own, so that the lesser part keeps its bits (S812).",
        "An operation with a real operand takes it as itself (G.5). Where a",
        "target evaluates float and double wider than their types, as a 32-bit",
        "x87 does, their exact steps are taken in long double, which it rounds in",
        "its own type.",
        "",
        "  C99's 22 functions: real, imag, conj and proj, exact, once, with the",
        "arithmetic; the other 18 with two bodies, as every real function in the",
        "core: the pure body a constant expression from C++14, one kernel of pure",
        "arithmetic, in double for float and double and in long double for long",
        "double (math_common.h, section 4.3; S833), each of its parts a pair and",
        "a power of 2, rounded once to the family, or where that leaves a doubt",
        "worked out in 256 bits (S811, S816) - or, where the argument lies on an",
        "axis and a part of the value is a real function's, the family's own real",
        "function; the library body the same algorithms in the family's own type",
        "on the C library's real functions, fast. The algorithms are the",
        "published ones (S268): Kahan's for the square root, the tangents and the",
        "cuts; Hull, Fairgrieve and Tang's for the inverse functions, as",
        "FreeBSD's catrig.c writes them; log near the unit circle by log1p of the",
        "exact |z|^2 - 1; pow's exp(w log z) with w log z carried as pairs, in",
        "both bodies. The branch cuts and the values at the zeros, infinities and",
        "NaNs are C99's Annex G's (G.6), cacosh's and ctanh's as C17 has them",
        "(its DR 471); no floating-point exception is promised, as a constant",
        "expression cannot raise one.",
        "",
        "  And the five C99 has only for real arguments, of a complex number:",
        "exp2, log2, log10, log1p and expm1 (S342). Each is one kernel of pure",
        "arithmetic, its parts carried as pairs and rounded once: log |z| and arg",
        "z as power.h's and tangent.h's pairs, times 1/ln b as a pair; log |1 +",
        "z| of 1 + w, w = 2x + x^2 + y^2 summed exactly, and 1 + z's angle with 1",
        "+ x as a pair; e^x - 1 and e^x by series in pairs, and sin and cos by",
        "their own, so that expm1's real part, (e^x - 1) - 2 e^x sin^2(y/2),",
        "cancels near the curve e^x cos y = 1 only to some 2^-(P+28) of its",
        "terms; and y ln 2 reduced by pi/2 exactly for every y, by 2 ln 2 / pi's",
        "digits as elementary.h reduces x by 2/pi's (S344). Both bodies are the",
        "kernel rounded to the family, as standard C's library has none of them",
        "to be faster with, C99 reserving their names and glibc and the UCRT",
        "giving clog10 alone (S266); on the real axis, where the value is real,",
        "each form is the family's real function in that form, and y's zero",
        "(S343). Where a part is infinite or NaN, the value of the function each",
        "is a form of: clog's for log2 and log10, the angle over ln b, and for",
        "log1p at 1 + z; cexp's for exp2, y ln 2 for y, and for expm1, less 1.",
        "",
        "  The bounds, in steps (float_order.h) of each part from the part",
        "correctly rounded, as tests/djinterp/modules/math/c/complex/t_complex.c",
        "checks them at the points of math_tests_complex_refs.h and, for the",
        "five, math_tests_complex_five_refs.h, computed by mpmath: points exact",
        "in float, each family's at the ends of its range, and double's and long",
        "double's at their full width. The product, the quotient, the modulus, the",
        "argument and the pure bodies, the five's among them, 0 in every family; the",
        "library bodies within 4, 3 for log and sqrt, 2 for the modulus and the",
        "argument and 5 for tan and tanh (6 for long double's), the C library's",
        "own errors among them; the library pow's as the pure body's, its general",
        "case being the pure kernel's (S266): C99's exp(w log z) in the family's",
        "type would carry |w log z| times log's error; and the library bodies of",
        "the five the pure ones.",
        "",
        "  A product's and a quotient's parts are the exact ones rounded once,",
        "whatever finite numbers they are of: where a pair leaves a doubt, by the",
        "four products themselves, whose sum is taken exactly, and for a quotient",
        "by the exact sign of what those leave at a midpoint (S817). A pure",
        "body's part is a pair good to some 2^-(P + 26) of itself, P the",
        "precision of the type it is computed in, and where that does not tell",
        "which of two values is the nearer the function is worked out again in",
        "256 bits (section 2.4): so it is the exact part correctly rounded, the",
        "same bits whatever long double is - MSVC's double, the x87's 64 bits,",
        "ARM64's 113 - and with a fused multiply- add or without (S811, S816),",
        "but for a chance of one in some 2^170. Where its first term lies on the",
        "middle between two values and the next is too little for those bits, as",
        "a part some 2^100 times the other can put it, the side of the next one",
        "tells; of a power to a complex exponent nothing does, and there it is",
        "rounded as if on the middle. 1 +- 0i to any finite w is 1 with the zero",
        "of Re w times that one (S834). And an angle of w log z past some 2^190",
        "costs a power its last bits, past 2^255 all. D_CFG_MATH_LAST_PHASE",
        "(cfg_precision.h) turns the last phase off, or asks it for every part.",
        "tests/djinterp/modules/math/c/core/t_long_double.c and",
        "precision/t_big_functions.c hold each function to it.",
        "",
        "  A whole power, z^n for n from -2^30 to 2^30, is repeated squaring",
        "carried in the same pairs, each part rounded once, in both bodies",
        "(S370), and where a part cancels past what those carry squared again in",
        "256 bits: each part correctly rounded, as t_complex.c checks it at the",
        "points of math_tests_complex_pow_refs.h, where a part cancels (0 in",
        "every family). The library body's whole power is the pure body's, bit",
        "for bit.",
    ]
    text = banner("complex_number.h", lines, "2026.10.27", "2026.12.25")
    text += "\n" + CPLX_HEAD
    structs = []
    for n, (suffix, ctype, prefix, prose) in enumerate(FAMILIES, 1):
        structs.append(instantiate(CPLX_STRUCT.replace("@N@", str(n)),
                                   suffix, ctype, prefix, prose))
    text += CPLX_TYPES.replace("@STRUCTS@", "\n".join(structs))
    text += "\n\n//" + "=" * 78 + "\n// 2.  THE ARITHMETIC\n//" + "=" * 78 + "\n"
    text += ("// Pure, once per family: the parts as given, a product's and a quotient's\n"
             "// parts by exact products, and Annex G's infinities (G.5).\n\n")
    for n, (suffix, ctype, prefix, prose) in enumerate(FAMILIES, 1):
        body = wide_by_kernel(CPLX_ARITH + CPLX_TURNS)
        body = body.replace("@SECTION@", "2").replace("@SUB@", str(n))
        text += cplx_wide(instantiate(body, suffix, ctype, prefix, prose),
                          suffix, True)
    whole = re.search(r"(?ms)^// d_internal_complex_pow_is_whole_ldbl\n"
                      r".*?^}\n\n", CPLX_BIG).group(0)
    text += "\n" + (CPLX_BIG.replace(whole, whole + in_double(whole))
                    .replace("@SECTION@", "2")
                    .replace("@LN2_TURNS@", ln2_turns_literal()))
    text += "\n\n//" + "=" * 78 + "\n// 3.  THE KERNELS\n//" + "=" * 78 + "\n"
    text += ("// C99's functions, once in pure arithmetic, the pure bodies' kernels, in long\n"
             "// double and by the same text in double (S833), and once in each family's\n"
             "// type on the C library's real functions, the library bodies', by the same\n"
             "// algorithms.\n\n")
    text += cplx_pure_kernels(3, 1, "Pure arithmetic, in pairs")
    for n, fam in enumerate(FAMILIES, 2):
        text += cplx_kernels(*fam, 3, n, "On the C library, in " + fam[3])
    text += "\n\n//" + "=" * 78 + "\n// 4.  THE FUNCTIONS\n//" + "=" * 78 + "\n"
    text += "// Each family's C99 functions, in both bodies.\n\n"
    for n, (suffix, ctype, prefix, prose) in enumerate(FAMILIES, 1):
        body = CPLX_FUNCTIONS_HEAD.replace("@SECTION@", "4").replace("@SUB@", str(n))
        item = 2
        for f in CPLX_UNARIES:
            doc = CPLX_UNARY_DOC[f][0]
            body += (CPLX_UNARY.replace("@F@", f).replace("@DOC@", doc)
                     .replace("@BIG@", f.upper())
                     .replace("@SPARE@", "d_internal_math_spare_ldbl()")
                     .replace("@AXES@", cplx_axes(f, suffix)))
        body += CPLX_POW
        body += ("\n// The five C99 has only for real arguments, of a complex "
                 "one: exp2, log2,\n// log10, log1p and expm1.\n")
        for f in CPLX_FIVE_UNARIES:
            doc, where = CPLX_FIVE_DOC[f]
            if where == "positive":
                axis = ("( (_z.part[1] == (@T@)0) &&\n"
                        "         (_z.part[0] > (@T@)0) )")
                where_text = ", x positive"
            elif where == "past -1":
                axis = ("( (_z.part[1] == (@T@)0) &&\n"
                        "         (_z.part[0] > (@T@)-1) )")
                where_text = ", x past -1"
            else:
                axis = "(_z.part[1] == (@T@)0)"
                where_text = ""
            body += (CPLX_FIVE.replace("@F@", f).replace("@DOC@", doc)
                     .replace("@AXIS@", axis).replace("@WHERE@", where_text)
                     .replace("@BIG@", f.upper())
                     .replace("@SPARE@",
                              "d_internal_complex_%s_spare_ldbl(p, z)" % f
                              if f in ("log1p", "expm1") else
                              "d_internal_math_spare_ldbl()"))
        text += instantiate(body, suffix, ctype, prefix, prose, True)
    text += "\n\n//" + "=" * 78 + "\n// 5.  C99'S _Complex (C ONLY)\n//" + "=" * 78 + "\n"
    text += ("// Where the C compiler has C99's complex types - C, from C99, but for\n"
             "// __STDC_NO_COMPLEX__ and MSVC - each family's converts to and from its\n"
             "// struct by a copy. <complex.h> is not included: its I and complex are\n"
             "// the user's to take, and _Complex is a keyword.\n\n")
    text += ("#if ( (!defined(__cplusplus))          &&                                     \\\n"
             "      (!defined(__STDC_NO_COMPLEX__)) &&                                     \\\n"
             "      (!defined(D_ENV_COMPILER_MSVC)) )\n")
    for n, (suffix, ctype, prefix, prose) in enumerate(FAMILIES, 1):
        body = CPLX_COMPLEX.replace("@SECTION@", "5").replace("@SUB@", str(n))
        text += instantiate(body, suffix, ctype, prefix, prose)
    text += "\n#endif  // C99's _Complex\n"
    text += overload_section("6.  ONE NAME FOR EVERY FAMILY (C++)", CPLX_OVERLOADS)
    text += CPLX_TAIL
    return text
