/*******************************************************************************
* djinterp [utility]                        color_cie_lab_tests_construction.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/util/color/color_cie_lab_tests_construction.cpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.09.21
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "./color_cie_lab_tests.hpp"  // corresponding header
// std
#include <type_traits>  // std::is_same, std::is_base_of


NS_DJINTERP
NS_TESTING

/*
tests_color_cie_xyz_default_is_zeroed
  Verifies the cie_xyz default constructor zeroes all three tristimulus
  values.
  Tests the following:
  - X, Y and Z are each exactly zero
  - the zeroed tristimulus is itself valid (the orthant is closed at zero)

*/
bool
tests_color_cie_xyz_default_is_zeroed()
{
    const DCieXyz v;

    D_CE_CHECK(ce_xyz_same(v,
                           channel_t(0),
                           channel_t(0),
                           channel_t(0)));
    D_CE_CHECK(v.x == channel_t(0));
    D_CE_CHECK(v.y == channel_t(0));
    D_CE_CHECK(v.z == channel_t(0));
    D_CE_CHECK(v.is_valid());

    return true;
}

/*
tests_color_cie_xyz_parameterized_stores_channels_verbatim
  Verifies the cie_xyz channel constructor stores its arguments unchanged,
  imposing no range policy of its own.
  Tests the following:
  - values land on the matching axis, in X, Y, Z order
  - a negative axis is stored as given rather than lifted to zero

*/
bool
tests_color_cie_xyz_parameterized_stores_channels_verbatim()
{
    const DCieXyz v(channel_t(0.95047),
                    channel_t(1),
                    channel_t(1.08883));

    D_CE_CHECK(ce_xyz_same(v,
                           channel_t(0.95047),
                           channel_t(1),
                           channel_t(1.08883)));

    // argument order is x, y, z - no two axes are transposed
    D_CE_CHECK(v.x != v.y);
    D_CE_CHECK(v.y != v.z);

    const DCieXyz negative(channel_t(-1),
                           channel_t(-2),
                           channel_t(-3));
    D_CE_CHECK(ce_xyz_same(negative,
                           channel_t(-1),
                           channel_t(-2),
                           channel_t(-3)));
    D_CE_CHECK(!negative.is_valid());

    return true;
}

/*
tests_color_cie_xyz_converting_constructor_wraps_pod
  Verifies a kernel-produced dj_color_xyz implicitly wraps into a cie_xyz with
  identical channels - the path every conversion result takes.
  Tests the following:
  - explicit construction from a POD copies all three axes
  - the conversion is implicit, and the wrapper slices back to the POD

*/
bool
tests_color_cie_xyz_converting_constructor_wraps_pod()
{
    const dj_color_xyz pod = d_color_xyz_make(channel_t(0.25),
                                              channel_t(0.5),
                                              channel_t(0.75));

    const DCieXyz direct(pod);
    D_CE_CHECK(ce_xyz_same(direct,
                           channel_t(0.25),
                           channel_t(0.5),
                           channel_t(0.75)));

    const DCieXyz implicit = pod;
    D_CE_CHECK(ce_xyz_same(implicit,
                           channel_t(0.25),
                           channel_t(0.5),
                           channel_t(0.75)));

    D_CE_CHECK((std::is_convertible<dj_color_xyz, DCieXyz>::value));

    const dj_color_xyz& sliced = direct;
    D_CE_CHECK(sliced.y == channel_t(0.5));
    D_CE_CHECK(d_color_xyz_is_valid(direct));

    return true;
}

