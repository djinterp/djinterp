/*******************************************************************************
* djinterp [text]                                                       sass.hpp
*
* Foundational Sass / SCSS module for the djinterp framework.
*   Layered on top of the CSS module: a Sass stylesheet is a CSS stylesheet plus
* the Sass-language extensions (variables, mixins, includes, extension, control
* flow, modules, interpolation, placeholder selectors, parent reference). The
* Sass facades extend the CSS facades so that storage and memory layout are
* unchanged below the extension surface; Sass-specific behaviour is added via
* methods and free functions only - never via additional state on the inherited
* CSS shape.
*
*   Covers both dialects:
*     - SCSS (curly-brace, semicolon-terminated)
*     - Sass (indented, newline-terminated)
*   Both share the same AST. The `DSassSyntax` enum on stylesheets drives
* emission style; parsing-side adapter backends pick it up automatically from
* file extension (.scss vs .sass).
*
*   Zero overhead:
*     - The Sass rule-kind enum is `re_std::uint8_t`-backed.
*     - Category and classification predicates are `D_CONSTEXPR`.
*     - Variable / mixin / function name constants live as
*       `static D_CONSTEXPR_VAR const char*` literal pointers in
*       `built_ins::` (no allocation, no dynamic init).
*     - The Sass facades inherit from CSS facades and add no data
*       members of their own.
*
*   Library agnosticism. This header pulls in the CSS module and nothing else
* beyond the standard library. Adapter backends for libsass / dart-sass IPC /
* sass-embedded / etc. are detected structurally via the trait layer.
*
* HOW TO USE
* ----------
*   Include sass_template.hpp to build Sass stylesheets; this header alone gives
* the Sass rule kinds and their classifiers, the built-in function and
* at-keyword names, and the backend traits.
*
* OPTIONS
* -------
*   The syntax (DSassSyntax: SCSS or indented) a stylesheet carries, set at run
* time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* path:      /inc/djinterp/cpp/text/css/sass/sass.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.10
*                                                            revised: 2026.12.18
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SHARED TYPES & CONSTANTS
    ------------------------
2.  SASS SYNTAX & DIALECT ENUMS
    ---------------------------
3.  SASS RULE KIND ENUM
    -------------------
4.  SASS AT-RULE KIND ENUM
    ----------------------
5.  SASS VALUE / EXPRESSION ENUMS
    -----------------------------
6.  RULE CATEGORY CLASSIFICATION
    ----------------------------
7.  BUILT-IN MODULE / FUNCTION NAMESPACES
    -------------------------------------
8.  KIND <-> NAME MAPPING
    ---------------------
9.  BACKEND TAG DISPATCH
    --------------------
10. BACKEND DETECTION
    -----------------
11. FOLDED TRAITS & CONCEPTS
    ------------------------
    1.  Sass rule kind accessor detection
    2.  Variable accessor detection
    3.  Mixin / function accessor detection
    4.  Include / extend accessor detection
    5.  Control flow accessor detection
    6.  Module accessor detection
    7.  Stylesheet syntax / dialect detection
    8.  Render method detection
    9.  Composite classifiers
    10. Classification structs
    11. Backend completeness
12. VARIABLE TEMPLATES
    ------------------
    1.  Rule concepts
    2.  Variable / mixin / function concepts
    3.  Include / extend concepts
    4.  Control flow concepts
    5.  Module concepts
    6.  Stylesheet concepts
    7.  Render-target concepts
    8.  Composite concepts
    9.  Backend concepts
*/

#ifndef DJINTERP_TEXT_CSS_SASS_HPP
#define DJINTERP_TEXT_CSS_SASS_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <ostream>      // std::ostream
#include <type_traits>  // std::false_type, std::true_type
#include <utility>      // std::declval
// djinterp
#include "../../../djinterp.hpp"  // framework root
#include "../css.hpp"             // A, R
// re_std
#include "../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint8_t


//==============================================================================
// 1.  SHARED TYPES & CONSTANTS
//==============================================================================

NS_DJINTERP

// NOTE: djinterp.hpp does not (yet) define NS_SASS. Using a plain
// namespace declaration here matching the html / markdown / css
// pattern; add `#define NS_SASS D_NAMESPACE(sass)` alongside the
// other NS_* macros if the macro idiom is preferred.
namespace sass {

// DSassString
//   type: alias for the string type used throughout the sass
// module. Same as `css::DCssString` but re-exported for
// convenience.
using DSassString = ::djinterp::css::DCssString;

// D_SASS_VARIABLE_PREFIX
//   constant: prefix character for Sass variables ("$").
#ifndef D_SASS_VARIABLE_PREFIX
    #define D_SASS_VARIABLE_PREFIX      "$"
#endif

// D_SASS_PLACEHOLDER_PREFIX
//   constant: prefix character for Sass placeholder selectors
// ("%name" - not emitted in compiled output, only used as
// extension targets).
#ifndef D_SASS_PLACEHOLDER_PREFIX
    #define D_SASS_PLACEHOLDER_PREFIX   "%"
#endif

// D_SASS_INTERPOLATION_OPEN / CLOSE
//   constant: delimiters for Sass interpolation ("#{...}").
#ifndef D_SASS_INTERPOLATION_OPEN
    #define D_SASS_INTERPOLATION_OPEN   "#{"
#endif
#ifndef D_SASS_INTERPOLATION_CLOSE
    #define D_SASS_INTERPOLATION_CLOSE  "}"
#endif


//==============================================================================
// 2.  SASS SYNTAX & DIALECT ENUMS
//==============================================================================

// DSassSyntax
//   enum: identifies which surface syntax the stylesheet uses.
enum class DSassSyntax : re_std::uint8_t
{
    scss,           // curly-brace, semicolon-terminated (.scss)
    indented,       // indentation-significant (.sass)
    auto_detect,    // detect from file extension or contents
    unspecified
};

// DSassDialect
//   enum: identifies the implementation / spec target. Drives
// which features (modern modules, calc-functions inside
// expressions, color-function math) are accepted.
enum class DSassDialect : re_std::uint8_t
{
    libsass_3,      // libsass 3.x (legacy import system)
    dart_sass,      // dart-sass (modern module system,
                    //   @use / @forward, sass:* built-in modules)
    sass_embedded,  // sass-embedded (host-controlled dart-sass)
    custom,
    unspecified
};


//==============================================================================
// 3.  SASS RULE KIND ENUM
//==============================================================================

// DSassRuleKind
//   enum: discriminator for Sass-specific rule kinds. The
// standard CSS rule kinds remain reachable through the
// inherited CSS layer (`css::DCssRuleKind`); this enum
// captures the additions Sass introduces. Values that shadow
// CSS kinds use the `sass_` prefix to avoid confusion at the
// switch site.
enum class DSassRuleKind : re_std::uint8_t
{
    // declaration of a Sass entity
    variable_declaration,       // $name: value;
    mixin_declaration,          // @mixin name(args) { ... }
    function_declaration,       // @function name(args) { ... }
    return_statement,           // @return expr;

    // invocation
    include_statement,          // @include name(args);
    extend_statement,           // @extend selector;
    debug_statement,            // @debug expr;
    warn_statement,             // @warn expr;
    error_statement,            // @error expr;

    // control flow
    if_statement,               // @if condition { ... }
    else_statement,             // @else { ... } / @else if ...
    each_statement,             // @each $x in list { ... }
    for_statement,              // @for $i from a through/to b { ... }
    while_statement,            // @while condition { ... }

    // module system (dart-sass)
    use_rule,                   // @use 'module' (with overrides)
    forward_rule,               // @forward 'module'
    at_root_rule,               // @at-root selector { ... }

    // legacy / dialect
    import_rule_legacy,         // @import 'partial' (libsass-style)

