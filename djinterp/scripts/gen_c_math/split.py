"""gen_c_math.split - the largest headers in parts (S436) (S439).

One module of scripts/gen_c_math_float.py, which runs them all; see it."""

from .banner_sections import PART
from .layout import guard_of as layout_guard_of
from .common import (NO_CONTRACT_CLOSE, NO_CONTRACT_OPEN, banner, re,
                     textwrap)
from .in_double import NARROW

# the counts of parts, as a banner's prose spells them
NUMBERS = {2: "two", 3: "three", 4: "four", 5: "five", 6: "six",
           7: "seven", 8: "eight", 9: "nine", 10: "ten", 11: "eleven",
           12: "twelve", 13: "thirteen", 14: "fourteen", 15: "fifteen",
           16: "sixteen", 17: "seventeen", 18: "eighteen"}


# -----------------------------------------------------------------------------
# The largest headers in parts (S436)
# -----------------------------------------------------------------------------
# A header past about 4,000 lines is written as parts of at most that, each a
# header of its own that stands alone, and the header of its name includes
# them all, in order: an includer sees what it saw, in the order it saw it.
# The text is the one the generator always wrote, cut at section headings:
# a part holds the original's includes, the parts whose names it uses, and
# its slice, inside the no-fusing pragma as the whole header was; gcc's
# diagnostic set aside for a section is restored in the part that sets it
# aside and set aside again in the part it continues into. Each part's name
# is its header's, then what it holds: a family's suffix, kernels shared by
# the families, the C++ names.

