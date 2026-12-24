/*******************************************************************************
* djinterp [text]                                                       font.hpp
*
* Abstract font model.
*   A framework-agnostic, OS-agnostic typography model. Defines the symbolic
* identity, axes, decorations, metrics, and variable-axis state a renderer or
* dialog needs to describe a font, with zero assumption about the underlying
* technology (FreeType, DirectWrite, CoreText, fontconfig, bitmap atlases,
* terminal SGR, SVG, ...).
*
*   The core type `DFont<Feat, ColorType>` is a compile-time configurable data
* aggregate. Capabilities that not every platform supports - underline,
* strikethrough, color, small caps, variable-font axes, OpenType feature tags -
* are gated behind feature-flag EBO mixins, one per capability. Disabled
* capabilities consume zero bytes (EBO folds the empty mixin into the outer
* struct).
*
*   Fundamental identity is always present:
*     - family name
*     - size (in a configurable unit)
*     - weight (symbolic + numeric)
*     - slant (upright / italic / oblique)
*
*   Everything else - underline, strikethrough, overline, small caps, stretch,
* letter spacing, line height, foreground color, background color, OpenType
* feature list, variable-axis values, language / script hint - is optional.
*
*   This module intentionally does not:
*     - open or enumerate files
*     - measure glyph advances or shape text
*     - touch the filesystem, GDI, FreeType, or any platform API
*     - prescribe a rendering pipeline
*
*   Backends map `DFont<>` onto their native representation; the font_traits
* module provides structural detection so adapters can branch with
* `if constexpr (has_underline_v<F>)`.
*
* HOW TO USE
* ----------
*   Name the capabilities a font needs as the first template argument, then set
* its fields directly or through the fn_* setters; a setter for a capability the
* font lacks does nothing:
*
*     DFont<ff_underline | ff_color> f;
*
*     fn_set_family(f, "Helvetica");
*     fn_set_size(f, 12.0f);
*     fn_set_bold(f, true);
*     fn_set_underline(f, true);
*
*   fn_convert_size converts a size between units.
*
* OPTIONS
* -------
*   The capabilities (Feat) and the color type (ColorType), template arguments;
* every field, at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/text/font.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.18
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FONT FEATURE FLAGS
    ------------------
2.  CORE ENUMS
    ----------
3.  COLOR TYPE
    ----------
4.  OPENTYPE FEATURE TAGS
    ---------------------
5.  VARIABLE-FONT AXIS
    ------------------
6.  FONT FAMILY INFO
    ----------------
7.  EBO MIXINS
    ----------
8.  FONT
    ----
9.  FREE FUNCTIONS
    --------------
    1.  Core setters
    2.  Decorations
    3.  Casing
    4.  Metrics overrides
    5.  Axes
    6.  Color / background
    7.  OpenType features
    8.  Variable-font axes
    9.  Script hint
    10. Backend handles
    11. Size conversion
10. FONT TRAITS
    -----------
    1.  Expression detectors
    2.  Individual capability traits
    3.  Composite traits
    4.  SFINAE helpers
11. FONT CONCEPTS
    -------------
    1.  Core identity concepts
    2.  Decoration and casing concepts
    3.  Metrics, axes, and color concepts
    4.  OpenType, script, and backend concepts
    5.  Composite profile concepts
*/

#ifndef DJINTERP_TEXT_FONT_HPP
#define DJINTERP_TEXT_FONT_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <string>       // std::string
#include <string_view>  // std::string_view
#include <type_traits>  // std::enable_if, std::enable_if_t
#include <utility>      // std::move, std::declval
#include <vector>       // std::vector
// djinterp
#include "../djinterp.hpp"              // framework root
#include "../meta/type_traits.hpp"  // is_detected<> (used by the font traits)
#include "../util/color/color_rgb.hpp"  // native rgb (default font color type)
// re_std
#include "../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint8_t,
                                                    // uint16_t, uint32_t


NS_DJINTERP


//==============================================================================
// 1.  FONT FEATURE FLAGS
//==============================================================================
//   Each flag gates a data member or mixin in `DFont<Feat>`. A flag
// costs nothing when disabled (empty base optimization folds the
// corresponding mixin into the outer type).
//
//   Rationale for the partitions:
//     - "core" (always present): family, size, weight, slant
//     - "decorations": underline, strikethrough, overline - commonly
//       absent on terminals and low-level glyph pipelines
//     - "casing": small caps, all caps, subscript, superscript
//     - "metrics overrides": letter_spacing, line_height
//     - "stretch + spacing axes": horizontal width, monospace hint
//     - "color": foreground RGBA (parameterised color type)
//     - "background": a distinct background-fill color
//     - "opentype_features": fourcc-tagged feature list (e.g. "liga")
//     - "variable": variable-font axis list (wght, wdth, slnt, ital, ...)
//     - "script_hint": language / script tag (for shaping selection)
//     - "backend_handles": PostScript name, file path, face index,
//       opaque native handle - resolution hints for adapters

// DFontFeat
//   enum: the feature flags, one bit a feature, and the presets that
// combine them; a DFont<Feat> carries the fields of each flag it is given.
enum DFontFeat : unsigned
{
    ff_none              = 0,
    ff_underline         = 1u << 0,
    ff_strikethrough     = 1u << 1,
    ff_overline          = 1u << 2,
    ff_small_caps        = 1u << 3,
    ff_all_caps          = 1u << 4,
    ff_subscript         = 1u << 5,
    ff_superscript       = 1u << 6,
    ff_letter_spacing    = 1u << 7,
    ff_line_height       = 1u << 8,
    ff_stretch           = 1u << 9,
    ff_spacing           = 1u << 10,
    ff_color             = 1u << 11,
    ff_background        = 1u << 12,
    ff_opentype_features = 1u << 13,
    ff_variable_axes     = 1u << 14,
    ff_script_hint       = 1u << 15,
    ff_backend_handles   = 1u << 16,

    // useful aggregates
    ff_decorations       = ff_underline | ff_strikethrough | ff_overline,
    ff_casing            = ff_small_caps | ff_all_caps
                         | ff_subscript | ff_superscript,
    ff_metrics           = ff_letter_spacing | ff_line_height,
    ff_axes              = ff_stretch | ff_spacing,

    // common platform profiles
    ff_terminal_basic    = ff_color | ff_background,
    ff_terminal_rich     = ff_color | ff_background
                         | ff_underline | ff_strikethrough,
    ff_gui_basic         = ff_decorations | ff_metrics | ff_color,
    ff_gui_standard      = ff_decorations | ff_casing | ff_metrics
                         | ff_axes | ff_color | ff_background
                         | ff_backend_handles,
    ff_gui_rich          = ff_decorations | ff_casing | ff_metrics
                         | ff_axes | ff_color | ff_background
                         | ff_opentype_features | ff_variable_axes
                         | ff_script_hint | ff_backend_handles,

    ff_all               = ff_decorations | ff_casing | ff_metrics
                         | ff_axes | ff_color | ff_background
                         | ff_opentype_features | ff_variable_axes
                         | ff_script_hint | ff_backend_handles
};

/**
 * @brief Combines two feature flags.
 *
 * @param[in] _a  the first flag.
 * @param[in] _b  the second.
 * @return the flags, as an unsigned mask.
 */
D_CONSTEXPR_REQ
unsigned
operator|(
    DFontFeat _a,
    DFontFeat _b
) D_NOEXCEPT
{
    return static_cast<unsigned>(_a) | static_cast<unsigned>(_b);
}

/**
 * @brief Tells whether a mask carries a feature flag.
 *
 * @param[in] _f    the mask.
 * @param[in] _bit  the flag.
 * @return true if it does.
 */
D_CONSTEXPR_REQ
bool
has_ff(
    unsigned  _f,
    DFontFeat _bit
) D_NOEXCEPT
{
    return (_f & static_cast<unsigned>(_bit)) != 0;
}


//==============================================================================
// 2.  CORE ENUMS
//==============================================================================

// DFontWeight
//   enum: symbolic weight names with numeric values matching the OS/2
// usWeightClass scale and the CSS font-weight keywords.  A custom
// numeric weight is carried in `font::weight_numeric`, which adapters
// should prefer when nonzero.
enum class DFontWeight : re_std::uint16_t
{
    thin        = 100,
    extra_light = 200,
    light       = 300,
    normal      = 400,
    medium      = 500,
    semi_bold   = 600,
    bold        = 700,
    extra_bold  = 800,
    black       = 900,
    extra_black = 950
};

// DFontSlant
//   enum: italic / oblique axis.  `oblique` is algorithmically slanted
// while `italic` is typographically designed - adapters that cannot
// distinguish may treat them as equivalent.
enum class DFontSlant : re_std::uint8_t
{
    upright,
    italic,
    oblique
};

// DFontStretch
//   enum: horizontal-scale axis, matching the OS/2 usWidthClass range.
// Only carried when ff_stretch is enabled.
enum class DFontStretch : re_std::uint8_t
{
    ultra_condensed = 1,
    extra_condensed = 2,
    condensed       = 3,
    semi_condensed  = 4,
    normal          = 5,
    semi_expanded   = 6,
    expanded        = 7,
    extra_expanded  = 8,
    ultra_expanded  = 9
};

// DFontSpacing
//   enum: how glyph advance widths are distributed.  Carried only
// when ff_spacing is enabled.
enum class DFontSpacing : re_std::uint8_t
{
    any,              // adapter should not filter or care
    proportional,
    monospace,
    dual_width,       // CJK half/full-width
    charcell          // terminal-grid cells only
};

// DFontSizeUnit
//   enum: unit the numeric `size` field is expressed in.  Backends
// convert to device-native units at resolution time; `fn_convert_size`
// offers a no-op-agnostic helper for the common case.
enum class DFontSizeUnit : re_std::uint8_t
{
    points,           // 1/72 inch
    pixels,
    em,
    percent,
    device_units      // already resolved
};


//==============================================================================
// 3.  COLOR TYPE
//==============================================================================