    // placeholder selectors are style rules whose selector
    // begins with `%`; not a separate rule kind, but exposed
    // here for the trait layer.
    placeholder_rule,

    // sentinel
    unknown = 255
};


//==============================================================================
// 4.  SASS AT-RULE KIND ENUM
//==============================================================================

// DSassAtRuleKind
//   enum: refines `css::DCssAtRuleKind` with Sass-specific
// at-keywords. Backends that store all at-rules under a single
// discriminator can use this to further classify.
enum class DSassAtRuleKind : re_std::uint8_t
{
    mixin,
    include,
    function,
    return_,                    // trailing _ (C++ keyword)
    extend,
    debug,
    warn,
    error,
    if_,
    else_,
    each,
    for_,
    while_,
    use,
    forward,
    at_root,
    import_legacy,              // @import in libsass-classic
    custom,
    unknown = 255
};


//==============================================================================
// 5.  SASS VALUE / EXPRESSION ENUMS
//==============================================================================

// DSassValueKind
//   enum: extends CSS's value kinds with Sass-specific value
// types. Sass values include all CSS values plus typed values
// the Sass evaluator produces (booleans, lists with separator
// type, maps).
enum class DSassValueKind : re_std::uint8_t
{
    null_,                      // null literal
    boolean,                    // true / false
    number,                     // number with optional unit
    string_,                    // quoted or unquoted string
    color,                      // a color value
    list,                       // (a, b, c) or a b c
    map,                        // (k1: v1, k2: v2)
    function_ref,               // get-function('name')
    calculation,                // calc() expression as Sass value
    arglist,                    // ...$args
    DInterpolation,              // #{...} fragment
    custom,
    unknown = 255
};

// DSassListSeparator
//   enum: identifies the separator style of a Sass list.
enum class DSassListSeparator : re_std::uint8_t
{
    comma,                      // a, b, c
    space,                      // a b c
    slash,                      // a / b / c (CSS Values 4)
    bracketed_comma,            // [a, b, c]
    bracketed_space,            // [a b c]
    none                        // single-element list
};


//==============================================================================
// 6.  RULE CATEGORY CLASSIFICATION
//==============================================================================

// DSassRuleCategory
//   enum: bitmask describing the categorical properties of a
// Sass rule kind. Backed by `unsigned`. Distinct from CSS
// categories because Sass rules are evaluated, not just
// emitted.
enum DSassRuleCategory : unsigned
{
    src_none           = 0u,
    src_declaration    = 1u <<  0,  // declares a variable / mixin / fn
    src_invocation     = 1u <<  1,  // calls a mixin / inserts an include
    src_control_flow   = 1u <<  2,  // @if / @each / @for / @while
    src_module         = 1u <<  3,  // @use / @forward / @import
    src_diagnostic     = 1u <<  4,  // @debug / @warn / @error
    src_extension      = 1u <<  5,  // @extend / placeholder consumer
    src_placeholder    = 1u <<  6,  // %name selector
    src_grouping       = 1u <<  7,  // hosts nested rules / statements
    src_returns_value  = 1u <<  8,  // @return inside @function
    src_at_root        = 1u <<  9   // @at-root: escapes nesting
};

/**
 * @brief Gives a Sass rule kind's category mask.
 *
 * @param[in] _k  the kind.
 * @return the mask.
 */
D_CONSTEXPR_INLINE
unsigned
sass_category_for_rule_kind(
    DSassRuleKind _k
)
{
    using K = DSassRuleKind;

    return (_k == K::variable_declaration) ? (src_declaration)
         : (_k == K::mixin_declaration)    ? (src_declaration | src_grouping)
         : (_k == K::function_declaration) ? (src_declaration | src_grouping)
         : (_k == K::return_statement)     ? (src_returns_value)

         : (_k == K::include_statement)    ? (src_invocation)
         : (_k == K::extend_statement)     ? (src_extension)
         : (_k == K::debug_statement)      ? (src_diagnostic)
         : (_k == K::warn_statement)       ? (src_diagnostic)
         : (_k == K::error_statement)      ? (src_diagnostic)

         : (_k == K::if_statement)         ? (src_control_flow | src_grouping)
         : (_k == K::else_statement)       ? (src_control_flow | src_grouping)
         : (_k == K::each_statement)       ? (src_control_flow | src_grouping)
         : (_k == K::for_statement)        ? (src_control_flow | src_grouping)
         : (_k == K::while_statement)      ? (src_control_flow | src_grouping)

         : (_k == K::use_rule)             ? (src_module)
         : (_k == K::forward_rule)         ? (src_module)
         : (_k == K::at_root_rule)         ? (src_grouping | src_at_root)
         : (_k == K::import_rule_legacy)   ? (src_module)

         : (_k == K::placeholder_rule)     ? (src_placeholder | src_grouping)

         :    src_none;
}

/**
 * @brief Tells whether a Sass rule declares an entity: a variable, a mixin or a
 *        function.
 *
 * @param[in] _k  the kind.
 * @return true if it does.
 */
D_CONSTEXPR_INLINE
bool
is_sass_declaration_kind(
    DSassRuleKind _k
)
{
    return ((sass_category_for_rule_kind(_k) & src_declaration) != 0u);
}

/**
 * @brief Tells whether a Sass rule is control flow: @if, @else, @each, @for or
 *        @while.
 *
 * @param[in] _k  the kind.
 * @return true if it is.
 */
D_CONSTEXPR_INLINE
bool
is_sass_control_flow_kind(
    DSassRuleKind _k
)
{
    return ((sass_category_for_rule_kind(_k) & src_control_flow) != 0u);
}

/**
 * @brief Tells whether a Sass rule loads a module: @use, @forward or @import.
 *
 * @param[in] _k  the kind.
 * @return true if it does.
 */
D_CONSTEXPR_INLINE
bool
is_sass_module_kind(
    DSassRuleKind _k
)
{
    return ((sass_category_for_rule_kind(_k) & src_module) != 0u);
}

/**
 * @brief Tells whether a Sass rule is a diagnostic: @debug, @warn or @error.
 *
 * @param[in] _k  the kind.
 * @return true if it is.
 */
D_CONSTEXPR_INLINE
bool
is_sass_diagnostic_kind(
    DSassRuleKind _k
)
{
    return ((sass_category_for_rule_kind(_k) & src_diagnostic) != 0u);
}

/**
 * @brief Tells whether a Sass rule hosts nested rules or statements.
 *
 * @param[in] _k  the kind.
 * @return true if it does.
 */
D_CONSTEXPR_INLINE
bool
is_sass_grouping_kind(
    DSassRuleKind _k
)
{
    return ((sass_category_for_rule_kind(_k) & src_grouping) != 0u);
}


//==============================================================================
// 7.  BUILT-IN MODULE / FUNCTION NAMESPACES
//==============================================================================

// modules
//   namespace: `static D_CONSTEXPR_VAR const char*` constants for
// the built-in dart-sass modules accessible via `@use`.
namespace modules
{

    static D_CONSTEXPR_VAR const char* color    = "sass:color";
    static D_CONSTEXPR_VAR const char* list     = "sass:list";
    static D_CONSTEXPR_VAR const char* map      = "sass:map";
    static D_CONSTEXPR_VAR const char* math     = "sass:math";
    static D_CONSTEXPR_VAR const char* meta     = "sass:meta";
    static D_CONSTEXPR_VAR const char* selector = "sass:selector";
    static D_CONSTEXPR_VAR const char* string   = "sass:string";

}   // namespace modules

// fns
//   namespace: name constants for commonly-used built-in
// functions. Names are unqualified; modern (dart-sass) code
// prefers the namespaced form (`color.adjust(...)` vs
// `adjust-color(...)`), but the unqualified names remain
// reachable when the module is imported with `@use ... as *`.
namespace fns
{