SPLITS = {
    "elementary.h": [
        ("exact_arithmetic.h", None,
         "exact sums and products, and each family's helpers: pairs, "
         "rounding, NaN, the wide words (core/, 2026.12.05)",
         {"also": [r"^// 1\.7    ", r"^// 2\.  THE FLOAT",
                   r"^// 3\.  THE DOUBLE", r"^// 4\.  THE LONG DOUBLE"],
          "drop": ["big_functions.h"]}),
        ("sqrt.h", r"^// 2\.2    Square root",
         "the square root, every family (core/, 2026.12.05)",
         {"also": [r"^// 3\.2    Square root", r"^// 4\.2    Square root"],
          "drop": ["big_functions.h"]}),
        ("trigonometric_kernels.h", r"^// 1\.2    ",
         "the kernels the circular functions share, in long double and in "
         "double: the digits of 2/pi, the reduction by pi/2, the sine and "
         "cosine of the reduced argument, the arc-tangent of the unit "
         "interval, the arc-sine and arc-cosine",
         {"also": [r"^// 1\.8    "], "drop": ["big_functions.h"]}),
        ("asin_acos.h", r"^// 2\.3    Arc-sine",
         "the arc-sine and arc-cosine, every family",
         {"also": [r"^// 3\.3    Arc-sine", r"^// 4\.3    Arc-sine"]}),
        ("sin_cos.h", r"^// 2\.4    Sine and cosine",
         "the float and long double sine and cosine (the double's are "
         "circular.h's)",
         {"also": [r"^// 3\.4    Sine and cosine",
                   r"^// 4\.4    Sine and cosine"]}),
        ("elementary_cpp.h", r"^// 5\.  ONE NAME",
         "one name for every family (C++)",
         {"drop": ["big_functions.h"]}),
    ],
    "circular.h": [
        ("reduction.h", None,
         "the double reduction by pi/2: Payne and Hanek's in fixed point "
         "and in doubles, Cody and Waite's, the fixed path as doubles, each "
         "path alone and the caller's choice"),
        ("wrap.h", r"^// 2\.  THE WRAPPING",
         "the wrapping into a turn, in radians and in degrees",
         {"drop": ["reduction_options.h"]}),
        ("sin_table.h", r"^// 3\.  THE SINE AND COSINE",
         "the double sine and cosine's table",
         {"drop": ["reduction_options.h"]}),
        ("sin_cos_dbl.h", r"^// 3\.2    ",
         "the double sine and cosine, correctly rounded: the first phase in "
         "pairs of doubles, the last in fixed point, sin_pure, cos_pure, "
         "sincos, sin and cos",
         {"drop": ["reduction_options.h"]}),
        ("tan_dbl.h", r"^// 4\.  THE TANGENT",
         "the double tangent, correctly rounded",
         {"drop": ["reduction_options.h"]}),
        ("circular_cpp.h", r"^// 5\.  ONE NAME",
         "one name for every family (C++)",
         {"drop": ["reduction_options.h"]}),
    ],
    "interval_float.h": [
        ("interval_float_f.h", None, "the float family"),
        ("interval_float_dbl.h", r"^// 2\.  THE DOUBLE", "the double family"),
        ("interval_float_ldbl.h", r"^// 3\.  THE LONG DOUBLE",
         "the long double family"),
        ("interval_float_cpp.h", r"^// 4\.  ONE NAME",
         "one name for every family (C++)"),
    ],
    "decomp.h": [
        ("decomp_f.h", None,
         "the float family's LU, QR, SVD, symmetric eigensolver and Cholesky",
         {"drop": ["complex_number.h"]}),
        ("decomp_f_hessenberg_pure.h", r"^// 1\.3    ",
         "the float family's balancing and Hessenberg form in pure arithmetic, "
         "the general eigensolver's first half"),
        ("decomp_f_eigensystem_pure.h",
         r"^// d_internal_decomp_standard_pair_pure_f$",
         "the float family's general eigensolver in pure arithmetic"),
        ("decomp_f_hessenberg.h", r"^// d_internal_decomp_rotation_of_f$",
         "the float family's balancing and Hessenberg form on the C library, "
         "and their names"),
        ("decomp_f_eigensystem.h",
         r"^// d_internal_decomp_standard_pair_lib_f$",
         "the float family's general eigensolver on the C library, and its "
         "names"),
        ("decomp_dbl.h", r"^// 2\.  THE DOUBLE",
         "the double family's LU, QR, SVD, symmetric eigensolver and Cholesky",
         {"drop": ["complex_number.h"]}),
        ("decomp_dbl_hessenberg_pure.h", r"^// 2\.3    ",
         "the double family's balancing and Hessenberg form in pure arithmetic, "
         "the general eigensolver's first half"),
        ("decomp_dbl_eigensystem_pure.h",
         r"^// d_internal_decomp_standard_pair_pure_dbl$",
         "the double family's general eigensolver in pure arithmetic"),
        ("decomp_dbl_hessenberg.h", r"^// d_internal_decomp_rotation_of_dbl$",
         "the double family's balancing and Hessenberg form on the C library, "
         "and their names"),
        ("decomp_dbl_eigensystem.h",
         r"^// d_internal_decomp_standard_pair_lib_dbl$",
         "the double family's general eigensolver on the C library, and its "
         "names"),
        ("decomp_ldbl.h", r"^// 3\.  THE LONG DOUBLE",
         "the long double family's LU, QR, SVD, symmetric eigensolver and "
         "Cholesky",
         {"drop": ["complex_number.h"]}),
        ("decomp_ldbl_hessenberg_pure.h", r"^// 3\.3    ",
         "the long double family's balancing and Hessenberg form in pure arithmetic, "
         "the general eigensolver's first half"),
        ("decomp_ldbl_eigensystem_pure.h",
         r"^// d_internal_decomp_standard_pair_pure_ldbl$",
         "the long double family's general eigensolver in pure arithmetic"),
        ("decomp_ldbl_hessenberg.h", r"^// d_internal_decomp_rotation_of_ldbl$",
         "the long double family's balancing and Hessenberg form on the C library, "
         "and their names"),
        ("decomp_ldbl_eigensystem.h",
         r"^// d_internal_decomp_standard_pair_lib_ldbl$",
         "the long double family's general eigensolver on the C library, and its "
         "names"),
        ("decomp_cpp.h", r"^// 4\.  ONE NAME",
         "one name for every family (C++)"),
    ],
    "complex_matrix.h": [
        ("complex_matrix_f.h", None,
         "the float family's products, LU, determinant, inverse, solution and "
         "Hermitian eigensystems"),
        ("complex_matrix_f_eigensystem_pure.h", r"^// 1\.3    ",
         "the float family's general eigensolver in pure arithmetic"),
        ("complex_matrix_f_eigensystem.h",
         r"^// d_internal_complex_matrix_abs_lib_f$",
         "the float family's general eigensolver on the C library, and its "
         "names"),
        ("complex_matrix_dbl.h", r"^// 2\.  THE DOUBLE",
         "the double family's products, LU, determinant, inverse, solution "
         "and Hermitian eigensystems"),
        ("complex_matrix_dbl_eigensystem_pure.h", r"^// 2\.3    ",
         "the double family's general eigensolver in pure arithmetic"),
        ("complex_matrix_dbl_eigensystem.h",
         r"^// d_internal_complex_matrix_abs_lib_dbl$",
         "the double family's general eigensolver on the C library, and its "
         "names"),
        ("complex_matrix_ldbl.h", r"^// 3\.  THE LONG DOUBLE",
         "the long double family's products, LU, determinant, inverse, "
         "solution and Hermitian eigensystems"),
        ("complex_matrix_ldbl_eigensystem_pure.h", r"^// 3\.3    ",
         "the long double family's general eigensolver in pure arithmetic"),
        ("complex_matrix_ldbl_eigensystem.h",
         r"^// d_internal_complex_matrix_abs_lib_ldbl$",
         "the long double family's general eigensolver on the C library, and its "
         "names"),
        ("complex_matrix_cpp.h", r"^// 4\.  ONE NAME",
         "one name for every family (C++)"),
    ],
    "complex_number.h": [
        ("complex_types.h", None, "the complex types, every family",
         {"drop": ["big_functions.h", "circular.h", "elementary.h",
                   "exponential.h", "float_order.h", "hyperbolic.h",
                   "nearest_integer.h", "power.h", "scalar.h",
                   "tangent.h"]}),
        ("complex_arith_f.h", r"^// 2\.  THE ARITHMETIC",
         "the arithmetic, the float family"),
        ("complex_arith_dbl.h", r"^// 2\.2    ",
         "the arithmetic, the double family"),
        ("complex_arith_ldbl.h", r"^// 2\.3    ",
         "the arithmetic, the long double family"),
        ("complex_big.h", r"^// 2\.4    ",
         "the functions in 256 bits, which settle a part that its pair of "
         "long doubles leaves too near the middle between two values"),
        ("complex_kernels_pure.h", r"^// 3\.  THE KERNELS",
         "the functions' kernels in pure arithmetic, in pairs of long "
         "doubles and of doubles: a part and its rounding"),
        ("complex_kernels_pure_powers.h", r"^// dj_internal_complex_power_ldbl$",
         "the functions' kernels in pure arithmetic, in pairs of long "
         "doubles and of doubles: exp, log, sqrt and pow"),
        ("complex_kernels_pure_functions.h",
         r"^// d_internal_complex_sinh_parts_ldbl$",
         "the functions' kernels in pure arithmetic, in pairs of long "
         "doubles: the "
         "hyperbolic functions, the inverse circular and hyperbolic "
         "functions, tan, atan, log1p, expm1 and exp2"),
        ("complex_kernels_pure_functions_dbl.h",
         r"^// d_internal_complex_sinh_parts_dbl$",
         "the same functions' kernels in pairs of doubles"),
        ("complex_kernels_lib_f.h", r"^// 3\.2    ",
         "the functions' kernels on the C library, in float"),
        ("complex_kernels_lib_dbl.h", r"^// 3\.3    ",
         "the functions' kernels on the C library, in double"),
        ("complex_kernels_lib_ldbl.h", r"^// 3\.4    ",
         "the functions' kernels on the C library, in long double"),
        ("complex_functions_f.h", r"^// 4\.  THE FUNCTIONS",
         "C99's complex functions, the float family"),
        ("complex_functions_dbl.h", r"^// 4\.2    ",
         "C99's complex functions, the double family"),
        ("complex_functions_ldbl.h", r"^// 4\.3    ",
         "C99's complex functions, the long double family"),
        ("complex_functions_c99.h", r"^// 5\.  C99",
         "C99's _Complex, every family (C only)"),
        ("complex_cpp.h", r"^// 6\.  ONE NAME",
         "one name for every family (C++)"),
    ],
    "quaternion.h": [
        ("quaternion_kernels.h", None,
         "the kernels every family shares"),
        ("quaternion_functions.h", r"^// 1\.7    ",
         "the kernels of slerp, exp, log, sqrt, powers and an axis and angle"),
        ("quaternion_big.h", r"^// 1\.8    ",
         "the functions in 256 bits, which settle a part that its pair leaves "
         "in doubt"),
        ("quaternion_kernels_dbl.h", r"^// 1\.9    ",
         "the kernels every family shares, in double"),
        ("quaternion_functions_dbl.h", r"^// 1\.14    ",
         "the kernels of slerp, exp, log, sqrt, powers and an axis and "
         "angle, in double"),
        ("quaternion_f.h", r"^// 2\.  THE FLOAT", "the float family"),
        ("quaternion_dbl.h", r"^// 3\.  THE DOUBLE", "the double family"),
        ("quaternion_ldbl.h", r"^// 4\.  THE LONG DOUBLE", "the long double family"),
        ("quaternion_cpp.h", r"^// 5\.  ONE NAME",
         "one name for every family (C++)"),
    ],
    "vector.h": [
        ("vector_f.h", None,
         "the compensated sums' arithmetic and the float family"),
        ("vector_dbl.h", r"^// 3\.  THE DOUBLE", "the double family"),
        ("vector_ldbl.h", r"^// 4\.  THE LONG DOUBLE", "the long double family"),
        ("vector_cpp.h", r"^// 5\.  ONE NAME",
         "one name for every family (C++)"),
    ],
    "coord.h": [
        ("coord_kernels.h", None, "the kernels every family shares"),
        ("coord_big.h", r"^// 1\.4    ",
         "the functions in 256 bits, which settle a value that its pair leaves "
         "in doubt"),
        ("coord_kernels_dbl.h", r"^// 1\.5    ",
         "the kernels every family shares, in double"),
        ("coord_f.h", r"^// 2\.  THE FLOAT", "the float family"),
        ("coord_dbl.h", r"^// 3\.  THE DOUBLE", "the double family"),
        ("coord_ldbl.h", r"^// 4\.  THE LONG DOUBLE", "the long double family"),
        ("coord_cpp.h", r"^// 5\.  ONE NAME",
         "one name for every family, and for every level and any type (C++)"),
    ],
    "plane.h": [
        ("plane_kernels.h", None, "the kernels every family shares"),
        ("plane_f.h", r"^// 2\.  THE FLOAT", "the float family"),
        ("plane_dbl.h", r"^// 3\.  THE DOUBLE", "the double family"),
        ("plane_ldbl.h", r"^// 4\.  THE LONG DOUBLE", "the long double family"),
        ("plane_cpp.h", r"^// 5\.  ONE NAME",
         "one name for every family (C++)"),
    ],
    "isect.h": [
        ("isect_kernels.h", None, "the kernels every family shares"),
        ("isect_f.h", r"^// 2\.  THE FLOAT", "the float family"),
        ("isect_dbl.h", r"^// 3\.  THE DOUBLE", "the double family"),
        ("isect_ldbl.h", r"^// 4\.  THE LONG DOUBLE", "the long double family"),
        ("isect_cpp.h", r"^// 5\.  ONE NAME",
         "one name for every family (C++)"),
    ],
    "matrix.h": [
        ("matrix_f.h", None, "the float family"),
        ("matrix_dbl.h", r"^// 2\.  THE DOUBLE", "the double family"),
        ("matrix_ldbl.h", r"^// 3\.  THE LONG DOUBLE", "the long double family"),
        ("matrix_cpp.h", r"^// 4\.  ONE NAME",
         "one name for every family (C++)"),
    ],
    "exponential.h": [
        ("exponential_kernels.h", None,
         "the long double kernels every family shares",
         {"drop": ["big_functions.h"]}),
        ("exponential_f.h", r"^// 2\.  THE FLOAT", "the float family"),
        ("fixed_point.h", r"^// d_internal_math_exp_pow2_dbl$",
         "the double family's fixed point, 2^e exact and a double times "
         "2^e, which the big float and the circular functions use too "
         "(precision/, 2026.12.05)",
         {"also": [r"^// d_internal_math_exp_times_pow2_dbl$",
                   r"^// D_INTERNAL_MATH_EXP_DIGITS_A_DBL, "
                   r"D_INTERNAL_MATH_EXP_DIGITS_B_DBL$"],
          "drop": ["elementary.h", "exponential_kernels.h",
                   "big_functions.h"]}),
        ("exponential_dbl.h", r"^// 3\.  THE DOUBLE",
         "the double family's helpers and exponentials, its correctly "
         "rounded and fast exp among them, and exp2 and expm1 on exp's "
         "phases (S633)",
         {"also": [r"^// dj_internal_math_exp_arg_dbl$",
                   r"^// d_internal_math_exp_side_dbl$",
                   r"^// d_internal_math_exp_phase3_from_dbl$",
                   r"^// d_internal_math_exp_phase3_dbl$",
                   r"^// 3\.4    Base-2 exponential$",
                   r"^// 3\.7    Exponential less 1$"]}),
        ("exponential_dbl_log.h", r"^// 3\.3    Natural logarithm",
         "the double family's logarithms, its correctly rounded and fast log "
         "among them, and log2, log10 and log1p on log's phases (S502)",
         {"also": [r"^// 3\.5    Base-2 and base-10 logarithms$"]}),
        ("exponential_ldbl.h", r"^// 4\.  THE LONG DOUBLE",
         "the long double family"),
        ("exponential_cpp.h", r"^// 5\.  ONE NAME",
         "one name for every family (C++)",
         {"drop": ["big_functions.h"]}),
    ],
    "power.h": [
        ("power_kernels.h", None,
         "the long double kernels every family shares",
         {"drop": ["big_functions.h"]}),
        ("power_f.h", r"^// 2\.  THE FLOAT", "the float family"),
        ("power_dbl.h", r"^// 3\.  THE DOUBLE", "the double family"),
        ("power_ldbl.h", r"^// 4\.  THE LONG DOUBLE",
         "the long double family"),
        ("power_cpp.h", r"^// 5\.  ONE NAME",
         "one name for every family (C++)",
         {"drop": ["big_functions.h"]}),
    ],
}