// DFontColor
//   struct: a legacy 8-bit RGBA color, retained so existing
// `DFont<F, DFontColor>` instantiations keep compiling.  The font's
// default color type is now the native djinterp::DRgb; prefer that (or
// djinterp::DRgba for alpha). Kept here as a self-contained option.
struct DFontColor
{
    re_std::uint8_t r = 0;
    re_std::uint8_t g = 0;
    re_std::uint8_t b = 0;
    re_std::uint8_t a = 255;

    /**
     * @brief Compares two colours channel by channel: red, green, blue and
     *        alpha.
     *
     * @param[in] _o  the other colour.
     * @return true if every channel matches.
     */
    D_CONSTEXPR
    bool operator==(
        const DFontColor& _o
    ) const D_NOEXCEPT
    {
        return ( (r == _o.r)  &&
                 (g == _o.g)  &&
                 (b == _o.b)  &&
                 (a == _o.a) );
    }
};


//==============================================================================
// 4.  OPENTYPE FEATURE TAGS
//==============================================================================

// DOpentypeTag
//   type: 4-character OpenType feature tag packed into a uint32.
// Use `ot_tag("liga")` at compile time; adapters unpack for their
// native API (hb_tag_t, DWRITE_FONT_FEATURE_TAG, CTFontFeatureTag).
using DOpentypeTag = re_std::uint32_t;

/**
 * @brief Packs a tag of up to four characters into an OpenType tag,
 *        big-endian, as the on-disk format has it, padded with spaces where it
 *        is shorter, as OpenType pads "cvt " and "lao ".
 *
 * @note The tag ends at the end of the view, and at most four characters are
 *       read, so a longer view gives its first four. A literal reaches the
 *       overload below.
 *
 * @param[in] _s  the tag's characters.
 * @return the tag.
 */
D_CONSTEXPR_CPP17_INLINE
DOpentypeTag
ot_tag(
    std::string_view _s
) D_NOEXCEPT
{
    DOpentypeTag tag = 0u;

    for (std::size_t i = 0u; i < 4u; ++i)
    {
        const unsigned char c = (i < _s.size())
                              ? static_cast<unsigned char>(_s[i])
                              : static_cast<unsigned char>(' ');

        // big-endian packing, matching the on-disk OpenType format
        tag = static_cast<DOpentypeTag>((tag << 8) | c);
    }

    return tag;
}

/**
 * @brief Packs a tag written as a literal, or held in a short array, into an
 *        OpenType tag: up to its first '\0', padded with spaces, so "lao"
 *        packs as "lao ".
 *
 * @note An array of more than five chars, a literal of more than four
 *       characters among them, reaches the deleted overload below and does
 *       not compile: no OpenType tag is that long. A longer buffer goes
 *       through std::string_view.
 *
 * @tparam    N   the array's length, its terminator included; at most 5.
 * @param[in] _s  the tag's characters.
 * @return the tag.
 */
template<std::size_t N,
         std::enable_if_t<(N <= 5u), int> = 0>
D_CONSTEXPR_CPP17
DOpentypeTag
ot_tag(
    const char (&_s)[N]
) D_NOEXCEPT
{
    const std::string_view whole(_s, N);

    return ot_tag(whole.substr(0u, whole.find('\0')));
}

/**
 * @brief Refuses an array of more than five chars, such as a literal of more
 *        than four characters: no OpenType tag is that long.
 *
 * @tparam N  the array's length, over 5.
 * @return nothing: the overload is deleted.
 */
template<std::size_t N,
         std::enable_if_t<(N > 5u), int> = 0>
D_DELETED_FN(DOpentypeTag ot_tag(const char (&)[N]) D_NOEXCEPT)

// DOpentypeFeature
//   struct: one OpenType feature entry.  Most features are boolean
// (value 0 or 1); some are integer-valued (e.g. `salt` salt variant
// 1..N, `ss01`..`ss20` stylistic sets).  `value = 0` disables the
// feature; nonzero enables or selects a variant.
struct DOpentypeFeature
{
    DOpentypeTag     tag    = 0;
    re_std::uint32_t value  = 1;
};


//==============================================================================
// 5.  VARIABLE-FONT AXIS
//==============================================================================

// DVariableAxis
//   struct: one variable-font axis value.  The tag identifies the
// axis in OpenType convention: "wght" weight, "wdth" width, "slnt"
// slant, "ital" italic, "opsz" optical size, plus any vendor-
// registered custom axes.
struct DVariableAxis
{
    DOpentypeTag  tag   = 0;
    float         value = 0.0f;
};


//==============================================================================
// 6.  FONT FAMILY INFO
//==============================================================================

// DFontFamilyInfo
//   struct: one entry in the catalogue of available families.  Kept
// here (rather than in the dialog) so that non-dialog consumers -
// font managers, asset pipelines, debug overlays - share one type.
struct DFontFamilyInfo
{
    std::string               family;
    std::vector<std::string>  styles;              // "Regular", "Bold", ...
    std::vector<float>        fixed_sizes;         // empty => scalable
    bool                      is_scalable   = true;
    bool                      is_monospace  = false;
    bool                      is_symbol     = false;
    bool                      is_variable   = false;   // OpenType variable
    std::vector<std::string>  writing_systems;     // "Latin", "Cyrillic", ...
    std::string               foundry;
    re_std::uint32_t          coverage_bits = 0;
};


//==============================================================================
// 7.  EBO MIXINS
//==============================================================================
//   Each mixin stores exactly the data its feature introduces.  The
// `Enable == false` specialisation is empty and subject to EBO.

namespace font_mixin
{

    // decorations

    // DUnderlineData
    //   struct: `underline` when Enable is true; empty, and folded away by EBO,
    // when it is false.
    template<bool Enable>
    struct DUnderlineData
    {};

    template<>
    struct DUnderlineData<true>
    {
        bool underline = false;
    };

    // DStrikethroughData
    //   struct: `strikethrough` when Enable is true; empty, and folded away by
    // EBO, when it is false.
    template<bool Enable>
    struct DStrikethroughData
    {};

    template<>
    struct DStrikethroughData<true>
    {
        bool strikethrough = false;
    };

    // DOverlineData
    //   struct: `overline` when Enable is true; empty, and folded away by EBO,
    // when it is false.
    template<bool Enable>
    struct DOverlineData
    {};

    template<>
    struct DOverlineData<true>
    {
        bool overline = false;
    };

    // casing

    // DSmallCapsData
    //   struct: `small_caps` when Enable is true; empty, and folded away by
    // EBO, when it is false.
    template<bool Enable>
    struct DSmallCapsData
    {};

    template<>
    struct DSmallCapsData<true>
    {
        bool small_caps = false;
    };

    // DAllCapsData
    //   struct: `all_caps` when Enable is true; empty, and folded away by EBO,
    // when it is false.
    template<bool Enable>
    struct DAllCapsData
    {};

    template<>
    struct DAllCapsData<true>
    {
        bool all_caps = false;
    };

    // DSubscriptData
    //   struct: `subscript` when Enable is true; empty, and folded away by EBO,
    // when it is false.
    template<bool Enable>
    struct DSubscriptData
    {};

    template<>
    struct DSubscriptData<true>
    {
        bool subscript = false;
    };

    // DSuperscriptData
    //   struct: `superscript` when Enable is true; empty, and folded away by
    // EBO, when it is false.
    template<bool Enable>
    struct DSuperscriptData
    {};

    template<>
    struct DSuperscriptData<true>
    {
        bool superscript = false;
    };

    // metrics overrides

    // DLetterSpacingData
    //   struct: `letter_spacing` when Enable is true; empty, and folded away by
    // EBO, when it is false.
    template<bool Enable>
    struct DLetterSpacingData
    {};

    template<>
    struct DLetterSpacingData<true>
    {
        float letter_spacing = 0.0f;    // em units
    };

    // DLineHeightData
    //   struct: `line_height` when Enable is true; empty, and folded away by
    // EBO, when it is false.
    template<bool Enable>
    struct DLineHeightData
    {};

    template<>
    struct DLineHeightData<true>
    {
        float line_height = 0.0f;       // multiplier; 0 => adapter default
    };

    // axes

    // DStretchData
    //   struct: `stretch` when Enable is true; empty, and folded away by EBO,
    // when it is false.
    template<bool Enable>
    struct DStretchData
    {};

    template<>
    struct DStretchData<true>
    {
        DFontStretch stretch = DFontStretch::normal;
    };

    // DSpacingData
    //   struct: `spacing` when Enable is true; empty, and folded away by EBO,
    // when it is false.
    template<bool Enable>
    struct DSpacingData
    {};

    template<>
    struct DSpacingData<true>
    {
        DFontSpacing spacing = DFontSpacing::any;
    };

    // color

    // DColorData
    //   struct: `foreground` when Enable is true; empty, and folded away by
    // EBO, when it is false.
    template<bool     Enable,
             typename ColorType>
    struct DColorData
    {};

    template<typename ColorType>
    struct DColorData<true, ColorType>
    {
        ColorType foreground {};
    };

    // DBackgroundData
    //   struct: `background`, `background_enabled` when Enable is true; empty,
    // and folded away by EBO, when it is false.
    template<bool     Enable,
             typename ColorType>
    struct DBackgroundData
    {};

    template<typename ColorType>
    struct DBackgroundData<true, ColorType>
    {
        ColorType background {};
        bool      background_enabled = false;
    };

    // opentype features

    // DOpentypeFeaturesData
    //   struct: `opentype_features` when Enable is true; empty, and folded away
    // by EBO, when it is false.
    template<bool Enable>
    struct DOpentypeFeaturesData
    {};

    template<>
    struct DOpentypeFeaturesData<true>
    {
        std::vector<DOpentypeFeature> opentype_features;
    };

    // variable-font axes

    // DVariableAxesData
    //   struct: `variable_axes` when Enable is true; empty, and folded away by
    // EBO, when it is false.
    template<bool Enable>
    struct DVariableAxesData
    {};