    // color
    static D_CONSTEXPR_VAR const char* rgb              = "rgb";
    static D_CONSTEXPR_VAR const char* rgba             = "rgba";
    static D_CONSTEXPR_VAR const char* hsl              = "hsl";
    static D_CONSTEXPR_VAR const char* hsla             = "hsla";
    static D_CONSTEXPR_VAR const char* mix              = "mix";
    static D_CONSTEXPR_VAR const char* lighten          = "lighten";
    static D_CONSTEXPR_VAR const char* darken           = "darken";
    static D_CONSTEXPR_VAR const char* saturate         = "saturate";
    static D_CONSTEXPR_VAR const char* desaturate       = "desaturate";
    static D_CONSTEXPR_VAR const char* adjust_hue       = "adjust-hue";
    static D_CONSTEXPR_VAR const char* invert           = "invert";
    static D_CONSTEXPR_VAR const char* grayscale        = "grayscale";
    static D_CONSTEXPR_VAR const char* alpha            = "alpha";
    static D_CONSTEXPR_VAR const char* opacify          = "opacify";
    static D_CONSTEXPR_VAR const char* transparentize   = "transparentize";
    static D_CONSTEXPR_VAR const char* fade_in          = "fade-in";
    static D_CONSTEXPR_VAR const char* fade_out         = "fade-out";
    static D_CONSTEXPR_VAR const char* color_adjust     = "adjust-color";
    static D_CONSTEXPR_VAR const char* color_change     = "change-color";
    static D_CONSTEXPR_VAR const char* color_scale      = "scale-color";

    // string
    static D_CONSTEXPR_VAR const char* unquote          = "unquote";
    static D_CONSTEXPR_VAR const char* quote            = "quote";
    static D_CONSTEXPR_VAR const char* str_length       = "str-length";
    static D_CONSTEXPR_VAR const char* str_insert       = "str-insert";
    static D_CONSTEXPR_VAR const char* str_index        = "str-index";
    static D_CONSTEXPR_VAR const char* str_slice        = "str-slice";
    static D_CONSTEXPR_VAR const char* to_upper_case    = "to-upper-case";
    static D_CONSTEXPR_VAR const char* to_lower_case    = "to-lower-case";

    // math
    static D_CONSTEXPR_VAR const char* percentage       = "percentage";
    static D_CONSTEXPR_VAR const char* round            = "round";
    static D_CONSTEXPR_VAR const char* ceil             = "ceil";
    static D_CONSTEXPR_VAR const char* floor            = "floor";
    static D_CONSTEXPR_VAR const char* abs              = "abs";
    static D_CONSTEXPR_VAR const char* min              = "min";
    static D_CONSTEXPR_VAR const char* max              = "max";
    static D_CONSTEXPR_VAR const char* random           = "random";

    // list
    static D_CONSTEXPR_VAR const char* length           = "length";
    static D_CONSTEXPR_VAR const char* nth              = "nth";
    static D_CONSTEXPR_VAR const char* set_nth          = "set-nth";
    static D_CONSTEXPR_VAR const char* join             = "join";
    static D_CONSTEXPR_VAR const char* append           = "append";
    static D_CONSTEXPR_VAR const char* zip              = "zip";
    static D_CONSTEXPR_VAR const char* index            = "index";
    static D_CONSTEXPR_VAR const char* list_separator   = "list-separator";

    // map
    static D_CONSTEXPR_VAR const char* map_get          = "map-get";
    static D_CONSTEXPR_VAR const char* map_merge        = "map-merge";
    static D_CONSTEXPR_VAR const char* map_remove       = "map-remove";
    static D_CONSTEXPR_VAR const char* map_keys         = "map-keys";
    static D_CONSTEXPR_VAR const char* map_values       = "map-values";
    static D_CONSTEXPR_VAR const char* map_has_key      = "map-has-key";

    // selector
    static D_CONSTEXPR_VAR const char* selector_nest    = "selector-nest";
    static D_CONSTEXPR_VAR const char* selector_append  = "selector-append";
    static D_CONSTEXPR_VAR const char* selector_extend  = "selector-extend";
    static D_CONSTEXPR_VAR const char* selector_replace = "selector-replace";
    static D_CONSTEXPR_VAR const char* selector_unify   = "selector-unify";
    static D_CONSTEXPR_VAR const char* is_superselector = "is-superselector";
    static D_CONSTEXPR_VAR const char* simple_selectors = "simple-selectors";
    static D_CONSTEXPR_VAR const char* selector_parse   = "selector-parse";

    // meta
    static D_CONSTEXPR_VAR const char* type_of          = "type-of";
    static D_CONSTEXPR_VAR const char* unit             = "unit";
    static D_CONSTEXPR_VAR const char* unitless         = "unitless";
    static D_CONSTEXPR_VAR const char* comparable       = "comparable";
    static D_CONSTEXPR_VAR const char* feature_exists   = "feature-exists";
    static D_CONSTEXPR_VAR const char* variable_exists  = "variable-exists";
    static D_CONSTEXPR_VAR const char* function_exists  = "function-exists";
    static D_CONSTEXPR_VAR const char* mixin_exists     = "mixin-exists";
    static D_CONSTEXPR_VAR const char* inspect          = "inspect";
    static D_CONSTEXPR_VAR const char* if_function      = "if";
    static D_CONSTEXPR_VAR const char* call             = "call";
    static D_CONSTEXPR_VAR const char* get_function     = "get-function";

}   // namespace fns

// at_keywords
//   namespace: name constants for Sass-specific at-keywords
// (without the leading `@`).
namespace at_keywords
{

