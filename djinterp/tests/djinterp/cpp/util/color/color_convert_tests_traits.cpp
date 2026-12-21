/*******************************************************************************
* djinterp [utility]                              color_convert_tests_traits.cpp
*
*   The color_convert suite, block "traits": which pairs are convertible, the
* trait's shape and _v form, qualifier stripping, the two argument orders,
* color_cast's deduction, and the C++20 concepts.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/util/color/color_convert_tests_traits.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.19
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./color_convert_tests.hpp"  // corresponding header
// std
#include <type_traits>  // std::is_same, std::integral_constant, std::true_type


NS_DJINTERP
NS_TESTING

/*
tests_color_convert_is_convertible_color_accepts_every_model_pair
  Verifies all forty-nine ordered pairs of the seven models are reported
  convertible, matching the reachability the crossmodel section establishes at
  run time.
  Tests the following:
  - each of the seven models is convertible to each of the seven models

*/
bool
tests_color_convert_is_convertible_color_accepts_every_model_pair()
{
    D_CX_CHECK((is_convertible_color<DRgb, DRgb>::value));
    D_CX_CHECK((is_convertible_color<DRgb, DHsl>::value));
    D_CX_CHECK((is_convertible_color<DRgb, DHsv>::value));
    D_CX_CHECK((is_convertible_color<DRgb, DCmyk>::value));
    D_CX_CHECK((is_convertible_color<DRgb, DYcbcr>::value));
    D_CX_CHECK((is_convertible_color<DRgb, DCieXyz>::value));
    D_CX_CHECK((is_convertible_color<DRgb, DCieLab>::value));

    D_CX_CHECK((is_convertible_color<DHsl, DRgb>::value));
    D_CX_CHECK((is_convertible_color<DHsl, DHsl>::value));
    D_CX_CHECK((is_convertible_color<DHsl, DHsv>::value));
    D_CX_CHECK((is_convertible_color<DHsl, DCmyk>::value));
    D_CX_CHECK((is_convertible_color<DHsl, DYcbcr>::value));
    D_CX_CHECK((is_convertible_color<DHsl, DCieXyz>::value));
    D_CX_CHECK((is_convertible_color<DHsl, DCieLab>::value));

    D_CX_CHECK((is_convertible_color<DHsv, DRgb>::value));
    D_CX_CHECK((is_convertible_color<DHsv, DHsl>::value));
    D_CX_CHECK((is_convertible_color<DHsv, DHsv>::value));
    D_CX_CHECK((is_convertible_color<DHsv, DCmyk>::value));
    D_CX_CHECK((is_convertible_color<DHsv, DYcbcr>::value));
    D_CX_CHECK((is_convertible_color<DHsv, DCieXyz>::value));
    D_CX_CHECK((is_convertible_color<DHsv, DCieLab>::value));

    D_CX_CHECK((is_convertible_color<DCmyk, DRgb>::value));
    D_CX_CHECK((is_convertible_color<DCmyk, DHsl>::value));
    D_CX_CHECK((is_convertible_color<DCmyk, DHsv>::value));
    D_CX_CHECK((is_convertible_color<DCmyk, DCmyk>::value));
    D_CX_CHECK((is_convertible_color<DCmyk, DYcbcr>::value));
    D_CX_CHECK((is_convertible_color<DCmyk, DCieXyz>::value));
    D_CX_CHECK((is_convertible_color<DCmyk, DCieLab>::value));

    D_CX_CHECK((is_convertible_color<DYcbcr, DRgb>::value));
    D_CX_CHECK((is_convertible_color<DYcbcr, DHsl>::value));
    D_CX_CHECK((is_convertible_color<DYcbcr, DHsv>::value));
    D_CX_CHECK((is_convertible_color<DYcbcr, DCmyk>::value));
    D_CX_CHECK((is_convertible_color<DYcbcr, DYcbcr>::value));
    D_CX_CHECK((is_convertible_color<DYcbcr, DCieXyz>::value));
    D_CX_CHECK((is_convertible_color<DYcbcr, DCieLab>::value));

    D_CX_CHECK((is_convertible_color<DCieXyz, DRgb>::value));
    D_CX_CHECK((is_convertible_color<DCieXyz, DHsl>::value));
    D_CX_CHECK((is_convertible_color<DCieXyz, DHsv>::value));
    D_CX_CHECK((is_convertible_color<DCieXyz, DCmyk>::value));
    D_CX_CHECK((is_convertible_color<DCieXyz, DYcbcr>::value));
    D_CX_CHECK((is_convertible_color<DCieXyz, DCieXyz>::value));
    D_CX_CHECK((is_convertible_color<DCieXyz, DCieLab>::value));

    D_CX_CHECK((is_convertible_color<DCieLab, DRgb>::value));
    D_CX_CHECK((is_convertible_color<DCieLab, DHsl>::value));
    D_CX_CHECK((is_convertible_color<DCieLab, DHsv>::value));
    D_CX_CHECK((is_convertible_color<DCieLab, DCmyk>::value));
    D_CX_CHECK((is_convertible_color<DCieLab, DYcbcr>::value));
    D_CX_CHECK((is_convertible_color<DCieLab, DCieXyz>::value));
    D_CX_CHECK((is_convertible_color<DCieLab, DCieLab>::value));

    return true;
}

