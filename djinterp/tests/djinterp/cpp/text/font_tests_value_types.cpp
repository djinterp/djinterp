/*******************************************************************************
* djinterp [text]                                     font_tests_value_types.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/text/font_tests_value_types.cpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.07.25
*                                                            revised: 2026.12.21
*******************************************************************************/
// djinterp [test]  font_tests_value_types.cpp
//   Sections 3-6: the plain value types - DFontColor, the OpenType tag
// packing, DOpentypeFeature, DVariableAxis, and DFontFamilyInfo.

#include "./font_tests.hpp"  // corresponding header
// std
#include <cstddef>      // std::size_t
#include <string>       // std::string
#include <type_traits>  // std::is_same, std::integral_constant, std::void_t
#include <utility>      // std::declval


NS_DJINTERP
NS_TESTING

// NOTE ON `!=`
//   DFontColor declares operator== and nothing else.  Under C++20 the
// compiler rewrites `a != b` as `!(a == b)`, but under C++17 it does NOT -
// so this suite always spells inequality as !(a == b).  That keeps the
// tests compiling on both faces AND documents the asymmetry, which is a
// real constraint on callers, not a stylistic quirk.

/*
tests_font_color_defaults
  Tests the following:
  - r, g, b default to 0
  - a defaults to 255 (opaque), NOT 0 - a value-initialised DFontColor is a
    visible black, not an invisible one

*/
bool
tests_font_color_defaults()
{
    const DFontColor c;

    D_FT_CHECK(c.r == 0u);
    D_FT_CHECK(c.g == 0u);
    D_FT_CHECK(c.b == 0u);
    D_FT_CHECK(c.a == 255u);

    // and the same through value-initialisation
    const DFontColor v {};

    D_FT_CHECK(v.a == 255u);

    return true;
}

/*
tests_font_color_aggregate_init
  Tests the following:
  - DFontColor is an aggregate, so brace-init fills the channels in order
  - a partial brace-init leaves the REMAINING members at their default,
    which for `a` means 255 rather than 0

*/
bool
tests_font_color_aggregate_init()
{
    D_FT_CHECK(std::is_aggregate<DFontColor>::value);

    const DFontColor full { 10u, 20u, 30u, 40u };

    D_FT_CHECK(full.r == 10u);
    D_FT_CHECK(full.g == 20u);
    D_FT_CHECK(full.b == 30u);
    D_FT_CHECK(full.a == 40u);

    // partial init: alpha keeps its default member initialiser
    const DFontColor rgb_only { 1u, 2u, 3u };

    D_FT_CHECK(rgb_only.r == 1u);
    D_FT_CHECK(rgb_only.g == 2u);
    D_FT_CHECK(rgb_only.b == 3u);
    D_FT_CHECK(rgb_only.a == 255u);

    return true;
}

/*
tests_font_color_equality
  Tests the following:
  - two identically-filled colors compare equal
  - equality is reflexive
  - two default colors compare equal

*/
bool
tests_font_color_equality()
{
    const DFontColor a { 1u, 2u, 3u, 4u };
    const DFontColor b { 1u, 2u, 3u, 4u };

    D_FT_CHECK(a == b);
    D_FT_CHECK(b == a);
    D_FT_CHECK(a == a);

    const DFontColor d1;
    const DFontColor d2;

    D_FT_CHECK(d1 == d2);

    return true;
}

/*
tests_font_color_inequality_per_channel
  operator== ANDs all four channels; a bug that dropped one term would still
pass a test that only varied a single channel.  So vary each in turn.
  Tests the following:
  - a difference in r alone breaks equality
  - likewise g, b, and a - alpha included

*/
bool
tests_font_color_inequality_per_channel()
{
    const DFontColor base { 10u, 20u, 30u, 40u };

    const DFontColor diff_r { 11u, 20u, 30u, 40u };
    const DFontColor diff_g { 10u, 21u, 30u, 40u };
    const DFontColor diff_b { 10u, 20u, 31u, 40u };
    const DFontColor diff_a { 10u, 20u, 30u, 41u };

    D_FT_CHECK(!(base == diff_r));
    D_FT_CHECK(!(base == diff_g));
    D_FT_CHECK(!(base == diff_b));
    D_FT_CHECK(!(base == diff_a));

    return true;
}