    template<>
    struct DVariableAxesData<true>
    {
        std::vector<DVariableAxis> variable_axes;
    };

    // script hint

    // DScriptHintData
    //   struct: `script_tag`, `language_tag` when Enable is true; empty, and
    // folded away by EBO, when it is false.
    template<bool Enable>
    struct DScriptHintData
    {};

    template<>
    struct DScriptHintData<true>
    {
        std::string  script_tag;         // "latn", "cyrl", "hani", ...
        std::string  language_tag;       // BCP-47: "en", "zh-Hans", ...
    };

    // backend handles

    // DBackendHandlesData
    //   struct: `postscript_name`, `full_name`, `file_path`, `face_index` when
    // Enable is true; empty, and folded away by EBO, when it is false.
    template<bool Enable>
    struct DBackendHandlesData
    {};

    template<>
    struct DBackendHandlesData<true>
    {
        std::string  postscript_name;
        std::string  full_name;          // e.g. "Inter Regular"
        std::string  file_path;
        int          face_index    = 0;  // TTC / OTC face index
        void*        native_handle = D_NULLPTR;
    };

}   // namespace font_mixin


//==============================================================================
// 8.  FONT
//==============================================================================

// DFont
//   struct: framework-agnostic font descriptor.  Carries symbolic
// identity plus any compile-time-enabled axes, decorations, or
// backend hints.
//
//   Feat        bitwise OR of DFontFeat values.  Gates mixins.
//   ColorType   color type used by the foreground/background mixins.
//               Defaults to the native djinterp::DRgb. Substitute any
//               type that is default-constructible, copyable, and
//               equality-comparable (e.g. djinterp::DRgba for alpha, or
//               the legacy DFontColor).
//
//   Always-present members:
//     family            std::string         display name
//     style_name        std::string         e.g. "Bold Italic"
//     size              float               numeric size
//     size_unit         DFontSizeUnit      size interpretation
//     weight            DFontWeight         symbolic weight
//     weight_numeric    re_std::uint16_t    0 => use `weight` enum;
//                                             nonzero wins
//     slant             DFontSlant          upright / italic / oblique

template<unsigned Feat      = ff_none,
         typename ColorType = DRgb>
struct DFont
    : font_mixin::DUnderlineData         <has_ff(Feat,
                                                 ff_underline)>
    , font_mixin::DStrikethroughData     <has_ff(Feat,
                                                 ff_strikethrough)>
    , font_mixin::DOverlineData          <has_ff(Feat,
                                                 ff_overline)>
    , font_mixin::DSmallCapsData        <has_ff(Feat,
                                                ff_small_caps)>
    , font_mixin::DAllCapsData          <has_ff(Feat,
                                                ff_all_caps)>
    , font_mixin::DSubscriptData         <has_ff(Feat,
                                                 ff_subscript)>
    , font_mixin::DSuperscriptData       <has_ff(Feat,
                                                 ff_superscript)>
    , font_mixin::DLetterSpacingData    <has_ff(Feat,
                                                ff_letter_spacing)>
    , font_mixin::DLineHeightData       <has_ff(Feat,
                                                ff_line_height)>
    , font_mixin::DStretchData           <has_ff(Feat,
                                                 ff_stretch)>
    , font_mixin::DSpacingData           <has_ff(Feat,
                                                 ff_spacing)>
    , font_mixin::DColorData             <has_ff(Feat,
                                                 ff_color),
                                          ColorType>
    , font_mixin::DBackgroundData        <has_ff(Feat,
                                                 ff_background),
                                          ColorType>
    , font_mixin::DOpentypeFeaturesData <has_ff(Feat,
                                                ff_opentype_features)>
    , font_mixin::DVariableAxesData     <has_ff(Feat,
                                                ff_variable_axes)>
    , font_mixin::DScriptHintData       <has_ff(Feat,
                                                ff_script_hint)>
    , font_mixin::DBackendHandlesData   <has_ff(Feat,
                                                ff_backend_handles)>
{
    using color_type = ColorType;

    static D_CONSTEXPR_VAR unsigned features = Feat;
    static D_CONSTEXPR_VAR bool has_underline = has_ff(Feat,
                                                       ff_underline);
    static D_CONSTEXPR_VAR bool has_strikethrough = has_ff(Feat,
                                                           ff_strikethrough);
    static D_CONSTEXPR_VAR bool has_overline = has_ff(Feat,
                                                      ff_overline);
    static D_CONSTEXPR_VAR bool has_small_caps = has_ff(Feat,
                                                        ff_small_caps);
    static D_CONSTEXPR_VAR bool has_all_caps = has_ff(Feat,
                                                      ff_all_caps);
    static D_CONSTEXPR_VAR bool has_subscript = has_ff(Feat,
                                                       ff_subscript);
    static D_CONSTEXPR_VAR bool has_superscript = has_ff(Feat,
                                                         ff_superscript);
    static D_CONSTEXPR_VAR bool has_letter_spacing = has_ff(Feat,
                                                            ff_letter_spacing);
    static D_CONSTEXPR_VAR bool has_line_height = has_ff(Feat,
                                                         ff_line_height);
    static D_CONSTEXPR_VAR bool has_stretch = has_ff(Feat,
                                                     ff_stretch);
    static D_CONSTEXPR_VAR bool has_spacing = has_ff(Feat,
                                                     ff_spacing);
    static D_CONSTEXPR_VAR bool has_color = has_ff(Feat,
                                                   ff_color);
    static D_CONSTEXPR_VAR bool has_background = has_ff(Feat,
                                                        ff_background);
    static D_CONSTEXPR_VAR bool has_opentype_features =
        has_ff(Feat,
               ff_opentype_features);
    static D_CONSTEXPR_VAR bool has_variable_axes = has_ff(Feat,
                                                           ff_variable_axes);
    static D_CONSTEXPR_VAR bool has_script_hint = has_ff(Feat,
                                                         ff_script_hint);
    static D_CONSTEXPR_VAR bool has_backend_handles =
        has_ff(Feat,
               ff_backend_handles);

    // core (always present)
    std::string      family;
    std::string      style_name;
    float            size            = 10.0f;
    DFontSizeUnit    size_unit       = DFontSizeUnit::points;
    DFontWeight      weight          = DFontWeight::normal;
    re_std::uint16_t weight_numeric  = 0;
    DFontSlant       slant           = DFontSlant::upright;

    // introspection

    /**
     * @brief Tells whether the font has no family.
     *
     * @return true if it has none.
     */
    D_NODISCARD
    bool empty() const D_NOEXCEPT
    {
        return family.empty();
    }

    // construction
    DFont() = default;

    /**
     * @brief Constructs a font of a family, every other field at its default.
     *
     * @param[in] _family  the family's name.
     */
    explicit
    DFont(
        std::string _family
    )
            : family(std::move(_family))
        {}

    /**
     * @brief Constructs a font of a family and size.
     *
     * @param[in] _family  the family's name.
     * @param[in] _size    the size, in the size unit.
     */
    DFont(
        std::string _family,
        float       _size
    )
            : family(std::move(_family)),
              size(_size)
        {}

    /**
     * @brief Constructs a font of a family, size, weight and slant.
     *
     * @param[in] _family  the family's name.
     * @param[in] _size    the size, in the size unit.
     * @param[in] _weight  the weight.
     * @param[in] _slant   the slant.
     */
    DFont(
        std::string _family,
        float       _size,
        DFontWeight _weight,
        DFontSlant  _slant = DFontSlant::upright
    )
            : family(std::move(_family)),
              size(_size),
              weight(_weight),
              slant(_slant)
        {}
};


//==============================================================================
// 9.  FREE FUNCTIONS
//==============================================================================

// 9.1    Core setters
//------------------------------------------------------------------------------
/**
 * @brief Sets a font's family.
 *
 * @tparam        F        the font's feature flags.
 * @tparam        C        the font's colour type.
 * @param[in,out] _fn      the font.
 * @param[in]     _family  the family's name.
 */
template<unsigned F,
         typename C>
void
fn_set_family(
    DFont<F, C>& _fn,
    std::string  _family
)
{
    _fn.family = std::move(_family);

    return;
}

/**
 * @brief Sets a font's style name, such as "Bold Italic".
 *
 * @tparam        F       the font's feature flags.
 * @tparam        C       the font's colour type.
 * @param[in,out] _fn     the font.
 * @param[in]     _style  the style's name.
 */
template<unsigned F,
         typename C>
void
fn_set_style_name(
    DFont<F, C>& _fn,
    std::string  _style
)
{
    _fn.style_name = std::move(_style);

    return;
}

/**
 * @brief Sets a font's size, in its size unit.
 *
 * @tparam        F      the font's feature flags.
 * @tparam        C      the font's colour type.
 * @param[in,out] _fn    the font.
 * @param[in]     _size  the size.
 */
template<unsigned F,
         typename C>
void
fn_set_size(
    DFont<F, C>& _fn,
    float        _size
)
{
    _fn.size = _size;

    return;
}

/**
 * @brief Sets the unit a font's size is in.
 *
 * @tparam        F      the font's feature flags.
 * @tparam        C      the font's colour type.
 * @param[in,out] _fn    the font.
 * @param[in]     _unit  the unit.
 */
template<unsigned F,
         typename C>
void
fn_set_size_unit(
    DFont<F, C>&  _fn,
    DFontSizeUnit _unit
)
{
    _fn.size_unit = _unit;

    return;
}

/**
 * @brief Sets a font's symbolic weight and clears any numeric override.
 *
 * @tparam        F    the font's feature flags.
 * @tparam        C    the font's colour type.
 * @param[in,out] _fn  the font.
 * @param[in]     _w   the weight.
 */
template<unsigned F,
         typename C>
void
fn_set_weight(
    DFont<F, C>& _fn,
    DFontWeight  _w
)
{
    _fn.weight         = _w;
    _fn.weight_numeric = 0;

    return;
}