/*
tests_color_cie_xyz_adds_no_state_to_the_pod
  Verifies cie_xyz derives publicly from dj_color_xyz and adds no members, so
  the wrapper is a pure ergonomics layer over the shared kernel type.
  Tests the following:
  - public derivation from the POD
  - identical size and alignment, standard layout preserved
  - trivially copyable and destructible, but not trivially default
    constructible

*/
bool
tests_color_cie_xyz_adds_no_state_to_the_pod()
{
    D_CE_CHECK((std::is_base_of<dj_color_xyz, DCieXyz>::value));
    D_CE_CHECK((std::is_convertible<DCieXyz*, dj_color_xyz*>::value));

    D_CE_CHECK(sizeof(DCieXyz) == sizeof(dj_color_xyz));
    D_CE_CHECK(sizeof(DCieXyz) == 3u * sizeof(channel_t));
    D_CE_CHECK(alignof(DCieXyz) == alignof(dj_color_xyz));

    D_CE_CHECK(std::is_standard_layout<DCieXyz>::value);
    D_CE_CHECK(std::is_trivially_copyable<DCieXyz>::value);
    D_CE_CHECK(std::is_trivially_destructible<DCieXyz>::value);
    D_CE_CHECK(!std::is_polymorphic<DCieXyz>::value);
    D_CE_CHECK(!std::is_trivially_default_constructible<DCieXyz>::value);

    return true;
}

/*
tests_color_cie_xyz_construction_is_constexpr
  Verifies every cie_xyz constructor is usable in a constant expression.
  Tests the following:
  - default, channel and POD-converting construction all evaluate at compile
    time, checked by static_assert on the resulting channels

*/
bool
tests_color_cie_xyz_construction_is_constexpr()
{
    D_CONSTEXPR DCieXyz zero;
    D_CONSTEXPR DCieXyz made(channel_t(0.25),
                             channel_t(0.5),
                             channel_t(0.75));
    D_CONSTEXPR DCieXyz wrapped(
        d_color_xyz_make(channel_t(1),
                         channel_t(2),
                         channel_t(3)));

    D_STATIC_ASSERT(zero.x == channel_t(0),
                    "default ctor must be constexpr");
    D_STATIC_ASSERT(made.y == channel_t(0.5),
                    "channel ctor must be constexpr");
    D_STATIC_ASSERT(wrapped.z == channel_t(3),
                    "POD ctor must be constexpr");

    D_CE_CHECK(zero.x == channel_t(0));
    D_CE_CHECK(made.y == channel_t(0.5));
    D_CE_CHECK(wrapped.z == channel_t(3));

    return true;
}

/*
tests_color_cie_xyz_model_type_identity
  Verifies the type identity that enrols cie_xyz in the conversion graph as
  the device-independent hub.
  Tests the following:
  - model_tag is cie_xyz_tag and derives from DColorModelTag
  - value_type is channel_t
  - is_color_model accepts cie_xyz through cv-ref qualifiers; the bare POD is
    not itself a model

*/
bool
tests_color_cie_xyz_model_type_identity()
{
    D_CE_CHECK((std::is_same<DCieXyz::model_tag, cie_xyz_tag>::value));
    D_CE_CHECK((std::is_base_of<DColorModelTag, DCieXyz::model_tag>::value));
    D_CE_CHECK((std::is_same<DCieXyz::value_type, channel_t>::value));

    D_CE_CHECK(is_color_model<DCieXyz>::value);
    D_CE_CHECK(is_color_model<const DCieXyz&>::value);
    D_CE_CHECK(is_color_model<DCieXyz&&>::value);

    D_CE_CHECK(!(is_color_model<dj_color_xyz>::value));

    return true;
}

/*
tests_color_cie_lab_default_is_zeroed
  Verifies the cie_lab default constructor zeroes L*, a* and b*.
  Tests the following:
  - all three axes are exactly zero
  - the zeroed value denotes black and is itself valid

*/
bool
tests_color_cie_lab_default_is_zeroed()
{
    const DCieLab v;

    D_CE_CHECK(ce_lab_same(v,
                           channel_t(0),
                           channel_t(0),
                           channel_t(0)));
    D_CE_CHECK(v.l == channel_t(0));
    D_CE_CHECK(v.a == channel_t(0));
    D_CE_CHECK(v.b == channel_t(0));
    D_CE_CHECK(v.is_valid());

    return true;
}