PART_CREATED = "2026.11.21"
# a part made after PART_CREATED: its own date
PART_CREATED_AT = {"complex_types.h": "2026.12.26",
                   "complex_arith_f.h": "2026.12.26",
                   "complex_arith_dbl.h": "2026.12.26",
                   "complex_arith_ldbl.h": "2026.12.26",
                   "complex_big.h": "2026.12.25",
                   "complex_kernels_pure_powers.h": "2026.12.27",
                   "complex_kernels_pure_functions_dbl.h": "2026.12.27",
                   "quaternion_functions.h": "2026.12.25",
                   "quaternion_big.h": "2026.12.25",
                   "quaternion_kernels_dbl.h": "2026.12.27",
                   "quaternion_functions_dbl.h": "2026.12.27",
                   "exponential_dbl_log.h": "2026.11.25",
                   "power_kernels.h": "2026.12.25", "power_f.h": "2026.12.17",
                   "power_dbl.h": "2026.12.17", "power_ldbl.h": "2026.12.17",
                   "power_cpp.h": "2026.12.17",
                   "coord_kernels.h": "2026.12.27",
                   "coord_big.h": "2026.12.27",
                   "coord_kernels_dbl.h": "2026.12.27",
                   "plane_kernels.h": "2026.12.31", "plane_f.h": "2026.12.31",
                   "plane_dbl.h": "2026.12.31", "plane_ldbl.h": "2026.12.31",
                   "plane_cpp.h": "2026.12.31",
                   "isect_kernels.h": "2026.12.31", "isect_f.h": "2026.12.31",
                   "isect_dbl.h": "2026.12.31", "isect_ldbl.h": "2026.12.31",
                   "isect_cpp.h": "2026.12.31"}
