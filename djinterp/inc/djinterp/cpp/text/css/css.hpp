/*******************************************************************************
* djinterp [text]                                                        css.hpp
*
* Foundational CSS module for the djinterp framework.
*   Models a CSS stylesheet as a tree of *rules*: style rules carry selector
* lists and declaration blocks; at-rules carry an at-keyword, an optional
* prelude, and either a declaration block or nested rules. The structure is
* deliberately distinct from `xml.hpp` / `html.hpp` / `markdown.hpp` - CSS is
* not a tagged-element format and not a bipartite block/inline AST.
*
*   Zero overhead:
*     - All kind enums are `re_std::uint8_t`-backed.
*     - Category and classification predicates are `D_CONSTEXPR` and
*       fold to compile-time constants when the kind is known
*       statically.
*     - Property name constants live as `static D_CONSTEXPR_VAR
*       const char*` literal pointers in `props::` - zero allocation,
*       zero dynamic init.
*     - The bundled default backend stores rules in a single node type
*       with optional fields; adapter backends (libcss, katana-parser,
*       stylo / Servo, etc.) are free to use distinct types.
*
*   Library agnosticism. This header pulls in nothing beyond the standard
* library. The trait layer (`css_template_traits.hpp`) detects backend types
* structurally so any third-party AST can plug in.
*
*   Level & module gating. The runtime `DCssLevel` enum identifies the
* document's target CSS level (1, 2.1, 3 modules-by-module, 4 drafts). A full
* compile-time `css_dialect<Flag>` template, mirroring `DHtmlDialect`, is a
* likely follow-on for static feature gating.
*
* HOW TO USE
* ----------
*   Include css_template.hpp to build stylesheets; this header alone gives the
* vocabulary: the kind enums and their classifiers, the property, at-rule and
* pseudo-class name constants (css::props::margin, css::at_rules::media, ...),
* the backend traits, and to_css_color and to_css_font for djinterp colors and
* fonts.
*
* OPTIONS
* -------
*   The CSS level (DCssLevel) and syntax mode (DCssSyntaxMode) a stylesheet
* carries, set at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* path:      /inc/djinterp/cpp/text/css/css.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.10
*                                                            revised: 2026.12.18
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SHARED TYPES & CONSTANTS
    ------------------------
2.  CSS LEVEL & SYNTAX MODE
    -----------------------
3.  RULE KIND ENUM
    --------------
4.  AT-RULE KIND ENUM
    -----------------
5.  DECLARATION ORIGIN / IMPORTANCE
    -------------------------------
6.  SELECTOR / COMBINATOR ENUMS
    ---------------------------
7.  VALUE TYPE ENUM
    ---------------
8.  RULE CATEGORY CLASSIFICATION
    ----------------------------
9.  PROPERTY NAME NAMESPACE
    -----------------------
10. AT-RULE NAME NAMESPACE
    ----------------------
11. PSEUDO-CLASS / PSEUDO-ELEMENT NAMESPACES
    ----------------------------------------
12. KIND <-> NAME MAPPING
    ---------------------
13. BACKEND TAG DISPATCH
    --------------------
14. BACKEND DETECTION
    -----------------
15. FOLDED TRAITS & CONCEPTS
    ------------------------
    1.  Rule kind accessor detection
    2.  At-rule accessor detection
    3.  Selector accessor detection
    4.  Declaration accessor detection
    5.  Declaration block accessors
    6.  Nested rules / children accessors
    7.  Stylesheet level / syntax mode detection
    8.  Render method detection
    9.  Composite classifiers
    10. Classification structs
    11. Backend completeness
    12. Variable templates
    13. Declaration concepts
    14. Rule concepts
    15. Stylesheet concepts
    16. Capability concepts
    17. Render-target concepts
    18. Composite concepts
    19. Backend concepts
16. NATIVE COLOR & FONT  ->  CSS VALUE FORMATTING
    ---------------------------------------------
*/

#ifndef DJINTERP_TEXT_CSS_HPP
#define DJINTERP_TEXT_CSS_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <cstdio>       // std::snprintf
#include <ostream>      // std::ostream
#include <sstream>      // std::ostringstream
#include <string>       // std::string, std::to_string
#include <type_traits>  // std::false_type, std::true_type, std::enable_if
#include <utility>      // std::declval
// djinterp
#include "../../djinterp.hpp"          // framework root
#include "../../util/color/color.hpp"  // native color models + color_cast
#include "../font.hpp"                 // native font (font-* properties)
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint8_t


//==============================================================================
// 1.  SHARED TYPES & CONSTANTS
//==============================================================================

NS_DJINTERP

// NOTE: djinterp.hpp does not (yet) define NS_CSS. Using a plain
// namespace declaration here matching the html / markdown / font
// pattern; add `#define NS_CSS D_NAMESPACE(css)` alongside the
// other NS_* macros if the macro idiom is preferred.
namespace css {

// DCssString
//   type: alias for the string type used throughout the css
// module. `std::string` matches the rest of the framework.
using DCssString  = std::string;

// DCssSize
//   type: alias for the size type used for counts and indices.
using DCssSize    = std::size_t;

// D_CSS_DEFAULT_INDENT
//   constant: default whitespace string used per indentation
// level when serialising CSS source.
#ifndef D_CSS_DEFAULT_INDENT
    #define D_CSS_DEFAULT_INDENT        "  "
#endif

// D_CSS_DEFAULT_NEWLINE
//   constant: default line terminator emitted between rules
// and declarations.
#ifndef D_CSS_DEFAULT_NEWLINE
    #define D_CSS_DEFAULT_NEWLINE       "\n"
#endif


//==============================================================================
// 2.  CSS LEVEL & SYNTAX MODE
//==============================================================================

// DCssLevel
//   enum: identifies the document's target CSS level. CSS3 is
// modular - "level 3" really means a particular module set -
// but the coarse level tag is still useful for runtime
// classification. CSS4 has no integrated spec; the value is
// used for "currently-in-draft" features.
enum class DCssLevel : re_std::uint8_t
{
    css_1,
    css_2_1,
    css_3,
    css_4,
    custom,
    unspecified
};

// DCssSyntaxMode
//   enum: identifies dialect-level differences in source syntax
// (vanilla CSS, SCSS, Sass-indented, Less, Stylus, native CSS
// nesting). Drives parsing and emission rules; the AST itself
// is the same shape across all dialects.
enum class DCssSyntaxMode : re_std::uint8_t
{
    css,                // vanilla CSS
    scss,               // SCSS (curly-brace Sass)
    sass,               // Sass (indented syntax)
    less,               // Less
    stylus,             // Stylus
    css_nesting,        // native CSS nesting (CSS Nesting Module)
    postcss,            // PostCSS (treat as vanilla + plugins)
    custom,
    unspecified
};


//==============================================================================
// 3.  RULE KIND ENUM
//==============================================================================

// DCssRuleKind
//   enum: discriminator for top-level rule entries in a
// stylesheet. Backed by `re_std::uint8_t`. The `unknown` value
// covers proprietary and not-yet-modelled rule kinds.
enum class DCssRuleKind : re_std::uint8_t
{
    // top-level
    stylesheet,             // root container

    // primary rule kinds
    style_rule,             // selector { declarations }
    at_rule,                // @keyword ...
    comment,                // /* ... */

    // commonly accessed at-rule subkinds (also reachable via
    // `at_rule` + `DCssAtRuleKind`; pulled into the rule
    // enum for convenient direct dispatch)
    media_rule,             // @media ...
    supports_rule,          // @supports ...
    keyframes_rule,         // @keyframes ...
    keyframe_rule,          // single keyframe block
    font_face_rule,         // @font-face
    page_rule,              // @page
    namespace_rule,         // @namespace
    import_rule,            // @import
    charset_rule,           // @charset
    document_rule,          // @document (Mozilla)
    container_rule,         // @container (CSS Containment)
    layer_rule,             // @layer
    scope_rule,             // @scope
    starting_style_rule,    // @starting-style
    counter_style_rule,     // @counter-style
    font_feature_values_rule,  // @font-feature-values
    property_rule,          // @property
    viewport_rule,          // @viewport (deprecated)

    // declaration block (when reified as a rule)
    declaration_block,

