/*******************************************************************************
* djinterp [text]                                                       less.hpp
*
* Foundational Less module for the djinterp framework.
*   Layered on top of the CSS module: a Less stylesheet is a CSS stylesheet plus
* the Less-language extensions (variables, mixins, guards, extension, parametric
* mixins, namespaces, interpolation, escaping, operations, plugins). The Less
* facades extend the CSS facades so that storage and memory layout are unchanged
* below the extension surface; Less-specific behaviour is added via methods and
* free functions only - never via additional state on the inherited CSS shape.
*
*   Zero overhead:
*     - The Less rule-kind enum is `re_std::uint8_t`-backed.
*     - Category and classification predicates are `D_CONSTEXPR`.
*     - Built-in function name constants live as
*       `static D_CONSTEXPR_VAR const char*` literal pointers (no
*       allocation, no dynamic init).
*     - The Less facades inherit from CSS facades and add no data
*       members of their own.
*
*   Library agnosticism. This header pulls in the CSS module and nothing else
* beyond the standard library. Adapter backends for less.js IPC, less-cpp, etc.
* are detected structurally via the trait layer.
*
*   Key differences from Sass:
*     - Variables use `@name: value;` (not `$name: value;`).
*     - Mixins are not a separate declaration form - any rule
*       `.name() { ... }` or `.name { ... }` is callable.
*     - Mixin guards use `when (...)` after the parameter list.
*     - Extension uses `:extend(selector)` pseudo or `&:extend(...)`.
*     - No module system - everything is `@import` (with optional
*       filter keywords: `(less)`, `(css)`, `(reference)`, `(once)`,
*       `(multiple)`, `(inline)`, `(optional)`).
*     - Interpolation uses `@{name}` (not `#{name}`).
*     - Namespaces are nested mixins acting as scoped accessors.
*
* HOW TO USE
* ----------
*   Include less_template.hpp to build Less stylesheets; this header alone gives
* the Less rule kinds and their classifiers, the built-in function names, and
* the backend traits.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/text/css/less/less.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.10
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SHARED TYPES & CONSTANTS
    ------------------------
2.  LESS DIALECT ENUM
    -----------------
3.  LESS RULE KIND ENUM
    -------------------
4.  LESS AT-RULE KIND ENUM
    ----------------------
5.  IMPORT OPTIONS / MERGE MODE
    ---------------------------
6.  RULE CATEGORY CLASSIFICATION
    ----------------------------
7.  BUILT-IN FUNCTION NAMESPACE
    ---------------------------
8.  AT-RULE NAME NAMESPACE
    ----------------------
9.  KIND <-> NAME MAPPING
    ---------------------
10. BACKEND TAG DISPATCH
    --------------------
11. BACKEND DETECTION
    -----------------
12. SUB-MODULE INCLUDES
    -------------------
*/

#ifndef DJINTERP_TEXT_CSS_LESS_HPP
#define DJINTERP_TEXT_CSS_LESS_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER


// std
// djinterp
#include "../../../djinterp.hpp"  // framework root
#include "../css.hpp"             // css_internal_streq_ci
// re_std
#include "../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint8_t


//==============================================================================
// 1.  SHARED TYPES & CONSTANTS
//==============================================================================

NS_DJINTERP

NS_LESS

// DLessString
//   type: alias for the string type used throughout the less
// module.
using DLessString = ::djinterp::css::DCssString;

// D_LESS_VARIABLE_PREFIX
//   constant: prefix character for Less variables ("@").
#ifndef D_LESS_VARIABLE_PREFIX
    #define D_LESS_VARIABLE_PREFIX      "@"
#endif

// D_LESS_INTERPOLATION_OPEN / CLOSE
//   constant: delimiters for Less interpolation ("@{name}").
#ifndef D_LESS_INTERPOLATION_OPEN
    #define D_LESS_INTERPOLATION_OPEN   "@{"
#endif
#ifndef D_LESS_INTERPOLATION_CLOSE
    #define D_LESS_INTERPOLATION_CLOSE  "}"
#endif

// D_LESS_ESCAPE_PREFIX
//   constant: prefix for Less string escaping (`~"..."`).
#ifndef D_LESS_ESCAPE_PREFIX
    #define D_LESS_ESCAPE_PREFIX        "~"
#endif


//==============================================================================
// 2.  LESS DIALECT ENUM
//==============================================================================