PART_DATE = "2026.12.03"
SPLIT_DATE = "2026.11.28"
# a split header revised since SPLIT_DATE: its own date
SPLIT_REVISED = {"exponential.h": "2026.12.27", "power.h": "2026.12.27",
                 "circular.h": "2026.12.21", "elementary.h": "2026.12.27",
                 "complex_number.h": "2026.12.27",
                 "quaternion.h": "2026.12.27", "coord.h": "2026.12.31",
                 "plane.h": "2026.12.31", "isect.h": "2026.12.31"}
# a part revised since PART_DATE: its own date
PART_REVISED = {"plane_kernels.h": "2026.12.31", "plane_f.h": "2027.01.01",
                "plane_dbl.h": "2027.01.01", "plane_ldbl.h": "2026.12.31",
                "plane_cpp.h": "2026.12.31", "isect_kernels.h": "2026.12.31",
                "isect_f.h": "2027.01.01", "isect_dbl.h": "2027.01.01",
                "isect_ldbl.h": "2026.12.31", "isect_cpp.h": "2026.12.31",
                "coord_ldbl.h": "2026.12.31",
                "coord_kernels_dbl.h": "2026.12.31",
                "coord_kernels.h": "2026.12.31", "coord_f.h": "2027.01.01",
                "coord_dbl.h": "2027.01.01", "coord_big.h": "2026.12.31",
                "quaternion_kernels_dbl.h": "2026.12.27",
                "quaternion_functions_dbl.h": "2026.12.27",
                "complex_types.h": "2026.12.27",
                "complex_kernels_pure_powers.h": "2026.12.27",
                "complex_kernels_pure_functions_dbl.h": "2026.12.27",
                "complex_arith_ldbl.h": "2026.12.27",
                "complex_arith_f.h": "2026.12.27",
                "complex_arith_dbl.h": "2026.12.27",
                "fixed_point.h": "2026.12.10", "reduction.h": "2026.12.22",
                "exact_arithmetic.h": "2026.12.27",
                "asin_acos.h": "2026.12.27", "coord_cpp.h": "2026.12.31",
                "exponential_dbl.h": "2026.12.27",
                "exponential_dbl_log.h": "2026.12.26",
                "sin_table.h": "2026.12.11", "sin_cos_dbl.h": "2026.12.11",
                "tan_dbl.h": "2026.12.11", "power_kernels.h": "2026.12.27",
                "power_f.h": "2027.01.01", "power_dbl.h": "2027.01.01",
                "power_ldbl.h": "2026.12.27", "power_cpp.h": "2026.12.17",
                "complex_cpp.h": "2026.12.27",
                "complex_functions_c99.h": "2026.12.27",
                "complex_functions_dbl.h": "2027.01.01",
                "complex_functions_f.h": "2027.01.01",
                "complex_functions_ldbl.h": "2026.12.27",
                "complex_kernels_lib_dbl.h": "2027.01.01",
                "complex_kernels_lib_f.h": "2027.01.01",
                "complex_kernels_lib_ldbl.h": "2026.12.27",
                "complex_kernels_pure.h": "2026.12.27",
                "complex_kernels_pure_functions.h": "2026.12.27",
                "complex_matrix_dbl.h": "2026.12.24",
                "complex_matrix_f.h": "2026.12.24",
                "complex_matrix_ldbl.h": "2026.12.24",
                "decomp_dbl.h": "2026.12.22",
                "decomp_dbl_eigensystem.h": "2026.12.22",
                "decomp_dbl_eigensystem_pure.h": "2026.12.22",
                "decomp_dbl_hessenberg.h": "2026.12.22",
                "decomp_dbl_hessenberg_pure.h": "2026.12.22",
                "decomp_f.h": "2026.12.22",
                "decomp_f_eigensystem.h": "2026.12.22",
                "decomp_f_eigensystem_pure.h": "2026.12.22",
                "decomp_f_hessenberg.h": "2026.12.22",
                "decomp_f_hessenberg_pure.h": "2026.12.22",
                "decomp_ldbl.h": "2026.12.22",
                "decomp_ldbl_eigensystem.h": "2026.12.22",
                "decomp_ldbl_eigensystem_pure.h": "2026.12.22",
                "decomp_ldbl_hessenberg.h": "2026.12.22",
                "decomp_ldbl_hessenberg_pure.h": "2026.12.22",
                "vector_dbl.h": "2026.12.27", "vector_f.h": "2026.12.27",
                "vector_ldbl.h": "2026.12.26", "quaternion_f.h": "2027.01.01",
                "quaternion_dbl.h": "2027.01.01",
                "quaternion_ldbl.h": "2026.12.27",
                "quaternion_kernels.h": "2026.12.27",
                "exponential_kernels.h": "2026.12.27",
                "trigonometric_kernels.h": "2026.12.27",
                "complex_big.h": "2026.12.27",
                "quaternion_big.h": "2026.12.27",
                "quaternion_cpp.h": "2026.12.27",
                "quaternion_functions.h": "2026.12.27",
                "exponential_f.h": "2027.01.01",
                "exponential_ldbl.h": "2026.12.26", "sin_cos.h": "2026.12.27"}