    // sentinel
    unknown = 255
};


//==============================================================================
// 4.  AT-RULE KIND ENUM
//==============================================================================

// DCssAtRuleKind
//   enum: refines `DCssRuleKind::at_rule` with the specific
// at-keyword. Useful when a backend stores all at-rules under
// a single `at_rule` discriminator and uses this enum to
// further classify.
enum class DCssAtRuleKind : re_std::uint8_t
{
    media,
    supports,
    keyframes,
    font_face,
    page,
    namespace_,             // trailing _ to avoid keyword
    import_,
    charset,
    document,
    container,
    layer,
    scope,
    starting_style,
    counter_style,
    font_feature_values,
    property,
    viewport,
    apply,                  // @apply (Tailwind / proposal)
    custom,                 // user-defined at-rule
    unknown = 255
};


//==============================================================================
// 5.  DECLARATION ORIGIN / IMPORTANCE
//==============================================================================

// DCssOrigin
//   enum: identifies the cascade origin of a declaration. Used
// by adapter backends that surface origin to client code; the
// default backend stores `author` for everything authored.
enum class DCssOrigin : re_std::uint8_t
{
    user_agent,
    user,
    author,
    animation,
    transition,
    inline_,                // style="..." attribute
    unknown
};

// DCssImportance
//   enum: identifies whether a declaration carries `!important`.
enum class DCssImportance : re_std::uint8_t
{
    normal,
    important
};


//==============================================================================
// 6.  SELECTOR / COMBINATOR ENUMS
//==============================================================================

// DCssSelectorKind
//   enum: categorises a single simple selector. The default
// backend stores selectors as opaque strings, but exposes this
// enum for adapter backends that parse the selector grammar
// (libcss, katana-parser, stylo).
enum class DCssSelectorKind : re_std::uint8_t
{
    type,                   // div
    universal,              // *
    class_,                 // .name
    id,                     // #name
    attribute,              // [attr=value]
    pseudo_class,           // :hover
    pseudo_element,         // ::before
    nesting,                // & (CSS Nesting / SCSS / Less)
    selector_list,          // a, b, c
    compound,               // a.b#c[d]:e
    complex,                // a > b ~ c
    relative,               // > a (used inside :has(), :is(), etc.)
    unknown = 255
};

// DCssSelectorCombinator
//   enum: identifies a combinator between compound selectors.
enum class DCssSelectorCombinator : re_std::uint8_t
{
    none,                   // no combinator (compound)
    descendant,             // " " (whitespace)
    child,                  // >
    next_sibling,           // +
    subsequent_sibling,     // ~
    column,                 // || (CSS Selectors Level 4)
    nesting,                // & (used to splice in parent context)
    unknown = 255
};

// DCssAttributeMatch
//   enum: identifies the match operator inside an attribute
// selector ([attr OP value]).
enum class DCssAttributeMatch : re_std::uint8_t
{
    exists,                 // [attr]
    equals,                 // [attr=value]
    includes,               // [attr~=value]
    dash_match,             // [attr|=value]
    prefix,                 // [attr^=value]
    suffix,                 // [attr$=value]
    substring,              // [attr*=value]
    unknown = 255
};


//==============================================================================
// 7.  VALUE TYPE ENUM
//==============================================================================

// DCssPropertyValueKind
//   enum: identifies the syntactic category of a property
// value. The default backend stores values as opaque strings,
// but exposes this enum for adapter backends that classify
// values during parsing.
enum class DCssPropertyValueKind : re_std::uint8_t
{
    keyword,                // auto, none, inherit
    identifier,             // bare ident not classified as keyword
    string,                 // "quoted"
    number,                 // 1.5
    integer,                // 42
    percentage,             // 50%
    dimension,              // 10px, 2em, 1.5rem
    color,                  // #fff, rgb(), hsl(), color()
    url,                    // url(...)
    function,               // calc(), var(), env(), linear-gradient(...)
    list_comma,             // a, b, c
    list_space,             // a b c
    list_slash,             // a / b
    custom_property_ref,    // var(--name)
    important_marker,       // !important (own token)
    initial,                // initial keyword
    inherit,                // inherit keyword
    unset,                  // unset keyword
    revert,                 // revert keyword
    revert_layer,           // revert-layer keyword
    raw,                    // unparsed token sequence
    unknown = 255
};


//==============================================================================
// 8.  RULE CATEGORY CLASSIFICATION
//==============================================================================

// DCssRuleCategory
//   enum: bitmask describing the categorical properties of a
// rule kind. Backed by `unsigned`.
enum DCssRuleCategory : unsigned
{
    crc_none           = 0u,
    crc_root           = 1u <<  0,  // top-level container
    crc_style          = 1u <<  1,  // selector + declarations
    crc_at             = 1u <<  2,  // at-rule
    crc_conditional    = 1u <<  3,  // @media, @supports, @container, ...
    crc_grouping       = 1u <<  4,  // contains nested rules
    crc_descriptor     = 1u <<  5,  // declarations describe an entity
    crc_keyframes      = 1u <<  6,  // @keyframes / single keyframe
    crc_layer          = 1u <<  7,  // @layer (cascade layer)
    crc_namespace      = 1u <<  8,  // @namespace
    crc_import         = 1u <<  9,  // @import
    crc_charset        = 1u << 10,  // @charset (must be first)
    crc_comment        = 1u << 11,
    crc_declaration    = 1u << 12,  // bare declaration block
    crc_nestable       = 1u << 13   // may host nested rules (CSS Nesting)
};

/**
 * @brief Gives a rule kind's category mask.
 *
 * @param[in] _k  the kind.
 * @return the mask.
 */
D_CONSTEXPR_INLINE
unsigned
css_category_for_rule_kind(
    DCssRuleKind _k
)
{
    using K = DCssRuleKind;

    return (_k == K::stylesheet)            ? (crc_root | crc_grouping)
         : (_k == K::style_rule)            ? (crc_style | crc_nestable)
         : (_k == K::at_rule)               ? (crc_at)
         : (_k == K::comment)               ? (crc_comment)

         : (_k == K::media_rule)            ? (crc_at | crc_conditional
                                               | crc_grouping | crc_nestable)
         : (_k == K::supports_rule)         ? (crc_at | crc_conditional
                                               | crc_grouping | crc_nestable)
         : (_k == K::container_rule)        ? (crc_at | crc_conditional
                                               | crc_grouping | crc_nestable)
         : (_k == K::scope_rule)            ? (crc_at | crc_conditional
                                               | crc_grouping | crc_nestable)
         : (_k == K::document_rule)         ? (crc_at | crc_conditional
                                               | crc_grouping)
         : (_k == K::starting_style_rule)   ? (crc_at | crc_conditional
                                               | crc_grouping)

         : (_k == K::keyframes_rule)        ? (crc_at | crc_grouping
                                               | crc_keyframes)
         : (_k == K::keyframe_rule)         ? (crc_keyframes
                                               | crc_descriptor)

         : (_k == K::layer_rule)            ? (crc_at | crc_grouping
                                               | crc_layer | crc_nestable)

         : (_k == K::font_face_rule)        ? (crc_at | crc_descriptor)
         : (_k == K::page_rule)             ? (crc_at | crc_descriptor
                                               | crc_grouping)
         : (_k == K::counter_style_rule)    ? (crc_at | crc_descriptor)
         : (_k == K::font_feature_values_rule) ? (crc_at | crc_descriptor
                                                  | crc_grouping)
         : (_k == K::property_rule)         ? (crc_at | crc_descriptor)
         : (_k == K::viewport_rule)         ? (crc_at | crc_descriptor)

         : (_k == K::namespace_rule)        ? (crc_at | crc_namespace)
         : (_k == K::import_rule)           ? (crc_at | crc_import)
         : (_k == K::charset_rule)          ? (crc_at | crc_charset)

         : (_k == K::declaration_block)     ? (crc_declaration)

         :    crc_none;
}

/**
 * @brief Tells whether a rule kind is an at-rule, of any flavour.
 *
 * @param[in] _k  the kind.
 * @return true if it is.
 */
D_CONSTEXPR_INLINE
bool
is_at_rule_kind(
    DCssRuleKind _k
)
{
    return ((css_category_for_rule_kind(_k) & crc_at) != 0u);
}

/**
 * @brief Tells whether a rule kind is conditional: @media, @supports,
 *        @container, @scope, @document or @starting-style.
 *
 * @param[in] _k  the kind.
 * @return true if it is.
 */
D_CONSTEXPR_INLINE
bool
is_conditional_rule_kind(
    DCssRuleKind _k
)
{
    return ((css_category_for_rule_kind(_k) & crc_conditional) != 0u);
}

/**
 * @brief Tells whether a rule kind hosts nested rules.
 *
 * @param[in] _k  the kind.
 * @return true if it does.
 */
D_CONSTEXPR_INLINE
bool
is_grouping_rule_kind(
    DCssRuleKind _k
)
{
    return ((css_category_for_rule_kind(_k) & crc_grouping) != 0u);
}

/**
 * @brief Tells whether a rule kind's body is a list of descriptors rather than
 *        property declarations, as @font-face's and @counter-style's are.
 *
 * @param[in] _k  the kind.
 * @return true if it is.
 */
D_CONSTEXPR_INLINE
bool
is_descriptor_rule_kind(
    DCssRuleKind _k
)
{
    return ((css_category_for_rule_kind(_k) & crc_descriptor) != 0u);
}

/**
 * @brief Tells whether a rule kind may host nested style rules, under CSS
 *        Nesting: style rules and conditional at-rules may; descriptor at-rules
 *        may not.
 *
 * @param[in] _k  the kind.
 * @return true if it may.
 */
D_CONSTEXPR_INLINE
bool
is_nestable_rule_kind(
    DCssRuleKind _k
)
{
    return ((css_category_for_rule_kind(_k) & crc_nestable) != 0u);
}

/**
 * @brief Tells whether a rule kind is @keyframes or a single keyframe rule.
 *
 * @param[in] _k  the kind.
 * @return true if it is.
 */
D_CONSTEXPR_INLINE
bool
is_keyframes_rule_kind(
    DCssRuleKind _k
)
{
    return ((css_category_for_rule_kind(_k) & crc_keyframes) != 0u);
}


//==============================================================================
// 9.  PROPERTY NAME NAMESPACE
//==============================================================================

// props
//   namespace: `static D_CONSTEXPR_VAR const char*` constants for
// the most commonly-accessed CSS property names. Use these
// instead of literal strings when calling `set_property`,
// `find_declaration`, etc. The list is intentionally limited
// to high-traffic properties; less common ones can always be
// passed as raw strings without loss of functionality.
//   Underscore suffix on names that collide with C++ keywords
// or reserved identifiers, matching the html::tags / html::attrs
// convention.
namespace props
{

    // box / layout
    static D_CONSTEXPR_VAR const char* display          = "display";
    static D_CONSTEXPR_VAR const char* position         = "position";
    static D_CONSTEXPR_VAR const char* top              = "top";
    static D_CONSTEXPR_VAR const char* right            = "right";
    static D_CONSTEXPR_VAR const char* bottom           = "bottom";
    static D_CONSTEXPR_VAR const char* left             = "left";
    static D_CONSTEXPR_VAR const char* float_           = "float";
    static D_CONSTEXPR_VAR const char* clear            = "clear";
    static D_CONSTEXPR_VAR const char* z_index          = "z-index";
    static D_CONSTEXPR_VAR const char* overflow         = "overflow";
    static D_CONSTEXPR_VAR const char* overflow_x       = "overflow-x";
    static D_CONSTEXPR_VAR const char* overflow_y       = "overflow-y";
    static D_CONSTEXPR_VAR const char* visibility       = "visibility";
    static D_CONSTEXPR_VAR const char* opacity          = "opacity";

    // box dimensions
    static D_CONSTEXPR_VAR const char* width            = "width";
    static D_CONSTEXPR_VAR const char* height           = "height";
    static D_CONSTEXPR_VAR const char* min_width        = "min-width";
    static D_CONSTEXPR_VAR const char* min_height       = "min-height";
    static D_CONSTEXPR_VAR const char* max_width        = "max-width";
    static D_CONSTEXPR_VAR const char* max_height       = "max-height";
    static D_CONSTEXPR_VAR const char* aspect_ratio     = "aspect-ratio";
    static D_CONSTEXPR_VAR const char* box_sizing       = "box-sizing";

