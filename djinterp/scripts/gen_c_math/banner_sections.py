"""gen_c_math.banner_sections - the three sections the style guides ask of
every header's banner (ruled 2026.11.17), HOW TO USE, OPTIONS and
CONFIGURATION, for each header the script writes (chunk 62, S473's
alternative as the owner ruled it). common.banner adds them under the
description; a part of a split header (S436) takes PART's, naming its
header. A header with no entry here is refused, so that a new header must
say how it is used.

One module of scripts/gen_c_math_float.py, which runs them all; see it."""

NONE_RUN = "None: nothing in this header is chosen at run time."
FAMILY = ("Each name comes for each family, its tag last, _f, _dbl or "
          "_ldbl: d_math_sqrt_f, d_math_sqrt_dbl, d_math_sqrt_ldbl; in C++ the "
          "name without its tag, d_math_sqrt, is overloaded on the three.")
TWICE = ("None: nothing in this header is chosen at run time. Each function "
         "is one name, and which of its two bodies the name calls, the pure "
         "one, a constant expression, or the library one, on the C library, "
         "is chosen once for the whole program (CONFIGURATION).")
BUILD = ("it compiles as C, and as C++ from ISO strict C++98; its pure "
         "bodies and kernels are constant expressions from C++14 "
         "(the root's D_CONSTEXPR_CPP14_INLINE).")
KNOB = ("math_common.h's D_CFG_MATH_LIBRARY, which picks for the whole "
        "program the body each function's name calls: undefined, each as "
        "ruling 12 left it; 0, the pure ones, the same bits on every "
        "platform; 1, the C library's wherever it has the function; in C++ "
        "the pure one in a constant evaluation wherever the compiler can "
        "tell one. ")
LEVELS = ("None: no knob of its own changes it. The knob that reaches it "
          "is " + KNOB + BUILD[0].upper() + BUILD[1:])
# a header whose pure bodies end in the last phase (S816)
LAST = ("cfg_precision.h's D_CFG_MATH_LAST_PHASE, which says when a pure body "
        "works a value out again in 256 bits: where its pair leaves the "
        "nearer of two values in doubt, the default; never; or always")
SETTLED = ("None: no knob of its own changes it. Two knobs reach it: " + LAST +
           "; and " + KNOB + BUILD[0].upper() + BUILD[1:])
# a header whose functions have one body each, pure arithmetic
PURE = ("None: no knob of its own changes it. It compiles as C, and as C++ "
        "from ISO strict C++98; its functions are constant expressions from "
        "C++14 (the root's D_CONSTEXPR_CPP14_INLINE).")
# the polygon's and the ray's functions, each with an exact and a fast form
EXACTLY = ("D_CFG_MATH_GEOMETRY (cfg_geometry.h) picks which form a plain "
           "name calls: D_CFG_MATH_GEOMETRY_EXACT, the default, or "
           "D_CFG_MATH_GEOMETRY_FAST; both are there by name. One more knob "
           "reaches the _exact forms: cfg_precision.h's "
           "D_CFG_MATH_LAST_PHASE, which says when a sum is taken exactly: "
           "where a pair cannot tell, the default; never; or always. It "
           "compiles as C, and as C++ from ISO strict C++98; its functions "
           "are constant expressions from C++14 (the root's "
           "D_CONSTEXPR_CPP14_INLINE).")
WIDE = (" Where double is evaluated wider than double, a 32-bit x87, the "
        "double family's correctly rounded forms need -msse2 -mfpmath=sse "
        "(math_common.h's D_MATH_DBL_EVAL_WIDE).")
REFINE = ("One knob, D_CFG_MATH_MAT_REFINE_STEPS "
          "(modules/math/config/c/cfg_mat.h): how many steps the solve "
          "refines a solution, 10 by default, at least 1 (S407). The header "
          + BUILD[len("it "):])