    static D_CONSTEXPR_VAR const char* mixin            = "mixin";
    static D_CONSTEXPR_VAR const char* include          = "include";
    static D_CONSTEXPR_VAR const char* function         = "function";
    static D_CONSTEXPR_VAR const char* return_          = "return";
    static D_CONSTEXPR_VAR const char* extend           = "extend";
    static D_CONSTEXPR_VAR const char* debug            = "debug";
    static D_CONSTEXPR_VAR const char* warn             = "warn";
    static D_CONSTEXPR_VAR const char* error            = "error";
    static D_CONSTEXPR_VAR const char* if_              = "if";
    static D_CONSTEXPR_VAR const char* else_            = "else";
    static D_CONSTEXPR_VAR const char* each             = "each";
    static D_CONSTEXPR_VAR const char* for_             = "for";
    static D_CONSTEXPR_VAR const char* while_           = "while";
    static D_CONSTEXPR_VAR const char* use              = "use";
    static D_CONSTEXPR_VAR const char* forward          = "forward";
    static D_CONSTEXPR_VAR const char* at_root          = "at-root";
    static D_CONSTEXPR_VAR const char* import_          = "import";

}   // namespace at_keywords


//==============================================================================
// 8.  KIND <-> NAME MAPPING
//==============================================================================

/**
 * @brief Compares two NUL-terminated strings, in a constant expression; kept
 *        here, so this header does not depend on the html, markdown or css
 *        helpers.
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
sass_internal_streq(
    const char* _a,
    const char* _b
)
{
    return ( (*_a == *_b) &&
             ( (*_a == '\0') ||
               (sass_internal_streq(_a + 1,
                                    _b + 1)) ) );
}

/**
 * @brief Maps an at-keyword, without its '@', to its Sass at-rule kind, matched
 *        exactly.
 *
 * @param[in] _name  the keyword.
 * @return the kind; unknown for a keyword outside Sass's extensions.
 */
D_CONSTEXPR_INLINE
DSassAtRuleKind
sass_at_rule_kind_from_name(
    const char* _name
)
{
    using K = DSassAtRuleKind;

    return (!_name)                                                 ? K::unknown
         : (sass_internal_streq(_name,
                                at_keywords::mixin))         ? K::mixin
         : (sass_internal_streq(_name,
                                at_keywords::include))       ? K::include
         : (sass_internal_streq(_name,
                                at_keywords::function))      ? K::function
         : (sass_internal_streq(_name,
                                at_keywords::return_))       ? K::return_
         : (sass_internal_streq(_name,
                                at_keywords::extend))        ? K::extend
         : (sass_internal_streq(_name,
                                at_keywords::debug))         ? K::debug
         : (sass_internal_streq(_name,
                                at_keywords::warn))          ? K::warn
         : (sass_internal_streq(_name,
                                at_keywords::error))         ? K::error
         : (sass_internal_streq(_name,
                                at_keywords::if_))           ? K::if_
         : (sass_internal_streq(_name,
                                at_keywords::else_))         ? K::else_
         : (sass_internal_streq(_name,
                                at_keywords::each))          ? K::each
         : (sass_internal_streq(_name,
                                at_keywords::for_))          ? K::for_
         : (sass_internal_streq(_name,
                                at_keywords::while_))        ? K::while_
         : (sass_internal_streq(_name,
                                at_keywords::use))           ? K::use
         : (sass_internal_streq(_name,
                                at_keywords::forward))       ? K::forward
         : (sass_internal_streq(_name,
                                at_keywords::at_root))       ? K::at_root
         : (sass_internal_streq(_name,
                                at_keywords::import_))       ? K::import_legacy
         :    K::unknown;
}

/**
 * @brief Maps a Sass at-rule kind to its keyword, without the '@'.
 *
 * @param[in] _k  the kind.
 * @return the keyword.
 */
D_CONSTEXPR_INLINE
const char*
name_from_sass_at_rule_kind(
    DSassAtRuleKind _k
)
{
    using K = DSassAtRuleKind;

    return (_k == K::mixin)         ? at_keywords::mixin
         : (_k == K::include)       ? at_keywords::include
         : (_k == K::function)      ? at_keywords::function
         : (_k == K::return_)       ? at_keywords::return_
         : (_k == K::extend)        ? at_keywords::extend
         : (_k == K::debug)         ? at_keywords::debug
         : (_k == K::warn)          ? at_keywords::warn
         : (_k == K::error)         ? at_keywords::error
         : (_k == K::if_)           ? at_keywords::if_
         : (_k == K::else_)         ? at_keywords::else_
         : (_k == K::each)          ? at_keywords::each
         : (_k == K::for_)          ? at_keywords::for_
         : (_k == K::while_)        ? at_keywords::while_
         : (_k == K::use)           ? at_keywords::use
         : (_k == K::forward)       ? at_keywords::forward
         : (_k == K::at_root)       ? at_keywords::at_root
         : (_k == K::import_legacy) ? at_keywords::import_
         :    "";
}

/**
 * @brief Maps a Sass at-rule kind to its rule kind.
 *
 * @param[in] _k  the at-rule kind.
 * @return the rule kind; unknown for a kind with no dedicated one.
 */
D_CONSTEXPR_INLINE
DSassRuleKind
sass_rule_kind_from_at_rule_kind(
    DSassAtRuleKind _k
)
{
    using A = DSassAtRuleKind;
    using R = DSassRuleKind;

    return (_k == A::mixin)         ? R::mixin_declaration
         : (_k == A::include)       ? R::include_statement
         : (_k == A::function)      ? R::function_declaration
         : (_k == A::return_)       ? R::return_statement
         : (_k == A::extend)        ? R::extend_statement
         : (_k == A::debug)         ? R::debug_statement
         : (_k == A::warn)          ? R::warn_statement
         : (_k == A::error)         ? R::error_statement
         : (_k == A::if_)           ? R::if_statement
         : (_k == A::else_)         ? R::else_statement
         : (_k == A::each)          ? R::each_statement
         : (_k == A::for_)          ? R::for_statement
         : (_k == A::while_)        ? R::while_statement
         : (_k == A::use)           ? R::use_rule
         : (_k == A::forward)       ? R::forward_rule
         : (_k == A::at_root)       ? R::at_root_rule
         : (_k == A::import_legacy) ? R::import_rule_legacy
         :    R::unknown;
}

/**
 * @brief Tells whether a name is a Sass variable's: '$' with more after it.
 *
 * @param[in] _name  the name.
 * @return true if it is; false for null.
 */
D_CONSTEXPR_INLINE
bool
is_sass_variable_name(
    const char* _name
)
{
    return ( (_name != D_NULLPTR)  &&
             (_name[0] == '$')     &&
             (_name[1] != '\0') );
}

/**
 * @brief Tells whether a name is a Sass placeholder's: '%' with more after it.
 *
 * @param[in] _name  the name.
 * @return true if it is; false for null.
 */
D_CONSTEXPR_INLINE
bool
is_sass_placeholder_name(
    const char* _name
)
{
    return ( (_name != D_NULLPTR)  &&
             (_name[0] == '%')     &&
             (_name[1] != '\0') );
}


//==============================================================================
// 9.  BACKEND TAG DISPATCH
//==============================================================================

// DSassBackendTag
//   struct: empty base tag for all Sass backend tag types.
struct DSassBackendTag
{};

// DSassDefaultBackendTag
struct DSassDefaultBackendTag : DSassBackendTag
{};

// DSassLibsassBackendTag
//   struct: tag identifying a libsass-based adapter backend.
struct DSassLibsassBackendTag : DSassBackendTag
{};

// DSassDartBackendTag
//   struct: tag identifying a dart-sass / sass-embedded
// adapter backend.
struct DSassDartBackendTag : DSassBackendTag
{};


//==============================================================================
// 10. BACKEND DETECTION
//==============================================================================

}   // namespace sass
NS_INTERNAL

    // has_sass_backend_tag_helper
    //   trait: SFINAE helper detecting a nested
    // `DSassBackendTag` alias. Primary template (failure).
    template<typename Type,
             typename = void>
    struct has_sass_backend_tag_helper
    {
        static D_CONSTEXPR_VAR bool value = false;
    };

    // has_sass_backend_tag_helper (specialization)
    template<typename Type>
    struct has_sass_backend_tag_helper<
        Type,
        void_t<typename Type::sass_backend_tag>
    >
    {
        static D_CONSTEXPR_VAR bool value = true;
    };

NS_END  // internal
namespace sass {

// is_sass_backend
//   trait: true if `Type` has a nested `DSassBackendTag`
// type.
template<typename    Type>
struct is_sass_backend
{
    static D_CONSTEXPR_VAR bool value =
        ::djinterp::internal::has_sass_backend_tag_helper<
                clean_t<Type>>::value;
};

// is_sass_backend_v
//   constant: convenience accessor.
#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    static D_CONSTEXPR_VAR bool is_sass_backend_v =
        is_sass_backend<Type>::value;
#endif

}   // namespace sass
NS_END  // djinterp


//==============================================================================
// 11. FOLDED TRAITS & CONCEPTS
//==============================================================================

// The structural traits and C++20 concepts (formerly
// sass_template_traits.hpp / sass_template_concepts.hpp) are folded in
// directly below.  Their CSS counterparts live in ../css/css.hpp
// (already included above), so the dead ../css/css_template_*.hpp
// includes are dropped.  The builder engine (sass_template.hpp) is a
// separate header that includes this one.

NS_DJINTERP