    // margin / padding
    static D_CONSTEXPR_VAR const char* margin           = "margin";
    static D_CONSTEXPR_VAR const char* margin_top       = "margin-top";
    static D_CONSTEXPR_VAR const char* margin_right     = "margin-right";
    static D_CONSTEXPR_VAR const char* margin_bottom    = "margin-bottom";
    static D_CONSTEXPR_VAR const char* margin_left      = "margin-left";
    static D_CONSTEXPR_VAR const char* padding          = "padding";
    static D_CONSTEXPR_VAR const char* padding_top      = "padding-top";
    static D_CONSTEXPR_VAR const char* padding_right    = "padding-right";
    static D_CONSTEXPR_VAR const char* padding_bottom   = "padding-bottom";
    static D_CONSTEXPR_VAR const char* padding_left     = "padding-left";

    // border
    static D_CONSTEXPR_VAR const char* border           = "border";
    static D_CONSTEXPR_VAR const char* border_top       = "border-top";
    static D_CONSTEXPR_VAR const char* border_right     = "border-right";
    static D_CONSTEXPR_VAR const char* border_bottom    = "border-bottom";
    static D_CONSTEXPR_VAR const char* border_left      = "border-left";
    static D_CONSTEXPR_VAR const char* border_width     = "border-width";
    static D_CONSTEXPR_VAR const char* border_style     = "border-style";
    static D_CONSTEXPR_VAR const char* border_color     = "border-color";
    static D_CONSTEXPR_VAR const char* border_radius    = "border-radius";

    static D_CONSTEXPR_VAR const char* outline          = "outline";
    static D_CONSTEXPR_VAR const char* outline_width    = "outline-width";
    static D_CONSTEXPR_VAR const char* outline_style    = "outline-style";
    static D_CONSTEXPR_VAR const char* outline_color    = "outline-color";
    static D_CONSTEXPR_VAR const char* outline_offset   = "outline-offset";

    // background
    static D_CONSTEXPR_VAR const char* background          = "background";
    static D_CONSTEXPR_VAR const char* background_color    = "background-color";
    static D_CONSTEXPR_VAR const char* background_image    = "background-image";
    static D_CONSTEXPR_VAR const char* background_position =
        "background-position";
    static D_CONSTEXPR_VAR const char* background_repeat =
        "background-repeat";
    static D_CONSTEXPR_VAR const char* background_size     = "background-size";
    static D_CONSTEXPR_VAR const char* background_clip     = "background-clip";
    static D_CONSTEXPR_VAR const char* background_origin =
        "background-origin";

    // text & font
    static D_CONSTEXPR_VAR const char* color             = "color";
    static D_CONSTEXPR_VAR const char* font              = "font";
    static D_CONSTEXPR_VAR const char* font_family       = "font-family";
    static D_CONSTEXPR_VAR const char* font_size         = "font-size";
    static D_CONSTEXPR_VAR const char* font_weight       = "font-weight";
    static D_CONSTEXPR_VAR const char* font_style        = "font-style";
    static D_CONSTEXPR_VAR const char* font_variant      = "font-variant";
    static D_CONSTEXPR_VAR const char* font_stretch      = "font-stretch";
    static D_CONSTEXPR_VAR const char* line_height       = "line-height";
    static D_CONSTEXPR_VAR const char* letter_spacing    = "letter-spacing";
    static D_CONSTEXPR_VAR const char* word_spacing      = "word-spacing";
    static D_CONSTEXPR_VAR const char* text_align        = "text-align";
    static D_CONSTEXPR_VAR const char* text_decoration   = "text-decoration";
    static D_CONSTEXPR_VAR const char* text_transform    = "text-transform";
    static D_CONSTEXPR_VAR const char* text_indent       = "text-indent";
    static D_CONSTEXPR_VAR const char* text_overflow     = "text-overflow";
    static D_CONSTEXPR_VAR const char* white_space       = "white-space";
    static D_CONSTEXPR_VAR const char* word_break        = "word-break";
    static D_CONSTEXPR_VAR const char* word_wrap         = "word-wrap";
    static D_CONSTEXPR_VAR const char* direction         = "direction";

    // flexbox
    static D_CONSTEXPR_VAR const char* flex              = "flex";
    static D_CONSTEXPR_VAR const char* flex_direction    = "flex-direction";
    static D_CONSTEXPR_VAR const char* flex_wrap         = "flex-wrap";
    static D_CONSTEXPR_VAR const char* flex_flow         = "flex-flow";
    static D_CONSTEXPR_VAR const char* flex_grow         = "flex-grow";
    static D_CONSTEXPR_VAR const char* flex_shrink       = "flex-shrink";
    static D_CONSTEXPR_VAR const char* flex_basis        = "flex-basis";
    static D_CONSTEXPR_VAR const char* justify_content   = "justify-content";
    static D_CONSTEXPR_VAR const char* align_items       = "align-items";
    static D_CONSTEXPR_VAR const char* align_self        = "align-self";
    static D_CONSTEXPR_VAR const char* align_content     = "align-content";
    static D_CONSTEXPR_VAR const char* gap               = "gap";
    static D_CONSTEXPR_VAR const char* row_gap           = "row-gap";
    static D_CONSTEXPR_VAR const char* column_gap        = "column-gap";
    static D_CONSTEXPR_VAR const char* order             = "order";

    // grid
    static D_CONSTEXPR_VAR const char* grid              = "grid";
    static D_CONSTEXPR_VAR const char* grid_template     = "grid-template";
    static D_CONSTEXPR_VAR const char* grid_template_rows =
        "grid-template-rows";
    static D_CONSTEXPR_VAR const char* grid_template_columns =
        "grid-template-columns";
    static D_CONSTEXPR_VAR const char* grid_template_areas =
        "grid-template-areas";
    static D_CONSTEXPR_VAR const char* grid_area         = "grid-area";
    static D_CONSTEXPR_VAR const char* grid_row          = "grid-row";
    static D_CONSTEXPR_VAR const char* grid_column       = "grid-column";
    static D_CONSTEXPR_VAR const char* grid_auto_rows    = "grid-auto-rows";
    static D_CONSTEXPR_VAR const char* grid_auto_columns = "grid-auto-columns";
    static D_CONSTEXPR_VAR const char* grid_auto_flow    = "grid-auto-flow";
    static D_CONSTEXPR_VAR const char* place_items       = "place-items";
    static D_CONSTEXPR_VAR const char* place_content     = "place-content";
    static D_CONSTEXPR_VAR const char* place_self        = "place-self";

    // transform / transition / animation
    static D_CONSTEXPR_VAR const char* transform                = "transform";
    static D_CONSTEXPR_VAR const char* transform_origin =
        "transform-origin";
    static D_CONSTEXPR_VAR const char* transition               = "transition";
    static D_CONSTEXPR_VAR const char* transition_property =
        "transition-property";
    static D_CONSTEXPR_VAR const char* transition_duration =
        "transition-duration";
    static D_CONSTEXPR_VAR const char* transition_timing_function =
        "transition-timing-function";
    static D_CONSTEXPR_VAR const char* transition_delay =
        "transition-delay";
    static D_CONSTEXPR_VAR const char* animation                = "animation";
    static D_CONSTEXPR_VAR const char* animation_name =
        "animation-name";
    static D_CONSTEXPR_VAR const char* animation_duration =
        "animation-duration";
    static D_CONSTEXPR_VAR const char* animation_timing_function =
        "animation-timing-function";
    static D_CONSTEXPR_VAR const char* animation_delay =
        "animation-delay";
    static D_CONSTEXPR_VAR const char* animation_iteration_count =
        "animation-iteration-count";
    static D_CONSTEXPR_VAR const char* animation_direction =
        "animation-direction";
    static D_CONSTEXPR_VAR const char* animation_fill_mode =
        "animation-fill-mode";
    static D_CONSTEXPR_VAR const char* animation_play_state =
        "animation-play-state";

    // misc
    static D_CONSTEXPR_VAR const char* cursor             = "cursor";
    static D_CONSTEXPR_VAR const char* pointer_events     = "pointer-events";
    static D_CONSTEXPR_VAR const char* user_select        = "user-select";
    static D_CONSTEXPR_VAR const char* will_change        = "will-change";
    static D_CONSTEXPR_VAR const char* content            = "content";
    static D_CONSTEXPR_VAR const char* list_style         = "list-style";
    static D_CONSTEXPR_VAR const char* list_style_type    = "list-style-type";
    static D_CONSTEXPR_VAR const char* list_style_position =
        "list-style-position";
    static D_CONSTEXPR_VAR const char* list_style_image   = "list-style-image";
    static D_CONSTEXPR_VAR const char* table_layout       = "table-layout";
    static D_CONSTEXPR_VAR const char* border_collapse    = "border-collapse";
    static D_CONSTEXPR_VAR const char* border_spacing     = "border-spacing";
    static D_CONSTEXPR_VAR const char* caption_side       = "caption-side";
    static D_CONSTEXPR_VAR const char* empty_cells        = "empty-cells";
    static D_CONSTEXPR_VAR const char* vertical_align     = "vertical-align";
    static D_CONSTEXPR_VAR const char* box_shadow         = "box-shadow";
    static D_CONSTEXPR_VAR const char* text_shadow        = "text-shadow";
    static D_CONSTEXPR_VAR const char* filter             = "filter";
    static D_CONSTEXPR_VAR const char* backdrop_filter    = "backdrop-filter";
    static D_CONSTEXPR_VAR const char* clip_path          = "clip-path";
    static D_CONSTEXPR_VAR const char* mix_blend_mode     = "mix-blend-mode";
    static D_CONSTEXPR_VAR const char* mask               = "mask";

    // logical properties
    static D_CONSTEXPR_VAR const char* inset                = "inset";
    static D_CONSTEXPR_VAR const char* inset_inline         = "inset-inline";
    static D_CONSTEXPR_VAR const char* inset_block          = "inset-block";
    static D_CONSTEXPR_VAR const char* inline_size          = "inline-size";
    static D_CONSTEXPR_VAR const char* block_size           = "block-size";
    static D_CONSTEXPR_VAR const char* margin_inline        = "margin-inline";
    static D_CONSTEXPR_VAR const char* margin_block         = "margin-block";
    static D_CONSTEXPR_VAR const char* padding_inline       = "padding-inline";
    static D_CONSTEXPR_VAR const char* padding_block        = "padding-block";

    // common custom-property prefixes (just the prefix; full
    // names are application-defined).
    static D_CONSTEXPR_VAR const char* custom_prefix        = "--";

}   // namespace props


//==============================================================================
// 10. AT-RULE NAME NAMESPACE
//==============================================================================

// at_rules
//   namespace: `static D_CONSTEXPR_VAR const char*` constants for
// the standard at-rule keywords (without the leading `@`).
namespace at_rules
{