// DLessDialect
//   enum: identifies the implementation / spec target.
enum class DLessDialect : re_std::uint8_t
{
    less_js,            // less.js (canonical implementation)
    less_node,          // less-node CLI (same engine, different host)
    less_browser,       // browser-side less.js
    less_cpp,           // less-cpp (community port)
    custom,
    unspecified
};


//==============================================================================
// 3.  LESS RULE KIND ENUM
//==============================================================================

// DLessRuleKind
//   enum: discriminator for Less-specific rule kinds. The
// standard CSS rule kinds remain reachable through the
// inherited CSS layer; this enum captures the additions Less
// introduces.
enum class DLessRuleKind : re_std::uint8_t
{
    // declarations
    variable_declaration,       // @name: value;
    property_variable,          // $name reference inside a value (Less 3.5+)

    // mixin model (Less mixins are just rules whose selector
    // happens to be callable, but it is useful to surface
    // the role explicitly when known)
    mixin_definition,           // .name(params) { ... } with body
    mixin_call,                 // .name(args); top-level invocation
    parametric_mixin,           // mixin with a parameter list
    rule_set_alias,             // .name() { ... }; - pattern-matching
                                //   mixin with the trailing ; to
                                //   suppress emission

    // extension
    extend_statement,           // &:extend(selector);
    extend_inside_selector,     // selector:extend(target) { ... }

    // guards
    guarded_mixin,              // .name() when (condition) { ... }
    guard_condition,            // when (condition) - statement form

    // imports
    import_with_options,        // @import (reference) 'file.less';
    plugin_import,              // @plugin 'name';

    // namespaces
    namespace_definition,       // #namespace { ... }
    namespace_access,           // #namespace > .mixin

    // detached rulesets (Less 1.7+)
    detached_ruleset_declaration,   // @name: { ... };
    detached_ruleset_call,          // @name();

    // interpolated selectors / property names
    interpolated_selector,
    interpolated_property,

    // sentinel
    unknown = 255
};


//==============================================================================
// 4.  LESS AT-RULE KIND ENUM
//==============================================================================

// DLessAtRuleKind
//   enum: refines `css::DCssAtRuleKind` with Less-specific
// at-keywords. Less reuses CSS at-rules unchanged, so the
// additions are limited.
enum class DLessAtRuleKind : re_std::uint8_t
{
    import_,                    // @import (with Less filter options)
    plugin,                     // @plugin (Less plugin import)
    options,                    // @options (Less options directive)
    custom,
    unknown = 255
};


//==============================================================================
// 5.  IMPORT OPTIONS / MERGE MODE
//==============================================================================

// DLessImportOption
//   enum: bitmask of options applicable to `@import` in Less.
// Multiple flags may be combined.
enum DLessImportOption : unsigned
{
    lio_none      = 0u,
    lio_reference = 1u << 0,    // (reference) - import without emit
    lio_inline_   = 1u << 1,    // (inline) - copy raw content
    lio_less      = 1u << 2,    // (less) - force Less parsing
    lio_css       = 1u << 3,    // (css) - emit unchanged
    lio_once      = 1u << 4,    // (once) - default behaviour
    lio_multiple  = 1u << 5,    // (multiple) - re-import
    lio_optional  = 1u << 6     // (optional) - skip if missing
};

// DLessMergeMode
//   enum: how a Less declaration carrying `+` or `+_` should
// be merged with previously-encountered declarations sharing
// the same property name.
enum class DLessMergeMode : re_std::uint8_t
{
    none,                       // no merge (default)
    comma,                      // `prop+: ...` - comma-merge
    space                       // `prop+_: ...` - space-merge
};


//==============================================================================
// 6.  RULE CATEGORY CLASSIFICATION
//==============================================================================

// DLessRuleCategory
//   enum: bitmask describing the categorical properties of a
// Less rule kind. Backed by `unsigned`.
enum DLessRuleCategory : unsigned
{
    lrc_none           = 0u,
    lrc_declaration    = 1u <<  0,  // declares a variable / mixin
    lrc_mixin          = 1u <<  1,  // mixin-related (def / call)
    lrc_invocation     = 1u <<  2,  // calls a mixin
    lrc_extension      = 1u <<  3,  // :extend(...)
    lrc_guard          = 1u <<  4,  // `when` clause
    lrc_import         = 1u <<  5,  // @import / @plugin
    lrc_namespace      = 1u <<  6,  // #ns { ... } scope
    lrc_interpolation  = 1u <<  7,  // `@{name}` inside selector / property
    lrc_detached       = 1u <<  8,  // detached ruleset declaration / call
    lrc_grouping       = 1u <<  9,  // hosts nested rules
    lrc_property_ref   = 1u << 10   // $name reference
};

