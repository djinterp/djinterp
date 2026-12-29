/*******************************************************************************
* djinterp [utility]                                         color_rgb_tests.hpp
*
*   Suite header for color_rgb.hpp.  This header supplies TWO types with
* deliberately different standing:
*
*     rgb    - a conversion-graph participant.  It carries a model_tag, so
*              is_color_model accepts it and color_convert will route through
*              it as the hub of the RGB-centred graph.
*     rgba   - a TRANSPORT type.  Same channels plus straight alpha, but NO
*              model_tag, so it is deliberately NOT a color model: alpha has
*              no meaning under a chromatic conversion, and the type system
*              is used to say so.
*
*   That distinction is the single most important thing this suite pins down,
* and the `traits` section exists for it.
*
*   Two faces, selected by DTEST_SPEC_MODE (see djinterp_testing.html S3).
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/util/color/color_rgb_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.19
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DECLARATIONS
    ------------
    1.  Construction (color_rgb_tests_construction.cpp)
    2.  Comparison (color_rgb_tests_comparison.cpp)
    3.  Type traits (color_rgb_tests_traits.cpp)
    4.  Alpha transport (color_rgb_tests_transport.cpp)
    5.  Interpolation (color_rgb_tests_interpolation.cpp)
2.  THE SPEC PROVIDER
    -----------------
*/

#ifndef DJINTERP_TESTS_COLOR_RGB_TESTS_
#define DJINTERP_TESTS_COLOR_RGB_TESTS_ 1

// std
#include <cstdio>       // std::printf
#include <limits>       // std::numeric_limits
#include <type_traits>  // std::is_same
// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#ifndef DTEST_SPEC_MODE
#include "../../../../../inc/djinterp/cpp/util/color/color_rgb.hpp"  // tested
#endif  // DTEST_SPEC_MODE
#ifdef DTEST_SPEC_MODE
#include "../../../../../inc/djinterp/modules/test/cpp/test_defaults.hpp"  // dt::DModuleSpec
#endif  // DTEST_SPEC_MODE


// ::djinterp::test must NAME a namespace in both faces before `dt` can alias
// it.  In spec mode test_defaults.hpp populates it; in normal mode nothing
// does - djinterp.hpp only defines the NS_TEST macro, and the color headers
// under test pull nothing from djinterp/test/.
NS_DJINTERP
NS_TEST
NS_END   // test
NS_END   // djinterp

NS_DJINTERP
NS_TESTING

// dt
//   namespace alias: the entities under test live in djinterp::test; declared
// unconditionally because the spec provider needs dt::DModuleSpec too.
namespace dt = ::djinterp::test;

// color_rgb_check
//   helper: reports a failed check with its expression and source location.
inline
bool
color_rgb_check(
    bool        _cond,
    const char* _expr,
    const char* _file,
    int         _line
)
{
    if (!_cond)
    {
        std::printf("    [FAIL] %s:%d: %s\n",
                    _file,
                    _line,
                    _expr);
    }

    return _cond;
}