    static D_CONSTEXPR_VAR const char* media               = "media";
    static D_CONSTEXPR_VAR const char* supports            = "supports";
    static D_CONSTEXPR_VAR const char* keyframes           = "keyframes";
    static D_CONSTEXPR_VAR const char* font_face           = "font-face";
    static D_CONSTEXPR_VAR const char* page                = "page";
    static D_CONSTEXPR_VAR const char* namespace_          = "namespace";
    static D_CONSTEXPR_VAR const char* import_             = "import";
    static D_CONSTEXPR_VAR const char* charset             = "charset";
    static D_CONSTEXPR_VAR const char* document            = "document";
    static D_CONSTEXPR_VAR const char* container           = "container";
    static D_CONSTEXPR_VAR const char* layer               = "layer";
    static D_CONSTEXPR_VAR const char* scope               = "scope";
    static D_CONSTEXPR_VAR const char* starting_style      = "starting-style";
    static D_CONSTEXPR_VAR const char* counter_style       = "counter-style";
    static D_CONSTEXPR_VAR const char* font_feature_values =
        "font-feature-values";
    static D_CONSTEXPR_VAR const char* property            = "property";
    static D_CONSTEXPR_VAR const char* viewport            = "viewport";
    static D_CONSTEXPR_VAR const char* apply               = "apply";

}   // namespace at_rules


//==============================================================================
// 11. PSEUDO-CLASS / PSEUDO-ELEMENT NAMESPACES
//==============================================================================

// pseudo_classes
//   namespace: name constants for standard pseudo-classes
// (without the leading `:`).
namespace pseudo_classes
{

    // user action
    static D_CONSTEXPR_VAR const char* hover                = "hover";
    static D_CONSTEXPR_VAR const char* active               = "active";
    static D_CONSTEXPR_VAR const char* focus                = "focus";
    static D_CONSTEXPR_VAR const char* focus_visible        = "focus-visible";
    static D_CONSTEXPR_VAR const char* focus_within         = "focus-within";
    static D_CONSTEXPR_VAR const char* visited              = "visited";
    static D_CONSTEXPR_VAR const char* link                 = "link";
    static D_CONSTEXPR_VAR const char* target               = "target";
    static D_CONSTEXPR_VAR const char* target_within        = "target-within";

    // tree-structural
    static D_CONSTEXPR_VAR const char* root                 = "root";
    static D_CONSTEXPR_VAR const char* empty_               = "empty";
    static D_CONSTEXPR_VAR const char* first_child          = "first-child";
    static D_CONSTEXPR_VAR const char* last_child           = "last-child";
    static D_CONSTEXPR_VAR const char* only_child           = "only-child";
    static D_CONSTEXPR_VAR const char* first_of_type        = "first-of-type";
    static D_CONSTEXPR_VAR const char* last_of_type         = "last-of-type";
    static D_CONSTEXPR_VAR const char* only_of_type         = "only-of-type";
    static D_CONSTEXPR_VAR const char* nth_child            = "nth-child";
    static D_CONSTEXPR_VAR const char* nth_last_child       = "nth-last-child";
    static D_CONSTEXPR_VAR const char* nth_of_type          = "nth-of-type";
    static D_CONSTEXPR_VAR const char* nth_last_of_type =
        "nth-last-of-type";

    // form / input state
    static D_CONSTEXPR_VAR const char* checked_             = "checked";
    static D_CONSTEXPR_VAR const char* disabled             = "disabled";
    static D_CONSTEXPR_VAR const char* enabled              = "enabled";
    static D_CONSTEXPR_VAR const char* required_            = "required";
    static D_CONSTEXPR_VAR const char* optional_            = "optional";
    static D_CONSTEXPR_VAR const char* read_only            = "read-only";
    static D_CONSTEXPR_VAR const char* read_write           = "read-write";
    static D_CONSTEXPR_VAR const char* placeholder_shown =
        "placeholder-shown";
    static D_CONSTEXPR_VAR const char* default_             = "default";
    static D_CONSTEXPR_VAR const char* valid                = "valid";
    static D_CONSTEXPR_VAR const char* invalid              = "invalid";
    static D_CONSTEXPR_VAR const char* in_range             = "in-range";
    static D_CONSTEXPR_VAR const char* out_of_range         = "out-of-range";
    static D_CONSTEXPR_VAR const char* indeterminate        = "indeterminate";

    // logical
    static D_CONSTEXPR_VAR const char* not_                 = "not";
    static D_CONSTEXPR_VAR const char* is_                  = "is";
    static D_CONSTEXPR_VAR const char* where                = "where";
    static D_CONSTEXPR_VAR const char* has                  = "has";

    // languages / locale
    static D_CONSTEXPR_VAR const char* lang                 = "lang";
    static D_CONSTEXPR_VAR const char* dir                  = "dir";

}   // namespace pseudo_classes

// pseudo_elements
//   namespace: name constants for standard pseudo-elements
// (without the leading `::`).
namespace pseudo_elements
{

    static D_CONSTEXPR_VAR const char* before               = "before";
    static D_CONSTEXPR_VAR const char* after                = "after";
    static D_CONSTEXPR_VAR const char* first_line           = "first-line";
    static D_CONSTEXPR_VAR const char* first_letter         = "first-letter";
    static D_CONSTEXPR_VAR const char* selection            = "selection";
    static D_CONSTEXPR_VAR const char* placeholder          = "placeholder";
    static D_CONSTEXPR_VAR const char* marker               = "marker";
    static D_CONSTEXPR_VAR const char* backdrop             = "backdrop";
    static D_CONSTEXPR_VAR const char* file_selector_button =
        "file-selector-button";
    static D_CONSTEXPR_VAR const char* part                 = "part";
    static D_CONSTEXPR_VAR const char* slotted              = "slotted";
    static D_CONSTEXPR_VAR const char* highlight            = "highlight";
    static D_CONSTEXPR_VAR const char* spelling_error       = "spelling-error";
    static D_CONSTEXPR_VAR const char* grammar_error        = "grammar-error";
    static D_CONSTEXPR_VAR const char* target_text          = "target-text";

}   // namespace pseudo_elements


//==============================================================================
// 12. KIND <-> NAME MAPPING
//==============================================================================

/**
 * @brief Compares two NUL-terminated strings, in a constant expression; it
 *        mirrors html.hpp's helper, so this header does not depend on the html
 *        module.
 *
 * @note It is D_CONSTEXPR inline rather than D_CONSTEXPR_INLINE: a constexpr
 *       function is inline already, and D_INLINE's forced inlining, outside
 *       testing, makes GCC refuse this recursive call whenever it runs at run
 *       time.
 *
 * @param[in] _a  the first string.
 * @param[in] _b  the second.
 * @return true if they are equal.
 */
D_CONSTEXPR inline
bool
css_internal_streq(
    const char* _a,
    const char* _b
)
{
    return ( (*_a == *_b) &&
             ( (*_a == '\0') ||
               (css_internal_streq(_a + 1,
                                   _b + 1)) ) );
}

/**
 * @brief Lowers an ASCII letter's case; any other byte stays as it is.
 *
 * @param[in] _c  the byte.
 * @return the byte.
 */
D_CONSTEXPR_INLINE
char
css_internal_lower(
    char _c
)
{
    return ( (_c >= 'A') &&
             (_c <= 'Z') ) ? static_cast<char>(_c + 32) : _c;
}

/**
 * @brief Compares two strings ignoring ASCII case, as CSS compares keywords:
 *        @MEDIA is @media. D_CONSTEXPR inline, as css_internal_streq is, for
 *        the same reason.
 *
 * @param[in] _a  the first string.
 * @param[in] _b  the second.
 * @return true if they are equal.
 */
D_CONSTEXPR inline
bool
css_internal_streq_ci(
    const char* _a,
    const char* _b
)
{
    return ( (css_internal_lower(*_a) == css_internal_lower(*_b)) &&
             ( (*_a == '\0') ||
               (css_internal_streq_ci(_a + 1,
                                      _b + 1)) ) );
}

/**
 * @brief Maps an at-keyword, without its '@', to its at-rule kind, ignoring
 *        ASCII case as CSS does.
 *
 * @param[in] _name  the keyword.
 * @return the kind; unknown for a keyword not recognised.
 */
D_CONSTEXPR_INLINE
DCssAtRuleKind
at_rule_kind_from_name(
    const char* _name
)
{
    using K = DCssAtRuleKind;

    return (!_name)                                              ? K::unknown
         : (css_internal_streq_ci(_name,
                                  at_rules::media))          ? K::media
         : (css_internal_streq_ci(_name,
                                  at_rules::supports))       ? K::supports
         : (css_internal_streq_ci(_name,
                                  at_rules::keyframes))      ? K::keyframes
         : (css_internal_streq_ci(_name,
                                  at_rules::font_face))      ? K::font_face
         : (css_internal_streq_ci(_name,
                                  at_rules::page))           ? K::page
         : (css_internal_streq_ci(_name,
                                  at_rules::namespace_))     ? K::namespace_
         : (css_internal_streq_ci(_name,
                                  at_rules::import_))        ? K::import_
         : (css_internal_streq_ci(_name,
                                  at_rules::charset))        ? K::charset
         : (css_internal_streq_ci(_name,
                                  at_rules::document))       ? K::document
         : (css_internal_streq_ci(_name,
                                  at_rules::container))      ? K::container
         : (css_internal_streq_ci(_name,
                                  at_rules::layer))          ? K::layer
         : (css_internal_streq_ci(_name,
                                  at_rules::scope))          ? K::scope
         : (css_internal_streq_ci(_name,
                                  at_rules::starting_style)) ? K::starting_style
         : (css_internal_streq_ci(_name,
                                  at_rules::counter_style))  ? K::counter_style
         : (css_internal_streq_ci(_name,
                                  at_rules::font_feature_values))
             ? K::font_feature_values
         : (css_internal_streq_ci(_name,
                                  at_rules::property))       ? K::property
         : (css_internal_streq_ci(_name,
                                  at_rules::viewport))       ? K::viewport
         : (css_internal_streq_ci(_name,
                                  at_rules::apply))          ? K::apply
         :    K::unknown;
}

/**
 * @brief Maps an at-rule kind to its keyword, without the '@'.
 *
 * @param[in] _k  the kind.
 * @return the keyword.
 */
D_CONSTEXPR_INLINE
const char*
name_from_at_rule_kind(
    DCssAtRuleKind _k
)
{
    using K = DCssAtRuleKind;

    return (_k == K::media)               ? at_rules::media
         : (_k == K::supports)            ? at_rules::supports
         : (_k == K::keyframes)           ? at_rules::keyframes
         : (_k == K::font_face)           ? at_rules::font_face
         : (_k == K::page)                ? at_rules::page
         : (_k == K::namespace_)          ? at_rules::namespace_
         : (_k == K::import_)             ? at_rules::import_
         : (_k == K::charset)             ? at_rules::charset
         : (_k == K::document)            ? at_rules::document
         : (_k == K::container)           ? at_rules::container
         : (_k == K::layer)               ? at_rules::layer
         : (_k == K::scope)               ? at_rules::scope
         : (_k == K::starting_style)      ? at_rules::starting_style
         : (_k == K::counter_style)       ? at_rules::counter_style
         : (_k == K::font_feature_values) ? at_rules::font_feature_values
         : (_k == K::property)            ? at_rules::property
         : (_k == K::viewport)            ? at_rules::viewport
         : (_k == K::apply)               ? at_rules::apply
         :    "";
}

/**
 * @brief Maps an at-rule kind to its dedicated rule kind, such as media to
 *        media_rule.
 *
 * @param[in] _k  the at-rule kind.
 * @return the rule kind; at_rule for a kind with no dedicated one.
 */
D_CONSTEXPR_INLINE
DCssRuleKind
rule_kind_from_at_rule_kind(
    DCssAtRuleKind _k
)
{
    using A = DCssAtRuleKind;
    using R = DCssRuleKind;

    return (_k == A::media)               ? R::media_rule
         : (_k == A::supports)            ? R::supports_rule
         : (_k == A::keyframes)           ? R::keyframes_rule
         : (_k == A::font_face)           ? R::font_face_rule
         : (_k == A::page)                ? R::page_rule
         : (_k == A::namespace_)          ? R::namespace_rule
         : (_k == A::import_)             ? R::import_rule
         : (_k == A::charset)             ? R::charset_rule
         : (_k == A::document)            ? R::document_rule
         : (_k == A::container)           ? R::container_rule
         : (_k == A::layer)               ? R::layer_rule
         : (_k == A::scope)               ? R::scope_rule
         : (_k == A::starting_style)      ? R::starting_style_rule
         : (_k == A::counter_style)       ? R::counter_style_rule
         : (_k == A::font_feature_values) ? R::font_feature_values_rule
         : (_k == A::property)            ? R::property_rule
         : (_k == A::viewport)            ? R::viewport_rule
         :    R::at_rule;
}

/**
 * @brief Tells whether a name is a custom property's: the "--" prefix with more
 *        after it, as "--" alone is reserved (CSS Custom Properties, section
 *        2).
 *
 * @param[in] _name  the name.
 * @return true if it is; false for null.
 */
D_CONSTEXPR_INLINE
bool
is_custom_property_name(
    const char* _name
)
{
    return ( (_name != D_NULLPTR)  &&
             (_name[0] == '-')     &&
             (_name[1] == '-')     &&
             (_name[2] != '\0') );
}


//==============================================================================
// 13. BACKEND TAG DISPATCH
//==============================================================================

// DCssBackendTag
//   struct: empty base tag for all CSS backend tag types.
struct DCssBackendTag
{};

// DCssDefaultBackendTag
//   struct: tag identifying the bundled in-memory backend.
struct DCssDefaultBackendTag : DCssBackendTag
{};

// DCssLibcssBackendTag
//   struct: tag identifying a NetSurf libcss adapter backend.
struct DCssLibcssBackendTag : DCssBackendTag
{};

// DCssKatanaBackendTag
//   struct: tag identifying a katana-parser adapter backend.
struct DCssKatanaBackendTag : DCssBackendTag
{};

// DCssStyloBackendTag
//   struct: tag identifying a Servo / stylo-based adapter
// backend.
struct DCssStyloBackendTag : DCssBackendTag
{};

// DCssPostcssBackendTag
//   struct: tag identifying a PostCSS-bridge backend (e.g.
// invoking a PostCSS pipeline through an FFI / IPC layer).
struct DCssPostcssBackendTag : DCssBackendTag
{};


//==============================================================================
// 14. BACKEND DETECTION
//==============================================================================

}   // namespace css
NS_INTERNAL

    // has_css_backend_tag_helper
    //   trait: SFINAE helper detecting a nested
    // `DCssBackendTag` alias. Primary template (failure case).
    template<typename Type,
             typename = void>
    struct has_css_backend_tag_helper
    {
        static D_CONSTEXPR_VAR bool value = false;
    };

    // has_css_backend_tag_helper (specialization)
    //   trait: success case.
    template<typename Type>
    struct has_css_backend_tag_helper<
        Type,
        void_t<typename Type::css_backend_tag>
    >
    {
        static D_CONSTEXPR_VAR bool value = true;
    };