/**
 * @brief Gives a Less rule kind's category mask.
 *
 * @param[in] _k  the kind.
 * @return the mask.
 */
D_CONSTEXPR_INLINE
unsigned
less_category_for_rule_kind(
    DLessRuleKind _k
)
{
    using K = DLessRuleKind;

    return (_k == K::variable_declaration)          ? (lrc_declaration)
         : (_k == K::property_variable)             ? (lrc_property_ref)

         : (_k == K::mixin_definition)              ? (lrc_declaration
                                                       | lrc_mixin
                                                       | lrc_grouping)
         : (_k == K::mixin_call)                    ? (lrc_invocation
                                                       | lrc_mixin)
         : (_k == K::parametric_mixin)              ? (lrc_declaration
                                                       | lrc_mixin
                                                       | lrc_grouping)
         : (_k == K::rule_set_alias)                ? (lrc_declaration
                                                       | lrc_mixin
                                                       | lrc_grouping)

         : (_k == K::extend_statement)              ? (lrc_extension)
         : (_k == K::extend_inside_selector)        ? (lrc_extension)

         : (_k == K::guarded_mixin)                 ? (lrc_declaration
                                                       | lrc_mixin | lrc_guard
                                                       | lrc_grouping)
         : (_k == K::guard_condition)               ? (lrc_guard | lrc_grouping)

         : (_k == K::import_with_options)           ? (lrc_import)
         : (_k == K::plugin_import)                 ? (lrc_import)

         : (_k == K::namespace_definition)          ? (lrc_namespace
                                                       | lrc_grouping)
         : (_k == K::namespace_access)              ? (lrc_namespace
                                                       | lrc_invocation)

         : (_k == K::detached_ruleset_declaration)  ? (lrc_declaration
                                                       | lrc_detached
                                                       | lrc_grouping)
         : (_k == K::detached_ruleset_call)         ? (lrc_invocation
                                                       | lrc_detached)

         : (_k == K::interpolated_selector)         ? (lrc_interpolation)
         : (_k == K::interpolated_property)         ? (lrc_interpolation)

         :    lrc_none;
}

/**
 * @brief Tells whether a Less rule concerns mixins: a definition, a call, a
 *        parametric mixin.
 *
 * @param[in] _k  the kind.
 * @return true if it does.
 */
D_CONSTEXPR_INLINE
bool
is_less_mixin_kind(
    DLessRuleKind _k
)
{
    return ((less_category_for_rule_kind(_k) & lrc_mixin) != 0u);
}

/**
 * @brief Tells whether a Less rule is an :extend statement.
 *
 * @param[in] _k  the kind.
 * @return true if it is.
 */
D_CONSTEXPR_INLINE
bool
is_less_extension_kind(
    DLessRuleKind _k
)
{
    return ((less_category_for_rule_kind(_k) & lrc_extension) != 0u);
}

/**
 * @brief Tells whether a Less rule carries a `when` guard.
 *
 * @param[in] _k  the kind.
 * @return true if it does.
 */
D_CONSTEXPR_INLINE
bool
is_less_guarded_kind(
    DLessRuleKind _k
)
{
    return ((less_category_for_rule_kind(_k) & lrc_guard) != 0u);
}

/**
 * @brief Tells whether a Less rule concerns namespaces.
 *
 * @param[in] _k  the kind.
 * @return true if it does.
 */
D_CONSTEXPR_INLINE
bool
is_less_namespace_kind(
    DLessRuleKind _k
)
{
    return ((less_category_for_rule_kind(_k) & lrc_namespace) != 0u);
}

/**
 * @brief Tells whether a Less rule is @import or @plugin.
 *
 * @param[in] _k  the kind.
 * @return true if it is.
 */
D_CONSTEXPR_INLINE
bool
is_less_import_kind(
    DLessRuleKind _k
)
{
    return ((less_category_for_rule_kind(_k) & lrc_import) != 0u);
}

/**
 * @brief Tells whether a Less rule hosts nested rules.
 *
 * @param[in] _k  the kind.
 * @return true if it does.
 */
D_CONSTEXPR_INLINE
bool
is_less_grouping_kind(
    DLessRuleKind _k
)
{
    return ((less_category_for_rule_kind(_k) & lrc_grouping) != 0u);
}


//==============================================================================
// 7.  BUILT-IN FUNCTION NAMESPACE
//==============================================================================