namespace sass {

// 11.1   Sass rule kind accessor detection
//------------------------------------------------------------------------------
// has_sass_rule_kind_method
//   trait: true if `Type` exposes `sass_rule_kind()` const.
template<typename Type,
         typename = void>
struct has_sass_rule_kind_method : std::false_type
{};
template<typename Type>
struct has_sass_rule_kind_method<Type, void_t<
    decltype(std::declval<const Type&>().sass_rule_kind())
>> : std::true_type
{};

// has_get_sass_rule_kind_method
template<typename Type,
         typename = void>
struct has_get_sass_rule_kind_method : std::false_type
{};
template<typename Type>
struct has_get_sass_rule_kind_method<Type, void_t<
    decltype(std::declval<const Type&>().get_sass_rule_kind())
>> : std::true_type
{};

// has_sass_rule_kind_access
template<typename Type>
struct has_sass_rule_kind_access
{
    static D_CONSTEXPR_VAR bool value =
        ( (has_sass_rule_kind_method<Type>::value) ||
          (has_get_sass_rule_kind_method<Type>::value) );
};

// has_sass_at_rule_kind_method
template<typename Type,
         typename = void>
struct has_sass_at_rule_kind_method : std::false_type
{};
template<typename Type>
struct has_sass_at_rule_kind_method<Type, void_t<
    decltype(std::declval<const Type&>().sass_at_rule_kind())
>> : std::true_type
{};

// 11.2   Variable accessor detection
//------------------------------------------------------------------------------
// has_variable_name_method / has_get_variable_name_method
template<typename Type,
         typename = void>
struct has_variable_name_method : std::false_type
{};
template<typename Type>
struct has_variable_name_method<Type, void_t<
    decltype(std::declval<const Type&>().variable_name())
>> : std::true_type
{};

template<typename Type,
         typename = void>
struct has_get_variable_name_method : std::false_type
{};
template<typename Type>
struct has_get_variable_name_method<Type, void_t<
    decltype(std::declval<const Type&>().get_variable_name())
>> : std::true_type
{};

// has_variable_name_access
//   trait: true if `Type` exposes `variable_name()` or `get_variable_name()`.
template<typename Type>
struct has_variable_name_access
{
    static D_CONSTEXPR_VAR bool value =
        ( (has_variable_name_method<Type>::value) ||
          (has_get_variable_name_method<Type>::value) );
};

// has_is_default_method
//   trait: true if `Type` exposes `is_default()` const -
// used for variable declarations carrying `!default`.
template<typename Type,
         typename = void>
struct has_is_default_method : std::false_type
{};
template<typename Type>
struct has_is_default_method<Type, void_t<
    decltype(std::declval<const Type&>().is_default())
>> : std::true_type
{};

// has_is_global_method
//   trait: true if `Type` exposes `is_global()` const - used
// for variable declarations carrying `!global`.
template<typename Type,
         typename = void>
struct has_is_global_method : std::false_type
{};
template<typename Type>
struct has_is_global_method<Type, void_t<
    decltype(std::declval<const Type&>().is_global())
>> : std::true_type
{};

// 11.3   Mixin / function accessor detection
//------------------------------------------------------------------------------
// has_mixin_name_method / has_get_mixin_name_method
template<typename Type,
         typename = void>
struct has_mixin_name_method : std::false_type
{};
template<typename Type>
struct has_mixin_name_method<Type, void_t<
    decltype(std::declval<const Type&>().mixin_name())
>> : std::true_type
{};

template<typename Type,
         typename = void>
struct has_get_mixin_name_method : std::false_type
{};
template<typename Type>
struct has_get_mixin_name_method<Type, void_t<
    decltype(std::declval<const Type&>().get_mixin_name())
>> : std::true_type
{};

// has_mixin_name_access
//   trait: true if `Type` exposes `mixin_name()` or `get_mixin_name()`.
template<typename Type>
struct has_mixin_name_access
{
    static D_CONSTEXPR_VAR bool value =
        ( (has_mixin_name_method<Type>::value) ||
          (has_get_mixin_name_method<Type>::value) );
};

// has_function_name_method / has_get_function_name_method
template<typename Type,
         typename = void>
struct has_function_name_method : std::false_type
{};
template<typename Type>
struct has_function_name_method<Type, void_t<
    decltype(std::declval<const Type&>().function_name())
>> : std::true_type
{};

template<typename Type,
         typename = void>
struct has_get_function_name_method : std::false_type
{};
template<typename Type>
struct has_get_function_name_method<Type, void_t<
    decltype(std::declval<const Type&>().get_function_name())
>> : std::true_type
{};

// has_function_name_access
//   trait: true if `Type` exposes `function_name()` or `get_function_name()`.
template<typename Type>
struct has_function_name_access
{
    static D_CONSTEXPR_VAR bool value =
        ( (has_function_name_method<Type>::value) ||
          (has_get_function_name_method<Type>::value) );
};

// has_parameters_method
//   trait: true if `Type` exposes `parameters()` const.
template<typename Type,
         typename = void>
struct has_parameters_method : std::false_type
{};
template<typename Type>
struct has_parameters_method<Type, void_t<
    decltype(std::declval<const Type&>().parameters())
>> : std::true_type
{};

// has_get_parameters_method
template<typename Type,
         typename = void>
struct has_get_parameters_method : std::false_type
{};
template<typename Type>
struct has_get_parameters_method<Type, void_t<
    decltype(std::declval<const Type&>().get_parameters())
>> : std::true_type
{};

// has_parameters_access
template<typename Type>
struct has_parameters_access
{
    static D_CONSTEXPR_VAR bool value =
        ( (has_parameters_method<Type>::value) ||
          (has_get_parameters_method<Type>::value) );
};

// has_accepts_content_block_method
//   trait: true if `Type` exposes `accepts_content_block()`
// const - mixins receiving an `@content` block.
template<typename Type,
         typename = void>
struct has_accepts_content_block_method : std::false_type
{};
template<typename Type>
struct has_accepts_content_block_method<Type, void_t<
    decltype(std::declval<const Type&>().accepts_content_block())
>> : std::true_type
{};

// 11.4   Include / extend accessor detection
//------------------------------------------------------------------------------
// has_include_target_method
//   trait: true if `Type` exposes `include_target()` const -
// the mixin name being included.
template<typename Type,
         typename = void>
struct has_include_target_method : std::false_type
{};
template<typename Type>
struct has_include_target_method<Type, void_t<
    decltype(std::declval<const Type&>().include_target())
>> : std::true_type
{};

// has_arguments_method
//   trait: true if `Type` exposes `arguments()` const.
template<typename Type,
         typename = void>
struct has_arguments_method : std::false_type
{};
template<typename Type>
struct has_arguments_method<Type, void_t<
    decltype(std::declval<const Type&>().arguments())
>> : std::true_type
{};

// has_extend_target_method
//   trait: true if `Type` exposes `extend_target()` const -
// the selector being extended.
template<typename Type,
         typename = void>
struct has_extend_target_method : std::false_type
{};
template<typename Type>
struct has_extend_target_method<Type, void_t<
    decltype(std::declval<const Type&>().extend_target())
>> : std::true_type
{};

// has_extend_optional_method
//   trait: true if `Type` exposes `extend_optional()` const
// - @extend ... !optional flag.
template<typename Type,
         typename = void>
struct has_extend_optional_method : std::false_type
{};
template<typename Type>
struct has_extend_optional_method<Type, void_t<
    decltype(std::declval<const Type&>().extend_optional())
>> : std::true_type
{};

// 11.5   Control flow accessor detection
//------------------------------------------------------------------------------
// has_condition_method / has_get_condition_method
template<typename Type,
         typename = void>
struct has_condition_method : std::false_type
{};
template<typename Type>
struct has_condition_method<Type, void_t<
    decltype(std::declval<const Type&>().condition())
>> : std::true_type
{};

template<typename Type,
         typename = void>
struct has_get_condition_method : std::false_type
{};
template<typename Type>
struct has_get_condition_method<Type, void_t<
    decltype(std::declval<const Type&>().get_condition())
>> : std::true_type
{};

// has_condition_access
//   trait: true if `Type` exposes `condition()` or `get_condition()`.
template<typename Type>
struct has_condition_access
{
    static D_CONSTEXPR_VAR bool value =
        ( (has_condition_method<Type>::value) ||
          (has_get_condition_method<Type>::value) );
};

// has_loop_variable_method
//   trait: true if `Type` exposes `loop_variable()` const -
// `$x` in `@each $x in ...` or `@for $x from ...`.
template<typename Type,
         typename = void>
struct has_loop_variable_method : std::false_type
{};
template<typename Type>
struct has_loop_variable_method<Type, void_t<
    decltype(std::declval<const Type&>().loop_variable())
>> : std::true_type
{};

// has_loop_iterable_method
//   trait: true if `Type` exposes `loop_iterable()` const -
// the list / range being iterated.
template<typename Type,
         typename = void>
struct has_loop_iterable_method : std::false_type
{};
template<typename Type>
struct has_loop_iterable_method<Type, void_t<
    decltype(std::declval<const Type&>().loop_iterable())
>> : std::true_type
{};

// has_loop_from_method / has_loop_to_method
template<typename Type,
         typename = void>
struct has_loop_from_method : std::false_type
{};
template<typename Type>
struct has_loop_from_method<Type, void_t<
    decltype(std::declval<const Type&>().loop_from())
>> : std::true_type
{};

template<typename Type,
         typename = void>
struct has_loop_to_method : std::false_type
{};
template<typename Type>
struct has_loop_to_method<Type, void_t<
    decltype(std::declval<const Type&>().loop_to())
>> : std::true_type
{};

// has_loop_through_method
//   trait: true if `Type` exposes `loop_is_through()` const
// - distinguishes `@for $i from 1 through 5` (inclusive)
// from `@for $i from 1 to 5` (exclusive).
template<typename Type,
         typename = void>
struct has_loop_through_method : std::false_type
{};
template<typename Type>
struct has_loop_through_method<Type, void_t<
    decltype(std::declval<const Type&>().loop_is_through())
>> : std::true_type
{};

// 11.6   Module accessor detection
//------------------------------------------------------------------------------
// has_module_url_method
//   trait: true if `Type` exposes `module_url()` const -
// the URL string of `@use 'name'` or `@forward 'name'`.
template<typename Type,
         typename = void>
struct has_module_url_method : std::false_type
{};
template<typename Type>
struct has_module_url_method<Type, void_t<
    decltype(std::declval<const Type&>().module_url())
>> : std::true_type
{};

// has_module_namespace_method
//   trait: true if `Type` exposes `module_namespace()` const
// - the namespace alias (`@use 'foo' as bar`).
template<typename Type,
         typename = void>
struct has_module_namespace_method : std::false_type
{};
template<typename Type>
struct has_module_namespace_method<Type, void_t<
    decltype(std::declval<const Type&>().module_namespace())
>> : std::true_type
{};

// has_module_configuration_method
//   trait: true if `Type` exposes `module_configuration()`
// const - the `with (...)` overrides on `@use`.
template<typename Type,
         typename = void>
struct has_module_configuration_method : std::false_type
{};
template<typename Type>
struct has_module_configuration_method<Type, void_t<
    decltype(std::declval<const Type&>().module_configuration())
>> : std::true_type
{};

// 11.7   Stylesheet syntax / dialect detection
//------------------------------------------------------------------------------
// has_sass_syntax_method / has_get_sass_syntax_method
template<typename Type,
         typename = void>
struct has_sass_syntax_method : std::false_type
{};
template<typename Type>
struct has_sass_syntax_method<Type, void_t<
    decltype(std::declval<const Type&>().sass_syntax())
>> : std::true_type
{};

template<typename Type,
         typename = void>
struct has_get_sass_syntax_method : std::false_type
{};
template<typename Type>
struct has_get_sass_syntax_method<Type, void_t<
    decltype(std::declval<const Type&>().get_sass_syntax())
>> : std::true_type
{};

// has_sass_syntax_access
//   trait: true if `Type` exposes `sass_syntax()` or `get_sass_syntax()`.
template<typename Type>
struct has_sass_syntax_access
{
    static D_CONSTEXPR_VAR bool value =
        ( (has_sass_syntax_method<Type>::value) ||
          (has_get_sass_syntax_method<Type>::value) );
};

// has_sass_dialect_method
template<typename Type,
         typename = void>
struct has_sass_dialect_method : std::false_type
{};
template<typename Type>
struct has_sass_dialect_method<Type, void_t<
    decltype(std::declval<const Type&>().sass_dialect())
>> : std::true_type
{};

// 11.8   Render method detection
//------------------------------------------------------------------------------
// has_render_to_scss_source_method
//   trait: true if `Type` exposes
// `render_to_scss_source(std::ostream&)` const - emits SCSS
// source rather than compiled CSS.
template<typename Type,
         typename = void>
struct has_render_to_scss_source_method : std::false_type
{};
template<typename Type>
struct has_render_to_scss_source_method<Type, void_t<
    decltype(std::declval<const Type&>().render_to_scss_source(
        std::declval<std::ostream&>()))
>> : std::true_type
{};

// has_render_to_sass_source_method
//   trait: true if `Type` exposes
// `render_to_sass_source(std::ostream&)` const - emits Sass
// (indented) source.
template<typename Type,
         typename = void>
struct has_render_to_sass_source_method : std::false_type
{};
template<typename Type>
struct has_render_to_sass_source_method<Type, void_t<
    decltype(std::declval<const Type&>().render_to_sass_source(
        std::declval<std::ostream&>()))
>> : std::true_type
{};

// has_compile_to_css_method
//   trait: true if `Type` exposes `compile_to_css(...)` -
// evaluates the Sass tree and emits compiled CSS.
template<typename Type,
         typename = void>
struct has_compile_to_css_method : std::false_type
{};
template<typename Type>
struct has_compile_to_css_method<Type, void_t<
    decltype(std::declval<const Type&>().compile_to_css(
        std::declval<std::ostream&>()))
>> : std::true_type
{};

// has_any_sass_render_method
template<typename Type>
struct has_any_sass_render_method
{
    static D_CONSTEXPR_VAR bool value =
        ( (has_render_to_scss_source_method<Type>::value)  ||
          (has_render_to_sass_source_method<Type>::value)  ||
          (has_compile_to_css_method<Type>::value) );
};

// 11.9   Composite classifiers
//------------------------------------------------------------------------------
// is_sass_rule
//   trait: true if `Type` satisfies the CSS rule protocol
// AND exposes a Sass rule-kind discriminator. The minimum bar
// is the CSS rule protocol; the Sass kind accessor marks it
// as Sass-aware.
template<typename Type>
struct is_sass_rule
{
    static D_CONSTEXPR_VAR bool value =
        ( (::djinterp::css::is_css_rule<Type>::value) &&
          (has_sass_rule_kind_access<Type>::value) );
};

// is_sass_rule_loose
//   trait: looser detection - any CSS rule is treated as a
// candidate Sass rule.
template<typename Type>
struct is_sass_rule_loose
{
    static D_CONSTEXPR_VAR bool value =
        ::djinterp::css::is_css_rule<Type>::value;
};

// is_sass_variable_declaration
//   trait: true if `Type` exposes the variable-declaration
// surface (variable name + value access).
template<typename Type>
struct is_sass_variable_declaration
{
    static D_CONSTEXPR_VAR bool value =
        ( (has_variable_name_access<Type>::value) &&
          (::djinterp::css::has_value_access<Type>::value) );
};

// is_sass_mixin_declaration
//   trait: true if `Type` exposes mixin-name and parameter
// access.
template<typename Type>
struct is_sass_mixin_declaration
{
    static D_CONSTEXPR_VAR bool value =
        ( (has_mixin_name_access<Type>::value) &&
          (has_parameters_access<Type>::value) );
};

// is_sass_function_declaration
//   trait: true if `Type` exposes function-name and parameter
// access.
template<typename Type>
struct is_sass_function_declaration
{
    static D_CONSTEXPR_VAR bool value =
        ( (has_function_name_access<Type>::value) &&
          (has_parameters_access<Type>::value) );
};

// is_sass_include_statement
//   trait: true if `Type` exposes include-target access.
template<typename Type>
struct is_sass_include_statement
{
    static D_CONSTEXPR_VAR bool value =
        has_include_target_method<Type>::value;
};

// is_sass_extend_statement
//   trait: true if `Type` exposes extend-target access.
template<typename Type>
struct is_sass_extend_statement
{
    static D_CONSTEXPR_VAR bool value =
        has_extend_target_method<Type>::value;
};

// is_sass_module_rule
//   trait: true if `Type` exposes module-url access.
template<typename Type>
struct is_sass_module_rule
{
    static D_CONSTEXPR_VAR bool value =
        has_module_url_method<Type>::value;
};

// is_sass_stylesheet
//   trait: true if `Type` satisfies the CSS stylesheet
// protocol AND exposes a Sass syntax accessor.
template<typename Type>
struct is_sass_stylesheet
{
    static D_CONSTEXPR_VAR bool value =
        ( (::djinterp::css::is_css_stylesheet<Type>::value) &&
          (has_sass_syntax_access<Type>::value) );
};

// is_sass_stylesheet_loose
//   trait: looser detection - any CSS stylesheet qualifies.
template<typename Type>
struct is_sass_stylesheet_loose
{
    static D_CONSTEXPR_VAR bool value =
        ::djinterp::css::is_css_stylesheet<Type>::value;
};

// 11.10  Classification structs
//------------------------------------------------------------------------------
// DSassRuleClass
//   struct: comprehensive classification of a Sass-rule-shaped
// type. Aggregates the CSS rule classification with Sass
// extensions.
template<typename Type>
struct DSassRuleClass
{
    static D_CONSTEXPR_VAR bool is_sass_rule_  = is_sass_rule<Type>::value;
    static D_CONSTEXPR_VAR bool is_css_rule_   =
        ::djinterp::css::is_css_rule<Type>::value;