NS_END  // internal
namespace css {

// is_css_backend
//   trait: true if `Type` has a nested `DCssBackendTag`
// type.
template<typename    Type>
struct is_css_backend
{
    static D_CONSTEXPR_VAR bool value =
        ::djinterp::internal::has_css_backend_tag_helper<
                clean_t<Type>>::value;
};

// is_css_backend_v
//   constant: convenience accessor.
#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    static D_CONSTEXPR_VAR bool is_css_backend_v =
        is_css_backend<Type>::value;
#endif

}   // namespace css
NS_END  // djinterp


//==============================================================================
// 15. FOLDED TRAITS & CONCEPTS
//==============================================================================

// The structural traits and C++20 concepts (formerly
// css_template_traits.hpp / css_template_concepts.hpp) are folded in
// directly below.  The builder engine (css_template.hpp) is a separate
// header that includes this one.

NS_DJINTERP

namespace css {

// 15.1   Rule kind accessor detection
//------------------------------------------------------------------------------
// has_rule_kind_method
//   trait: true if `Type` exposes `rule_kind()` const.
template<typename Type,
         typename = void>
struct has_rule_kind_method : std::false_type
{};

template<typename Type>
struct has_rule_kind_method<Type, void_t<
    decltype(std::declval<const Type&>().rule_kind())
>> : std::true_type
{};

// has_get_rule_kind_method
template<typename Type,
         typename = void>
struct has_get_rule_kind_method : std::false_type
{};

template<typename Type>
struct has_get_rule_kind_method<Type, void_t<
    decltype(std::declval<const Type&>().get_rule_kind())
>> : std::true_type
{};

// has_rule_kind_access
//   trait: true if either form is available.
template<typename Type>
struct has_rule_kind_access
{
    static D_CONSTEXPR_VAR bool value =
        ( (has_rule_kind_method<Type>::value) ||
          (has_get_rule_kind_method<Type>::value) );
};

// 15.2   At-rule accessor detection
//------------------------------------------------------------------------------
// has_at_rule_kind_method / has_get_at_rule_kind_method
template<typename Type,
         typename = void>
struct has_at_rule_kind_method : std::false_type
{};
template<typename Type>
struct has_at_rule_kind_method<Type, void_t<
    decltype(std::declval<const Type&>().at_rule_kind())
>> : std::true_type
{};

template<typename Type,
         typename = void>
struct has_get_at_rule_kind_method : std::false_type
{};
template<typename Type>
struct has_get_at_rule_kind_method<Type, void_t<
    decltype(std::declval<const Type&>().get_at_rule_kind())
>> : std::true_type
{};

// has_at_rule_kind_access
//   trait: true if `Type` exposes `at_rule_kind()` or `get_at_rule_kind()`.
template<typename Type>
struct has_at_rule_kind_access
{
    static D_CONSTEXPR_VAR bool value =
        ( (has_at_rule_kind_method<Type>::value) ||
          (has_get_at_rule_kind_method<Type>::value) );
};

// has_at_keyword_method / has_get_at_keyword_method
template<typename Type,
         typename = void>
struct has_at_keyword_method : std::false_type
{};
template<typename Type>
struct has_at_keyword_method<Type, void_t<
    decltype(std::declval<const Type&>().at_keyword())
>> : std::true_type
{};

template<typename Type,
         typename = void>
struct has_get_at_keyword_method : std::false_type
{};
template<typename Type>
struct has_get_at_keyword_method<Type, void_t<
    decltype(std::declval<const Type&>().get_at_keyword())
>> : std::true_type
{};

// has_at_keyword_access
//   trait: true if `Type` exposes `at_keyword()` or `get_at_keyword()`.
template<typename Type>
struct has_at_keyword_access
{
    static D_CONSTEXPR_VAR bool value =
        ( (has_at_keyword_method<Type>::value) ||
          (has_get_at_keyword_method<Type>::value) );
};

// has_prelude_method / has_get_prelude_method
template<typename Type,
         typename = void>
struct has_prelude_method : std::false_type
{};
template<typename Type>
struct has_prelude_method<Type, void_t<
    decltype(std::declval<const Type&>().prelude())
>> : std::true_type
{};

template<typename Type,
         typename = void>
struct has_get_prelude_method : std::false_type
{};
template<typename Type>
struct has_get_prelude_method<Type, void_t<
    decltype(std::declval<const Type&>().get_prelude())
>> : std::true_type
{};

// has_prelude_access
//   trait: true if `Type` exposes `prelude()` or `get_prelude()`.
template<typename Type>
struct has_prelude_access
{
    static D_CONSTEXPR_VAR bool value =
        ( (has_prelude_method<Type>::value) ||
          (has_get_prelude_method<Type>::value) );
};

// 15.3   Selector accessor detection
//------------------------------------------------------------------------------
// has_selector_method / has_get_selector_method
template<typename Type,
         typename = void>
struct has_selector_method : std::false_type
{};
template<typename Type>
struct has_selector_method<Type, void_t<
    decltype(std::declval<const Type&>().selector())
>> : std::true_type
{};

template<typename Type,
         typename = void>
struct has_get_selector_method : std::false_type
{};
template<typename Type>
struct has_get_selector_method<Type, void_t<
    decltype(std::declval<const Type&>().get_selector())
>> : std::true_type
{};

// has_selector_access
//   trait: true if `Type` exposes `selector()` or `get_selector()`.
template<typename Type>
struct has_selector_access
{
    static D_CONSTEXPR_VAR bool value =
        ( (has_selector_method<Type>::value) ||
          (has_get_selector_method<Type>::value) );
};

// has_selectors_method
//   trait: true if `Type` exposes `selectors()` const
// returning a list of selector strings (or selector facades).
// Distinct from `selector()` which typically returns the joined
// selector list as a single string.
template<typename Type,
         typename = void>
struct has_selectors_method : std::false_type
{};
template<typename Type>
struct has_selectors_method<Type, void_t<
    decltype(std::declval<const Type&>().selectors())
>> : std::true_type
{};

// has_set_selector_method
template<typename Type,
         typename = void>
struct has_set_selector_method : std::false_type
{};
template<typename Type>
struct has_set_selector_method<Type, void_t<
    decltype(std::declval<Type&>().set_selector(
        std::declval<const std::string&>()))
>> : std::true_type
{};

// 15.4   Declaration accessor detection
//------------------------------------------------------------------------------
// has_property_method / has_get_property_method
template<typename Type,
         typename = void>
struct has_property_method : std::false_type
{};
template<typename Type>
struct has_property_method<Type, void_t<
    decltype(std::declval<const Type&>().property())
>> : std::true_type
{};

template<typename Type,
         typename = void>
struct has_get_property_method : std::false_type
{};
template<typename Type>
struct has_get_property_method<Type, void_t<
    decltype(std::declval<const Type&>().get_property())
>> : std::true_type
{};

// has_property_access
//   trait: true if `Type` exposes `property()` or `get_property()`.
template<typename Type>
struct has_property_access
{
    static D_CONSTEXPR_VAR bool value =
        ( (has_property_method<Type>::value) ||
          (has_get_property_method<Type>::value) );
};

// has_value_method / has_get_value_method
template<typename Type,
         typename = void>
struct has_value_method : std::false_type
{};
template<typename Type>
struct has_value_method<Type, void_t<
    decltype(std::declval<const Type&>().value())
>> : std::true_type
{};

template<typename Type,
         typename = void>
struct has_get_value_method : std::false_type
{};
template<typename Type>
struct has_get_value_method<Type, void_t<
    decltype(std::declval<const Type&>().get_value())
>> : std::true_type
{};

// has_value_access
//   trait: true if `Type` exposes `value()` or `get_value()`.
template<typename Type>
struct has_value_access
{
    static D_CONSTEXPR_VAR bool value = ( (has_value_method<Type>::value) ||
                                          (has_get_value_method<Type>::value) );
};

// has_importance_method / has_is_important_method
template<typename Type,
         typename = void>
struct has_importance_method : std::false_type
{};
template<typename Type>
struct has_importance_method<Type, void_t<
    decltype(std::declval<const Type&>().importance())
>> : std::true_type
{};

template<typename Type,
         typename = void>
struct has_is_important_method : std::false_type
{};
template<typename Type>
struct has_is_important_method<Type, void_t<
    decltype(std::declval<const Type&>().is_important())
>> : std::true_type
{};

// has_importance_access
//   trait: true if `Type` exposes `importance()` or `is_important()`.
template<typename Type>
struct has_importance_access
{
    static D_CONSTEXPR_VAR bool value =
        ( (has_importance_method<Type>::value) ||
          (has_is_important_method<Type>::value) );
};

// has_origin_method
template<typename Type,
         typename = void>
struct has_origin_method : std::false_type
{};
template<typename Type>
struct has_origin_method<Type, void_t<
    decltype(std::declval<const Type&>().origin())
>> : std::true_type
{};

// has_set_property_method
template<typename Type,
         typename = void>
struct has_set_property_method : std::false_type
{};
template<typename Type>
struct has_set_property_method<Type, void_t<
    decltype(std::declval<Type&>().set_property(
        std::declval<const std::string&>()))
>> : std::true_type
{};

// has_set_value_method
template<typename Type,
         typename = void>
struct has_set_value_method : std::false_type
{};
template<typename Type>
struct has_set_value_method<Type, void_t<
    decltype(std::declval<Type&>().set_value(
        std::declval<const std::string&>()))
>> : std::true_type
{};

// 15.5   Declaration block accessors
//------------------------------------------------------------------------------
// has_declarations_method
//   trait: true if `Type` exposes `declarations()` const
// returning an iterable of declaration nodes.
template<typename Type,
         typename = void>
struct has_declarations_method : std::false_type
{};
template<typename Type>
struct has_declarations_method<Type, void_t<
    decltype(std::declval<const Type&>().declarations())
>> : std::true_type
{};

// has_get_declarations_method
template<typename Type,
         typename = void>
struct has_get_declarations_method : std::false_type
{};
template<typename Type>
struct has_get_declarations_method<Type, void_t<
    decltype(std::declval<const Type&>().get_declarations())
>> : std::true_type
{};

// has_declarations_access
template<typename Type>
struct has_declarations_access
{
    static D_CONSTEXPR_VAR bool value =
        ( (has_declarations_method<Type>::value) ||
          (has_get_declarations_method<Type>::value) );
};

// has_declaration_count_method
template<typename Type,
         typename = void>
struct has_declaration_count_method : std::false_type
{};
template<typename Type>
struct has_declaration_count_method<Type, void_t<
    decltype(std::declval<const Type&>().declaration_count())
>> : std::true_type
{};

// has_find_declaration_method
//   trait: true if `Type` exposes `find_declaration(name)`.
template<typename Type,
         typename = void>
struct has_find_declaration_method : std::false_type
{};
template<typename Type>
struct has_find_declaration_method<Type, void_t<
    decltype(std::declval<const Type&>().find_declaration(
        std::declval<const std::string&>()))
>> : std::true_type
{};

// has_add_declaration_method
template<typename Type,
         typename = void>
struct has_add_declaration_method : std::false_type
{};
template<typename Type>
struct has_add_declaration_method<Type, void_t<
    decltype(std::declval<Type&>().add_declaration(
                                       std::declval<const std::string&>(),
                                       std::declval<const std::string&>()))
>> : std::true_type
{};

// 15.6   Nested rules / children accessors
//------------------------------------------------------------------------------
// has_rules_method
//   trait: true if `Type` exposes `rules()` const returning
// an iterable of nested rules. Stylesheets and grouping at-
// rules expose this; style rules expose it for CSS Nesting.
template<typename Type,
         typename = void>
struct has_rules_method : std::false_type
{};
template<typename Type>
struct has_rules_method<Type, void_t<
    decltype(std::declval<const Type&>().rules())
>> : std::true_type
{};

// has_get_rules_method
template<typename Type,
         typename = void>
struct has_get_rules_method : std::false_type
{};
template<typename Type>
struct has_get_rules_method<Type, void_t<
    decltype(std::declval<const Type&>().get_rules())
>> : std::true_type
{};

// has_rules_access
template<typename Type>
struct has_rules_access
{
    static D_CONSTEXPR_VAR bool value = ( (has_rules_method<Type>::value) ||
                                          (has_get_rules_method<Type>::value) );
};

// has_rule_count_method
template<typename Type,
         typename = void>
struct has_rule_count_method : std::false_type
{};
template<typename Type>
struct has_rule_count_method<Type, void_t<
    decltype(std::declval<const Type&>().rule_count())
>> : std::true_type
{};

// has_add_rule_method
template<typename Type,
         typename = void>
struct has_add_rule_method : std::false_type
{};
template<typename Type>
struct has_add_rule_method<Type, void_t<
    decltype(std::declval<Type&>().add_rule())
>> : std::true_type
{};

// 15.7   Stylesheet level / syntax mode detection
//------------------------------------------------------------------------------
// has_css_level_method
//   trait: true if `Type` exposes `level()` const returning a
// `DCssLevel` enum value.
template<typename Type,
         typename = void>
struct has_css_level_method : std::false_type
{};
template<typename Type>
struct has_css_level_method<Type, void_t<
    decltype(std::declval<const Type&>().level())
>> : std::true_type
{};

// has_get_css_level_method
template<typename Type,
         typename = void>
struct has_get_css_level_method : std::false_type
{};
template<typename Type>
struct has_get_css_level_method<Type, void_t<
    decltype(std::declval<const Type&>().get_level())
>> : std::true_type
{};

// has_css_level_access
template<typename Type>
struct has_css_level_access
{
    static D_CONSTEXPR_VAR bool value =
        ( (has_css_level_method<Type>::value) ||
          (has_get_css_level_method<Type>::value) );
};

// has_syntax_mode_method
template<typename Type,
         typename = void>
struct has_syntax_mode_method : std::false_type
{};
template<typename Type>
struct has_syntax_mode_method<Type, void_t<
    decltype(std::declval<const Type&>().syntax_mode())
>> : std::true_type
{};

// has_get_syntax_mode_method
template<typename Type,
         typename = void>
struct has_get_syntax_mode_method : std::false_type
{};
template<typename Type>
struct has_get_syntax_mode_method<Type, void_t<
    decltype(std::declval<const Type&>().get_syntax_mode())
>> : std::true_type
{};

// has_syntax_mode_access
template<typename Type>
struct has_syntax_mode_access
{
    static D_CONSTEXPR_VAR bool value =
        ( (has_syntax_mode_method<Type>::value) ||
          (has_get_syntax_mode_method<Type>::value) );
};

// 15.8   Render method detection
//------------------------------------------------------------------------------
// has_render_to_css_method
//   trait: true if `Type` exposes
// `render_to_css(std::ostream&)` const.
template<typename Type,
         typename = void>
struct has_render_to_css_method : std::false_type
{};
template<typename Type>
struct has_render_to_css_method<Type, void_t<
    decltype(std::declval<const Type&>().render_to_css(
        std::declval<std::ostream&>()))
>> : std::true_type
{};

// has_render_to_minified_css_method
template<typename Type,
         typename = void>
struct has_render_to_minified_css_method : std::false_type
{};
template<typename Type>
struct has_render_to_minified_css_method<Type, void_t<
    decltype(std::declval<const Type&>().render_to_minified_css(
        std::declval<std::ostream&>()))
>> : std::true_type
{};

// has_render_to_scss_method
template<typename Type,
         typename = void>
struct has_render_to_scss_method : std::false_type
{};
template<typename Type>
struct has_render_to_scss_method<Type, void_t<
    decltype(std::declval<const Type&>().render_to_scss(
        std::declval<std::ostream&>()))
>> : std::true_type
{};

// has_any_render_method
template<typename Type>
struct has_any_render_method
{
    static D_CONSTEXPR_VAR bool value =
        ( (has_render_to_css_method<Type>::value)           ||
          (has_render_to_minified_css_method<Type>::value)  ||
          (has_render_to_scss_method<Type>::value) );
};

// 15.9   Composite classifiers
//------------------------------------------------------------------------------
// is_css_declaration
//   trait: true if `Type` satisfies the declaration protocol
// (property-name accessor + value accessor).
template<typename Type>
struct is_css_declaration
{
    static D_CONSTEXPR_VAR bool value = ( (has_property_access<Type>::value) &&
                                          (has_value_access<Type>::value) );
};

// is_css_declaration_loose
//   trait: looser variant - property-name accessor alone.
template<typename Type>
struct is_css_declaration_loose
{
    static D_CONSTEXPR_VAR bool value =
        has_property_access<Type>::value;
};

// is_css_rule
//   trait: true if `Type` satisfies the rule protocol -
// rule-kind accessor plus selector OR at-keyword OR
// declarations OR rules access.
template<typename Type>
struct is_css_rule
{
    static D_CONSTEXPR_VAR bool value =
        ( (has_rule_kind_access<Type>::value) &&
          ( (has_selector_access<Type>::value)      ||
            (has_at_keyword_access<Type>::value)    ||
            (has_declarations_access<Type>::value)  ||
            (has_rules_access<Type>::value) ) );
};

// is_css_rule_loose
//   trait: looser variant - rule-kind accessor alone.
template<typename Type>
struct is_css_rule_loose
{
    static D_CONSTEXPR_VAR bool value =
        has_rule_kind_access<Type>::value;
};

// is_css_style_rule
//   trait: true if `Type` is identifiable as a style rule -
// has selector access AND declaration access.
template<typename Type>
struct is_css_style_rule
{
    static D_CONSTEXPR_VAR bool value =
        ( (has_selector_access<Type>::value) &&
          (has_declarations_access<Type>::value) );
};

// is_css_at_rule
//   trait: true if `Type` is identifiable as an at-rule -
// has at-keyword access.
template<typename Type>
struct is_css_at_rule
{
    static D_CONSTEXPR_VAR bool value =
        has_at_keyword_access<Type>::value;
};

// is_css_stylesheet
//   trait: true if `Type` satisfies the stylesheet protocol
// - level / syntax accessor plus rule traversal.
template<typename Type>
struct is_css_stylesheet
{
    static D_CONSTEXPR_VAR bool value =
        ( ( (has_css_level_access<Type>::value) ||
            (has_syntax_mode_access<Type>::value) ) &&
          (has_rules_access<Type>::value) );
};

// is_css_stylesheet_loose
//   trait: looser variant - rules access alone.
template<typename Type>
struct is_css_stylesheet_loose
{
    static D_CONSTEXPR_VAR bool value =
        has_rules_access<Type>::value;
};

// 15.10  Classification structs
//------------------------------------------------------------------------------
// DCssDeclarationClass
//   struct: comprehensive classification of a declaration-
// shaped type.
template<typename Type>
struct DCssDeclarationClass
{
    static D_CONSTEXPR_VAR bool is_decl         =
        is_css_declaration<Type>::value;
    static D_CONSTEXPR_VAR bool has_property    =
        has_property_access<Type>::value;
    static D_CONSTEXPR_VAR bool has_value       =
        has_value_access<Type>::value;
    static D_CONSTEXPR_VAR bool has_importance  =
        has_importance_access<Type>::value;
    static D_CONSTEXPR_VAR bool has_origin      =
        has_origin_method<Type>::value;
    static D_CONSTEXPR_VAR bool has_set_property =
        has_set_property_method<Type>::value;
    static D_CONSTEXPR_VAR bool has_set_value   =
        has_set_value_method<Type>::value;
};

// DCssRuleClass
//   struct: comprehensive classification of a rule-shaped
// type.
template<typename Type>
struct DCssRuleClass
{
    static D_CONSTEXPR_VAR bool is_rule          =
        is_css_rule<Type>::value;
    static D_CONSTEXPR_VAR bool is_style_rule    =
        is_css_style_rule<Type>::value;
    static D_CONSTEXPR_VAR bool is_at_rule       =
        is_css_at_rule<Type>::value;
    static D_CONSTEXPR_VAR bool has_kind         =
        has_rule_kind_access<Type>::value;
    static D_CONSTEXPR_VAR bool has_at_kind      =
        has_at_rule_kind_access<Type>::value;
    static D_CONSTEXPR_VAR bool has_at_keyword   =
        has_at_keyword_access<Type>::value;
    static D_CONSTEXPR_VAR bool has_prelude      =
        has_prelude_access<Type>::value;
    static D_CONSTEXPR_VAR bool has_selector     =
        has_selector_access<Type>::value;
    static D_CONSTEXPR_VAR bool has_selectors    =
        has_selectors_method<Type>::value;
    static D_CONSTEXPR_VAR bool has_declarations =
        has_declarations_access<Type>::value;
    static D_CONSTEXPR_VAR bool has_rules        =
        has_rules_access<Type>::value;
    static D_CONSTEXPR_VAR bool can_find_decl    =
        has_find_declaration_method<Type>::value;
    static D_CONSTEXPR_VAR bool can_add_decl     =
        has_add_declaration_method<Type>::value;
};

// DCssStylesheetClass
//   struct: comprehensive classification of a stylesheet-
// shaped type.
template<typename Type>
struct DCssStylesheetClass
{
    static D_CONSTEXPR_VAR bool is_sheet         =
        is_css_stylesheet<Type>::value;
    static D_CONSTEXPR_VAR bool has_level        =
        has_css_level_access<Type>::value;
    static D_CONSTEXPR_VAR bool has_syntax       =
        has_syntax_mode_access<Type>::value;
    static D_CONSTEXPR_VAR bool has_rules        =
        has_rules_access<Type>::value;
    static D_CONSTEXPR_VAR bool can_render_css   =
        has_render_to_css_method<Type>::value;
    static D_CONSTEXPR_VAR bool can_render_min   =
        has_render_to_minified_css_method<Type>::value;
    static D_CONSTEXPR_VAR bool can_render_scss  =
        has_render_to_scss_method<Type>::value;
};

// 15.11  Backend completeness
//------------------------------------------------------------------------------
// has_rule_type_alias
//   trait: true if `Type` exposes a nested `rule_type` alias.
template<typename Type,
         typename = void>
struct has_rule_type_alias : std::false_type
{};
template<typename Type>
struct has_rule_type_alias<Type, void_t<
    typename clean_t<Type>::rule_type
>> : std::true_type
{};

// has_declaration_type_alias
template<typename Type,
         typename = void>
struct has_declaration_type_alias : std::false_type
{};
template<typename Type>
struct has_declaration_type_alias<Type, void_t<
    typename clean_t<Type>::declaration_type
>> : std::true_type
{};

// has_stylesheet_type_alias
template<typename Type,
         typename = void>
struct has_stylesheet_type_alias : std::false_type
{};
template<typename Type>
struct has_stylesheet_type_alias<Type, void_t<
    typename clean_t<Type>::stylesheet_type
>> : std::true_type
{};

// has_make_stylesheet_method
//   trait: true if `Type` exposes a static factory
// `make_stylesheet()` returning a `stylesheet_type`.
template<typename Type,
         typename = void>
struct has_make_stylesheet_method : std::false_type
{};
template<typename Type>
struct has_make_stylesheet_method<Type, void_t<
    decltype(clean_t<Type>::make_stylesheet())
>> : std::true_type
{};

// is_css_backend_complete
//   trait: true if `Type` exposes the full CSS backend
// protocol - every nested type alias.
template<typename Type>
struct is_css_backend_complete
{
    static D_CONSTEXPR_VAR bool value =
        ( (has_rule_type_alias<Type>::value)         &&
          (has_declaration_type_alias<Type>::value)  &&
          (has_stylesheet_type_alias<Type>::value) );
};

// 15.12  Variable templates
//------------------------------------------------------------------------------
#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES

    template<typename Type>
    D_CONSTEXPR_VAR bool has_rule_kind_access_v =
        has_rule_kind_access<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool has_property_access_v =
        has_property_access<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool has_value_access_v =
        has_value_access<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool has_importance_access_v =
        has_importance_access<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool has_selector_access_v =
        has_selector_access<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool has_declarations_access_v =
        has_declarations_access<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool has_rules_access_v =
        has_rules_access<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool has_at_keyword_access_v =
        has_at_keyword_access<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool has_any_render_method_v =
        has_any_render_method<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool is_css_declaration_v =
        is_css_declaration<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool is_css_rule_v =
        is_css_rule<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool is_css_rule_loose_v =
        is_css_rule_loose<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool is_css_style_rule_v =
        is_css_style_rule<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool is_css_at_rule_v =
        is_css_at_rule<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool is_css_stylesheet_v =
        is_css_stylesheet<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool is_css_stylesheet_loose_v =
        is_css_stylesheet_loose<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool is_css_backend_complete_v =
        is_css_backend_complete<Type>::value;

#endif  // variable templates

}   // namespace css
NS_END  // djinterp

#if D_ENV_CPP_FEATURE_LANG_CONCEPTS

NS_DJINTERP

namespace css {

// 15.13  Declaration concepts
//------------------------------------------------------------------------------
// css_declaration_type
//   concept: satisfied by any type that satisfies the CSS
// declaration protocol (property + value accessors).
template<typename Type>
concept css_declaration_type =
    is_css_declaration<Type>::value;

// css_declaration_loose_type
//   concept: looser variant - property accessor alone.
template<typename Type>
concept css_declaration_loose_type =
    is_css_declaration_loose<Type>::value;

// important_aware_declaration
//   concept: a declaration exposing importance state.
template<typename Type>
concept important_aware_declaration =
    ( ( css_declaration_type<Type> ) &&
      ( has_importance_access<Type>::value ) );

// origin_aware_declaration
//   concept: a declaration exposing cascade-origin state.
template<typename Type>
concept origin_aware_declaration = ( ( css_declaration_type<Type> ) &&
                                     ( has_origin_method<Type>::value ) );

// 15.14  Rule concepts
//------------------------------------------------------------------------------
// css_rule_type
//   concept: satisfied by any type that satisfies the CSS
// rule protocol (rule-kind accessor plus selector / at-keyword
// / declarations / rules access).
template<typename Type>
concept css_rule_type =
    is_css_rule<Type>::value;

// css_rule_loose_type
//   concept: looser variant - rule-kind accessor alone.
template<typename Type>
concept css_rule_loose_type =
    is_css_rule_loose<Type>::value;

// css_style_rule_type
//   concept: a rule identifiable as a style rule (selector +
// declarations).
template<typename Type>
concept css_style_rule_type =
    is_css_style_rule<Type>::value;

// css_at_rule_type
//   concept: a rule identifiable as an at-rule (has at-keyword
// access).
template<typename Type>
concept css_at_rule_type =
    is_css_at_rule<Type>::value;

// nestable_css_rule_type
//   concept: a rule whose body may host nested rules (CSS
// Nesting / SCSS).
template<typename Type>
concept nestable_css_rule_type = ( ( css_rule_type<Type> ) &&
                                   ( has_rules_access<Type>::value ) );

// declaration_holding_rule_type
//   concept: a rule whose body is a declaration block.
template<typename Type>
concept declaration_holding_rule_type =
    ( ( css_rule_type<Type> ) &&
      ( has_declarations_access<Type>::value ) );

// queryable_rule_type
//   concept: a rule supporting find_declaration().
template<typename Type>
concept queryable_rule_type = ( ( css_rule_type<Type> ) &&
                                ( has_find_declaration_method<Type>::value ) );

// 15.15  Stylesheet concepts
//------------------------------------------------------------------------------
// css_stylesheet_type
//   concept: a stylesheet exposing level-or-syntax accessor
// plus rule traversal.
template<typename Type>
concept css_stylesheet_type =
    is_css_stylesheet<Type>::value;

// css_stylesheet_loose_type
//   concept: looser variant - rules access alone.
template<typename Type>
concept css_stylesheet_loose_type =
    is_css_stylesheet_loose<Type>::value;

// levelled_css_stylesheet
//   concept: a stylesheet exposing the css-level accessor.
template<typename Type>
concept levelled_css_stylesheet = ( ( css_stylesheet_type<Type> ) &&
                                    ( has_css_level_access<Type>::value ) );

// flavoured_css_stylesheet
//   concept: a stylesheet exposing the syntax-mode accessor.
template<typename Type>
concept flavoured_css_stylesheet = ( ( css_stylesheet_type<Type> ) &&
                                     ( has_syntax_mode_access<Type>::value ) );

// 15.16  Capability concepts
//------------------------------------------------------------------------------
// mutable_css_declaration
//   concept: a declaration exposing both property and value
// mutators.
template<typename Type>
concept mutable_css_declaration = ( ( css_declaration_type<Type> )            &&
                                    ( has_set_property_method<Type>::value )  &&
                                    ( has_set_value_method<Type>::value ) );

// mutable_css_rule
//   concept: a rule exposing the add_declaration mutator.
template<typename Type>
concept mutable_css_rule = ( ( css_rule_type<Type> ) &&
                             ( has_add_declaration_method<Type>::value ) );

// 15.17  Render-target concepts
//------------------------------------------------------------------------------
// css_renderable_stylesheet
//   concept: a stylesheet exposing render_to_css.
template<typename Type>
concept css_renderable_stylesheet =
    has_render_to_css_method<Type>::value;

// minifiable_stylesheet
//   concept: a stylesheet exposing render_to_minified_css.
template<typename Type>
concept minifiable_stylesheet =
    has_render_to_minified_css_method<Type>::value;

// scss_renderable_stylesheet
//   concept: a stylesheet exposing render_to_scss.
template<typename Type>
concept scss_renderable_stylesheet =
    has_render_to_scss_method<Type>::value;

// 15.18  Composite concepts
//------------------------------------------------------------------------------
// full_css_stylesheet
//   concept: a stylesheet exposing every render target plus
// both metadata accessors.
template<typename Type>
concept full_css_stylesheet = ( ( css_stylesheet_type<Type> )        &&
                                ( levelled_css_stylesheet<Type> )    &&
                                ( flavoured_css_stylesheet<Type> )   &&
                                ( css_renderable_stylesheet<Type> )  &&
                                ( minifiable_stylesheet<Type> )      &&
                                ( scss_renderable_stylesheet<Type> ) );

// 15.19  Backend concepts
//------------------------------------------------------------------------------
// css_backend_type
//   concept: satisfied by any type tagged with
// `DCssBackendTag`.
template<typename Type>
concept css_backend_type =
    is_css_backend<Type>::value;

// complete_css_backend
//   concept: a CSS backend that additionally exposes the full
// nested-type-alias protocol AND a make_stylesheet factory.
template<typename Type>
concept complete_css_backend = ( ( css_backend_type<Type> )                &&
                                 ( is_css_backend_complete<Type>::value )  &&
                                 ( has_make_stylesheet_method<Type>::value ) );

}   // namespace css
NS_END  // djinterp