// fns
//   namespace: name constants for commonly-used built-in
// functions in Less.
namespace fns
{

    // string
    static D_CONSTEXPR_VAR const char* e                = "e";
    static D_CONSTEXPR_VAR const char* escape           = "escape";
    static D_CONSTEXPR_VAR const char* format           = "%";
    static D_CONSTEXPR_VAR const char* replace          = "replace";

    // logical
    static D_CONSTEXPR_VAR const char* if_              = "if";
    static D_CONSTEXPR_VAR const char* boolean          = "boolean";

    // list
    static D_CONSTEXPR_VAR const char* length           = "length";
    static D_CONSTEXPR_VAR const char* extract          = "extract";
    static D_CONSTEXPR_VAR const char* range            = "range";
    static D_CONSTEXPR_VAR const char* each             = "each";

    // math
    static D_CONSTEXPR_VAR const char* ceil             = "ceil";
    static D_CONSTEXPR_VAR const char* floor            = "floor";
    static D_CONSTEXPR_VAR const char* percentage       = "percentage";
    static D_CONSTEXPR_VAR const char* round            = "round";
    static D_CONSTEXPR_VAR const char* sqrt             = "sqrt";
    static D_CONSTEXPR_VAR const char* abs              = "abs";
    static D_CONSTEXPR_VAR const char* sin              = "sin";
    static D_CONSTEXPR_VAR const char* cos              = "cos";
    static D_CONSTEXPR_VAR const char* tan              = "tan";
    static D_CONSTEXPR_VAR const char* asin             = "asin";
    static D_CONSTEXPR_VAR const char* acos             = "acos";
    static D_CONSTEXPR_VAR const char* atan             = "atan";
    static D_CONSTEXPR_VAR const char* pi               = "pi";
    static D_CONSTEXPR_VAR const char* pow              = "pow";
    static D_CONSTEXPR_VAR const char* mod              = "mod";
    static D_CONSTEXPR_VAR const char* min              = "min";
    static D_CONSTEXPR_VAR const char* max              = "max";

    // type predicates
    static D_CONSTEXPR_VAR const char* isnumber         = "isnumber";
    static D_CONSTEXPR_VAR const char* isstring         = "isstring";
    static D_CONSTEXPR_VAR const char* iscolor          = "iscolor";
    static D_CONSTEXPR_VAR const char* iskeyword        = "iskeyword";
    static D_CONSTEXPR_VAR const char* isurl            = "isurl";
    static D_CONSTEXPR_VAR const char* ispixel          = "ispixel";
    static D_CONSTEXPR_VAR const char* isem             = "isem";
    static D_CONSTEXPR_VAR const char* ispercentage     = "ispercentage";
    static D_CONSTEXPR_VAR const char* isunit           = "isunit";
    static D_CONSTEXPR_VAR const char* isruleset        = "isruleset";
    static D_CONSTEXPR_VAR const char* isdefined        = "isdefined";

    // color definition
    static D_CONSTEXPR_VAR const char* rgb              = "rgb";
    static D_CONSTEXPR_VAR const char* rgba             = "rgba";
    static D_CONSTEXPR_VAR const char* argb             = "argb";
    static D_CONSTEXPR_VAR const char* hsl              = "hsl";
    static D_CONSTEXPR_VAR const char* hsla             = "hsla";
    static D_CONSTEXPR_VAR const char* hsv              = "hsv";
    static D_CONSTEXPR_VAR const char* hsva             = "hsva";
    static D_CONSTEXPR_VAR const char* hwb              = "hwb";

    // color channel
    static D_CONSTEXPR_VAR const char* hue              = "hue";
    static D_CONSTEXPR_VAR const char* saturation       = "saturation";
    static D_CONSTEXPR_VAR const char* lightness        = "lightness";
    static D_CONSTEXPR_VAR const char* hsvhue           = "hsvhue";
    static D_CONSTEXPR_VAR const char* hsvsaturation    = "hsvsaturation";
    static D_CONSTEXPR_VAR const char* hsvvalue         = "hsvvalue";
    static D_CONSTEXPR_VAR const char* red              = "red";
    static D_CONSTEXPR_VAR const char* green            = "green";
    static D_CONSTEXPR_VAR const char* blue             = "blue";
    static D_CONSTEXPR_VAR const char* alpha            = "alpha";
    static D_CONSTEXPR_VAR const char* luma             = "luma";
    static D_CONSTEXPR_VAR const char* luminance        = "luminance";