/*
tests_color_convert_is_convertible_color_rejects_non_models
  Verifies types without a model_tag are rejected in either position.  The
  trait keys on nothing but that nested type, which is exactly how rgba - a
  transport type, not a colour model - is kept out of the graph.
  Tests the following:
  - rgba is rejected as source and as target
  - the bare kernel PODs are rejected, since the tag lives on the wrapper
  - unrelated types are rejected

*/
bool
tests_color_convert_is_convertible_color_rejects_non_models()
{
    D_CX_CHECK(!(is_convertible_color<DRgba, DRgb>::value));
    D_CX_CHECK(!(is_convertible_color<DRgb, DRgba>::value));
    D_CX_CHECK(!(is_convertible_color<DRgba, DRgba>::value));

    D_CX_CHECK(!(is_convertible_color<dj_color_hsl, DRgb>::value));
    D_CX_CHECK(!(is_convertible_color<DRgb, dj_color_hsl>::value));
    D_CX_CHECK(!(is_convertible_color<dj_color_cmyk, dj_color_hsv>::value));

    D_CX_CHECK(!(is_convertible_color<int, DRgb>::value));
    D_CX_CHECK(!(is_convertible_color<DRgb, void*>::value));
    D_CX_CHECK(!(is_convertible_color<channel_t, channel_t>::value));

    return true;
}

/*
tests_color_convert_is_convertible_color_v_matches_the_trait
  Verifies the _v shorthand agrees with the trait it abbreviates on every
  probe.
  Tests the following:
  - accepted and rejected pairs agree between the two spellings

*/
bool
tests_color_convert_is_convertible_color_v_matches_the_trait()
{
    D_CX_CHECK((is_convertible_color_v<DRgb, DHsl>)
               == (is_convertible_color<DRgb, DHsl>::value));
    D_CX_CHECK((is_convertible_color_v<DCieLab, DCmyk>)
               == (is_convertible_color<DCieLab, DCmyk>::value));
    D_CX_CHECK((is_convertible_color_v<DRgba, DRgb>)
               == (is_convertible_color<DRgba, DRgb>::value));
    D_CX_CHECK((is_convertible_color_v<int, DRgb>)
               == (is_convertible_color<int, DRgb>::value));

    D_CX_CHECK((is_convertible_color_v<DRgb, DHsl>));
    D_CX_CHECK(!(is_convertible_color_v<DRgba, DRgb>));

    return true;
}

