/*******************************************************************************
* djinterp [text]                                           font_tests_enums.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/text/font_tests_enums.cpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.07.25
*                                                            revised: 2026.12.21
*******************************************************************************/
// djinterp [test]  font_tests_enums.cpp
//   Section 2: DFontWeight, DFontSlant, DFontStretch, DFontSpacing,
// DFontSizeUnit.  These enums are wire values - they mirror OS/2
// usWeightClass and usWidthClass - so their numbers are a contract with
// every backend, not an internal detail.

#include "./font_tests.hpp"  // corresponding header
// std
#include <cstddef>      // std::size_t
#include <type_traits>  // std::is_same, std::is_same, std::is_convertible


NS_DJINTERP
NS_TESTING

/*
tests_font_weight_underlying_type
  Tests the following:
  - DFontWeight is backed by uint16_t (it must hold 950)
  - it is a scoped enum

*/
bool
tests_font_weight_underlying_type()
{
    static_assert(std::is_same<std::underlying_type<DFontWeight>::type,
                               uint16_t>::value,
                  "DFontWeight must be backed by uint16_t");

    D_FT_CHECK(std::is_enum<DFontWeight>::value);
    D_FT_CHECK(!std::is_convertible<DFontWeight,
               int>::value);

    return true;
}

/*
tests_font_weight_values
  The numbers ARE the OS/2 usWeightClass / CSS font-weight scale; a renderer
casts the enum straight through.
  Tests the following:
  - all ten symbolic weights against their standard numeric values
  - extra_black is 950, not 1000 (the OS/2 tail value)

*/
bool
tests_font_weight_values()
{
    D_FT_CHECK(weight_of(DFontWeight::thin)        == 100u);
    D_FT_CHECK(weight_of(DFontWeight::extra_light) == 200u);
    D_FT_CHECK(weight_of(DFontWeight::light)       == 300u);
    D_FT_CHECK(weight_of(DFontWeight::normal)      == 400u);
    D_FT_CHECK(weight_of(DFontWeight::medium)      == 500u);
    D_FT_CHECK(weight_of(DFontWeight::semi_bold)   == 600u);
    D_FT_CHECK(weight_of(DFontWeight::bold)        == 700u);
    D_FT_CHECK(weight_of(DFontWeight::extra_bold)  == 800u);
    D_FT_CHECK(weight_of(DFontWeight::black)       == 900u);
    D_FT_CHECK(weight_of(DFontWeight::extra_black) == 950u);

    return true;
}

/*
tests_font_weight_is_monotonic
  fn_is_bold compares numerically, so the scale must be strictly increasing
in declaration order or the comparison means nothing.
  Tests the following:
  - each weight is strictly greater than its predecessor
  - normal < semi_bold <= bold (the boundary fn_is_bold keys off)

*/
bool
tests_font_weight_is_monotonic()
{
    const uint16_t scale[] =
    {
        weight_of(
            DFontWeight::thin),        weight_of(DFontWeight::extra_light),
        weight_of(DFontWeight::light),       weight_of(DFontWeight::normal),
        weight_of(DFontWeight::medium),      weight_of(DFontWeight::semi_bold),
        weight_of(DFontWeight::bold),        weight_of(DFontWeight::extra_bold),
        weight_of(DFontWeight::black),       weight_of(DFontWeight::extra_black)
    };

    const std::size_t count = sizeof(scale) / sizeof(scale[0]);

    D_FT_CHECK(count == 10u);

    // strictly increasing
    for (std::size_t i = 1; i < count; ++i)
    {
        D_FT_CHECK(scale[i] > scale[i - 1u]);
    }

    D_FT_CHECK(weight_of(DFontWeight::normal) <
               weight_of(DFontWeight::semi_bold));
    D_FT_CHECK(weight_of(DFontWeight::semi_bold) <
               weight_of(DFontWeight::bold));

    return true;
}

/*
tests_font_slant_underlying_type
  Tests the following:
  - DFontSlant is backed by uint8_t
  - it is scoped (no implicit int conversion)

*/
bool
tests_font_slant_underlying_type()
{
    static_assert(std::is_same<std::underlying_type<DFontSlant>::type,
                               uint8_t>::value,
                  "font_slant must be backed by uint8_t");

    D_FT_CHECK(!std::is_convertible<DFontSlant,
               int>::value);

    return true;
}