/*
tests_font_color_equality_is_constexpr_and_noexcept
  Tests the following:
  - operator== folds in a constant expression
  - it is noexcept

*/
bool
tests_font_color_equality_is_constexpr_and_noexcept()
{
    constexpr DFontColor a { 1u, 2u, 3u, 4u };
    constexpr DFontColor b { 1u, 2u, 3u, 4u };
    constexpr DFontColor c { 9u, 2u, 3u, 4u };

    static_assert((a == b),
                  "font_color::operator== must be constexpr");
    static_assert(!(a == c),
                  "font_color::operator== must be constexpr");
    static_assert(noexcept(a == b),
                  "font_color::operator== must be noexcept");

    D_FT_CHECK(a == b);
    D_FT_CHECK(!(a == c));

    return true;
}

/*
tests_opentype_tag_is_uint32
  Tests the following:
  - DOpentypeTag is exactly uint32_t, so it drops into hb_tag_t /
    DWRITE_FONT_FEATURE_TAG / CTFontFeatureTag with a plain cast

*/
bool
tests_opentype_tag_is_uint32()
{
    static_assert(std::is_same<DOpentypeTag, uint32_t>::value,
                  "DOpentypeTag must be uint32_t");

    D_FT_CHECK(sizeof(DOpentypeTag) == 4u);
    D_FT_CHECK((std::is_same<DOpentypeTag, uint32_t>::value));

    return true;
}

/*
tests_ot_tag_packs_big_endian
  The on-disk OpenType layout is big-endian: the FIRST character lands in
the MOST significant byte.  Getting this backwards would produce tags that
look plausible and match nothing.
  Tests the following:
  - character 0 occupies bits 24..31, character 3 bits 0..7
  - each byte can be recovered by shifting back out

*/
bool
tests_ot_tag_packs_big_endian()
{
    const DOpentypeTag t = ot_tag("abcd");

    D_FT_CHECK(((t >> 24) & 0xFFu) == static_cast<DOpentypeTag>('a'));
    D_FT_CHECK(((t >> 16) & 0xFFu) == static_cast<DOpentypeTag>('b'));
    D_FT_CHECK(((t >>  8) & 0xFFu) == static_cast<DOpentypeTag>('c'));
    D_FT_CHECK(((t      ) & 0xFFu) == static_cast<DOpentypeTag>('d'));

    // the whole word, spelled out
    D_FT_CHECK(t == 0x61626364u);

    // and the reverse string must NOT collide with it
    D_FT_CHECK(ot_tag("dcba") != t);

    return true;
}

/*
tests_ot_tag_known_tags
  The real tags an adapter will actually pack.
  Tests the following:
  - liga / kern / smcp / ss01 / calt against their canonical words
  - four spaces packs to the all-space tag, not to zero

*/
bool
tests_ot_tag_known_tags()
{
    D_FT_CHECK(ot_tag("liga") == 0x6C696761u);
    D_FT_CHECK(ot_tag("kern") == 0x6B65726Eu);
    D_FT_CHECK(ot_tag("smcp") == 0x736D6370u);
    D_FT_CHECK(ot_tag("ss01") == 0x73733031u);
    D_FT_CHECK(ot_tag("calt") == 0x63616C74u);

    // the all-space tag is 0x20202020 - a real value, distinct from "unset"
    D_FT_CHECK(ot_tag("    ") == 0x20202020u);
    D_FT_CHECK(ot_tag("    ") != 0u);

    return true;
}

/*
tests_ot_tag_is_constexpr_and_noexcept
  Tags are meant to be baked at compile time: `ot_tag("liga")` should cost
nothing at run time.
  Tests the following:
  - ot_tag folds in a constant expression
  - it is usable as a non-type template argument
  - it is noexcept

*/
bool
tests_ot_tag_is_constexpr_and_noexcept()
{
    constexpr DOpentypeTag liga = ot_tag("liga");

    static_assert((liga == 0x6C696761u),
                  "ot_tag must fold at compile time");
    static_assert(noexcept(ot_tag("liga")),
                  "ot_tag must be noexcept");

    using probe = std::integral_constant<DOpentypeTag, ot_tag("kern")>;

    D_FT_CHECK(probe::value == 0x6B65726Eu);
    D_FT_CHECK(liga == 0x6C696761u);

    return true;
}