def strip_c_comments(text):
    """the text without its comments and its string and character
    literals, its lines kept, for finding the names a part uses."""
    out = []
    i = 0
    n = len(text)
    while i < n:
        c = text[i]
        if text.startswith("//", i):
            j = text.find("\n", i)
            i = n if j < 0 else j
        elif text.startswith("/*", i):
            j = text.find("*/", i + 2)
            j = n if j < 0 else j + 2
            out.append("\n" * text.count("\n", i, j))
            i = j
        elif c in "\"'":
            j = i + 1
            while (j < n) and (text[j] != c):
                j += 2 if text[j] == "\\" else 1
            out.append(" ")
            i = j + 1
        else:
            out.append(c)
            i += 1
    return "".join(out)


def names_defined(text):
    """the names a slice of generated C defines at its margin: functions,
    whose names begin a line; structs; macros; tables and constants."""
    code = strip_c_comments(text)
    found = set(re.findall(r"(?m)^([A-Za-z_]\w*)\(", code))
    found |= set(re.findall(r"(?m)^(?:typedef )?struct (\w+)\s*\n\{", code))
    found |= set(re.findall(r"(?m)^\s*#\s*define\s+(\w+)", code))
    found |= set(re.findall(
        r"(?m)^(?:static )?(?:D_\w+ )*(?:const )?(?:struct )?\w[\w ]*?[\s*]"
        r"(\w+)\s*(?:\[[^\]]*\])+\s*=", code))
    return found