/**
 * @brief Sets a font's numeric weight override.
 *
 * @tparam        F    the font's feature flags.
 * @tparam        C    the font's colour type.
 * @param[in,out] _fn  the font.
 * @param[in]     _w   the weight; 0 clears the override, so the symbolic weight
 *                     applies again.
 */
template<unsigned F,
         typename C>
void
fn_set_weight_numeric(
    DFont<F, C>&     _fn,
    re_std::uint16_t _w
)
{
    _fn.weight_numeric = _w;

    return;
}

/**
 * @brief Gives the weight a renderer applies: the numeric override where it is
 *        not 0, else the symbolic weight's number.
 *
 * @tparam    F    the font's feature flags.
 * @tparam    C    the font's colour type.
 * @param[in] _fn  the font.
 * @return the weight.
 */
template<unsigned F,
         typename C>
re_std::uint16_t
fn_effective_weight(
    const DFont<F, C>& _fn
) D_NOEXCEPT
{
    if (_fn.weight_numeric != 0)
    {
        return _fn.weight_numeric;
    }

    return static_cast<re_std::uint16_t>(_fn.weight);
}

/**
 * @brief Sets a font's slant.
 *
 * @tparam        F    the font's feature flags.
 * @tparam        C    the font's colour type.
 * @param[in,out] _fn  the font.
 * @param[in]     _s   the slant.
 */
template<unsigned F,
         typename C>
void
fn_set_slant(
    DFont<F, C>& _fn,
    DFontSlant   _s
)
{
    _fn.slant = _s;

    return;
}

/**
 * @brief Sets a font bold, 700, or normal, 400, clearing any numeric override
 *        so the change takes effect.
 *
 * @tparam        F    the font's feature flags.
 * @tparam        C    the font's colour type.
 * @param[in,out] _fn  the font.
 * @param[in]     _on  true for bold.
 */
template<unsigned F,
         typename C>
void
fn_set_bold(
    DFont<F, C>& _fn,
    bool         _on
)
{
    _fn.weight         = _on ? DFontWeight::bold : DFontWeight::normal;
    _fn.weight_numeric = 0;

    return;
}

/**
 * @brief Tells whether a font's effective weight is semi-bold or heavier.
 *
 * @tparam    F    the font's feature flags.
 * @tparam    C    the font's colour type.
 * @param[in] _fn  the font.
 * @return true if it is.
 */
template<unsigned F,
         typename C>
bool
fn_is_bold(
    const DFont<F, C>& _fn
) D_NOEXCEPT
{
    return (fn_effective_weight(_fn) >= static_cast<re_std::uint16_t>(
        DFontWeight::semi_bold));
}

/**
 * @brief Sets a font italic or upright.
 *
 * @tparam        F    the font's feature flags.
 * @tparam        C    the font's colour type.
 * @param[in,out] _fn  the font.
 * @param[in]     _on  true for italic.
 */
template<unsigned F,
         typename C>
void
fn_set_italic(
    DFont<F, C>& _fn,
    bool         _on
)
{
    _fn.slant = _on ? DFontSlant::italic : DFontSlant::upright;

    return;
}

/**
 * @brief Tells whether a font slants, italic or oblique.
 *
 * @tparam    F    the font's feature flags.
 * @tparam    C    the font's colour type.
 * @param[in] _fn  the font.
 * @return true if it does.
 */
template<unsigned F,
         typename C>
bool
fn_is_italic(
    const DFont<F, C>& _fn
) D_NOEXCEPT
{
    return ( (_fn.slant == DFontSlant::italic) ||
             (_fn.slant == DFontSlant::oblique) );
}

// 9.2    Decorations
//------------------------------------------------------------------------------
//   Each decoration setter is a static_assert-guarded function that
// fails cleanly at compile time if the feature flag wasn't enabled.

/**
 * @brief Sets whether the text is underlined.
 *
 * @note The font must carry ff_underline; without it, the call does not
 *       compile.
 *
 * @tparam        F    the font's feature flags.
 * @tparam        C    the font's colour type.
 * @param[in,out] _fn  the font.
 * @param[in]     _on  true to underline it.
 */
template<unsigned F,
         typename C>
void
fn_set_underline(
    DFont<F, C>& _fn,
    bool         _on
)
{
    D_STATIC_ASSERT(has_ff(F,
                           ff_underline),
                    "requires ff_underline");

    _fn.underline = _on;

    return;
}

/**
 * @brief Sets whether the text is struck through.
 *
 * @note The font must carry ff_strikethrough; without it, the call does not
 *       compile.
 *
 * @tparam        F    the font's feature flags.
 * @tparam        C    the font's colour type.
 * @param[in,out] _fn  the font.
 * @param[in]     _on  true to strike it through.
 */
template<unsigned F,
         typename C>
void
fn_set_strikethrough(
    DFont<F, C>& _fn,
    bool         _on
)
{
    D_STATIC_ASSERT(has_ff(F,
                           ff_strikethrough),
                    "requires ff_strikethrough");

    _fn.strikethrough = _on;

    return;
}

/**
 * @brief Sets whether the text is overlined.
 *
 * @note The font must carry ff_overline; without it, the call does not compile.
 *
 * @tparam        F    the font's feature flags.
 * @tparam        C    the font's colour type.
 * @param[in,out] _fn  the font.
 * @param[in]     _on  true to overline it.
 */
template<unsigned F,
         typename C>
void
fn_set_overline(
    DFont<F, C>& _fn,
    bool         _on
)
{
    D_STATIC_ASSERT(has_ff(F,
                           ff_overline),
                    "requires ff_overline");

    _fn.overline = _on;

    return;
}

// 9.3    Casing
//------------------------------------------------------------------------------
/**
 * @brief Sets whether the text is set in small capitals.
 *
 * @note The font must carry ff_small_caps; without it, the call does not
 *       compile.
 *
 * @tparam        F    the font's feature flags.
 * @tparam        C    the font's colour type.
 * @param[in,out] _fn  the font.
 * @param[in]     _on  true for small capitals.
 */
template<unsigned F,
         typename C>
void
fn_set_small_caps(
    DFont<F, C>& _fn,
    bool         _on
)
{
    D_STATIC_ASSERT(has_ff(F,
                           ff_small_caps),
                    "requires ff_small_caps");

    _fn.small_caps = _on;

    return;
}

/**
 * @brief Sets whether the text is set in capitals.
 *
 * @note The font must carry ff_all_caps; without it, the call does not compile.
 *
 * @tparam        F    the font's feature flags.
 * @tparam        C    the font's colour type.
 * @param[in,out] _fn  the font.
 * @param[in]     _on  true for capitals.
 */
template<unsigned F,
         typename C>
void
fn_set_all_caps(
    DFont<F, C>& _fn,
    bool         _on
)
{
    D_STATIC_ASSERT(has_ff(F,
                           ff_all_caps),
                    "requires ff_all_caps");

    _fn.all_caps = _on;

    return;
}

/**
 * @brief Sets whether the text is a subscript.
 *
 * @note The font must carry ff_subscript; without it, the call does not
 *       compile.
 *
 * @tparam        F    the font's feature flags.
 * @tparam        C    the font's colour type.
 * @param[in,out] _fn  the font.
 * @param[in]     _on  true for a subscript.
 */
template<unsigned F,
         typename C>
void
fn_set_subscript(
    DFont<F, C>& _fn,
    bool         _on
)
{
    D_STATIC_ASSERT(has_ff(F,
                           ff_subscript),
                    "requires ff_subscript");

    _fn.subscript = _on;

    return;
}

/**
 * @brief Sets whether the text is a superscript.
 *
 * @note The font must carry ff_superscript; without it, the call does not
 *       compile.
 *
 * @tparam        F    the font's feature flags.
 * @tparam        C    the font's colour type.
 * @param[in,out] _fn  the font.
 * @param[in]     _on  true for a superscript.
 */
template<unsigned F,
         typename C>
void
fn_set_superscript(
    DFont<F, C>& _fn,
    bool         _on
)
{
    D_STATIC_ASSERT(has_ff(F,
                           ff_superscript),
                    "requires ff_superscript");

    _fn.superscript = _on;

    return;
}

// 9.4    Metrics overrides
//------------------------------------------------------------------------------
/**
 * @brief Sets the extra space between letters.
 *
 * @note The font must carry ff_letter_spacing; without it, the call does not
 *       compile.
 *
 * @tparam        F     the font's feature flags.
 * @tparam        C     the font's colour type.
 * @param[in,out] _fn   the font.
 * @param[in]     _ems  the space, in ems.
 */
template<unsigned F,
         typename C>
void
fn_set_letter_spacing(
    DFont<F, C>& _fn,
    float        _ems
)
{
    D_STATIC_ASSERT(has_ff(F,
                           ff_letter_spacing),
                    "requires ff_letter_spacing");

    _fn.letter_spacing = _ems;

    return;
}

/**
 * @brief Sets the line height, as a multiple of the font's size.
 *
 * @note The font must carry ff_line_height; without it, the call does not
 *       compile.
 *
 * @tparam        F            the font's feature flags.
 * @tparam        C            the font's colour type.
 * @param[in,out] _fn          the font.
 * @param[in]     _multiplier  the multiple.
 */
template<unsigned F,
         typename C>
void
fn_set_line_height(
    DFont<F, C>& _fn,
    float        _multiplier
)
{
    D_STATIC_ASSERT(has_ff(F,
                           ff_line_height),
                    "requires ff_line_height");

    _fn.line_height = _multiplier;

    return;
}

// 9.5    Axes
//------------------------------------------------------------------------------
/**
 * @brief Sets a font's stretch, its width axis.
 *
 * @note The font must carry ff_stretch; without it, the call does not compile.
 *
 * @tparam        F    the font's feature flags.
 * @tparam        C    the font's colour type.
 * @param[in,out] _fn  the font.
 * @param[in]     _s   the stretch.
 */
template<unsigned F,
         typename C>