/*
tests_color_convert_is_convertible_color_has_integral_constant_shape
  Verifies the trait is a std::integral_constant, as is_color_model is, so it
  has ::type and ::value_type, converts to bool, and composes with the
  standard library's traits.
  Tests the following:
  - a model pair derives from integral_constant<bool, true>; rgba from
    integral_constant<bool, false>
  - value_type is bool, and ::type is the integral_constant itself
  - an instance converts to bool in a constant expression
  - std::is_same<..., std::true_type> holds through ::type

*/
bool
tests_color_convert_is_convertible_color_has_integral_constant_shape()
{
    D_CX_CHECK((std::is_base_of<std::integral_constant<bool, true>,
                                is_convertible_color<DHsl, DCieLab> >::value));
    D_CX_CHECK((std::is_base_of<std::integral_constant<bool, false>,
                                is_convertible_color<DRgba, DRgb> >::value));

    D_CX_CHECK((std::is_same<is_convertible_color<DRgb, DCmyk>::value_type,
                             bool>::value));
    D_CX_CHECK((std::is_same<is_convertible_color<DRgb, DCmyk>::type,
                             std::true_type>::value));
    D_CX_CHECK((std::is_same<is_convertible_color<int, DRgb>::type,
                             std::false_type>::value));

    D_CONSTEXPR bool as_value = is_convertible_color<DYcbcr, DHsv>();

    D_CX_CHECK(as_value);
    D_CX_CHECK(!(is_convertible_color<DRgb, DRgba>()));

    return true;
}

/*
tests_color_convert_traits_strip_cv_and_reference
  Verifies the trait answers the same for a model however it is cv-ref
  qualified, because clean_t is applied before the tag is looked up.  Without
  this a perfectly ordinary `const hsl&` parameter would fail the check.
  Tests the following:
  - const, volatile, lvalue-reference and rvalue-reference spellings all
    report convertible
  - the stripping applies in both operand positions

*/
bool
tests_color_convert_traits_strip_cv_and_reference()
{
    D_CX_CHECK((is_convertible_color<const DRgb, DHsl>::value));
    D_CX_CHECK((is_convertible_color<DRgb&, DHsl>::value));
    D_CX_CHECK((is_convertible_color<const DRgb&, DHsl>::value));
    D_CX_CHECK((is_convertible_color<DRgb&&, DHsl>::value));

    D_CX_CHECK((is_convertible_color<DRgb, const DHsl>::value));
    D_CX_CHECK((is_convertible_color<DRgb, DHsl&>::value));
    D_CX_CHECK((is_convertible_color<DRgb, const DHsl&>::value));

    D_CX_CHECK((is_convertible_color<const DRgb&, const DHsl&>::value));

    // and stripping does not rescue a type that was never a model
    D_CX_CHECK(!(is_convertible_color<const DRgba&, const DRgb&>::value));

    return true;
}

/*
tests_color_convert_argument_order_differs_between_api_and_trait
  Verifies the ordering asymmetry head-on, so it is documented rather than
  discovered.  color_convert is TARGET-first, because it reads as a cast;
  is_convertible_color is SOURCE-first, because it reads as a question about a
  direction of travel.  The same conversion is therefore spelled with its two
  type arguments in opposite orders.
  Tests the following:
  - color_convert's FIRST parameter determines the return type
  - is_convertible_color's FIRST parameter is the source
  - both spellings of the one conversion agree that it is available

*/
bool
tests_color_convert_argument_order_differs_between_api_and_trait()
{
    const DRgb source(channel_t(1),
                      channel_t(0),
                      channel_t(0));

    // target first: the leading argument is what comes back
    D_CX_CHECK((std::is_same<decltype(color_convert<DHsl, DRgb>::apply(source)),
                             DHsl>::value));
    D_CX_CHECK((std::is_same<
                    decltype(color_convert<DCmyk, DRgb>::apply(source)),
                    DCmyk>::value));

    // source first: the leading argument is where we are coming from
    D_CX_CHECK((is_convertible_color<DRgb, DHsl>::value));

    // the same conversion, its arguments reversed between the two spellings
    const DHsl converted = color_convert<DHsl, DRgb>::apply(source);
    D_CX_CHECK(cx_near(converted.h,
                       channel_t(0)));
    D_CX_CHECK(cx_near(converted.s,
                       channel_t(1)));

    // color_cast follows the API order, naming only the target
    D_CX_CHECK((std::is_same<decltype(color_cast<DHsl>(source)), DHsl>::value));

    return true;
}