def names_used(text):
    """every name in a slice of generated C, and each of the two that
    D_INTERNAL_MATH_WORK (math_common.h) makes of the one it is given"""
    code = strip_c_comments(text)
    found = set(re.findall(r"[A-Za-z_]\w*", code))
    for name in re.findall(r"\bD_INTERNAL_MATH_WORK\((\w+)\)", code):
        found |= {name + "_dbl", name + "_ldbl"}
    return found


def guard_of(name):
    """a header's include guard, from its path (layout.guard_of)"""
    return layout_guard_of(name)


def part_contents(piece):
    """The table of contents dcheck --renumber gave each part on main
    (112915f3), as the style guide's Tables of Contents has it: each
    section box's heading in the part, a rule under it, the subsections
    under it by their numbers and a subsection's numbered items by their
    names; nothing where the part has no section box of its own."""
    lines = piece.split("\n")
    rows = []
    for i, line in enumerate(lines):
        m = re.match(r"// (\d+)\.  (\S.*)$", line)
        if m and (i > 0) and lines[i - 1].startswith("//===="):
            rows += [m.group(1) + ".  " + m.group(2),
                     "    " + "-" * len(m.group(2))]
            continue
        if not rows:
            continue
        m = re.match(r"// \d+\.(\d+)    (\S.*)$", line)
        if m:
            rows.append("    %s.  %s" % (m.group(1), m.group(2)))
            continue
        m = re.match(r"// \d+\.\d+\.(\d+)$", line)
        if m and (i + 1 < len(lines)) and lines[i + 1].startswith("// "):
            rows.append("         %s.  %s" % (m.group(1), lines[i + 1][3:]))
    if not rows:
        return ""
    return ("/*\nTABLE OF CONTENTS\n=================\n" +
            "\n".join(rows) + "\n*/\n\n")