/*
tests_ot_tag_handles_high_bit_bytes
  ot_tag casts each character through `unsigned char` before widening.  On a
platform where `char` is signed - which is most of them - dropping that cast
would sign-extend any byte >= 0x80 and flood the high bits with ones.  This
is the test that would catch its removal.
  Tests the following:
  - a byte of 0xC3 in position 0 packs to 0xC3......, not 0xFFFFFFC3
  - a high byte in the LAST position does not bleed upward either

*/
bool
tests_ot_tag_handles_high_bit_bytes()
{
    constexpr char lead[5] =
    {
        static_cast<char>(0xC3), 'a', 'b', 'c', '\0'
    };

    constexpr DOpentypeTag t = ot_tag(lead);

    static_assert((t == 0xC3616263u),
                  "ot_tag must widen through unsigned char, not sign-extend");

    D_FT_CHECK(t == 0xC3616263u);

    constexpr char trail[5] =
    {
        'a', 'b', 'c', static_cast<char>(0xFF), '\0'
    };

    constexpr DOpentypeTag u = ot_tag(trail);

    static_assert((u == 0x616263FFu),
                  "a high trailing byte must not bleed into the upper bits");

    D_FT_CHECK(u == 0x616263FFu);

    return true;
}

/*
tests_ot_tag_takes
  Detects whether ot_tag accepts an argument of a type: an array of more than
five chars reaches the deleted overload, so the call is ill-formed.
*/
template<typename Type,
         typename = void>
struct tests_ot_tag_takes : std::false_type
{};

template<typename Type>
struct tests_ot_tag_takes<Type,
                          std::void_t<decltype(ot_tag(
                              std::declval<Type>()))>> : std::true_type
{};

/*
tests_ot_tag_pads_a_short_tag
  OpenType pads a tag shorter than four characters with spaces: "lao " is
Lao's script tag, and "cvt " a table's. ot_tag reads up to the end of what it
is given, and pads the rest, so ot_tag("lao") is that tag and reads nothing
past its literal.
  Tests the following:
  - a short literal packs as its space-padded form, the pad in the low bytes
  - the empty literal packs as four spaces
  - an array ends at its first '\0'
  - a pointer and a std::string are read to their ends, four at most
  - it folds at compile time
  - a literal of more than four characters does not compile; four does

*/
bool
tests_ot_tag_pads_a_short_tag()
{
    const DOpentypeTag padded = ot_tag("aa");

    D_FT_CHECK(padded == 0x61612020u);
    D_FT_CHECK(padded == ot_tag("aa  "));
    D_FT_CHECK(((padded      ) & 0xFFu) == 0x20u);
    D_FT_CHECK(((padded >>  8) & 0xFFu) == 0x20u);
    D_FT_CHECK(((padded >> 16) & 0xFFu) == static_cast<DOpentypeTag>('a'));
    D_FT_CHECK(((padded >> 24) & 0xFFu) == static_cast<DOpentypeTag>('a'));

    D_FT_CHECK(ot_tag("lao") == ot_tag("lao "));
    D_FT_CHECK(ot_tag("lao") == 0x6C616F20u);
    D_FT_CHECK(ot_tag("") == 0x20202020u);
    D_FT_CHECK(ot_tag("dlig") != ot_tag("dli"));

    constexpr char cut[5] =
    {
        'a', 'b', '\0', 'd', '\0'
    };

    D_FT_CHECK(ot_tag(cut) == ot_tag("ab"));

    const char*       cvt  = "cvt";
    const std::string kern = "kerning";

    D_FT_CHECK(ot_tag(cvt) == ot_tag("cvt "));
    D_FT_CHECK(ot_tag(kern) == ot_tag("kern"));

    static_assert((ot_tag("lao") == 0x6C616F20u),
                  "a short tag must pad at compile time");
    static_assert(tests_ot_tag_takes<const char (&)[5]>::value,
                  "a literal of four characters is a tag");
    static_assert(!tests_ot_tag_takes<const char (&)[6]>::value,
                  "a literal of five characters must not compile");

    return true;
}