    // color operation
    static D_CONSTEXPR_VAR const char* saturate         = "saturate";
    static D_CONSTEXPR_VAR const char* desaturate       = "desaturate";
    static D_CONSTEXPR_VAR const char* lighten          = "lighten";
    static D_CONSTEXPR_VAR const char* darken           = "darken";
    static D_CONSTEXPR_VAR const char* fadein           = "fadein";
    static D_CONSTEXPR_VAR const char* fadeout          = "fadeout";
    static D_CONSTEXPR_VAR const char* fade             = "fade";
    static D_CONSTEXPR_VAR const char* spin             = "spin";
    static D_CONSTEXPR_VAR const char* mix              = "mix";
    static D_CONSTEXPR_VAR const char* tint             = "tint";
    static D_CONSTEXPR_VAR const char* shade            = "shade";
    static D_CONSTEXPR_VAR const char* greyscale        = "greyscale";
    static D_CONSTEXPR_VAR const char* contrast         = "contrast";

    // color blending
    static D_CONSTEXPR_VAR const char* multiply         = "multiply";
    static D_CONSTEXPR_VAR const char* screen           = "screen";
    static D_CONSTEXPR_VAR const char* overlay          = "overlay";
    static D_CONSTEXPR_VAR const char* softlight        = "softlight";
    static D_CONSTEXPR_VAR const char* hardlight        = "hardlight";
    static D_CONSTEXPR_VAR const char* difference       = "difference";
    static D_CONSTEXPR_VAR const char* exclusion        = "exclusion";
    static D_CONSTEXPR_VAR const char* average          = "average";
    static D_CONSTEXPR_VAR const char* negation         = "negation";

    // misc
    static D_CONSTEXPR_VAR const char* default_         = "default";
    static D_CONSTEXPR_VAR const char* unit             = "unit";
    static D_CONSTEXPR_VAR const char* get_unit         = "get-unit";
    static D_CONSTEXPR_VAR const char* convert          = "convert";
    static D_CONSTEXPR_VAR const char* data_uri         = "data-uri";
    static D_CONSTEXPR_VAR const char* image_size       = "image-size";
    static D_CONSTEXPR_VAR const char* image_width      = "image-width";
    static D_CONSTEXPR_VAR const char* image_height     = "image-height";
    static D_CONSTEXPR_VAR const char* svg_gradient     = "svg-gradient";

}   // namespace fns


//==============================================================================
// 8.  AT-RULE NAME NAMESPACE
//==============================================================================

// at_keywords
//   namespace: name constants for Less-specific at-keywords.
namespace at_keywords
{

    static D_CONSTEXPR_VAR const char* import_          = "import";
    static D_CONSTEXPR_VAR const char* plugin           = "plugin";
    static D_CONSTEXPR_VAR const char* options          = "options";

}   // namespace at_keywords


//==============================================================================
// 9.  KIND <-> NAME MAPPING
//==============================================================================

/**
 * @brief Compares two NUL-terminated strings, in a constant expression.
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
less_internal_streq(
    const char* _a,
    const char* _b
)
{
    return ( (*_a == *_b) &&
             ( (*_a == '\0') ||
               (less_internal_streq(_a + 1,
                                    _b + 1)) ) );
}

/**
 * @brief Maps an at-keyword to its Less at-rule kind, @import, @plugin or
 *        @options, ignoring ASCII case as Less and CSS compare keywords.
 *
 * @param[in] _name  the keyword.
 * @return the kind; unknown for null or a keyword not recognised.
 */
D_CONSTEXPR_INLINE
DLessAtRuleKind
less_at_rule_kind_from_name(
    const char* _name
)
{
    using K = DLessAtRuleKind;
    using ::djinterp::css::css_internal_streq_ci;

    return (!_name)                                           ? K::unknown
         : (css_internal_streq_ci(_name,
                                  at_keywords::import_)) ? K::import_
         : (css_internal_streq_ci(_name,
                                  at_keywords::plugin))  ? K::plugin
         : (css_internal_streq_ci(_name,
                                  at_keywords::options)) ? K::options
         :    K::unknown;
}

/**
 * @brief Maps a Less at-rule kind to its keyword.
 *
 * @param[in] _k  the kind.
 * @return the keyword.
 */
D_CONSTEXPR_INLINE
const char*
name_from_less_at_rule_kind(
    DLessAtRuleKind _k
)
{
    using K = DLessAtRuleKind;

    return (_k == K::import_) ? at_keywords::import_
         : (_k == K::plugin)  ? at_keywords::plugin
         : (_k == K::options) ? at_keywords::options
         :    "";
}