#endif  // D_ENV_CPP_FEATURE_LANG_CONCEPTS


//==============================================================================
// 16. NATIVE COLOR & FONT  ->  CSS VALUE FORMATTING
//==============================================================================

NS_DJINTERP

namespace css {

/**
 * @brief Maps a colour channel in [0, 1] to an 8-bit integer, rounded and
 *        clamped.
 *
 * @param[in] _v  the channel.
 * @return 0 to 255.
 */
inline
int
css_channel_to_255(
    ::djinterp::channel_t _v
)
{
    int i = static_cast<int>(_v * 255.0f + 0.5f);

    return (i < 0) ? 0 : ((i > 255) ? 255 : i);
}

/**
 * @brief Formats an RGB colour as a CSS value, "#rrggbb".
 *
 * @param[in] _c  the colour.
 * @return the value.
 */
inline
DCssString
to_css_color(
    const ::djinterp::DRgb& _c
)
{
    char buf[8];  // filled before it is read
    std::snprintf(buf,
                  sizeof(buf),
                  "#%02x%02x%02x",
                  css_channel_to_255(_c.r),
                  css_channel_to_255(_c.g),
                  css_channel_to_255(_c.b));

    return DCssString(buf);
}

/**
 * @brief Formats an RGBA colour as a CSS value, "rgba(r, g, b, a)".
 *
 * @param[in] _c  the colour.
 * @return the value.
 */
inline
DCssString
to_css_color(
    const ::djinterp::DRgba& _c
)
{
    std::ostringstream os;
    os << "rgba(" << css_channel_to_255(_c.r) << ", "
                  << css_channel_to_255(_c.g) << ", "
                  << css_channel_to_255(_c.b) << ", " << _c.a << ")";

    return os.str();
}

/**
 * @brief Formats any other native colour model as a CSS value, "#rrggbb",
 *        through the RGB hub.
 *
 * @tparam    Model  a colour model other than DRgb.
 * @param[in] _c     the colour.
 * @return the value.
 */
template<typename Model,
         typename = typename std::enable_if<
             ( (::djinterp::is_color_model<Model>::value) &&
               (!std::is_same<clean_t<Model>,
                              ::djinterp::DRgb>::value) )>::type>
DCssString
to_css_color(
    const Model& _c
)
{
    return to_css_color(::djinterp::color_cast< ::djinterp::DRgb >(_c));
}

/**
 * @brief Projects a native font's family onto CSS's font-family value.
 *
 * @tparam    Feat   the font's feature flags.
 * @tparam    Color  the font's colour type.
 * @param[in] _f     the font.
 * @return the family, or "inherit" where it is empty.
 */
template<unsigned Feat,
         typename Color>
DCssString
to_css_font_family(
    const ::djinterp::DFont<Feat, Color>& _f
)
{
    return _f.family.empty() ? DCssString("inherit") : DCssString(_f.family);
}

/**
 * @brief Spells a font size's unit as CSS spells it: pt, px, em or %; device
 *        units, already resolved for a screen, as px.
 *
 * @param[in] _unit  the unit.
 * @return the unit's CSS spelling.
 */
inline
const char*
css_font_size_unit(
    ::djinterp::DFontSizeUnit _unit
) D_NOEXCEPT
{
    switch (_unit)
    {
        case ::djinterp::DFontSizeUnit::points:  return "pt";
        case ::djinterp::DFontSizeUnit::em:      return "em";
        case ::djinterp::DFontSizeUnit::percent: return "%";
        default:                                 return "px";
    }
}

/**
 * @brief Projects a native font's size onto CSS's font-size value, in the
 *        font's own unit, so a 12-point font is "12pt".
 *
 * @tparam    Feat   the font's feature flags.
 * @tparam    Color  the font's colour type.
 * @param[in] _f     the font.
 * @return the value.
 */
template<unsigned Feat,
         typename Color>
DCssString
to_css_font_size(
    const ::djinterp::DFont<Feat, Color>& _f
)
{
    std::ostringstream os;
    os << _f.size << css_font_size_unit(_f.size_unit);

    return os.str();
}

/**
 * @brief Projects a native font's effective weight onto CSS's numeric
 *        font-weight.
 *
 * @tparam    Feat   the font's feature flags.
 * @tparam    Color  the font's colour type.
 * @param[in] _f     the font.
 * @return the value, such as "400".
 */
template<unsigned Feat,
         typename Color>
DCssString
to_css_font_weight(
    const ::djinterp::DFont<Feat, Color>& _f
)
{
    return DCssString(std::to_string(::djinterp::fn_effective_weight(_f)));
}

/**
 * @brief Projects a native font's slant onto CSS's font-style.
 *
 * @tparam    Feat   the font's feature flags.
 * @tparam    Color  the font's colour type.
 * @param[in] _f     the font.
 * @return "italic", "oblique" or "normal".
 */
template<unsigned Feat,
         typename Color>
DCssString
to_css_font_style(
    const ::djinterp::DFont<Feat, Color>& _f
)
{
    switch (_f.slant)
    {
        case ::djinterp::DFontSlant::italic:  return DCssString("italic");
        case ::djinterp::DFontSlant::oblique: return DCssString("oblique");
        default:                              return DCssString("normal");
    }
}

/**
 * @brief Writes CSS's `font` shorthand for a native font, "[style] [weight]
 *        size family": the size and family always, the style and weight only
 *        where they are not the defaults.
 *
 * @tparam    Feat   the font's feature flags.
 * @tparam    Color  the font's colour type.
 * @param[in] _f     the font.
 * @return the value.
 */
template<unsigned Feat,
         typename Color>
DCssString
to_css_font(
    const ::djinterp::DFont<Feat, Color>& _f
)
{
    std::ostringstream os;

    const DCssString style = to_css_font_style(_f);
    if (style != "normal")
    {
        os << style << " ";
    }

    const unsigned w =
        static_cast<unsigned>(::djinterp::fn_effective_weight(_f));
    if (w != 400u)
    {
        os << w << " ";
    }

    os << to_css_font_size(_f) << " " << to_css_font_family(_f);

    return os.str();
}

}   // namespace css
NS_END  // djinterp

#endif  // floor, for now

#endif  // DJINTERP_TEXT_CSS_HPP