/*
tests_ot_tag_distinct_tags_are_distinct_values
  The packing must be injective or two different features would collide in
the feature vector, and fn_set_opentype_feature would overwrite the wrong
entry.
  Tests the following:
  - a set of real tags are pairwise distinct
  - tags differing in ONE character differ in the packed word

*/
bool
tests_ot_tag_distinct_tags_are_distinct_values()
{
    const DOpentypeTag tags[] =
    {
        ot_tag("liga"), ot_tag("kern"), ot_tag("smcp"), ot_tag("ss01"),
        ot_tag("ss02"), ot_tag("calt"), ot_tag("dlig"), ot_tag("wght")
    };

    const std::size_t count = sizeof(tags) / sizeof(tags[0]);

    // pairwise distinct
    for (std::size_t i = 0; i < count; ++i)
    {
        for (std::size_t j = (i + 1u); j < count; ++j)
        {
            D_FT_CHECK(tags[i] != tags[j]);
        }
    }

    // a single-character difference is visible
    D_FT_CHECK(ot_tag("ss01") != ot_tag("ss02"));
    D_FT_CHECK(ot_tag("ss01") != ot_tag("ss11"));

    return true;
}

/*
tests_opentype_feature_defaults
  The default VALUE is 1, not 0: a default-constructed DOpentypeFeature is
an ENABLED feature.  Zero means disabled, so the defaults are chosen so that
`push_back({tag})` turns something on.
  Tests the following:
  - tag defaults to 0
  - value defaults to 1 (enabled), not 0

*/
bool
tests_opentype_feature_defaults()
{
    const DOpentypeFeature f;

    D_FT_CHECK(f.tag   == 0u);
    D_FT_CHECK(f.value == 1u);

    const DOpentypeFeature v {};

    D_FT_CHECK(v.value == 1u);

    return true;
}

/*
tests_opentype_feature_aggregate_init
  Tests the following:
  - the struct is an aggregate; {tag, value} fills in order
  - {tag} alone leaves value at its default of 1
  - an explicit 0 value is representable (a DISABLED entry)

*/
bool
tests_opentype_feature_aggregate_init()
{
    D_FT_CHECK(std::is_aggregate<DOpentypeFeature>::value);

    const DOpentypeFeature both { ot_tag("liga"), 3u };

    D_FT_CHECK(both.tag   == ot_tag("liga"));
    D_FT_CHECK(both.value == 3u);

    const DOpentypeFeature tag_only { ot_tag("kern") };

    D_FT_CHECK(tag_only.tag   == ot_tag("kern"));
    D_FT_CHECK(tag_only.value == 1u);

    const DOpentypeFeature disabled { ot_tag("liga"), 0u };

    D_FT_CHECK(disabled.value == 0u);

    return true;
}

/*
tests_variable_axis_defaults
  Unlike DOpentypeFeature, DVariableAxis defaults its value to 0.0f - an
axis is a coordinate, not a switch, so there is no "enabled" to default to.
  Tests the following:
  - tag defaults to 0
  - value defaults to 0.0f

*/
bool
tests_variable_axis_defaults()
{
    const DVariableAxis a;

    D_FT_CHECK(a.tag == 0u);
    D_FT_CHECK_NEAR(a.value,
                    0.0f);

    const DVariableAxis v {};

    D_FT_CHECK_NEAR(v.value,
                    0.0f);

    return true;
}

/*
tests_variable_axis_aggregate_init
  Tests the following:
  - the struct is an aggregate; {tag, value} fills in order
  - the value is a float and carries fractional coordinates
  - the registered axis tags pack as expected

*/
bool
tests_variable_axis_aggregate_init()
{
    D_FT_CHECK(std::is_aggregate<DVariableAxis>::value);

    const DVariableAxis wght { ot_tag("wght"), 650.0f };

    D_FT_CHECK(wght.tag == ot_tag("wght"));
    D_FT_CHECK_NEAR(wght.value,
                    650.0f);

    const DVariableAxis opsz { ot_tag("opsz"), 14.5f };

    D_FT_CHECK_NEAR(opsz.value,
                    14.5f);

    const DVariableAxis tag_only { ot_tag("wdth") };

    D_FT_CHECK_NEAR(tag_only.value,
                    0.0f);

    return true;
}