def drop_includes(block, names):
    """an include block without the includes of the headers named, each
    with the comment lines that continue it"""
    if not names:
        return block
    out, skipping = [], False
    for line in block.split("\n"):
        m = re.match(r'\s*#\s*include\s+"\./([^"]+)"', line)
        if m:
            skipping = m.group(1) in names
        elif not re.match(r"\s+//", line):
            skipping = False
        if not skipping:
            out.append(line)
    return "\n".join(out)


def split_header(name, text, spec):
    """{file: text}: the header of <name>, which includes its parts, and
    each part, from the generated <text> and the parts' <spec>."""
    open_at = text.index(NO_CONTRACT_OPEN)
    close_at = text.rindex(NO_CONTRACT_CLOSE)
    head = text[:open_at]
    body = text[open_at + len(NO_CONTRACT_OPEN):close_at]
    guard = guard_of(name)
    define = "#define %s 1\n" % guard
    includes = head[head.index(define) + len(define):].strip("\n") + "\n"
    lines = body.split("\n")
    opts = [(entry[3] if len(entry) > 3 else {}) for entry in spec]
    spec = [entry[:3] for entry in spec]

    def back_up(at):
        """a heading's line, moved up over the rule above a section's, the
        blank lines before it, and a C++ section's #ifdef or the #if of a text
        in double"""
        if (at > 0) and lines[at - 1].startswith("//===="):
            at -= 1
        while (at > 0) and ((lines[at - 1].strip() == "") or
                            (lines[at - 1] in ("#ifdef __cplusplus",
                                               NARROW))):
            at -= 1
        return at
    if not any(o.get("also") for o in opts):
        # where each part begins: its heading, with the rule above a
        # section's
        starts = [0]
        for part, pattern, _ in spec[1:]:
            rx = re.compile(pattern)
            at = next(i for i in range(starts[-1] + 1, len(lines))
                      if rx.search(lines[i]))
            starts.append(back_up(at))
        starts.append(len(lines))
        slices = ["\n".join(lines[a:b]) for a, b in zip(starts, starts[1:])]
    else:
        # a part gathered from several slices (2026.12.05): each heading,
        # the part's own and those it also takes, begins a slice that runs
        # to the next heading of any part; a part is its slices in their
        # order in the text, and the parts' order is the spec's, each using
        # only names of the parts before it (asserted below)
        cuts = [(0, 0)]
        for k, ((part, pattern, _), o) in enumerate(zip(spec, opts)):
            for p in ([pattern] if pattern else []) + o.get("also", []):
                rx = re.compile(p)
                found = [i for i in range(len(lines)) if rx.search(lines[i])]
                assert len(found) == 1, "%s: %s matches %d lines" % (
                    part, p, len(found))
                cuts.append((back_up(found[0]), k))
        cuts.sort()
        bounds = [c[0] for c in cuts[1:]] + [len(lines)]
        gathered = [[] for _ in spec]
        for (at, k), end in zip(cuts, bounds):
            gathered[k].append("\n".join(lines[at:end]))
        slices = ["\n".join(g) for g in gathered]
    # gcc's diagnostic block, as the header sets a section's aside
    push = re.search(r"(?m)^#if \( defined\(__GNUC__\) &&[^\n]*\n"
                     r"[^\n]*\n    #pragma GCC diagnostic push\n"
                     r"(?:    #pragma GCC diagnostic ignored [^\n]*\n)+"
                     r"#endif\n", body)
    pop = re.search(r"(?m)^#if \( defined\(__GNUC__\) &&[^\n]*\n"
                    r"[^\n]*\n    #pragma GCC diagnostic pop\n#endif\n", body)
    files = {}
    defined = []
    every = [names_defined(p) for p in slices]
    for k, piece in enumerate(slices):
        later = set().union(*every[k + 1:]) - every[k]
        early = names_used(piece) & later
        assert not early, "%s uses names of a later part: %s" % (
            spec[k][0], sorted(early)[:8])
    depth_note = "the preprocessor's #if and #endif balance in each part"
    for k, ((part, _, what), piece) in enumerate(zip(spec, slices)):
        code = strip_c_comments(piece)
        ifs = len(re.findall(r"(?m)^\s*#\s*if", code))
        ends = len(re.findall(r"(?m)^\s*#\s*endif", code))
        assert ifs == ends, "%s: %s" % (part, depth_note)
        level = 0
        lead = ""
        for m in re.finditer(r"#pragma GCC diagnostic (push|pop)", code):
            if m.group(1) == "push":
                level += 1
            elif level == 0:
                lead = "\n// gcc's diagnostic as the part before set it\n" + \
                       push.group(0)
            else:
                level -= 1
        tail = ("\n// gcc's diagnostic restored for the part after\n" +
                pop.group(0)) if level else ""
        used = names_used(piece)
        deps = [spec[j][0] for j in range(k) if defined[j] & used]
        defined.append(names_defined(piece))
        lines_ = [
            "One part of %s (S436): %s." % (name, what),
            "  GENERATED by scripts/gen_c_math_float.py from one text for the three",
            "families: edit the generator, not this file.",
            "",
            "  It stands alone, and %s includes it with the other parts, in"
            % name,
            "order: what it holds is described there.",
        ]
        guard_p = guard_of(part)
        own = "".join('#include "./%s"\n' % d for d in deps)
        mine = drop_includes(includes, opts[k].get("drop", ()))
        if own:
            own = "// the parts before this one whose names it uses\n" + own
        files[part] = (
            banner(part, textwrap.wrap(" ".join(l for l in lines_[:1]), 72)
                   + lines_[1:], PART_CREATED_AT.get(part, PART_CREATED),
                   PART_REVISED.get(part, max(
                       PART_DATE, PART_CREATED_AT.get(part, PART_CREATED))),
                   tuple(t % {"header": name, "count": NUMBERS[len(spec)]}
                         for t in PART)) + "\n\n" + part_contents(piece) +
            "#ifndef %s\n#define %s 1\n\n" % (guard_p, guard_p) +
            mine + own + NO_CONTRACT_OPEN + lead + "\n\n" +
            piece.strip("\n") + "\n" + tail + NO_CONTRACT_CLOSE +
            "#endif  // %s\n" % guard_p)
    # the header of the name: its banner and contents, then the parts
    stop = head.index("\n#ifndef " + guard)
    top = head[:stop].rstrip("\n")
    top = re.sub(r"revised: \d{4}\.\d\d\.\d\d",
                 "revised: " + SPLIT_REVISED.get(name, SPLIT_DATE), top,
                 count=1)
    note = ("*   Its text is in %d parts, each a header that stands alone, "
            "included\n* below in order (S436)." % len(spec))
    # before the sections, which close the description (S474)
    assert top.count("\n*\n* HOW TO USE\n") == 1, name
    top = top.replace("\n*\n* HOW TO USE\n",
                      "\n*\n" + note + "\n*\n* HOW TO USE\n", 1)
    # the header's own sections count its parts as the split does
    prose = " ".join(" ".join(l[2:] for l in top.split("\n")
                              if l.startswith("* ")).split())
    assert ("its %s parts" % NUMBERS[len(spec)]) in prose, name
    width = max(len(p) for p, _, _ in spec) + 2
    listing = []
    for p, _, w in spec:
        rows = textwrap.wrap(w, 79 - width)
        listing.append(p.ljust(width) + rows[0])
        listing += [" " * width + r for r in rows[1:]]
    files[name] = (
        top + "\n\n/*\nTHE PARTS\n=========\n" + "\n".join(listing) +
        "\n*/\n\n#ifndef %s\n%s\n" % (guard, define) +
        "".join('#include "./%s"\n' % p for p, _, _ in spec) +
        "\n#endif  // %s\n" % guard)
    return files