void
fn_set_stretch(
    DFont<F, C>& _fn,
    DFontStretch _s
)
{
    D_STATIC_ASSERT(has_ff(F,
                           ff_stretch),
                    "requires ff_stretch");

    _fn.stretch = _s;

    return;
}

/**
 * @brief Sets the spacing a font must have: proportional, monospace,
 *        dual-width, character cells, or any.
 *
 * @note The font must carry ff_spacing; without it, the call does not compile.
 *
 * @tparam        F    the font's feature flags.
 * @tparam        C    the font's colour type.
 * @param[in,out] _fn  the font.
 * @param[in]     _s   the spacing.
 */
template<unsigned F,
         typename C>
void
fn_set_spacing(
    DFont<F, C>& _fn,
    DFontSpacing _s
)
{
    D_STATIC_ASSERT(has_ff(F,
                           ff_spacing),
                    "requires ff_spacing");

    _fn.spacing = _s;

    return;
}

// 9.6    Color / background
//------------------------------------------------------------------------------
/**
 * @brief Sets the text's colour.
 *
 * @note The font must carry ff_color; without it, the call does not compile.
 *
 * @tparam        F       the font's feature flags.
 * @tparam        C       the font's colour type.
 * @param[in,out] _fn     the font.
 * @param[in]     _color  the colour.
 */
template<unsigned F,
         typename C>
void
fn_set_foreground(
    DFont<F, C>& _fn,
    C            _color
)
{
    D_STATIC_ASSERT(has_ff(F,
                           ff_color),
                    "requires ff_color");

    _fn.foreground = std::move(_color);

    return;
}

/**
 * @brief Sets the background's colour and turns the background on.
 *
 * @note The font must carry ff_background; without it, the call does not
 *       compile.
 *
 * @tparam        F       the font's feature flags.
 * @tparam        C       the font's colour type.
 * @param[in,out] _fn     the font.
 * @param[in]     _color  the colour.
 */
template<unsigned F,
         typename C>
void
fn_set_background(
    DFont<F, C>& _fn,
    C            _color
)
{
    D_STATIC_ASSERT(has_ff(F,
                           ff_background),
                    "requires ff_background");

    _fn.background         = std::move(_color);
    _fn.background_enabled = true;

    return;
}

/**
 * @brief Turns the background off.
 *
 * @note The font must carry ff_background; without it, the call does not
 *       compile.
 *
 * @tparam        F    the font's feature flags.
 * @tparam        C    the font's colour type.
 * @param[in,out] _fn  the font.
 */
template<unsigned F,
         typename C>
void
fn_clear_background(
    DFont<F, C>& _fn
)
{
    D_STATIC_ASSERT(has_ff(F,
                           ff_background),
                    "requires ff_background");

    _fn.background_enabled = false;

    return;
}

// 9.7    OpenType features
//------------------------------------------------------------------------------
/**
 * @brief Sets or replaces an OpenType feature's value.
 *
 * @note The font must carry ff_opentype_features; without it, the call does not
 *       compile.
 *
 * @tparam        F       the font's feature flags.
 * @tparam        C       the font's colour type.
 * @param[in,out] _fn     the font.
 * @param[in]     _tag    the feature's tag.
 * @param[in]     _value  its value; 0 turns the feature off, the idiom for a
 *                        boolean such as liga.
 */
template<unsigned F,
         typename C>
void
fn_set_opentype_feature(
    DFont<F, C>&     _fn,
    DOpentypeTag     _tag,
    re_std::uint32_t _value = 1
)
{
    D_STATIC_ASSERT(has_ff(F,
                           ff_opentype_features),
                    "requires ff_opentype_features");

    for (auto& e : _fn.opentype_features)
    {
        if (e.tag == _tag)
        {
            e.value = _value;

            return;
        }
    }

    _fn.opentype_features.push_back({_tag, _value});

    return;
}

/**
 * @brief Removes an OpenType feature.
 *
 * @note The font must carry ff_opentype_features; without it, the call does not
 *       compile.
 *
 * @tparam        F     the font's feature flags.
 * @tparam        C     the font's colour type.
 * @param[in,out] _fn   the font.
 * @param[in]     _tag  the feature's tag.
 * @return true if the feature was set.
 */
template<unsigned F,
         typename C>
bool
fn_remove_opentype_feature(
    DFont<F, C>& _fn,
    DOpentypeTag _tag
)
{
    D_STATIC_ASSERT(has_ff(F,
                           ff_opentype_features),
                    "requires ff_opentype_features");

    for (auto it = _fn.opentype_features.begin();
         it != _fn.opentype_features.end();
         ++it)
    {
        if (it->tag == _tag)
        {
            _fn.opentype_features.erase(it);

            return true;
        }
    }

    return false;
}

/**
 * @brief Gives an OpenType feature's value.
 *
 * @note The font must carry ff_opentype_features; without it, the call does not
 *       compile.
 *
 * @tparam    F     the font's feature flags.
 * @tparam    C     the font's colour type.
 * @param[in] _fn   the font.
 * @param[in] _tag  the feature's tag.
 * @return the value, or 0 where it is not set.
 */
template<unsigned F,
         typename C>
re_std::uint32_t
fn_get_opentype_feature(
    const DFont<F, C>& _fn,
    DOpentypeTag       _tag
)
{
    D_STATIC_ASSERT(has_ff(F,
                           ff_opentype_features),
                    "requires ff_opentype_features");

    for (const auto& e : _fn.opentype_features)
    {
        if (e.tag == _tag)
        {
            return e.value;
        }
    }

    return 0;
}

// 9.8    Variable-font axes
//------------------------------------------------------------------------------
/**
 * @brief Sets or replaces a variable font axis's value.
 *
 * @note The font must carry ff_variable_axes; without it, the call does not
 *       compile.
 *
 * @tparam        F       the font's feature flags.
 * @tparam        C       the font's colour type.
 * @param[in,out] _fn     the font.
 * @param[in]     _tag    the axis's tag.
 * @param[in]     _value  its value.
 */
template<unsigned F,
         typename C>
void
fn_set_variable_axis(
    DFont<F, C>& _fn,
    DOpentypeTag _tag,
    float        _value
)
{
    D_STATIC_ASSERT(has_ff(F,
                           ff_variable_axes),
                    "requires ff_variable_axes");

    for (auto& a : _fn.variable_axes)
    {
        if (a.tag == _tag)
        {
            a.value = _value;

            return;
        }
    }

    _fn.variable_axes.push_back({_tag, _value});

    return;
}

/**
 * @brief Gives a variable font axis's value.
 *
 * @note The font must carry ff_variable_axes; without it, the call does not
 *       compile.
 *
 * @tparam    F         the font's feature flags.
 * @tparam    C         the font's colour type.
 * @param[in] _fn       the font.
 * @param[in] _tag      the axis's tag.
 * @param[in] _default  what an axis not set gives.
 * @return the value.
 */
template<unsigned F,
         typename C>
float
fn_get_variable_axis(
    const DFont<F, C>& _fn,
    DOpentypeTag       _tag,
    float              _default = 0.0f
)
{
    D_STATIC_ASSERT(has_ff(F,
                           ff_variable_axes),
                    "requires ff_variable_axes");

    for (const auto& a : _fn.variable_axes)
    {
        if (a.tag == _tag)
        {
            return a.value;
        }
    }

    return _default;
}

// 9.9    Script hint
//------------------------------------------------------------------------------
/**
 * @brief Sets the script and language hints, for choosing how text is shaped.
 *
 * @note The font must carry ff_script_hint; without it, the call does not
 *       compile.
 *
 * @tparam        F          the font's feature flags.
 * @tparam        C          the font's colour type.
 * @param[in,out] _fn        the font.
 * @param[in]     _script    the script's tag.
 * @param[in]     _language  the language's tag; empty for none.
 */
template<unsigned F,
         typename C>
void
fn_set_script(
    DFont<F, C>& _fn,
    std::string  _script,
    std::string  _language = std::string()
)
{
    D_STATIC_ASSERT(has_ff(F,
                           ff_script_hint),
                    "requires ff_script_hint");

    _fn.script_tag   = std::move(_script);
    _fn.language_tag = std::move(_language);

    return;
}

// 9.10   Backend handles
//------------------------------------------------------------------------------
/**
 * @brief Sets the font file's path and the face within it, as a hint for
 *        adapters.
 *
 * @note The font must carry ff_backend_handles; without it, the call does not
 *       compile.
 *
 * @tparam        F            the font's feature flags.
 * @tparam        C            the font's colour type.
 * @param[in,out] _fn          the font.
 * @param[in]     _path        the file's path.
 * @param[in]     _face_index  the face's index in the file.
 */
template<unsigned F,
         typename C>
void
fn_set_file_path(
    DFont<F, C>& _fn,
    std::string  _path,
    int          _face_index = 0
)
{
    D_STATIC_ASSERT(has_ff(F,
                           ff_backend_handles),
                    "requires ff_backend_handles");

    _fn.file_path  = std::move(_path);
    _fn.face_index = _face_index;

    return;
}

// 9.11   Size conversion
//------------------------------------------------------------------------------
/**
 * @brief Converts a size from one unit to another, using a DPI for points and
 *        pixels and an em size for ems and percentages.
 *
 * @note A conversion that needs data it lacks, such as em to device units with
 *       no em anchor, is a no-op rather than an error, so the function can sit
 *       on a hot path without traps.
 *
 * @param[in] _value   the size.
 * @param[in] _from    its unit.
 * @param[in] _to      the unit wanted.
 * @param[in] _dpi     the target surface's dots per inch.
 * @param[in] _em_pts  the em size, in points, for em and percentage
 *                     conversions.
 * @return the size in `_to`; `_value` itself where the units match or the
 *         conversion lacks data.
 */