    // Sass-specific surface
    static D_CONSTEXPR_VAR bool has_kind       =
        has_sass_rule_kind_access<Type>::value;

    static D_CONSTEXPR_VAR bool is_variable    =
        is_sass_variable_declaration<Type>::value;
    static D_CONSTEXPR_VAR bool is_mixin       =
        is_sass_mixin_declaration<Type>::value;
    static D_CONSTEXPR_VAR bool is_function    =
        is_sass_function_declaration<Type>::value;
    static D_CONSTEXPR_VAR bool is_include     =
        is_sass_include_statement<Type>::value;
    static D_CONSTEXPR_VAR bool is_extend      =
        is_sass_extend_statement<Type>::value;
    static D_CONSTEXPR_VAR bool is_module      =
        is_sass_module_rule<Type>::value;

    // capability flags
    static D_CONSTEXPR_VAR bool has_default    =
        has_is_default_method<Type>::value;
    static D_CONSTEXPR_VAR bool has_global     =
        has_is_global_method<Type>::value;
    static D_CONSTEXPR_VAR bool has_content    =
        has_accepts_content_block_method<Type>::value;
    static D_CONSTEXPR_VAR bool has_condition  =
        has_condition_access<Type>::value;
    static D_CONSTEXPR_VAR bool has_loop_var   =
        has_loop_variable_method<Type>::value;
    static D_CONSTEXPR_VAR bool has_namespace_ =
        has_module_namespace_method<Type>::value;
};

// DSassStylesheetClass
//   struct: comprehensive classification of a Sass-stylesheet
// shaped type.
template<typename Type>
struct DSassStylesheetClass
{
    static D_CONSTEXPR_VAR bool is_sass_sheet  =
        is_sass_stylesheet<Type>::value;
    static D_CONSTEXPR_VAR bool is_css_sheet   =
        ::djinterp::css::is_css_stylesheet<Type>::value;
    static D_CONSTEXPR_VAR bool has_syntax     =
        has_sass_syntax_access<Type>::value;
    static D_CONSTEXPR_VAR bool has_dialect    =
        has_sass_dialect_method<Type>::value;
    static D_CONSTEXPR_VAR bool can_render_scss =
        has_render_to_scss_source_method<Type>::value;
    static D_CONSTEXPR_VAR bool can_render_sass =
        has_render_to_sass_source_method<Type>::value;
    static D_CONSTEXPR_VAR bool can_compile    =
        has_compile_to_css_method<Type>::value;
};

// 11.11  Backend completeness
//------------------------------------------------------------------------------
// has_sass_rule_type_alias
//   trait: true if `Type` exposes a nested `sass_rule_type`
// alias (in addition to the inherited CSS `rule_type`).
template<typename Type,
         typename = void>
struct has_sass_rule_type_alias : std::false_type
{};
template<typename Type>
struct has_sass_rule_type_alias<Type, void_t<
    typename clean_t<Type>::sass_rule_type
>> : std::true_type
{};

// has_sass_stylesheet_type_alias
template<typename Type,
         typename = void>
struct has_sass_stylesheet_type_alias : std::false_type
{};
template<typename Type>
struct has_sass_stylesheet_type_alias<Type, void_t<
    typename clean_t<Type>::sass_stylesheet_type
>> : std::true_type
{};

// has_make_sass_stylesheet_method
//   trait: true if `Type` exposes a static factory
// `make_sass_stylesheet()`.
template<typename Type,
         typename = void>
struct has_make_sass_stylesheet_method : std::false_type
{};
template<typename Type>
struct has_make_sass_stylesheet_method<Type, void_t<
    decltype(clean_t<Type>::make_sass_stylesheet())
>> : std::true_type
{};

// is_sass_backend_complete
//   trait: true if `Type` exposes the full Sass backend
// protocol - nested type aliases plus factory.
template<typename Type>
struct is_sass_backend_complete
{
    static D_CONSTEXPR_VAR bool value =
        ( (has_sass_rule_type_alias<Type>::value)        &&
          (has_sass_stylesheet_type_alias<Type>::value)  &&
          (has_make_sass_stylesheet_method<Type>::value) );
};


//==============================================================================
// 12. VARIABLE TEMPLATES
//==============================================================================

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES

    template<typename Type>
    D_CONSTEXPR_VAR bool has_sass_rule_kind_access_v =
        has_sass_rule_kind_access<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool has_variable_name_access_v =
        has_variable_name_access<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool has_mixin_name_access_v =
        has_mixin_name_access<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool has_parameters_access_v =
        has_parameters_access<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool has_condition_access_v =
        has_condition_access<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool has_module_url_method_v =
        has_module_url_method<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool is_sass_rule_v =
        is_sass_rule<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool is_sass_rule_loose_v =
        is_sass_rule_loose<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool is_sass_variable_declaration_v =
        is_sass_variable_declaration<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool is_sass_mixin_declaration_v =
        is_sass_mixin_declaration<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool is_sass_function_declaration_v =
        is_sass_function_declaration<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool is_sass_include_statement_v =
        is_sass_include_statement<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool is_sass_extend_statement_v =
        is_sass_extend_statement<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool is_sass_module_rule_v =
        is_sass_module_rule<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool is_sass_stylesheet_v =
        is_sass_stylesheet<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool is_sass_stylesheet_loose_v =
        is_sass_stylesheet_loose<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool is_sass_backend_complete_v =
        is_sass_backend_complete<Type>::value;

#endif  // variable templates

}   // namespace sass
NS_END  // djinterp