/*
tests_color_cie_lab_parameterized_stores_channels_verbatim
  Verifies the cie_lab channel constructor stores its arguments unchanged,
  including chroma far outside any displayable gamut.
  Tests the following:
  - values land on the matching axis, in L*, a*, b* order
  - out-of-range lightness and absurd chroma are both stored as given

*/
bool
tests_color_cie_lab_parameterized_stores_channels_verbatim()
{
    const DCieLab v(channel_t(53.2408),
                    channel_t(80.0925),
                    channel_t(67.2032));

    D_CE_CHECK(ce_lab_same(v,
                           channel_t(53.2408),
                           channel_t(80.0925),
                           channel_t(67.2032)));

    // argument order is l, a, b - no two axes are transposed
    D_CE_CHECK(v.l != v.a);
    D_CE_CHECK(v.a != v.b);

    const DCieLab wild(channel_t(-50),
                       channel_t(1000),
                       channel_t(-1000));
    D_CE_CHECK(ce_lab_same(wild,
                           channel_t(-50),
                           channel_t(1000),
                           channel_t(-1000)));

    return true;
}

/*
tests_color_cie_lab_converting_constructor_wraps_pod
  Verifies a kernel-produced dj_color_lab implicitly wraps into a cie_lab with
  identical channels - the path every conversion result takes.
  Tests the following:
  - explicit construction from a POD copies all three axes
  - the conversion is implicit, and the wrapper slices back to the POD

*/
bool
tests_color_cie_lab_converting_constructor_wraps_pod()
{
    const dj_color_lab pod = d_color_lab_make(channel_t(50),
                                              channel_t(25),
                                              channel_t(-25));

    const DCieLab direct(pod);
    D_CE_CHECK(ce_lab_same(direct,
                           channel_t(50),
                           channel_t(25),
                           channel_t(-25)));

    const DCieLab implicit = pod;
    D_CE_CHECK(ce_lab_same(implicit,
                           channel_t(50),
                           channel_t(25),
                           channel_t(-25)));

    D_CE_CHECK((std::is_convertible<dj_color_lab, DCieLab>::value));

    const dj_color_lab& sliced = direct;
    D_CE_CHECK(sliced.a == channel_t(25));
    D_CE_CHECK(d_color_lab_is_valid(direct));

    return true;
}

/*
tests_color_cie_lab_adds_no_state_to_the_pod
  Verifies cie_lab derives publicly from dj_color_lab and adds no members, so
  the wrapper is a pure ergonomics layer over the shared kernel type.
  Tests the following:
  - public derivation from the POD
  - identical size and alignment, standard layout preserved
  - trivially copyable and destructible, but not trivially default
    constructible

*/
bool
tests_color_cie_lab_adds_no_state_to_the_pod()
{
    D_CE_CHECK((std::is_base_of<dj_color_lab, DCieLab>::value));
    D_CE_CHECK((std::is_convertible<DCieLab*, dj_color_lab*>::value));

    D_CE_CHECK(sizeof(DCieLab) == sizeof(dj_color_lab));
    D_CE_CHECK(sizeof(DCieLab) == 3u * sizeof(channel_t));
    D_CE_CHECK(alignof(DCieLab) == alignof(dj_color_lab));

    D_CE_CHECK(std::is_standard_layout<DCieLab>::value);
    D_CE_CHECK(std::is_trivially_copyable<DCieLab>::value);
    D_CE_CHECK(std::is_trivially_destructible<DCieLab>::value);
    D_CE_CHECK(!std::is_polymorphic<DCieLab>::value);
    D_CE_CHECK(!std::is_trivially_default_constructible<DCieLab>::value);

    return true;
}