/*
tests_color_cast_deduces_the_source_type
  Verifies color_cast needs only the target named explicitly and agrees with
  the fully spelled-out call.
  Tests the following:
  - the deduced call and the explicit call produce identical results
  - the return type is the named target

*/
bool
tests_color_cast_deduces_the_source_type()
{
    const DRgb source(channel_t(0.25),
                      channel_t(0.5),
                      channel_t(0.75));

    const DHsl deduced = color_cast<DHsl>(source);
    const DHsl explicit_ = color_convert<DHsl, DRgb>::apply(source);

    D_CX_CHECK(deduced.h == explicit_.h);
    D_CX_CHECK(deduced.s == explicit_.s);
    D_CX_CHECK(deduced.l == explicit_.l);

    D_CX_CHECK((std::is_same<decltype(color_cast<DCieLab>(source)),
                             DCieLab>::value));

    return true;
}

/*
tests_color_cast_accepts_const_and_reference_sources
  Verifies const, reference and cv-qualified sources all convert, exercising
  the qualifier stripping the entry point performs before dispatching.
  Tests the following:
  - a const value, a reference and a const reference all convert identically
  - an rvalue source converts too

*/
bool
tests_color_cast_accepts_const_and_reference_sources()
{
    DRgb       mutable_source(channel_t(1),
                              channel_t(0),
                              channel_t(0));
    const DRgb const_source(channel_t(1),
                            channel_t(0),
                            channel_t(0));
    const DRgb& ref_source = const_source;

    const DHsl from_mutable = color_cast<DHsl>(mutable_source);
    const DHsl from_const  = color_cast<DHsl>(const_source);
    const DHsl from_ref    = color_cast<DHsl>(ref_source);
    const DHsl from_rvalue =
        color_cast<DHsl>(DRgb(channel_t(1),
                              channel_t(0),
                              channel_t(0)));

    D_CX_CHECK(from_mutable == from_const);
    D_CX_CHECK(from_const == from_ref);
    D_CX_CHECK(from_ref == from_rvalue);

    D_CX_CHECK(cx_near(from_const.h,
                       channel_t(0)));
    D_CX_CHECK(cx_near(from_const.s,
                       channel_t(1)));

    return true;
}

/*
tests_color_convert_concepts_agree_with_the_traits
  Verifies the C++20 concepts accept exactly what the underlying traits
  accept, so constraining a template on the concept and testing the trait are
  interchangeable.  The body is gated on the language level; below C++20 the
  concepts do not exist and the traits alone are checked.
  Tests the following:
  - color_model_type agrees with is_color_model_v
  - convertible_color_type agrees with is_convertible_color_v
  - rgba is refused by both concepts, as it is by both traits

*/
bool
tests_color_convert_concepts_agree_with_the_traits()
{
#if D_ENV_LANG_IS_CPP20_OR_HIGHER
    D_CX_CHECK(color_model_type<DRgb>);
    D_CX_CHECK(color_model_type<DCieLab>);
    D_CX_CHECK(!color_model_type<DRgba>);
    D_CX_CHECK(!color_model_type<int>);

    D_CX_CHECK(color_model_type<DRgb> == is_color_model_v<DRgb>);
    D_CX_CHECK(color_model_type<DRgba> == is_color_model_v<DRgba>);

    D_CX_CHECK((convertible_color_type<DRgb, DHsl>));
    D_CX_CHECK((convertible_color_type<DCieLab, DCmyk>));
    D_CX_CHECK(!(convertible_color_type<DRgba, DHsl>));

    D_CX_CHECK((convertible_color_type<DRgb, DHsl>)
               == (is_convertible_color_v<DRgb, DHsl>));
    D_CX_CHECK((convertible_color_type<DRgba, DHsl>)
               == (is_convertible_color_v<DRgba, DHsl>));
#else
    // below C++20 only the traits exist; check them so the test still has
    // content at every language level
    D_CX_CHECK(is_color_model<DRgb>::value);
    D_CX_CHECK(!is_color_model<DRgba>::value);
    D_CX_CHECK((is_convertible_color<DRgb, DHsl>::value));
#endif

    return true;
}

NS_END
NS_END