/*
tests_font_slant_values
  Tests the following:
  - upright / italic / oblique are 0 / 1 / 2
  - upright is zero, so a zero-initialised slant is upright
  - the three are pairwise distinct

*/
bool
tests_font_slant_values()
{
    D_FT_CHECK(static_cast<uint8_t>(DFontSlant::upright) == 0u);
    D_FT_CHECK(static_cast<uint8_t>(DFontSlant::italic)  == 1u);
    D_FT_CHECK(static_cast<uint8_t>(DFontSlant::oblique) == 2u);

    D_FT_CHECK(DFontSlant::upright != DFontSlant::italic);
    D_FT_CHECK(DFontSlant::italic  != DFontSlant::oblique);
    D_FT_CHECK(DFontSlant::upright != DFontSlant::oblique);

    return true;
}

/*
tests_font_stretch_underlying_type
  Tests the following:
  - DFontStretch is backed by uint8_t

*/
bool
tests_font_stretch_underlying_type()
{
    static_assert(std::is_same<std::underlying_type<DFontStretch>::type,
                               uint8_t>::value,
                  "DFontStretch must be backed by uint8_t");

    D_FT_CHECK(!std::is_convertible<DFontStretch,
               int>::value);

    return true;
}

/*
tests_font_stretch_values
  The OS/2 usWidthClass range starts at 1, NOT 0 - so a zero-initialised
DFontStretch would be an invalid width class.  That is precisely why the
mixin default-initialises it to `normal` rather than leaving it {}.
  Tests the following:
  - ultra_condensed..ultra_expanded are 1..9
  - no member is 0

*/
bool
tests_font_stretch_values()
{
    D_FT_CHECK(static_cast<uint8_t>(DFontStretch::ultra_condensed) == 1u);
    D_FT_CHECK(static_cast<uint8_t>(DFontStretch::extra_condensed) == 2u);
    D_FT_CHECK(static_cast<uint8_t>(DFontStretch::condensed)       == 3u);
    D_FT_CHECK(static_cast<uint8_t>(DFontStretch::semi_condensed)  == 4u);
    D_FT_CHECK(static_cast<uint8_t>(DFontStretch::normal)          == 5u);
    D_FT_CHECK(static_cast<uint8_t>(DFontStretch::semi_expanded)   == 6u);
    D_FT_CHECK(static_cast<uint8_t>(DFontStretch::expanded)        == 7u);
    D_FT_CHECK(static_cast<uint8_t>(DFontStretch::extra_expanded)  == 8u);
    D_FT_CHECK(static_cast<uint8_t>(DFontStretch::ultra_expanded)  == 9u);

    // 1-based: zero is not a width class
    D_FT_CHECK(static_cast<uint8_t>(DFontStretch::ultra_condensed) != 0u);

    return true;
}

/*
tests_font_stretch_normal_is_the_midpoint
  Tests the following:
  - normal (5) sits exactly between ultra_condensed (1) and
    ultra_expanded (9)
  - the scale is strictly increasing

*/
bool
tests_font_stretch_normal_is_the_midpoint()
{
    const uint8_t lo  = static_cast<uint8_t>(
        DFontStretch::ultra_condensed);
    const uint8_t mid = static_cast<uint8_t>(DFontStretch::normal);
    const uint8_t hi  = static_cast<uint8_t>(
        DFontStretch::ultra_expanded);

    D_FT_CHECK((static_cast<unsigned>(lo) + static_cast<unsigned>(hi)) ==
               (2u * static_cast<unsigned>(mid)));

    const uint8_t scale[] =
    {
        static_cast<uint8_t>(DFontStretch::ultra_condensed),
        static_cast<uint8_t>(DFontStretch::extra_condensed),
        static_cast<uint8_t>(DFontStretch::condensed),
        static_cast<uint8_t>(DFontStretch::semi_condensed),
        static_cast<uint8_t>(DFontStretch::normal),
        static_cast<uint8_t>(DFontStretch::semi_expanded),
        static_cast<uint8_t>(DFontStretch::expanded),
        static_cast<uint8_t>(DFontStretch::extra_expanded),
        static_cast<uint8_t>(DFontStretch::ultra_expanded)
    };

    // strictly increasing
    for (std::size_t i = 1; i < 9u; ++i)
    {
        D_FT_CHECK(scale[i] > scale[i - 1u]);
    }

    return true;
}

/*
tests_font_spacing_underlying_type
  Tests the following:
  - DFontSpacing is backed by uint8_t

*/
bool
tests_font_spacing_underlying_type()
{
    static_assert(std::is_same<std::underlying_type<DFontSpacing>::type,
                               uint8_t>::value,
                  "font_spacing must be backed by uint8_t");

    D_FT_CHECK(!std::is_convertible<DFontSpacing,
               int>::value);

    return true;
}