#if D_ENV_CPP_FEATURE_LANG_CONCEPTS

NS_DJINTERP

namespace sass {

// 12.1   Rule concepts
//------------------------------------------------------------------------------
// sass_rule_type
//   concept: satisfied by any type that satisfies the CSS rule
// protocol AND exposes a Sass rule-kind discriminator.
template<typename Type>
concept sass_rule_type =
    is_sass_rule<Type>::value;

// sass_rule_loose_type
//   concept: looser variant - any CSS rule qualifies.
template<typename Type>
concept sass_rule_loose_type =
    is_sass_rule_loose<Type>::value;

// 12.2   Variable / mixin / function concepts
//------------------------------------------------------------------------------
// sass_variable_declaration_type
//   concept: a rule exposing variable-name and value access.
template<typename Type>
concept sass_variable_declaration_type =
    is_sass_variable_declaration<Type>::value;

// defaulted_variable_declaration
//   concept: a variable declaration that exposes the
// `!default` flag.
template<typename Type>
concept defaulted_variable_declaration =
    ( ( sass_variable_declaration_type<Type> ) &&
      ( has_is_default_method<Type>::value ) );

// global_variable_declaration
//   concept: a variable declaration that exposes the
// `!global` flag.
template<typename Type>
concept global_variable_declaration =
    ( ( sass_variable_declaration_type<Type> ) &&
      ( has_is_global_method<Type>::value ) );

// sass_mixin_declaration_type
//   concept: a rule exposing mixin-name and parameter access.
template<typename Type>
concept sass_mixin_declaration_type =
    is_sass_mixin_declaration<Type>::value;

// content_aware_mixin
//   concept: a mixin declaration exposing the
// `accepts_content_block()` predicate.
template<typename Type>
concept content_aware_mixin =
    ( ( sass_mixin_declaration_type<Type> ) &&
      ( has_accepts_content_block_method<Type>::value ) );

// sass_function_declaration_type
//   concept: a rule exposing function-name and parameter
// access.
template<typename Type>
concept sass_function_declaration_type =
    is_sass_function_declaration<Type>::value;

// 12.3   Include / extend concepts
//------------------------------------------------------------------------------
// sass_include_statement_type
//   concept: a rule exposing include-target access.
template<typename Type>
concept sass_include_statement_type =
    is_sass_include_statement<Type>::value;

// sass_extend_statement_type
//   concept: a rule exposing extend-target access.
template<typename Type>
concept sass_extend_statement_type =
    is_sass_extend_statement<Type>::value;

// optional_extend_statement
//   concept: an extend statement exposing the `!optional`
// flag.
template<typename Type>
concept optional_extend_statement =
    ( ( sass_extend_statement_type<Type> ) &&
      ( has_extend_optional_method<Type>::value ) );

// 12.4   Control flow concepts
//------------------------------------------------------------------------------
// conditional_sass_rule
//   concept: a rule exposing a condition expression (i.e.
// classifiable as @if / @while).
template<typename Type>
concept conditional_sass_rule = ( ( sass_rule_type<Type> ) &&
                                  ( has_condition_access<Type>::value ) );

// loop_sass_rule
//   concept: a rule exposing a loop binding (i.e.
// classifiable as @each / @for).
template<typename Type>
concept loop_sass_rule = ( ( sass_rule_type<Type> ) &&
                           ( has_loop_variable_method<Type>::value ) );

// each_sass_rule
//   concept: a loop rule whose iterable is a list / map.
template<typename Type>
concept each_sass_rule = ( ( loop_sass_rule<Type> ) &&
                           ( has_loop_iterable_method<Type>::value ) );

// numeric_loop_sass_rule
//   concept: a loop rule with from / to numeric bounds (@for).
template<typename Type>
concept numeric_loop_sass_rule = ( ( loop_sass_rule<Type> )               &&
                                   ( has_loop_from_method<Type>::value )  &&
                                   ( has_loop_to_method<Type>::value ) );

// 12.5   Module concepts
//------------------------------------------------------------------------------
// sass_module_rule_type
//   concept: a rule exposing module-url access.
template<typename Type>
concept sass_module_rule_type =
    is_sass_module_rule<Type>::value;

// namespaced_module_rule
//   concept: a module rule exposing namespace-alias access.
template<typename Type>
concept namespaced_module_rule =
    ( ( sass_module_rule_type<Type> ) &&
      ( has_module_namespace_method<Type>::value ) );

// configured_module_rule
//   concept: a module rule exposing `with (...)` configuration
// access.
template<typename Type>
concept configured_module_rule =
    ( ( sass_module_rule_type<Type> ) &&
      ( has_module_configuration_method<Type>::value ) );

// 12.6   Stylesheet concepts
//------------------------------------------------------------------------------
// sass_stylesheet_type
//   concept: a stylesheet exposing syntax accessor plus the
// inherited CSS stylesheet protocol.
template<typename Type>
concept sass_stylesheet_type =
    is_sass_stylesheet<Type>::value;

// sass_stylesheet_loose_type
//   concept: looser variant - any CSS stylesheet qualifies.
template<typename Type>
concept sass_stylesheet_loose_type =
    is_sass_stylesheet_loose<Type>::value;

// flavoured_sass_stylesheet
//   concept: a stylesheet exposing the dialect accessor.
template<typename Type>
concept flavoured_sass_stylesheet =
    ( ( sass_stylesheet_type<Type> ) &&
      ( has_sass_dialect_method<Type>::value ) );

// 12.7   Render-target concepts
//------------------------------------------------------------------------------
// scss_renderable_sass_stylesheet
//   concept: a stylesheet that emits SCSS source.
template<typename Type>
concept scss_renderable_sass_stylesheet =
    has_render_to_scss_source_method<Type>::value;

// indented_renderable_sass_stylesheet
//   concept: a stylesheet that emits Sass-indented source.
template<typename Type>
concept indented_renderable_sass_stylesheet =
    has_render_to_sass_source_method<Type>::value;

// compilable_sass_stylesheet
//   concept: a stylesheet that compiles to CSS.
template<typename Type>
concept compilable_sass_stylesheet =
    has_compile_to_css_method<Type>::value;

// 12.8   Composite concepts
//------------------------------------------------------------------------------
// full_sass_stylesheet
//   concept: a stylesheet exposing every Sass render target
// plus syntax and dialect metadata.
template<typename Type>
concept full_sass_stylesheet =
    ( ( sass_stylesheet_type<Type> )                 &&
      ( flavoured_sass_stylesheet<Type> )            &&
      ( scss_renderable_sass_stylesheet<Type> )      &&
      ( indented_renderable_sass_stylesheet<Type> )  &&
      ( compilable_sass_stylesheet<Type> ) );

// 12.9   Backend concepts
//------------------------------------------------------------------------------
// sass_backend_type
//   concept: satisfied by any type tagged with
// `DSassBackendTag`.
template<typename Type>
concept sass_backend_type =
    is_sass_backend<Type>::value;

// complete_sass_backend
//   concept: a Sass backend that additionally exposes the
// full nested-type-alias protocol and the
// `make_sass_stylesheet` factory.
template<typename Type>
concept complete_sass_backend = ( ( sass_backend_type<Type> ) &&
                                  ( is_sass_backend_complete<Type>::value ) );

}   // namespace sass
NS_END  // djinterp

#endif  // D_ENV_CPP_FEATURE_LANG_CONCEPTS

#endif  // floor, for now

#endif  // DJINTERP_TEXT_CSS_SASS_HPP