D_CONSTEXPR_CPP14_INLINE
float
fn_convert_size(
    float         _value,
    DFontSizeUnit _from,
    DFontSizeUnit _to,
    float         _dpi = 96.0f,
    float         _em_pts = 10.0f
) D_NOEXCEPT
{
    if (_from == _to)
    {
        return _value;
    }

    // normalise `_value` to points as an intermediate
    float pts = _value;

    switch (_from)
    {
        case DFontSizeUnit::points:
            pts = _value;
            break;
        case DFontSizeUnit::pixels:
            pts = _value * 72.0f / _dpi;
            break;
        case DFontSizeUnit::em:
            pts = _value * _em_pts;
            break;
        case DFontSizeUnit::percent:
            pts = _value * 0.01f * _em_pts;
            break;
        case DFontSizeUnit::device_units:   return _value;  // opaque; no-op
    }

    switch (_to)
    {
        case DFontSizeUnit::points:         return pts;
        case DFontSizeUnit::pixels:         return pts * _dpi / 72.0f;
        case DFontSizeUnit::em:
            return (_em_pts != 0.0f) ? (pts / _em_pts) : _value;
        case DFontSizeUnit::percent:
            return (_em_pts != 0.0f) ? (pts / _em_pts * 100.0f) : _value;
        case DFontSizeUnit::device_units:   return _value;  // opaque; no-op
    }

    return _value;
}


//==============================================================================
// 10. FONT TRAITS
//==============================================================================
// consolidated from font_traits.hpp.

// 10.1   Expression detectors
//------------------------------------------------------------------------------
//   Each `using` alias probes for a specific member.  In SFINAE
// context, a well-formed detector names the member's type; an
// ill-formed one silently falls out.  The detection idiom from
// djinterp::type_traits (is_detected<>) then classifies the result.

// 10.1.1
// Core identity

// font_family_t
//   detector: `.family` member (expected: std::string or string-like).
template<typename Type>
using font_family_t = decltype(std::declval<Type&>().family);

// font_style_name_t
//   detector: `.style_name` member.
template<typename Type>
using font_style_name_t = decltype(std::declval<Type&>().style_name);

// font_size_t
//   detector: `.size` member (expected: float or arithmetic).
template<typename Type>
using font_size_t = decltype(std::declval<Type&>().size);

// font_size_unit_t
//   detector: `.size_unit` member.
template<typename Type>
using font_size_unit_t = decltype(std::declval<Type&>().size_unit);

// font_weight_t
//   detector: `.weight` member (symbolic weight).
template<typename Type>
using font_weight_t = decltype(std::declval<Type&>().weight);

// font_weight_numeric_t
//   detector: `.weight_numeric` member.
template<typename Type>
using font_weight_numeric_t = decltype(std::declval<Type&>().weight_numeric);

// font_slant_t
//   detector: `.slant` member.
template<typename Type>
using font_slant_t = decltype(std::declval<Type&>().slant);

// font_empty_t
//   detector: `.empty()` method returning bool.
template<typename Type>
using font_empty_t = decltype(std::declval<const Type&>().empty());

// 10.1.2
// Decorations

// font_underline_t
//   detector: `.underline` member.
template<typename Type>
using font_underline_t = decltype(std::declval<Type&>().underline);

// font_strikethrough_t
//   detector: `.strikethrough` member.
template<typename Type>
using font_strikethrough_t = decltype(std::declval<Type&>().strikethrough);

// font_overline_t
//   detector: `.overline` member.
template<typename Type>
using font_overline_t = decltype(std::declval<Type&>().overline);

// 10.1.3
// Casing

// font_small_caps_t
//   detector: `.small_caps` member.
template<typename Type>
using font_small_caps_t = decltype(std::declval<Type&>().small_caps);

// font_all_caps_t
//   detector: `.all_caps` member.
template<typename Type>
using font_all_caps_t = decltype(std::declval<Type&>().all_caps);

// font_subscript_t
//   detector: `.subscript` member.
template<typename Type>
using font_subscript_t = decltype(std::declval<Type&>().subscript);

// font_superscript_t
//   detector: `.superscript` member.
template<typename Type>
using font_superscript_t = decltype(std::declval<Type&>().superscript);

// 10.1.4
// Metrics overrides

// font_letter_spacing_t
//   detector: `.letter_spacing` member.
template<typename Type>
using font_letter_spacing_t = decltype(std::declval<Type&>().letter_spacing);

// font_line_height_t
//   detector: `.line_height` member.
template<typename Type>
using font_line_height_t = decltype(std::declval<Type&>().line_height);

// 10.1.5
// Axes

// font_stretch_t
//   detector: `.stretch` member.
template<typename Type>
using font_stretch_t = decltype(std::declval<Type&>().stretch);

// font_spacing_t
//   detector: `.spacing` member.
template<typename Type>
using font_spacing_t = decltype(std::declval<Type&>().spacing);

// 10.1.6
// Color / background

// font_foreground_t
//   detector: `.foreground` member.
template<typename Type>
using font_foreground_t = decltype(std::declval<Type&>().foreground);

// font_background_t
//   detector: `.background` member.
template<typename Type>
using font_background_t = decltype(std::declval<Type&>().background);

// font_background_enabled_t
//   detector: `.background_enabled` member.
template<typename Type>
using font_background_enabled_t =
    decltype(std::declval<Type&>().background_enabled);

// 10.1.7
// OpenType features

// font_opentype_features_t
//   detector: `.opentype_features` member.
template<typename Type>
using font_opentype_features_t =
    decltype(std::declval<Type&>().opentype_features);

// 10.1.8
// Variable-font axes

// font_variable_axes_t
//   detector: `.variable_axes` member.
template<typename Type>
using font_variable_axes_t = decltype(std::declval<Type&>().variable_axes);

// 10.1.9
// Script hint

// font_script_tag_t
//   detector: `.script_tag` member.
template<typename Type>
using font_script_tag_t = decltype(std::declval<Type&>().script_tag);

// font_language_tag_t
//   detector: `.language_tag` member.
template<typename Type>
using font_language_tag_t = decltype(std::declval<Type&>().language_tag);

// 10.1.10
// Backend handles

// font_postscript_name_t
//   detector: `.postscript_name` member.
template<typename Type>
using font_postscript_name_t = decltype(std::declval<Type&>().postscript_name);

// font_full_name_t
//   detector: `.full_name` member.
template<typename Type>
using font_full_name_t = decltype(std::declval<Type&>().full_name);

// font_file_path_t
//   detector: `.file_path` member.
template<typename Type>
using font_file_path_t = decltype(std::declval<Type&>().file_path);

// font_face_index_t
//   detector: `.face_index` member.
template<typename Type>
using font_face_index_t = decltype(std::declval<Type&>().face_index);

// font_native_handle_t
//   detector: `.native_handle` member.
template<typename Type>
using font_native_handle_t = decltype(std::declval<Type&>().native_handle);

// 10.1.11
// Color-type alias

// font_color_type_t
//   detector: the nested `color_type`.
template<typename Type>
using font_color_type_t =
    typename clean_t<Type>::color_type;

// 10.2   Individual capability traits
//------------------------------------------------------------------------------
// 10.2.1
// Core identity

// has_font_family
//   trait: checks for a `.family` member.
template<typename Type>
struct has_font_family
    : djinterp::is_detected<font_family_t, Type>
{};

template<typename Type>
D_CONSTEXPR_VAR bool has_font_family_v =
    has_font_family<Type>::value;

// has_font_style_name
template<typename Type>
struct has_font_style_name
    : djinterp::is_detected<font_style_name_t, Type>
{};

template<typename Type>
D_CONSTEXPR_VAR bool has_font_style_name_v =
    has_font_style_name<Type>::value;

// has_font_size
template<typename Type>
struct has_font_size
    : djinterp::is_detected<font_size_t, Type>
{};

template<typename Type>
D_CONSTEXPR_VAR bool has_font_size_v =
    has_font_size<Type>::value;

// has_font_size_unit
template<typename Type>
struct has_font_size_unit
    : djinterp::is_detected<font_size_unit_t, Type>
{};

template<typename Type>
D_CONSTEXPR_VAR bool has_font_size_unit_v =
    has_font_size_unit<Type>::value;

// has_font_weight
template<typename Type>
struct has_font_weight
    : djinterp::is_detected<font_weight_t, Type>
{};

template<typename Type>
D_CONSTEXPR_VAR bool has_font_weight_v =
    has_font_weight<Type>::value;

// has_font_weight_numeric
template<typename Type>
struct has_font_weight_numeric
    : djinterp::is_detected<font_weight_numeric_t, Type>
{};

template<typename Type>
D_CONSTEXPR_VAR bool has_font_weight_numeric_v =
    has_font_weight_numeric<Type>::value;

// has_font_slant
template<typename Type>
struct has_font_slant
    : djinterp::is_detected<font_slant_t, Type>
{};

template<typename Type>
D_CONSTEXPR_VAR bool has_font_slant_v =
    has_font_slant<Type>::value;

// 10.2.2
// Decorations

// has_font_underline
template<typename Type>
struct has_font_underline
    : djinterp::is_detected<font_underline_t, Type>
{};

template<typename Type>
D_CONSTEXPR_VAR bool has_font_underline_v =
    has_font_underline<Type>::value;

// has_font_strikethrough
template<typename Type>
struct has_font_strikethrough
    : djinterp::is_detected<font_strikethrough_t, Type>
{};

template<typename Type>
D_CONSTEXPR_VAR bool has_font_strikethrough_v =
    has_font_strikethrough<Type>::value;

// has_font_overline
template<typename Type>
struct has_font_overline
    : djinterp::is_detected<font_overline_t, Type>
{};

template<typename Type>
D_CONSTEXPR_VAR bool has_font_overline_v =
    has_font_overline<Type>::value;

// has_font_decorations
//   trait: true when at least one decoration (underline, strikethrough,
// or overline) is exposed.  Useful for adapters that render any
// decoration via a single code path.
template<typename Type>
struct has_font_decorations : djinterp::disjunction<
    has_font_underline<Type>,
    has_font_strikethrough<Type>,
    has_font_overline<Type>>
{};

template<typename Type>
D_CONSTEXPR_VAR bool has_font_decorations_v =
    has_font_decorations<Type>::value;