/*
tests_font_spacing_values
  `any` is zero, which is what makes "don't care" the zero-initialised
default: the mixin's spacing member starts at DFontSpacing::any and an
adapter reading it will not filter.
  Tests the following:
  - any / proportional / monospace / dual_width / charcell are 0..4
  - any == 0

*/
bool
tests_font_spacing_values()
{
    D_FT_CHECK(static_cast<uint8_t>(DFontSpacing::any)          == 0u);
    D_FT_CHECK(static_cast<uint8_t>(DFontSpacing::proportional) == 1u);
    D_FT_CHECK(static_cast<uint8_t>(DFontSpacing::monospace)    == 2u);
    D_FT_CHECK(static_cast<uint8_t>(DFontSpacing::dual_width)   == 3u);
    D_FT_CHECK(static_cast<uint8_t>(DFontSpacing::charcell)     == 4u);

    return true;
}

/*
tests_font_size_unit_underlying_type
  Tests the following:
  - DFontSizeUnit is backed by uint8_t

*/
bool
tests_font_size_unit_underlying_type()
{
    static_assert(std::is_same<std::underlying_type<DFontSizeUnit>::type,
                               uint8_t>::value,
                  "font_size_unit must be backed by uint8_t");

    D_FT_CHECK(!std::is_convertible<DFontSizeUnit,
               int>::value);

    return true;
}

/*
tests_font_size_unit_values
  fn_convert_size switches over every one of these; the switch has no
default label, so a new unit added here without a case would be a silently
unconverted value.
  Tests the following:
  - points / pixels / em / percent / device_units are 0..4
  - points == 0, matching DFont<>'s size_unit default
  - all five are pairwise distinct

*/
bool
tests_font_size_unit_values()
{
    D_FT_CHECK(static_cast<uint8_t>(DFontSizeUnit::points)       == 0u);
    D_FT_CHECK(static_cast<uint8_t>(DFontSizeUnit::pixels)       == 1u);
    D_FT_CHECK(static_cast<uint8_t>(DFontSizeUnit::em)           == 2u);
    D_FT_CHECK(static_cast<uint8_t>(DFontSizeUnit::percent)      == 3u);
    D_FT_CHECK(static_cast<uint8_t>(DFontSizeUnit::device_units) == 4u);

    const DFontSizeUnit units[] =
    {
        DFontSizeUnit::points,  DFontSizeUnit::pixels,
        DFontSizeUnit::em,      DFontSizeUnit::percent,
        DFontSizeUnit::device_units
    };

    // pairwise distinct
    for (std::size_t i = 0; i < 5u; ++i)
    {
        for (std::size_t j = (i + 1u); j < 5u; ++j)
        {
            D_FT_CHECK(units[i] != units[j]);
        }
    }

    return true;
}

/*
tests_enums_are_scoped
  All five are `enum class`, so none of them decays to an integer.  That is
what stops a caller passing a raw 700 where a DFontWeight belongs.
  Tests the following:
  - none of the five converts implicitly to int
  - each is still explicitly castable to its underlying type

*/
bool
tests_enums_are_scoped()
{
    D_FT_CHECK(!std::is_convertible<DFontWeight,
               int>::value);
    D_FT_CHECK(!std::is_convertible<DFontSlant,
               int>::value);
    D_FT_CHECK(!std::is_convertible<DFontStretch,
               int>::value);
    D_FT_CHECK(!std::is_convertible<DFontSpacing,
               int>::value);
    D_FT_CHECK(!std::is_convertible<DFontSizeUnit,
               int>::value);

    // but the explicit cast is always available (adapters need it)
    D_FT_CHECK(static_cast<int>(DFontWeight::bold) == 700);
    D_FT_CHECK(static_cast<int>(DFontSlant::oblique) == 2);

    // DFontFeat, by contrast, is deliberately UNSCOPED
    D_FT_CHECK(std::is_convertible<DFontFeat,
               unsigned>::value);

    return true;
}

/*
tests_enum_defaults_match_the_model
  The enum values a default-constructed font actually lands on.
  Tests the following:
  - DFont<>::weight defaults to normal (400)
  - DFont<>::slant defaults to upright
  - DFont<>::size_unit defaults to points
  - the stretch mixin defaults to normal (5), NOT to a zero width class
  - the spacing mixin defaults to any (0)

*/
bool
tests_enum_defaults_match_the_model()
{
    const bare_font base;

    D_FT_CHECK(base.weight    == DFontWeight::normal);
    D_FT_CHECK(base.slant     == DFontSlant::upright);
    D_FT_CHECK(base.size_unit == DFontSizeUnit::points);

    const axes_font ax;

    D_FT_CHECK(ax.stretch == DFontStretch::normal);
    D_FT_CHECK(ax.spacing == DFontSpacing::any);

    // the stretch default is a VALID width class; zero-init would not be
    D_FT_CHECK(static_cast<uint8_t>(ax.stretch) == 5u);

    return true;
}

NS_END  // testing
NS_END  // djinterp