/*
tests_color_cie_lab_construction_is_constexpr
  Verifies every cie_lab constructor is usable in a constant expression.
  Tests the following:
  - default, channel and POD-converting construction all evaluate at compile
    time, checked by static_assert on the resulting channels

*/
bool
tests_color_cie_lab_construction_is_constexpr()
{
    D_CONSTEXPR DCieLab zero;
    D_CONSTEXPR DCieLab made(channel_t(50),
                             channel_t(25),
                             channel_t(-25));
    D_CONSTEXPR DCieLab wrapped(
        d_color_lab_make(channel_t(100),
                         channel_t(0),
                         channel_t(0)));

    D_STATIC_ASSERT(zero.l == channel_t(0),
                    "default ctor must be constexpr");
    D_STATIC_ASSERT(made.a == channel_t(25),
                    "channel ctor must be constexpr");
    D_STATIC_ASSERT(made.b == channel_t(-25),
                    "channel ctor must be constexpr");
    D_STATIC_ASSERT(wrapped.l == channel_t(100),
                    "POD ctor must be constexpr");

    D_CE_CHECK(zero.l == channel_t(0));
    D_CE_CHECK(made.a == channel_t(25));
    D_CE_CHECK(wrapped.l == channel_t(100));

    return true;
}

/*
tests_color_cie_lab_model_type_identity
  Verifies the type identity that enrols cie_lab in the conversion graph.
  Tests the following:
  - model_tag is cie_lab_tag and derives from DColorModelTag
  - value_type is channel_t
  - is_color_model accepts cie_lab through cv-ref qualifiers; the bare POD is
    not itself a model

*/
bool
tests_color_cie_lab_model_type_identity()
{
    D_CE_CHECK((std::is_same<DCieLab::model_tag, cie_lab_tag>::value));
    D_CE_CHECK((std::is_base_of<DColorModelTag, DCieLab::model_tag>::value));
    D_CE_CHECK((std::is_same<DCieLab::value_type, channel_t>::value));

    D_CE_CHECK(is_color_model<DCieLab>::value);
    D_CE_CHECK(is_color_model<const DCieLab&>::value);
    D_CE_CHECK(is_color_model<DCieLab&&>::value);

    D_CE_CHECK(!(is_color_model<dj_color_lab>::value));

    return true;
}

/*
tests_color_cie_models_are_distinct_types
  Verifies cie_xyz and cie_lab are unrelated types carrying different tags, so
  neither converts silently to the other despite their identical shape.  The
  two are connected only through the conversion graph.
  Tests the following:
  - the types are not the same and neither derives from the other
  - their model tags differ, though both derive from DColorModelTag
  - neither POD cross-converts into the other wrapper

*/
bool
tests_color_cie_models_are_distinct_types()
{
    D_CE_CHECK(!(std::is_same<DCieXyz, DCieLab>::value));
    D_CE_CHECK(!(std::is_base_of<DCieXyz, DCieLab>::value));
    D_CE_CHECK(!(std::is_base_of<DCieLab, DCieXyz>::value));

    D_CE_CHECK(!(std::is_same<DCieXyz::model_tag, DCieLab::model_tag>::value));
    D_CE_CHECK((std::is_base_of<DColorModelTag, DCieXyz::model_tag>::value));
    D_CE_CHECK((std::is_base_of<DColorModelTag, DCieLab::model_tag>::value));

    D_CE_CHECK(!(std::is_convertible<DCieXyz, DCieLab>::value));
    D_CE_CHECK(!(std::is_convertible<DCieLab, DCieXyz>::value));
    D_CE_CHECK(!(std::is_convertible<dj_color_xyz, DCieLab>::value));
    D_CE_CHECK(!(std::is_convertible<dj_color_lab, DCieXyz>::value));

    // both are nonetheless models, and identically shaped
    D_CE_CHECK(is_color_model<DCieXyz>::value);
    D_CE_CHECK(is_color_model<DCieLab>::value);
    D_CE_CHECK(sizeof(DCieXyz) == sizeof(DCieLab));

    return true;
}

NS_END
NS_END