// 10.2.3
// Casing

// has_font_small_caps
template<typename Type>
struct has_font_small_caps
    : djinterp::is_detected<font_small_caps_t, Type>
{};

template<typename Type>
D_CONSTEXPR_VAR bool has_font_small_caps_v =
    has_font_small_caps<Type>::value;

// has_font_all_caps
template<typename Type>
struct has_font_all_caps
    : djinterp::is_detected<font_all_caps_t, Type>
{};

template<typename Type>
D_CONSTEXPR_VAR bool has_font_all_caps_v =
    has_font_all_caps<Type>::value;

// has_font_subscript
template<typename Type>
struct has_font_subscript
    : djinterp::is_detected<font_subscript_t, Type>
{};

template<typename Type>
D_CONSTEXPR_VAR bool has_font_subscript_v =
    has_font_subscript<Type>::value;

// has_font_superscript
template<typename Type>
struct has_font_superscript
    : djinterp::is_detected<font_superscript_t, Type>
{};

template<typename Type>
D_CONSTEXPR_VAR bool has_font_superscript_v =
    has_font_superscript<Type>::value;

// has_font_casing
//   trait: true if any casing transform is exposed.
template<typename Type>
struct has_font_casing : djinterp::disjunction<
    has_font_small_caps<Type>,
    has_font_all_caps<Type>,
    has_font_subscript<Type>,
    has_font_superscript<Type>>
{};

template<typename Type>
D_CONSTEXPR_VAR bool has_font_casing_v =
    has_font_casing<Type>::value;

// 10.2.4
// Metrics overrides

// has_font_letter_spacing
template<typename Type>
struct has_font_letter_spacing
    : djinterp::is_detected<font_letter_spacing_t, Type>
{};

template<typename Type>
D_CONSTEXPR_VAR bool has_font_letter_spacing_v =
    has_font_letter_spacing<Type>::value;

// has_font_line_height
template<typename Type>
struct has_font_line_height
    : djinterp::is_detected<font_line_height_t, Type>
{};

template<typename Type>
D_CONSTEXPR_VAR bool has_font_line_height_v =
    has_font_line_height<Type>::value;

// has_font_metrics_overrides
//   trait: true if either metrics override is exposed.
template<typename Type>
struct has_font_metrics_overrides : djinterp::disjunction<
    has_font_letter_spacing<Type>,
    has_font_line_height<Type>>
{};

template<typename Type>
D_CONSTEXPR_VAR bool has_font_metrics_overrides_v =
    has_font_metrics_overrides<Type>::value;

// 10.2.5
// Axes

// has_font_stretch
template<typename Type>
struct has_font_stretch
    : djinterp::is_detected<font_stretch_t, Type>
{};

template<typename Type>
D_CONSTEXPR_VAR bool has_font_stretch_v =
    has_font_stretch<Type>::value;

// has_font_spacing
template<typename Type>
struct has_font_spacing
    : djinterp::is_detected<font_spacing_t, Type>
{};

template<typename Type>
D_CONSTEXPR_VAR bool has_font_spacing_v =
    has_font_spacing<Type>::value;

// 10.2.6
// Color / background

// has_font_color
//   trait: true if the type exposes a `foreground` member.
template<typename Type>
struct has_font_color
    : djinterp::is_detected<font_foreground_t, Type>
{};

template<typename Type>
D_CONSTEXPR_VAR bool has_font_color_v =
    has_font_color<Type>::value;

// has_font_background
//   trait: true when both `background` and `background_enabled` are
// exposed.  The paired check avoids false positives on types that
// carry only a nominal background field.
template<typename Type>
struct has_font_background : djinterp::conjunction<
    djinterp::is_detected<font_background_t,         Type>,
    djinterp::is_detected<font_background_enabled_t, Type>>
{};

template<typename Type>
D_CONSTEXPR_VAR bool has_font_background_v =
    has_font_background<Type>::value;

// 10.2.7
// OpenType features

// has_font_opentype_features
template<typename Type>
struct has_font_opentype_features
    : djinterp::is_detected<font_opentype_features_t, Type>
{};

template<typename Type>
D_CONSTEXPR_VAR bool has_font_opentype_features_v =
    has_font_opentype_features<Type>::value;

// 10.2.8
// Variable-font axes

// has_font_variable_axes
template<typename Type>
struct has_font_variable_axes
    : djinterp::is_detected<font_variable_axes_t, Type>
{};

template<typename Type>
D_CONSTEXPR_VAR bool has_font_variable_axes_v =
    has_font_variable_axes<Type>::value;

// 10.2.9
// Script hint

// has_font_script_hint
//   trait: true when both script_tag and language_tag are exposed.
template<typename Type>
struct has_font_script_hint : djinterp::conjunction<
    djinterp::is_detected<font_script_tag_t,   Type>,
    djinterp::is_detected<font_language_tag_t, Type>>
{};

template<typename Type>
D_CONSTEXPR_VAR bool has_font_script_hint_v =
    has_font_script_hint<Type>::value;

// 10.2.10
// Backend handles

// has_font_file_path
template<typename Type>
struct has_font_file_path
    : djinterp::is_detected<font_file_path_t, Type>
{};

template<typename Type>
D_CONSTEXPR_VAR bool has_font_file_path_v =
    has_font_file_path<Type>::value;

// has_font_postscript_name
template<typename Type>
struct has_font_postscript_name
    : djinterp::is_detected<font_postscript_name_t, Type>
{};

template<typename Type>
D_CONSTEXPR_VAR bool has_font_postscript_name_v =
    has_font_postscript_name<Type>::value;

// has_font_native_handle
template<typename Type>
struct has_font_native_handle
    : djinterp::is_detected<font_native_handle_t, Type>
{};

template<typename Type>
D_CONSTEXPR_VAR bool has_font_native_handle_v =
    has_font_native_handle<Type>::value;

// has_font_backend_handles
//   trait: true if ANY backend-resolution handle is exposed (file
// path, PostScript name, or opaque native handle).  Adapters use
// this to decide whether symbolic-only resolution is sufficient.
template<typename Type>
struct has_font_backend_handles : djinterp::disjunction<
    has_font_file_path<Type>,
    has_font_postscript_name<Type>,
    has_font_native_handle<Type>>
{};

template<typename Type>
D_CONSTEXPR_VAR bool has_font_backend_handles_v =
    has_font_backend_handles<Type>::value;

// 10.2.11
// Color type alias

// has_font_color_type_alias
//   trait: true if the type exposes a `color_type` nested alias.
// Used by templates that need to forward the color type without
// assuming `DFontColor`.
template<typename Type>
struct has_font_color_type_alias
    : djinterp::is_detected<font_color_type_t, Type>
{};

template<typename Type>
D_CONSTEXPR_VAR bool has_font_color_type_alias_v =
    has_font_color_type_alias<Type>::value;

// 10.3   Composite traits
//------------------------------------------------------------------------------
// is_font_like
//   trait: compound check for the minimal font interface - family +
// size + weight + slant.  This is the least-common-denominator a
// backend can rely on across Win32 LOGFONT, Cocoa NSFont, fontconfig
// patterns, FreeType face descriptors, and bitmap atlas refs.
//
//   Note: `style_name`, `size_unit`, `weight_numeric`, and `empty()`
// are conveniences rather than requirements - many backend types
// lack them, and adapters provide defaults when absent.
template<typename Type>
struct is_font_like : djinterp::conjunction<
    has_font_family<Type>,
    has_font_size<Type>,
    has_font_weight<Type>,
    has_font_slant<Type>>
{};

template<typename Type>
D_CONSTEXPR_VAR bool is_font_like_v =
    is_font_like<Type>::value;

// is_font_bold_like
//   trait: true if `Type` is font-like AND exposes a weight axis.
// Equivalent to is_font_like here (weight is in the minimal set),
// provided as an explicit name to mirror is_font_italic_like and
// document intent at the call site.
template<typename Type>
struct is_font_bold_like : djinterp::conjunction<
    is_font_like<Type>,
    has_font_weight<Type>>
{};

template<typename Type>
D_CONSTEXPR_VAR bool is_font_bold_like_v =
    is_font_bold_like<Type>::value;

// is_font_italic_like
//   trait: true if `Type` is font-like AND exposes slant.
template<typename Type>
struct is_font_italic_like : djinterp::conjunction<
    is_font_like<Type>,
    has_font_slant<Type>>
{};

template<typename Type>
D_CONSTEXPR_VAR bool is_font_italic_like_v =
    is_font_italic_like<Type>::value;

// is_font_with_decorations
template<typename Type>
struct is_font_with_decorations : djinterp::conjunction<
    is_font_like<Type>,
    has_font_decorations<Type>>
{};

template<typename Type>
D_CONSTEXPR_VAR bool is_font_with_decorations_v =
    is_font_with_decorations<Type>::value;

// is_font_with_casing
template<typename Type>
struct is_font_with_casing : djinterp::conjunction<
    is_font_like<Type>,
    has_font_casing<Type>>
{};

template<typename Type>
D_CONSTEXPR_VAR bool is_font_with_casing_v =
    is_font_with_casing<Type>::value;

// is_font_with_color
template<typename Type>
struct is_font_with_color : djinterp::conjunction<
    is_font_like<Type>,
    has_font_color<Type>>
{};

template<typename Type>
D_CONSTEXPR_VAR bool is_font_with_color_v =
    is_font_with_color<Type>::value;

// is_font_with_background
template<typename Type>
struct is_font_with_background : djinterp::conjunction<
    is_font_like<Type>,
    has_font_background<Type>>
{};

template<typename Type>
D_CONSTEXPR_VAR bool is_font_with_background_v =
    is_font_with_background<Type>::value;

// is_font_with_metrics
template<typename Type>
struct is_font_with_metrics : djinterp::conjunction<
    is_font_like<Type>,
    has_font_metrics_overrides<Type>>
{};

template<typename Type>
D_CONSTEXPR_VAR bool is_font_with_metrics_v =
    is_font_with_metrics<Type>::value;