SECTIONS = {
    "dd.h": (
        "Included by the double family's correctly rounded functions; a "
        "caller may include it from C or C++ for the pairs themselves: "
        "d_math_dd_two_sum and d_math_dd_two_product, the exact sum and "
        "product of two doubles, then d_math_dd_add, _sub, _mul, _div and "
        "_sqrt of pairs, d_math_dd_of to make one and d_math_dd_value to "
        "round one to a double.",
        NONE_RUN,
        "None: no knob of its own changes it. Every function is a constant "
        "expression from C++14. Its bounds need double evaluated in double: "
        "on a 32-bit x87, build with -msse2 -mfpmath=sse."),
    "self_test.h": (
        "Include it from C or C++ and call d_math_self_test() once, at "
        "start-up: it says whether this translation unit's build keeps the "
        "double family's guarantees. d_math_formulas_fuse() says whether "
        "the build fuses a multiply and an add, which changes the plain "
        "formulas' bits and the _fast forms', never the correctly rounded "
        "functions'.",
        "None: nothing in this header is chosen at run time. What it checks "
        "is fixed; what to do on a failure is the caller's.",
        "None: no knob of its own changes it. It checks the build it is "
        "compiled in, such flags as -ffast-math among what it can catch."),
    "float_order.h": (
        "Include it from C or C++. d_math_next_up_dbl and _next_down give a "
        "double's neighbours, d_math_steps_dbl the count of values between "
        "two and d_math_advance_dbl the value some steps away, with _f and "
        "_ld beside them; interval_float.h walks its intervals by them.",
        NONE_RUN,
        "None: no knob of its own changes it. It is pure arithmetic, a "
        "constant expression from C++14. It assumes subnormals: a build "
        "that flushes them to zero sees gaps the order does not know."),
    "interval_float.h": (
        "Include it from C or C++, or through the C++ interval templates "
        "with a floating-point value type; it includes its four parts. Make an interval with "
        "d_interval_make_dbl, its bounds, their openness and its step, then "
        "ask it what it contains and how it meets another, as interval.h's "
        "integer families do; _f and _ld beside it.",
        "None: nothing in this header is chosen at run time. An interval's "
        "bounds, openness and step are its arguments.",
        "None: no knob of its own changes it. Every kernel but formatting "
        "is a constant expression from C++14; it assumes subnormals, as "
        "float_order.h does."),
    "elementary.h": (
        "Include it from C or C++; it includes its six parts. "
        "d_math_sqrt_dbl, _asin, _acos, _sin and "
        "_cos each call their pure body, d_math_sqrt_c_dbl and its kin, "
        "which compute in pure arithmetic, or their library body, which "
        "calls the C library. " + FAMILY,
        TWICE,
        SETTLED + " A long double wider than the reduction by pi/2 was "
        "written for is refused at compile time."),
    "exponential.h": (
        "Include it from C or C++; it includes its seven parts. "
        "d_math_exp_dbl, _log, _exp2, _log2, _log10, _log1p and _expm1 each "
        "call their pure body, which computes in pure arithmetic, or their "
        "library body, which calls the C library, but for the double exp, "
        "exp2, log, log2, log10, log1p and expm1, whose library bodies are "
        "their pure ones, d_math_exp_c_dbl and the rest, correctly rounded, "
        "wherever double is evaluated in double (S478, S496, S618, S623, "
        "S628, S635); and "
        "d_math_exp_fast_dbl and "
        "d_math_log_fast_dbl give e^x within 0.511 of an ulp and log x "
        "within 0.53 of one, at the C library's time (S490, S500). "
        + FAMILY,
        "The body each name calls is chosen once for the whole program "
        "(CONFIGURATION); for double's exponential and logarithm the fast "
        "one is the caller's, by name. d_math_exp_fast_with_dbl "
        "and d_math_log_fast_with_dbl take the fast form's own formula or "
        "the C library's, as their argument, D_CFG_MATH_FAST_OWN or "
        "D_CFG_MATH_FAST_LIBRARY, names it at run time (S506); nothing "
        "else is chosen at run time.",
        "Three knobs (modules/math/config/c/cfg_exponential.h): "
        "D_CFG_MATH_EXP_FAST and D_CFG_MATH_LOG_FAST, whether "
        "d_math_exp_fast_dbl and d_math_log_fast_dbl are djinterp's own "
        "formulas, the default, or the C library's exp and log, and "
        "D_CFG_MATH_FAST, both at once (S505); " + LAST + "; and " + KNOB +
        "The header "
        + BUILD[len("it "):] + WIDE),
    "tangent.h": (
        "Include it from C or C++. d_math_tan_dbl, _atan and _atan2 each "
        "call their pure body, which computes in pure arithmetic, or their "
        "library body, which calls the C library. " + FAMILY,
        TWICE,
        SETTLED),
    "hyperbolic.h": (
        "Include it from C or C++. d_math_sinh_dbl, _cosh, _tanh, _asinh, "
        "_acosh and _atanh each call their pure body, which computes in "
        "pure arithmetic, or their library body, which calls the C "
        "library. " + FAMILY,
        TWICE,
        SETTLED),
    "power.h": (
        "Include it from C or C++; it includes its five parts. "
        "d_math_cbrt_dbl, _pow and _hypot each "
        "call their pure body, which computes in pure arithmetic, cbrt_c "
        "and hypot_c correctly rounded, or their library body, which calls "
        "the C library, but for the double pow, whose library body is its "
        "pure one, d_math_pow_c_dbl, correctly rounded, wherever double is "
        "evaluated in double (S640). " + FAMILY,
        TWICE,
        SETTLED),
    "remainder.h": (
        "Include it from C or C++. d_math_fmod_dbl, _remainder and _remquo "
        "each call their pure body or their library body, which calls the "
        "C library, and the two agree bit for bit. " + FAMILY,
        "None: nothing in this header is chosen at run time. The two bodies "
        "give the same bits, so which one the program's configuration picks "
        "changes nothing.",
        LEVELS),
    "nearest_integer.h": (
        "Include it from C or C++. d_math_floor_dbl, _ceil, _trunc and "
        "_round each call their pure body or their library body, which "
        "calls the C library, and the two agree bit for bit, a zero's sign "
        "included. " + FAMILY,
        "None: nothing in this header is chosen at run time. The two bodies "
        "give the same bits, so which one the program's configuration picks "
        "changes nothing.",
        LEVELS),
    "reduction_options.h": (
        "Include it from C or C++, or circular.h or reduction.h, which "
        "include it. Fill a struct dj_math_reduction_options_dbl and pass it "
        "to d_math_reduce_half_pi_with_dbl (reduction.h): options of 0 are "
        "the defaults, the automatic path and the pair; or name a path and "
        "a precision by cfg_circular.h's values, which this header "
        "includes.",
        "dj_math_reduction_options_dbl: path, one of "
        "D_CFG_MATH_REDUCE_PATH_AUTOMATIC, _PAYNE_HANEK and _FIXED, and "
        "precision, one of D_CFG_MATH_REDUCE_PRECISION_PAIR, _TRIPLE and "
        "_FIXED (S564). Any other value is the first of each.",
        "None: no knob of its own changes it. D_CFG_MATH_REDUCE_PATH "
        "(cfg_circular.h), the build's path, may be passed as the path. It "
        "compiles as C, and as C++ from ISO strict C++98."),
    "circular.h": (
        "Include it from C or C++; it includes its six parts. "
        "d_math_reduce_half_pi_dbl gives x's "
        "quadrant and its remainder by pi/2 as a dj_math_dd pair (dd.h); "
        "d_math_reduce_half_pi_cody_waite_dbl and "
        "d_math_reduce_half_pi_payne_hanek_dbl the same by one path alone, "
        "d_math_reduce_half_pi_fixed_dbl r in fixed point and as three "
        "doubles, a dj_math_reduction_dbl, and d_math_reduce_half_pi_with_dbl "
        "r by the path and precision a dj_math_reduction_options_dbl names "
        "(reduction_options.h); "
        "d_math_wrap_pi_dbl and d_math_wrap_two_pi_dbl give x's angle in "
        "[-pi, pi] and [0, 2 pi), d_math_wrap_180_dbl and d_math_wrap_360_dbl "
        "in (-180, 180] and [0, 360); d_math_sin_c_dbl and d_math_cos_c_dbl give "
        "sin x and cos x correctly rounded, d_math_sincos_c_dbl both from one "
        "reduction, and d_math_sin_dbl and d_math_cos_dbl are they; "
        "d_math_tan_c_dbl gives tan x correctly rounded, and d_math_tan_dbl is "
        "it (chunk 78). Double alone: the double family's work in 6a (S511, "
        "chunk 71); the float and long double sine and cosine stay in "
        "elementary.h, and the float and long double tangent in tangent.h, "
        "which includes this header for the double one.",
        "d_math_reduce_half_pi_with_dbl takes its path and precision at run "
        "time, by values of cfg_circular.h, whatever the knobs say (S564), "
        "in a dj_math_reduction_options_dbl, whose header, "
        "reduction_options.h, reduction.h includes. "
        "Elsewhere each function has one body, and its path is the build's "
        "(CONFIGURATION); the wraps', the sine's, the cosine's and the "
        "tangent's bits are the same at every setting. sin, cos and tan call "
        "sin_c, cos_c and tan_c (ruling 12) but where math_common.h's "
        "D_CFG_MATH_LIBRARY is 1, where they call the C library's.",
        "Four knobs of cfg_circular.h (S563): D_CFG_MATH_REDUCE_PATH, the "
        "automatic path by default, Cody and Waite's way below "
        "D_CFG_MATH_REDUCE_PAIR_LIMIT, 2^31, and Payne and Hanek's in doubles "
        "past it, the sine reducing in three parts below "
        "D_CFG_MATH_REDUCE_NEAR_LIMIT, 2^20, first; or Payne and Hanek's, or "
        "the fixed path, at every x; and D_CFG_MATH_SINCOS_FIRST_PHASE, 1, or "
        "0 for the sine's, cosine's and tangent's last phase alone (S587). It "
        "compiles as C, "
        "and as C++ from ISO strict C++98; its functions are constant "
        "expressions from C++14 (the root's D_CONSTEXPR_CPP14_INLINE). Where "
        "double is evaluated wider than double, a 32-bit x87, "
        "d_math_reduce_half_pi_dbl and its forms in doubles need -msse2 "
        "-mfpmath=sse, d_math_reduce_half_pi_fixed_dbl, the wraps and sin_c, "
        "cos_c and tan_c take their fixed path, which gives the same bits, "
        "and sin, cos and tan call the C library's (math_common.h's "
        "D_MATH_DBL_EVAL_WIDE)."),
    "big_float.h": (
        "Include it from C or C++: the headers that need it do. "
        "dj_internal_math_big_dbl is a value of 256 bits' precision and an "
        "exponent of its own; d_internal_math_big_of_dbl, _of_fixed and "
        "_of_limbs make one, _mul, _add, _sub, _div_small and _div combine "
        "two, each truncating, and _round gives the double nearest. Internal "
        "alone: stumpff.h's Stumpff functions and circular.h's tangent "
        "compute in it (chunks 77 and 78).",
        "None: nothing in this header is chosen at run time. Every "
        "operation is one way, on integers.",
        "None: no knob of its own changes it. It compiles as C, and as C++ "
        "from ISO strict C++98; its functions are constant expressions from "
        "C++14 (the root's D_CONSTEXPR_CPP14_INLINE), and give the same "
        "bits wherever they compile, the 32-bit x87 among them."),
    "big_functions.h": (
        "Include it from C or C++: the real functions' headers do. "
        "d_internal_math_settled_T takes a function's pair, which function "
        "it is and its arguments, and gives the value of the family: the "
        "pair rounded where it decides, and otherwise "
        "d_internal_math_big_value_ldbl's, rounded once by "
        "d_internal_math_big_rounded_T. Internal alone.",
        "None: nothing in this header is chosen at run time.",
        "D_CFG_MATH_LAST_PHASE (cfg_precision.h) says when a function is "
        "worked out in 256 bits: D_CFG_MATH_LAST_PHASE_NEEDED, the default, "
        "where its pair cannot tell which of two values is the nearer; "
        "D_CFG_MATH_LAST_PHASE_NEVER, the pair's rounding whatever it is; "
        "D_CFG_MATH_LAST_PHASE_ALWAYS, at every call. It compiles as C, and "
        "as C++ from ISO strict C++98; its functions are constant "
        "expressions from C++14 (the root's D_CONSTEXPR_CPP14_INLINE)."),
    "exact_sum.h": (
        "Include it from C or C++: geometry/plane.h and geometry/isect.h do. "
        "A sum begins as d_internal_math_sum_of_nothing(); while "
        "d_internal_math_sum_again says so, each of its terms is added by "
        "d_internal_math_sum_add_ldbl; then d_internal_math_sum_sign gives "
        "its sign, and d_internal_math_sum_quotient_T the quotient of two, "
        "rounded once. Internal alone.",
        "None: nothing in this header is chosen at run time.",
        "D_CFG_MATH_LAST_PHASE (cfg_precision.h) says when a sum is taken "
        "exactly: D_CFG_MATH_LAST_PHASE_NEEDED, the default, where a pair "
        "cannot tell its sign, or which of two values is the nearer; "
        "D_CFG_MATH_LAST_PHASE_NEVER, the pair's answer whatever it is; "
        "D_CFG_MATH_LAST_PHASE_ALWAYS, at every call. It compiles as C, and "
        "as C++ from ISO strict C++98; its functions are constant "
        "expressions from C++14 (the root's D_CONSTEXPR_CPP14_INLINE)."),
    "stumpff.h": (
        "Include it from C or C++. d_math_stumpff_dbl(k, z) gives the "
        "Stumpff function c_k(z) for 0 <= k <= 7, correctly rounded where its "
        "computation's bound decides; d_math_stumpff_each_dbl(z, n, c) gives "
        "c0 to c(n-1) at once, from one square root and one reduction, and "
        "returns n, or 0 where n is outside [1, 8]. Double alone: the double "
        "family's work in 6a, on circular.h's reduction (chunk 77).",
        "None: nothing in this header is chosen at run time. Every value is "
        "computed first in pairs of doubles and rounded where its bound "
        "allows, else in a big float of 256 bits and rounded once, the same "
        "bits either way.",
        "None: no knob of its own changes it. It compiles as C, and as C++ "
        "from ISO strict C++98; its functions are constant expressions from "
        "C++14 (math_common.h's D_CONSTEXPR_CPP14_INLINE). Where double is "
        "evaluated wider than double, a 32-bit x87, its functions need "
        "-msse2 -mfpmath=sse, as d_math_reduce_half_pi_dbl does "
        "(math_common.h's D_MATH_DBL_EVAL_WIDE)."),
    "scalar.h": (
        "Include it from C or C++. d_math_abs_dbl, _copysign and _is_finite, "
        "d_math_min_dbl and _max, IEEE 754-2019's minimum and maximum, "
        "d_math_min_num_dbl and _max_num, which pass a NaN over, "
        "d_math_clamp_dbl, d_math_lerp_dbl, and d_math_ldexp_dbl and _frexp; "
        "abs, copysign, is_finite, ldexp and frexp have two bodies, a "
        "pure one and a library one. " + FAMILY,
        "None: nothing in this header is chosen at run time. The body a "
        "name calls is chosen once for the program (CONFIGURATION), and "
        "both give the same bits.",
        "None: no knob of its own changes it. The knob that reaches it "
        "is " + KNOB + "It compiles as C, and as C++ "
        "from ISO strict C++98, where copysign's and is_finite's library "
        "bodies are their pure ones; every function but the library bodies "
        "is a constant expression from C++14 (the root's D_CONSTEXPR_CPP14_INLINE). "
        "It assumes subnormals, as float_order.h does."),
    "vector.h": (
        "Include it from C or C++; it includes its four parts. A vector "
        "is the caller's array and its count: d_vector_add_dbl, _dot, _cross, "
        "_norm, _normalize, _lerp and the rest, with _f and _ld beside "
        "them; linear_algebra/vector.hpp is its C++ face.",
        "None: nothing in this header is chosen at run time. Dot, cross and "
        "sum are compensated, and their _fast forms are the formulas as "
        "written, chosen by name (S404); a root is the pure one or the "
        "library one as the program's configuration picks.",
        LEVELS + WIDE),
    "matrix.h": (
        "Include it from C or C++; it includes its four parts. A matrix "
        "is the caller's row-major array: d_matrix_multiply_dbl, _transpose, "
        "_determinant, _inverse, _solve and the rest, with _f and _ld "
        "beside them; linear_algebra/matrix.hpp is its C++ face.",
        "None: nothing in this header is chosen at run time. The products, "
        "the trace and the solve have _fast forms, the formulas as written, "
        "chosen by name (S404, S406).",
        REFINE),
    "quaternion.h": (
        "Include it from C or C++; it includes its nine parts. A "
        "quaternion is the caller's array [x, y, z, w]: d_quaternion_multiply_dbl, "
        "_inverse, _from_axis_angle, _rotate, _slerp, _exp, _log and the "
        "rest, with _f and _ld beside them; quaternion.hpp is its C++ "
        "face.",
        "None: nothing in this header is chosen at run time. Each accurate "
        "operation has a _fast form, the formula as written, chosen by name "
        "(S405); a root or a sine is the pure one or the library one as the "
        "program's configuration picks.",
        SETTLED + WIDE),
    "coord.h": (
        "Include it from C or C++; it includes its seven parts. A point is "
        "the caller's array: d_coord_polar_from_cartesian_dbl and the other "
        "conversions, then each system's distances, norms and canonical "
        "forms, with _f and _ld beside them; in C++ "
        "d_coord_polar_from_cartesian_dbl and the rest are overloaded on the "
        "three, and the math/coordinate headers are its C++ faces.",
        "None: nothing in this header is chosen at run time. Each function "
        "that needs a root, a sine or an arc-tangent has a pure body and a "
        "library one, the program's configuration picking which its name "
        "calls, and in C++ an _auto form that from C++20 takes the pure one "
        "in a constant expression.",
        SETTLED),
    "isect.h": (
        "Include it from C or C++; it includes its five parts. "
        "d_isect_ray_aabb_dbl and d_isect_ray_triangle_dbl test a ray, its "
        "origin and direction 3-arrays, against a box or a triangle, with _f "
        "and _ld beside them, and each with a _fast form, the plain formula "
        "in the family's own arithmetic; geometry/ray.hpp is its C++ face.",
        NONE_RUN,
        EXACTLY),
    "plane.h": (
        "Include it from C or C++; it includes its five parts. "
        "d_plane_ray_crosses_dbl, d_plane_polygon_contains_dbl, "
        "_polygon_area and _polygon_centroid take a point as an (x, y) pair "
        "and a polygon's vertices interleaved, with _f and _ld beside them, "
        "and each with a _fast form, the plain formula in the family's own "
        "arithmetic; geometry/shape_2d.hpp's polygons are its C++ face.",
        NONE_RUN,
        EXACTLY),
    "decomp.h": (
        "Include it from C or C++; it includes its sixteen parts. Matrices "
        "are the caller's row-major arrays: d_decomp_lu_dbl, _cholesky, "
        "_qr, the substitutions, the SVD and the eigensolvers, with _f and "
        "_ld beside them; linear_algebra/decomposition.hpp, solve.hpp, "
        "svd.hpp and eigen.hpp are its C++ faces.",
        "The Jacobi kernels take a tolerance, and the general "
        "eigensolvers a step budget, as arguments; what takes a root has a "
        "pure body and a library one, the program's configuration picking "
        "which its name calls.",
        LEVELS),
    "complex_number.h": (
        "Include it from C or C++; it includes its seventeen parts. A complex "
        "number is struct dj_complex_dbl (and _f, _ld), the real part first: "
        "d_complex_add_dbl and the arithmetic, then C99's 22 functions, "
        "d_complex_exp_dbl, _log, _sqrt, _pow and the rest; complex.hpp is its "
        "C++ face. Where the C compiler has _Complex, its section 5 "
        "converts.",
        "None: nothing in this header is chosen at run time. The body each "
        "function's name calls, the pure one or the library one, is chosen "
        "once for the program (CONFIGURATION).",
        SETTLED + " Where float and double are evaluated wider, as on a "
        "32-bit x87, their exact steps are taken in long double "
        "(D_MATH_FLT_EVAL_WIDE, D_MATH_DBL_EVAL_WIDE)."),
    "complex_matrix.h": (
        "Include it from C or C++; it includes its ten parts. Matrices "
        "are the caller's row-major arrays of struct dj_complex_dbl (and _f, "
        "_ld): d_complex_matrix_lu_dbl, _determinant, _inverse, _solve, "
        "_hermitian_eigen and _eigen, with _f and _ld beside them; the "
        "linear-algebra faces' complex element types reach them.",
        "None: nothing in this header is chosen at run time. The product "
        "and the solve have _fast forms, the formulas as written, chosen by "
        "name (S410); the iterative kernels take a tolerance and a step "
        "budget as arguments.",
        REFINE),
}

# a part of a split header: its header's name and its count of parts
PART = (
    "Include %(header)s, which includes its %(count)s parts in order; or "
    "this part alone, which includes the parts before it whose names it "
    "uses.",
    "As %(header)s's, whose banner says.",
    "As %(header)s's, whose banner says.")