/**
 * @brief Tells whether a name is a Less variable's: '@' with more after it.
 *
 * @param[in] _name  the name.
 * @return true if it is; false for null.
 */
D_CONSTEXPR_INLINE
bool
is_less_variable_name(
    const char* _name
)
{
    return ( (_name != D_NULLPTR)  &&
             (_name[0] == '@')     &&
             (_name[1] != '\0') );
}

/**
 * @brief Tells whether a name is a Less property reference: '$' with more after
 *        it.
 *
 * @param[in] _name  the name.
 * @return true if it is; false for null.
 */
D_CONSTEXPR_INLINE
bool
is_less_property_variable_name(
    const char* _name
)
{
    return ( (_name != D_NULLPTR)  &&
             (_name[0] == '$')     &&
             (_name[1] != '\0') );
}

/**
 * @brief Tells whether a string holds a '('; a loop, which a constexpr function
 *        may hold from C++14, so nothing recursive is forced inline.
 *
 * @param[in] _text  the string.
 * @return true if it does.
 */
D_CONSTEXPR_CPP14_INLINE
bool
less_internal_has_paren(
    const char* _text
)
{
    for (; *_text != '\0'; ++_text)
    {
        if (*_text == '(')
        {
            return true;
        }
    }

    return false;
}

/**
 * @brief Tells whether a selector looks like a Less mixin call: it begins with
 *        '.' or '#' and holds a parameter list, `()` included, as `.m()` and
 *        `#ns.m(@a)` do; a plain class selector, `.a`, does not.
 *
 * @note A heuristic; an adapter backend with full parsing overrides it.
 *
 * @param[in] _selector  the selector.
 * @return true if it does; false for null.
 */
D_CONSTEXPR_INLINE
bool
is_less_mixin_selector(
    const char* _selector
)
{
    return ( (_selector != D_NULLPTR)   &&
             ( (_selector[0] == '.') ||
               (_selector[0] == '#') )  &&
             (less_internal_has_paren(_selector)) );
}


//==============================================================================
// 10. BACKEND TAG DISPATCH
//==============================================================================

// DLessBackendTag
//   struct: empty base tag for all Less backend tag types.
struct DLessBackendTag
{};

// DLessDefaultBackendTag
struct DLessDefaultBackendTag : DLessBackendTag
{};

// DLessLessjsBackendTag
//   struct: tag identifying an adapter backend bound to
// less.js (via N-API / IPC).
struct DLessLessjsBackendTag : DLessBackendTag
{};

// DLessCppBackendTag
//   struct: tag identifying an adapter backend bound to
// less-cpp.
struct DLessCppBackendTag : DLessBackendTag
{};


//==============================================================================
// 11. BACKEND DETECTION
//==============================================================================

NS_END  // less
NS_INTERNAL

    // has_less_backend_tag_helper
    //   trait: SFINAE helper detecting a nested
    // `DLessBackendTag` alias.
    template<typename Type,
             typename = void>
    struct has_less_backend_tag_helper
    {
        static D_CONSTEXPR_VAR bool value = false;
    };

    // has_less_backend_tag_helper (specialization)
    template<typename Type>
    struct has_less_backend_tag_helper<
        Type,
        void_t<typename Type::less_backend_tag>
    >
    {
        static D_CONSTEXPR_VAR bool value = true;
    };

NS_END  // internal
NS_LESS

// is_less_backend
//   trait: true if `Type` has a nested `DLessBackendTag`
// type.
template<typename    Type>
struct is_less_backend
{
    static D_CONSTEXPR_VAR bool value =
        ::djinterp::internal::has_less_backend_tag_helper<
                clean_t<Type>>::value;
};

// is_less_backend_v
#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    static D_CONSTEXPR_VAR bool is_less_backend_v =
        is_less_backend<Type>::value;
#endif

NS_END  // less
NS_END  // djinterp


//==============================================================================
// 12. SUB-MODULE INCLUDES
//==============================================================================

// djinterp
#include "./less_template_traits.hpp"    // css_internal_streq_ci, void_t,
                                         // clean_t
#include "./less_template.hpp"           // DLessString, DLessDialect,
                                         // DLessRuleKind
#include "./less_template_concepts.hpp"  // DLessString, D_LESS_VARIABLE_PREFIX

#endif  // floor, for now


#endif  // DJINTERP_TEXT_CSS_LESS_HPP