// is_font_with_opentype
template<typename Type>
struct is_font_with_opentype : djinterp::conjunction<
    is_font_like<Type>,
    has_font_opentype_features<Type>>
{};

template<typename Type>
D_CONSTEXPR_VAR bool is_font_with_opentype_v =
    is_font_with_opentype<Type>::value;

// is_font_variable
//   trait: true when variable-font axes are exposed.  Used by
// adapters that want to fall back to static-font resolution when
// the input doesn't carry axes.
template<typename Type>
struct is_font_variable : djinterp::conjunction<
    is_font_like<Type>,
    has_font_variable_axes<Type>>
{};

template<typename Type>
D_CONSTEXPR_VAR bool is_font_variable_v =
    is_font_variable<Type>::value;

// is_font_terminal
//   trait: appropriate for a terminal / TUI backend - family + size +
// weight + slant + (color or background).  Terminals rarely carry
// decorations or metric overrides; this gate reflects that.
template<typename Type>
struct is_font_terminal : djinterp::conjunction<
    is_font_like<Type>,
    djinterp::disjunction<
        has_font_color<Type>,
        has_font_background<Type>>>
{};

template<typename Type>
D_CONSTEXPR_VAR bool is_font_terminal_v =
    is_font_terminal<Type>::value;

// is_font_rich
//   trait: the "full" gate - decorations + casing + metrics + axes
// + color + opentype features.  A font that satisfies this is
// suitable input for any modern GUI text renderer.
template<typename Type>
struct is_font_rich : djinterp::conjunction<
    is_font_like<Type>,
    has_font_decorations<Type>,
    has_font_casing<Type>,
    has_font_metrics_overrides<Type>,
    has_font_color<Type>,
    has_font_opentype_features<Type>>
{};

template<typename Type>
D_CONSTEXPR_VAR bool is_font_rich_v =
    is_font_rich<Type>::value;

// 10.4   SFINAE helpers
//------------------------------------------------------------------------------
// enable_if_font_like
//   type: SFINAE helper selecting overloads that accept any font-like type.
template<typename Type>
using enable_if_font_like =
    typename std::enable_if<is_font_like<Type>::value>::type;

// enable_if_has_font_underline
template<typename Type>
using enable_if_has_font_underline =
    typename std::enable_if<has_font_underline<Type>::value>::type;

// enable_if_has_font_strikethrough
template<typename Type>
using enable_if_has_font_strikethrough =
    typename std::enable_if<has_font_strikethrough<Type>::value>::type;

// enable_if_has_font_color
template<typename Type>
using enable_if_has_font_color =
    typename std::enable_if<has_font_color<Type>::value>::type;

// enable_if_is_font_variable
template<typename Type>
using enable_if_is_font_variable =
    typename std::enable_if<is_font_variable<Type>::value>::type;

// enable_if_is_font_rich
template<typename Type>
using enable_if_is_font_rich =
    typename std::enable_if<is_font_rich<Type>::value>::type;


//==============================================================================
// 11. FONT CONCEPTS
//==============================================================================
// consolidated from font_concepts.hpp.

#if ( defined(__cpp_concepts) &&                                              \
      (__cpp_concepts >= 201907L) )

// 11.1   Core identity concepts
//------------------------------------------------------------------------------
// font_family_font
//   concept: the type exposes a font family member.
template<typename Type>
concept font_family_font = has_font_family<Type>::value;

// font_style_named_font
//   concept: the type exposes a font style-name member.
template<typename Type>
concept font_style_named_font = has_font_style_name<Type>::value;

// font_sized_font
//   concept: the type exposes a font size member.
template<typename Type>
concept font_sized_font = has_font_size<Type>::value;

// font_size_unit_font
//   concept: the type exposes a font size-unit member.
template<typename Type>
concept font_size_unit_font = has_font_size_unit<Type>::value;

// font_weighted_font
//   concept: the type exposes a font weight member.
template<typename Type>
concept font_weighted_font = has_font_weight<Type>::value;

// font_numeric_weight_font
//   concept: the type exposes a numeric font weight member.
template<typename Type>
concept font_numeric_weight_font = has_font_weight_numeric<Type>::value;

// font_slanted_font
//   concept: the type exposes a slant member.
template<typename Type>
concept font_slanted_font = has_font_slant<Type>::value;

// font_like_type
//   concept: the type satisfies the minimal font-like profile.
template<typename Type>
concept font_like_type = is_font_like<Type>::value;

// 11.2   Decoration and casing concepts
//------------------------------------------------------------------------------
// underline_font
//   concept: the type exposes underline support.
template<typename Type>
concept underline_font = has_font_underline<Type>::value;

// strikethrough_font
//   concept: the type exposes strikethrough support.
template<typename Type>
concept strikethrough_font = has_font_strikethrough<Type>::value;

// overline_font
//   concept: the type exposes overline support.
template<typename Type>
concept overline_font = has_font_overline<Type>::value;

// decorated_font
//   concept: the type exposes at least one decoration axis.
template<typename Type>
concept decorated_font = has_font_decorations<Type>::value;

// small_caps_font
//   concept: the type exposes small-caps support.
template<typename Type>
concept small_caps_font = has_font_small_caps<Type>::value;

// all_caps_font
//   concept: the type exposes all-caps support.
template<typename Type>
concept all_caps_font = has_font_all_caps<Type>::value;

// subscript_font
//   concept: the type exposes subscript support.
template<typename Type>
concept subscript_font = has_font_subscript<Type>::value;

// superscript_font
//   concept: the type exposes superscript support.
template<typename Type>
concept superscript_font = has_font_superscript<Type>::value;

// casing_font
//   concept: the type exposes at least one casing feature.
template<typename Type>
concept casing_font = has_font_casing<Type>::value;

// 11.3   Metrics, axes, and color concepts
//------------------------------------------------------------------------------
// letter_spacing_font
//   concept: the type exposes letter-spacing overrides.
template<typename Type>
concept letter_spacing_font = has_font_letter_spacing<Type>::value;

// line_height_font
//   concept: the type exposes line-height overrides.
template<typename Type>
concept line_height_font = has_font_line_height<Type>::value;

// metrics_override_font
//   concept: the type exposes any metrics override.
template<typename Type>
concept metrics_override_font = has_font_metrics_overrides<Type>::value;

// stretch_font
//   concept: the type exposes a stretch axis.
template<typename Type>
concept stretch_font = has_font_stretch<Type>::value;

// spacing_axis_font
//   concept: the type exposes a spacing axis.
template<typename Type>
concept spacing_axis_font = has_font_spacing<Type>::value;

// foreground_color_font
//   concept: the type exposes foreground color.
template<typename Type>
concept foreground_color_font = has_font_color<Type>::value;

// background_color_font
//   concept: the type exposes background color.
template<typename Type>
concept background_color_font = has_font_background<Type>::value;

// color_typed_font
//   concept: the type exposes a color_type alias.
template<typename Type>
concept color_typed_font = has_font_color_type_alias<Type>::value;

// 11.4   OpenType, script, and backend concepts
//------------------------------------------------------------------------------
// opentype_feature_font
//   concept: the type exposes OpenType feature support.
template<typename Type>
concept opentype_feature_font = has_font_opentype_features<Type>::value;

// variable_axis_font
//   concept: the type exposes variable-font axes.
template<typename Type>
concept variable_axis_font = has_font_variable_axes<Type>::value;

// script_hint_font
//   concept: the type exposes script and language hint members.
template<typename Type>
concept script_hint_font = has_font_script_hint<Type>::value;

// file_backed_font
//   concept: the type exposes a font file path.
template<typename Type>
concept file_backed_font = has_font_file_path<Type>::value;

// postscript_named_font
//   concept: the type exposes a PostScript name.
template<typename Type>
concept postscript_named_font = has_font_postscript_name<Type>::value;

// native_handle_font
//   concept: the type exposes a native backend handle.
template<typename Type>
concept native_handle_font = has_font_native_handle<Type>::value;

// backend_resolvable_font
//   concept: the type exposes at least one backend-resolution handle.
template<typename Type>
concept backend_resolvable_font = has_font_backend_handles<Type>::value;

// 11.5   Composite profile concepts
//------------------------------------------------------------------------------
// bold_like_font
//   concept: font-like type with weight support.
template<typename Type>
concept bold_like_font = is_font_bold_like<Type>::value;

// italic_like_font
//   concept: font-like type with slant support.
template<typename Type>
concept italic_like_font = is_font_italic_like<Type>::value;

// decoration_capable_font
//   concept: font-like type with decoration support.
template<typename Type>
concept decoration_capable_font = is_font_with_decorations<Type>::value;

// casing_capable_font
//   concept: font-like type with casing support.
template<typename Type>
concept casing_capable_font = is_font_with_casing<Type>::value;

// color_capable_font
//   concept: font-like type with foreground color support.
template<typename Type>
concept color_capable_font = is_font_with_color<Type>::value;

// background_capable_font
//   concept: font-like type with background color support.
template<typename Type>
concept background_capable_font = is_font_with_background<Type>::value;

// metrics_capable_font
//   concept: font-like type with metric override support.
template<typename Type>
concept metrics_capable_font = is_font_with_metrics<Type>::value;

// opentype_capable_font
//   concept: font-like type with OpenType feature support.
template<typename Type>
concept opentype_capable_font = is_font_with_opentype<Type>::value;

// variable_font_type
//   concept: font-like type with variable-font axes.
template<typename Type>
concept variable_font_type = is_font_variable<Type>::value;

// terminal_font_type
//   concept: font-like type suitable for terminal or TUI rendering.
template<typename Type>
concept terminal_font_type = is_font_terminal<Type>::value;

// rich_font_type
//   concept: font-like type satisfying the rich modern renderer profile.
template<typename Type>
concept rich_font_type = is_font_rich<Type>::value;

#endif  // __cpp_concepts >= 201907L

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_TEXT_FONT_HPP