// D_CR_CHECK
//   macro: evaluate once, report on failure, early-return false.  Variadic so
// a top-level comma inside a trait expression passes through whole.
#define D_CR_CHECK(...)                                                       \
    do                                                                        \
    {                                                                         \
        if (!::djinterp::testing::color_rgb_check(                            \
                (__VA_ARGS__), #__VA_ARGS__, __FILE__, __LINE__))             \
        {                                                                     \
            return false;                                                     \
        }                                                                     \
    }                                                                         \
    while (0)

#ifndef DTEST_SPEC_MODE   // ---- fixtures (normal mode only) ----------------

// cr_nan
//   helper: a quiet NaN of the channel scalar type.
inline
channel_t
cr_nan()
{
    return std::numeric_limits<channel_t>::quiet_NaN();
}

// cr_rgb_same
//   helper: exact channel-wise comparison of an rgb against three raw values,
// used where operator== is itself under test and must not be the oracle.
inline
bool
cr_rgb_same(
    const DRgb& _col,
    channel_t  _r,
    channel_t  _g,
    channel_t  _b
)
{
    return ( (_col.r == _r)  &&
             (_col.g == _g)  &&
             (_col.b == _b) );
}

// cr_rgba_same
//   helper: exact channel-wise comparison of an rgba against four raw values.
inline
bool
cr_rgba_same(
    const DRgba& _col,
    channel_t   _r,
    channel_t   _g,
    channel_t   _b,
    channel_t   _a
)
{
    return ( (_col.r == _r)  &&
             (_col.g == _g)  &&
             (_col.b == _b)  &&
             (_col.a == _a) );
}

// cr_has_model_tag
//   helper: detects whether a type publishes a nested model_tag.  That single
// nested type is the whole basis on which is_color_model admits or excludes a
// type, so detecting it directly lets the traits section show WHY rgba is
// rejected rather than merely THAT it is.
template<typename T,
         typename = void>
struct cr_has_model_tag : std::false_type
{};

template<typename T>
struct cr_has_model_tag<T, void_t<typename T::model_tag> > : std::true_type
{};

#endif  // !DTEST_SPEC_MODE  (fixtures)


//==============================================================================
// 1.  DECLARATIONS
//==============================================================================
// visible in both modes.

// 1.1    Construction (color_rgb_tests_construction.cpp)
//------------------------------------------------------------------------------
bool
tests_color_rgb_default_is_zeroed();

bool
tests_color_rgb_parameterized_stores_channels_verbatim();

bool
tests_color_rgb_copy_and_assignment();

bool
tests_color_rgb_construction_is_constexpr();

bool
tests_color_rgb_layout_is_flat();

bool
tests_color_rgba_default_is_zeroed();

bool
tests_color_rgba_parameterized_stores_channels_verbatim();

bool
tests_color_rgba_from_rgb_and_alpha();

bool
tests_color_rgba_copy_and_assignment();

bool
tests_color_rgba_construction_is_constexpr();

bool
tests_color_rgba_layout_is_flat();

// 1.2    Comparison (color_rgb_tests_comparison.cpp)
//------------------------------------------------------------------------------
bool
tests_color_rgb_equality_is_reflexive();

bool
tests_color_rgb_equality_detects_each_channel();

bool
tests_color_rgb_equality_is_symmetric();

bool
tests_color_rgb_inequality_is_declared_not_rewritten();

bool
tests_color_rgb_equality_signed_zero_and_nan();

bool
tests_color_rgb_equality_is_constexpr();

bool
tests_color_rgba_equality_includes_alpha();

bool
tests_color_rgba_inequality_is_declared_not_rewritten();

bool
tests_color_rgba_equality_is_constexpr();

bool
tests_color_rgb_equality_accepts_the_c_struct();

// 1.3    Type traits (color_rgb_tests_traits.cpp)
//------------------------------------------------------------------------------
bool
tests_color_rgb_model_type_identity();

bool
tests_color_rgb_is_recognised_as_a_color_model();

bool
tests_color_rgba_is_not_a_color_model();

bool
tests_color_rgba_has_value_type_but_no_model_tag();

bool
tests_color_rgb_and_rgba_are_distinct_types();

bool
tests_color_rgb_detection_sees_through_cv_and_reference();

bool
tests_color_rgb_channel_type_is_the_common_scalar();

// 1.4    Alpha transport (color_rgb_tests_transport.cpp)
//------------------------------------------------------------------------------
bool
tests_color_rgba_to_rgb_drops_alpha();

bool
tests_color_rgba_to_rgb_preserves_color_channels();

bool
tests_color_rgba_to_rgb_is_constexpr();

bool
tests_color_rgba_round_trips_through_rgb();

bool
tests_color_rgba_alpha_is_independent_of_color();

bool
tests_color_rgba_to_rgb_ignores_the_alpha_value();

// 1.5    Interpolation (color_rgb_tests_interpolation.cpp)
//------------------------------------------------------------------------------
bool
tests_color_rgb_lerp_reaches_its_endpoints();

bool
tests_color_rgb_lerp_is_linear_per_channel();

bool
tests_color_rgb_lerp_does_not_clamp();

bool
tests_color_rgb_lerp_matches_the_c_kernel();

bool
tests_color_rgba_lerp_includes_alpha();

bool
tests_color_rgba_lerp_returns_rgba();


//==============================================================================
// 2.  THE SPEC PROVIDER
//==============================================================================
// spec mode only.

#ifdef DTEST_SPEC_MODE

// color_rgb_spec
//   provider: the declarative description of this suite, one block per
// section translation unit.
inline
dt::DModuleSpec
color_rgb_spec()
{
    return dt::DModuleSpec{
        "color_rgb",
        "The RGB hub type and its alpha transport companion. `DRgb` is the "
        "centre of the conversion graph and carries a model_tag; `DRgba` "
        "carries the same channels plus straight alpha but deliberately has "
        "NO model_tag, so the type system refuses to treat it as a "
        "convertible color. Both are flat aggregates with exact channel "
        "equality and explicitly declared operator!=.",
        {
            dt::DBlockSpec{
                "construction",
                "The constructors of both types, including DRgba's "
                "composition from a DRgb plus an alpha, and the flat "
                "aggregate layout each guarantees.",
                {
                    { "tests_color_rgb_default_is_zeroed",
                      "the DRgb default constructor zeroes all three channels",
                      &tests_color_rgb_default_is_zeroed },
                    { "tests_color_rgb_parameterized_stores_channels_verbatim",
                      "the DRgb channel constructor stores its arguments "
                      "unchanged and in order",
                      &tests_color_rgb_parameterized_stores_channels_verbatim },
                    { "tests_color_rgb_copy_and_assignment",
                      "DRgb copy construction and assignment reproduce every "
                      "channel, and copies are independent",
                      &tests_color_rgb_copy_and_assignment },
                    { "tests_color_rgb_construction_is_constexpr",
                      "both DRgb constructors are usable in a constant "
                      "expression",
                      &tests_color_rgb_construction_is_constexpr },
                    { "tests_color_rgb_layout_is_flat",
                      "DRgb is a standard-layout, trivially copyable aggregate "
                      "of exactly three channels with no hidden state",
                      &tests_color_rgb_layout_is_flat },
                    { "tests_color_rgba_default_is_zeroed",
                      "the DRgba default constructor zeroes colour AND alpha - "
                      "the default is fully transparent black, not opaque",
                      &tests_color_rgba_default_is_zeroed },
                    { "tests_color_rgba_parameterized_stores_channels_verbatim",
                      "the DRgba channel constructor stores all four arguments "
                      "unchanged and in order",
                      &tests_color_rgba_parameterized_stores_channels_verbatim
                    },
                    { "tests_color_rgba_from_rgb_and_alpha",
                      "the composing constructor takes a DRgb and an alpha "
                      "and copies the three colour channels across intact",
                      &tests_color_rgba_from_rgb_and_alpha },
                    { "tests_color_rgba_copy_and_assignment",
                      "DRgba copy construction and assignment reproduce every "
                      "channel including alpha",
                      &tests_color_rgba_copy_and_assignment },
                    { "tests_color_rgba_construction_is_constexpr",
                      "all three DRgba constructors are usable in a constant "
                      "expression",
                      &tests_color_rgba_construction_is_constexpr },
                    { "tests_color_rgba_layout_is_flat",
                      "DRgba is a standard-layout, trivially copyable "
                      "aggregate of exactly four channels",
                      &tests_color_rgba_layout_is_flat },
                }
            },
            dt::DBlockSpec{
                "comparison",
                "Exact channel equality on both types, the explicitly "
                "declared operator!= (this header does not rely on the C++20 "
                "rewrite), and alpha's participation in DRgba comparison.",
                {
                    { "tests_color_rgb_equality_is_reflexive",
                      "a DRgb equals itself and equals a separately built "
                      "copy",
                      &tests_color_rgb_equality_is_reflexive },
                    { "tests_color_rgb_equality_detects_each_channel",
                      "changing red, green or blue alone breaks equality",
                      &tests_color_rgb_equality_detects_each_channel },
                    { "tests_color_rgb_equality_is_symmetric",
                      "the comparison gives the same verdict in either operand "
                      "order",
                      &tests_color_rgb_equality_is_symmetric },
                    { "tests_color_rgb_inequality_is_declared_not_rewritten",
                      "operator!= is declared outright and agrees with the "
                      "negation of operator==, so != works below C++20 too",
                      &tests_color_rgb_inequality_is_declared_not_rewritten },
                    { "tests_color_rgb_equality_signed_zero_and_nan",
                      "negative zero equals positive zero, and a NaN channel "
                      "makes the value unequal to itself",
                      &tests_color_rgb_equality_signed_zero_and_nan },
                    { "tests_color_rgb_equality_is_constexpr",
                      "DRgb operator== and operator!= are usable in a constant "
                      "expression",
                      &tests_color_rgb_equality_is_constexpr },
                    { "tests_color_rgba_equality_includes_alpha",
                      "two DRgba values with identical colour but different "
                      "alpha compare unequal - alpha is a full participant",
                      &tests_color_rgba_equality_includes_alpha },
                    { "tests_color_rgba_inequality_is_declared_not_rewritten",
                      "DRgba operator!= is declared outright and agrees with "
                      "the negation of operator==",
                      &tests_color_rgba_inequality_is_declared_not_rewritten },
                    { "tests_color_rgba_equality_is_constexpr",
                      "DRgba operator== and operator!= are usable in a "
                      "constant expression",
                      &tests_color_rgba_equality_is_constexpr },
                    { "tests_color_rgb_equality_accepts_the_c_struct",
                      "== and != accept the C struct on either side, for DRgb "
                      "and DRgba, at every level",
                      &tests_color_rgb_equality_accepts_the_c_struct },
                }
            },
            dt::DBlockSpec{
                "traits",
                "The type-level distinction between a conversion-graph "
                "participant and a transport type. This is the section that "
                "pins down WHY DRgba is not a color model.",
                {
                    { "tests_color_rgb_model_type_identity",
                      "DRgb::model_tag is rgb_tag and DRgb::value_type is "
                      "channel_t",
                      &tests_color_rgb_model_type_identity },
                    { "tests_color_rgb_is_recognised_as_a_color_model",
                      "is_color_model accepts DRgb and reports the "
                      "integral_constant shape a trait is expected to have",
                      &tests_color_rgb_is_recognised_as_a_color_model },
                    { "tests_color_rgba_is_not_a_color_model",
                      "is_color_model REJECTS DRgba, and keeps rejecting it "
                      "through every cv-ref qualification - alpha has no "
                      "meaning under a chromatic conversion",
                      &tests_color_rgba_is_not_a_color_model },
                    { "tests_color_rgba_has_value_type_but_no_model_tag",
                      "DRgba still exposes value_type for generic channel "
                      "code, so the exclusion is specifically the missing "
                      "model_tag and not a lack of type information",
                      &tests_color_rgba_has_value_type_but_no_model_tag },
                    { "tests_color_rgb_and_rgba_are_distinct_types",
                      "neither type derives from or silently converts to the "
                      "other; going from DRgba to DRgb requires the explicit "
                      "to_rgb call",
                      &tests_color_rgb_and_rgba_are_distinct_types },
                    { "tests_color_rgb_detection_sees_through_cv_and_reference",
                      "is_color_model<DRgb> holds through const, volatile, "
                      "lvalue-reference and rvalue-reference qualification",
                      &tests_color_rgb_detection_sees_through_cv_and_reference
                    },
                    { "tests_color_rgb_channel_type_is_the_common_scalar",
                      "DRgb::value_type is the same channel_t the rest of the "
                      "color subframework uses, so channels interoperate "
                      "without conversion",
                      &tests_color_rgb_channel_type_is_the_common_scalar },
                }
            },
            dt::DBlockSpec{
                "transport",
                "DRgba's one and only bridge back to the conversion graph: "
                "to_rgb, which drops alpha explicitly rather than letting it "
                "leak silently into a chromatic computation.",
                {
                    { "tests_color_rgba_to_rgb_drops_alpha",
                      "to_rgb returns a DRgb, so alpha is discarded at a "
                      "visible call site and cannot leak into a conversion",
                      &tests_color_rgba_to_rgb_drops_alpha },
                    { "tests_color_rgba_to_rgb_preserves_color_channels",
                      "the three colour channels survive to_rgb bit-exact",
                      &tests_color_rgba_to_rgb_preserves_color_channels },
                    { "tests_color_rgba_to_rgb_is_constexpr",
                      "to_rgb is usable in a constant expression",
                      &tests_color_rgba_to_rgb_is_constexpr },
                    { "tests_color_rgba_round_trips_through_rgb",
                      "composing a DRgba from a DRgb and then calling to_rgb "
                      "recovers the original colour exactly, for any alpha",
                      &tests_color_rgba_round_trips_through_rgb },
                    { "tests_color_rgba_alpha_is_independent_of_color",
                      "writing alpha never disturbs the colour channels, and "
                      "vice versa - the channels are genuinely orthogonal",
                      &tests_color_rgba_alpha_is_independent_of_color },
                    { "tests_color_rgba_to_rgb_ignores_the_alpha_value",
                      "to_rgb performs no premultiplication: the colour is "
                      "returned unscaled even at zero alpha",
                      &tests_color_rgba_to_rgb_ignores_the_alpha_value },
                }
            },
            dt::DBlockSpec{
                "interpolation",
                "lerp on DRgb and on DRgba: the C kernel's straight line from "
                "one colour to another, per channel, alpha included, and "
                "unclamped.",
                {
                    { "tests_color_rgb_lerp_reaches_its_endpoints",
                      "t = 0 gives the first colour and t = 1 the second, "
                      "exactly",
                      &tests_color_rgb_lerp_reaches_its_endpoints },
                    { "tests_color_rgb_lerp_is_linear_per_channel",
                      "each channel moves on its own line, whichever way it "
                      "goes",
                      &tests_color_rgb_lerp_is_linear_per_channel },
                    { "tests_color_rgb_lerp_does_not_clamp",
                      "t outside [0, 1] extrapolates, and channels may leave "
                      "the unit range",
                      &tests_color_rgb_lerp_does_not_clamp },
                    { "tests_color_rgb_lerp_matches_the_c_kernel",
                      "the C++ lerp gives d_color_rgb_lerp's channels exactly",
                      &tests_color_rgb_lerp_matches_the_c_kernel },
                    { "tests_color_rgba_lerp_includes_alpha",
                      "alpha moves on the same line as the colour channels",
                      &tests_color_rgba_lerp_includes_alpha },
                    { "tests_color_rgba_lerp_returns_rgba",
                      "lerp keeps each overload's type: DRgba stays DRgba",
                      &tests_color_rgba_lerp_returns_rgba },
                }
            },
        }
    };
}

#endif  // DTEST_SPEC_MODE

NS_END   // testing
NS_END   // djinterp


#endif  // DJINTERP_TESTS_COLOR_RGB_TESTS_