/*
tests_font_family_info_defaults
  The catalogue entry a font manager hands back.
  Tests the following:
  - the string members start empty
  - the three vectors start empty
  - is_scalable defaults to TRUE while the other three flags default to false
  - coverage_bits defaults to 0

*/
bool
tests_font_family_info_defaults()
{
    const DFontFamilyInfo info;

    D_FT_CHECK(info.family.empty());
    D_FT_CHECK(info.foundry.empty());
    D_FT_CHECK(info.styles.empty());
    D_FT_CHECK(info.fixed_sizes.empty());
    D_FT_CHECK(info.writing_systems.empty());

    D_FT_CHECK(info.is_scalable);       // the odd one out
    D_FT_CHECK(!info.is_monospace);
    D_FT_CHECK(!info.is_symbol);
    D_FT_CHECK(!info.is_variable);

    D_FT_CHECK(info.coverage_bits == 0u);

    return true;
}

/*
tests_font_family_info_scalable_is_the_odd_default
  Naming the asymmetry so nobody "tidies" it away: every other flag on
DFontFamilyInfo defaults false, but is_scalable defaults TRUE.  A
zero-initialised entry would otherwise claim to be a bitmap-only face.
  Tests the following:
  - is_scalable is the ONLY bool member that starts true
  - a default entry with an empty fixed_sizes list is consistent with the
    documented "empty => scalable" contract

*/
bool
tests_font_family_info_scalable_is_the_odd_default()
{
    const DFontFamilyInfo info;

    D_FT_CHECK(info.is_scalable);
    D_FT_CHECK(!info.is_monospace);
    D_FT_CHECK(!info.is_symbol);
    D_FT_CHECK(!info.is_variable);

    // the documented pairing: no fixed sizes means a scalable outline face
    D_FT_CHECK(info.fixed_sizes.empty());
    D_FT_CHECK(info.is_scalable);

    // a bitmap face is the deliberate opposite: fixed sizes, not scalable
    DFontFamilyInfo bitmap;
    bitmap.fixed_sizes = { 8.0f, 10.0f, 12.0f };
    bitmap.is_scalable = false;

    D_FT_CHECK(bitmap.fixed_sizes.size() == 3u);
    D_FT_CHECK(!bitmap.is_scalable);

    return true;
}

/*
tests_font_family_info_population
  Tests the following:
  - every member is writable and round-trips its value
  - the vectors hold their contents in insertion order

*/
bool
tests_font_family_info_population()
{
    DFontFamilyInfo info;

    info.family          = "Inter";
    info.styles          = { "Regular", "Bold", "Italic" };
    info.fixed_sizes     = { 9.0f, 12.0f };
    info.is_scalable     = true;
    info.is_monospace    = false;
    info.is_symbol       = false;
    info.is_variable     = true;
    info.writing_systems = { "Latin", "Cyrillic", "Greek" };
    info.foundry         = "Rasmus Andersson";
    info.coverage_bits   = 0xDEADBEEFu;

    D_FT_CHECK(info.family == "Inter");
    D_FT_CHECK(info.foundry == "Rasmus Andersson");

    D_FT_CHECK(info.styles.size() == 3u);
    D_FT_CHECK(info.styles[0] == "Regular");
    D_FT_CHECK(info.styles[1] == "Bold");
    D_FT_CHECK(info.styles[2] == "Italic");

    D_FT_CHECK(info.fixed_sizes.size() == 2u);
    D_FT_CHECK_NEAR(info.fixed_sizes[0],
                    9.0f);
    D_FT_CHECK_NEAR(info.fixed_sizes[1],
                    12.0f);

    D_FT_CHECK(info.writing_systems.size() == 3u);
    D_FT_CHECK(info.writing_systems[2] == "Greek");

    D_FT_CHECK(info.is_variable);
    D_FT_CHECK(info.coverage_bits == 0xDEADBEEFu);

    // copies are independent
    DFontFamilyInfo copy = info;
    copy.styles.push_back("Black");

    D_FT_CHECK(copy.styles.size() == 4u);
    D_FT_CHECK(info.styles.size() == 3u);

    return true;
}

NS_END  // testing
NS_END  // djinterp
