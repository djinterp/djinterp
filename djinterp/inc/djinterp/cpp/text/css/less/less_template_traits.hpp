/*******************************************************************************
* djinterp [text]                                       less_template_traits.hpp
*
* Structural SFINAE detection traits for Less extension-specific accessors.
*   Layered on top of `css_template_traits.hpp`: any Less type that satisfies
* the CSS protocol automatically inherits CSS trait classification, so this
* header focuses purely on the Less-specific surface area (variables, mixins,
* mixin calls, guards, extensions, namespaces, plugin imports, detached
* rulesets, interpolation).
*
*   Both naming conventions are detected for every accessor: short-form
* (`variable_name()`, `mixin_selector()`) and getter-form
* (`get_variable_name()`, `get_mixin_selector()`).
*
*   Detected protocols:
*
*   less_variable protocol:
*     A rule with `is_variable_declaration() == true` exposing
*     variable-name (with `@` prefix) and value accessors.
*
*   less_mixin protocol:
*     A rule whose selector is callable (begins with `.` or `#`),
*     exposing parameter access and an optional guard accessor.
*
*   less_extend protocol:
*     A rule or pseudo-selector exposing extend-target and
*     extend-all accessors.
*
*   less_guard protocol:
*     A rule exposing a `when (...)` clause via `guard_clause()`.
*
*   less_import protocol:
*     A rule exposing `import_url()` and `import_options()`
*     accessors.
*
* HOW TO USE
* ----------
*   Ask of a type at compile time, as is_less_variable<Rule>::value; the
* classification structs gather a type's answers.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. The traits are answered
* at compile time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/text/css/less/less_template_traits.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.10
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  LESS RULE KIND ACCESSOR DETECTION
    ---------------------------------
2.  VARIABLE ACCESSOR DETECTION
    ---------------------------
3.  MIXIN ACCESSOR DETECTION
    ------------------------
4.  GUARD ACCESSOR DETECTION
    ------------------------
5.  EXTEND ACCESSOR DETECTION
    -------------------------
6.  IMPORT / PLUGIN ACCESSOR DETECTION
    ----------------------------------
7.  NAMESPACE / DETACHED RULESET DETECTION
    --------------------------------------
8.  STYLESHEET DIALECT DETECTION
    ----------------------------
9.  RENDER METHOD DETECTION
    -----------------------
10. COMPOSITE CLASSIFIERS
    ---------------------
11. CLASSIFICATION STRUCTS
    ----------------------
12. BACKEND COMPLETENESS
    --------------------
13. VARIABLE TEMPLATES
    ------------------
*/

#ifndef DJINTERP_TEXT_CSS_LESS_TEMPLATE_TRAITS_HPP
#define DJINTERP_TEXT_CSS_LESS_TEMPLATE_TRAITS_HPP 1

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
#include "../css.hpp"             // css::is_css_rule, css::is_css_stylesheet,
                                  // css::has_value_access


NS_DJINTERP

NS_LESS


//==============================================================================
// 1.  LESS RULE KIND ACCESSOR DETECTION
//==============================================================================

// has_less_rule_kind_method
template<typename Type,
         typename = void>
struct has_less_rule_kind_method : std::false_type
{};
template<typename Type>
struct has_less_rule_kind_method<Type, void_t<
    decltype(std::declval<const Type&>().less_rule_kind())
>> : std::true_type
{};

// has_get_less_rule_kind_method
template<typename Type,
         typename = void>
struct has_get_less_rule_kind_method : std::false_type
{};
template<typename Type>
struct has_get_less_rule_kind_method<Type, void_t<
    decltype(std::declval<const Type&>().get_less_rule_kind())
>> : std::true_type
{};

// has_less_rule_kind_access
template<typename Type>
struct has_less_rule_kind_access
{
    static D_CONSTEXPR_VAR bool value =
        ( (has_less_rule_kind_method<Type>::value) ||
          (has_get_less_rule_kind_method<Type>::value) );
};


//==============================================================================
// 2.  VARIABLE ACCESSOR DETECTION
//==============================================================================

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

// has_is_detached_ruleset_method
//   trait: true if `Type` exposes
// `is_detached_ruleset()` const - variable declarations whose
// value is a curly-brace block.
template<typename Type,
         typename = void>
struct has_is_detached_ruleset_method : std::false_type
{};
template<typename Type>
struct has_is_detached_ruleset_method<Type, void_t<
    decltype(std::declval<const Type&>().is_detached_ruleset())
>> : std::true_type
{};


//==============================================================================
// 3.  MIXIN ACCESSOR DETECTION
//==============================================================================

// has_mixin_selector_method / has_get_mixin_selector_method
template<typename Type,
         typename = void>
struct has_mixin_selector_method : std::false_type
{};
template<typename Type>
struct has_mixin_selector_method<Type, void_t<
    decltype(std::declval<const Type&>().mixin_selector())
>> : std::true_type
{};

template<typename Type,
         typename = void>
struct has_get_mixin_selector_method : std::false_type
{};
template<typename Type>
struct has_get_mixin_selector_method<Type, void_t<
    decltype(std::declval<const Type&>().get_mixin_selector())
>> : std::true_type
{};

// has_mixin_selector_access
//   trait: true if `Type` exposes `mixin_selector()` or `get_mixin_selector()`.
template<typename Type>
struct has_mixin_selector_access
{
    static D_CONSTEXPR_VAR bool value =
        ( (has_mixin_selector_method<Type>::value) ||
          (has_get_mixin_selector_method<Type>::value) );
};

// has_parameters_method / has_get_parameters_method
template<typename Type,
         typename = void>
struct has_parameters_method : std::false_type
{};
template<typename Type>
struct has_parameters_method<Type, void_t<
    decltype(std::declval<const Type&>().parameters())
>> : std::true_type
{};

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
//   trait: true if `Type` exposes `parameters()` or `get_parameters()`.
template<typename Type>
struct has_parameters_access
{
    static D_CONSTEXPR_VAR bool value =
        ( (has_parameters_method<Type>::value) ||
          (has_get_parameters_method<Type>::value) );
};

// has_arguments_method
//   trait: true if `Type` exposes `arguments()` const -
// the argument list of a mixin call.
template<typename Type,
         typename = void>
struct has_arguments_method : std::false_type
{};
template<typename Type>
struct has_arguments_method<Type, void_t<
    decltype(std::declval<const Type&>().arguments())
>> : std::true_type
{};

// has_is_mixin_call_method
//   trait: true if `Type` exposes `is_mixin_call()` const.
template<typename Type,
         typename = void>
struct has_is_mixin_call_method : std::false_type
{};
template<typename Type>
struct has_is_mixin_call_method<Type, void_t<
    decltype(std::declval<const Type&>().is_mixin_call())
>> : std::true_type
{};

// has_is_mixin_definition_method
//   trait: true if `Type` exposes `is_mixin_definition()`
// const.
template<typename Type,
         typename = void>
struct has_is_mixin_definition_method : std::false_type
{};
template<typename Type>
struct has_is_mixin_definition_method<Type, void_t<
    decltype(std::declval<const Type&>().is_mixin_definition())
>> : std::true_type
{};


//==============================================================================
// 4.  GUARD ACCESSOR DETECTION
//==============================================================================

// has_guard_clause_method / has_get_guard_clause_method
template<typename Type,
         typename = void>
struct has_guard_clause_method : std::false_type
{};
template<typename Type>
struct has_guard_clause_method<Type, void_t<
    decltype(std::declval<const Type&>().guard_clause())
>> : std::true_type
{};

template<typename Type,
         typename = void>
struct has_get_guard_clause_method : std::false_type
{};
template<typename Type>
struct has_get_guard_clause_method<Type, void_t<
    decltype(std::declval<const Type&>().get_guard_clause())
>> : std::true_type
{};

// has_guard_clause_access
//   trait: true if `Type` exposes `guard_clause()` or `get_guard_clause()`.
template<typename Type>
struct has_guard_clause_access
{
    static D_CONSTEXPR_VAR bool value =
        ( (has_guard_clause_method<Type>::value) ||
          (has_get_guard_clause_method<Type>::value) );
};

// has_is_guarded_method
//   trait: true if `Type` exposes `is_guarded()` const.
template<typename Type,
         typename = void>
struct has_is_guarded_method : std::false_type
{};
template<typename Type>
struct has_is_guarded_method<Type, void_t<
    decltype(std::declval<const Type&>().is_guarded())
>> : std::true_type
{};


//==============================================================================
// 5.  EXTEND ACCESSOR DETECTION
//==============================================================================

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

// has_extend_all_method
//   trait: true if `Type` exposes `extend_all()` const -
// the `all` keyword on an :extend pseudo (`:extend(target all)`).
template<typename Type,
         typename = void>
struct has_extend_all_method : std::false_type
{};
template<typename Type>
struct has_extend_all_method<Type, void_t<
    decltype(std::declval<const Type&>().extend_all())
>> : std::true_type
{};


//==============================================================================
// 6.  IMPORT / PLUGIN ACCESSOR DETECTION
//==============================================================================

// has_import_url_method
//   trait: true if `Type` exposes `import_url()` const -
// the URL string in `@import 'path'`.
template<typename Type,
         typename = void>
struct has_import_url_method : std::false_type
{};
template<typename Type>
struct has_import_url_method<Type, void_t<
    decltype(std::declval<const Type&>().import_url())
>> : std::true_type
{};

// has_import_options_method
//   trait: true if `Type` exposes `import_options()` const -
// the bitmask of Less import-option keywords (reference,
// inline, css, less, once, multiple, optional).
template<typename Type,
         typename = void>
struct has_import_options_method : std::false_type
{};
template<typename Type>
struct has_import_options_method<Type, void_t<
    decltype(std::declval<const Type&>().import_options())
>> : std::true_type
{};

// has_plugin_url_method
//   trait: true if `Type` exposes `plugin_url()` const -
// the URL on `@plugin 'name'`.
template<typename Type,
         typename = void>
struct has_plugin_url_method : std::false_type
{};
template<typename Type>
struct has_plugin_url_method<Type, void_t<
    decltype(std::declval<const Type&>().plugin_url())
>> : std::true_type
{};


//==============================================================================
// 7.  NAMESPACE / DETACHED RULESET DETECTION
//==============================================================================

// has_namespace_path_method
//   trait: true if `Type` exposes `namespace_path()` const -
// the chain of identifiers in `#ns > .mixin`.
template<typename Type,
         typename = void>
struct has_namespace_path_method : std::false_type
{};
template<typename Type>
struct has_namespace_path_method<Type, void_t<
    decltype(std::declval<const Type&>().namespace_path())
>> : std::true_type
{};

// has_detached_ruleset_body_method
//   trait: true if `Type` exposes
// `detached_ruleset_body()` const - the body of a detached
// ruleset value.
template<typename Type,
         typename = void>
struct has_detached_ruleset_body_method : std::false_type
{};
template<typename Type>
struct has_detached_ruleset_body_method<Type, void_t<
    decltype(std::declval<const Type&>().detached_ruleset_body())
>> : std::true_type
{};


//==============================================================================
// 8.  STYLESHEET DIALECT DETECTION
//==============================================================================

// has_less_dialect_method / has_get_less_dialect_method
template<typename Type,
         typename = void>
struct has_less_dialect_method : std::false_type
{};
template<typename Type>
struct has_less_dialect_method<Type, void_t<
    decltype(std::declval<const Type&>().less_dialect())
>> : std::true_type
{};

template<typename Type,
         typename = void>
struct has_get_less_dialect_method : std::false_type
{};
template<typename Type>
struct has_get_less_dialect_method<Type, void_t<
    decltype(std::declval<const Type&>().get_less_dialect())
>> : std::true_type
{};

// has_less_dialect_access
//   trait: true if `Type` exposes `less_dialect()` or `get_less_dialect()`.
template<typename Type>
struct has_less_dialect_access
{
    static D_CONSTEXPR_VAR bool value =
        ( (has_less_dialect_method<Type>::value) ||
          (has_get_less_dialect_method<Type>::value) );
};


//==============================================================================
// 9.  RENDER METHOD DETECTION
//==============================================================================

// has_render_to_less_source_method
//   trait: true if `Type` exposes
// `render_to_less_source(std::ostream&)` const.
template<typename Type,
         typename = void>
struct has_render_to_less_source_method : std::false_type
{};
template<typename Type>
struct has_render_to_less_source_method<Type, void_t<
    decltype(std::declval<const Type&>().render_to_less_source(
        std::declval<std::ostream&>()))
>> : std::true_type
{};

// has_compile_less_to_css_method
//   trait: true if `Type` exposes
// `compile_to_css(std::ostream&)` const.
template<typename Type,
         typename = void>
struct has_compile_less_to_css_method : std::false_type
{};
template<typename Type>
struct has_compile_less_to_css_method<Type, void_t<
    decltype(std::declval<const Type&>().compile_to_css(
        std::declval<std::ostream&>()))
>> : std::true_type
{};

// has_any_less_render_method
template<typename Type>
struct has_any_less_render_method
{
    static D_CONSTEXPR_VAR bool value =
        ( (has_render_to_less_source_method<Type>::value) ||
          (has_compile_less_to_css_method<Type>::value) );
};


//==============================================================================
// 10. COMPOSITE CLASSIFIERS
//==============================================================================

// is_less_rule
//   trait: true if `Type` satisfies the CSS rule protocol
// AND exposes a Less rule-kind discriminator.
template<typename Type>
struct is_less_rule
{
    static D_CONSTEXPR_VAR bool value =
        ( (::djinterp::css::is_css_rule<Type>::value) &&
          (has_less_rule_kind_access<Type>::value) );
};

// is_less_rule_loose
//   trait: looser variant - any CSS rule qualifies.
template<typename Type>
struct is_less_rule_loose
{
    static D_CONSTEXPR_VAR bool value =
        ::djinterp::css::is_css_rule<Type>::value;
};

// is_less_variable_declaration
//   trait: true if `Type` exposes variable-name + value
// access.
template<typename Type>
struct is_less_variable_declaration
{
    static D_CONSTEXPR_VAR bool value =
        ( (has_variable_name_access<Type>::value) &&
          (::djinterp::css::has_value_access<Type>::value) );
};

// is_less_mixin
//   trait: true if `Type` exposes mixin-selector access.
template<typename Type>
struct is_less_mixin
{
    static D_CONSTEXPR_VAR bool value =
        has_mixin_selector_access<Type>::value;
};

// is_less_guarded_rule
//   trait: true if `Type` exposes guard-clause access.
template<typename Type>
struct is_less_guarded_rule
{
    static D_CONSTEXPR_VAR bool value =
        has_guard_clause_access<Type>::value;
};

// is_less_extend_statement
//   trait: true if `Type` exposes extend-target access.
template<typename Type>
struct is_less_extend_statement
{
    static D_CONSTEXPR_VAR bool value =
        has_extend_target_method<Type>::value;
};

// is_less_import_rule
//   trait: true if `Type` exposes import-url access.
template<typename Type>
struct is_less_import_rule
{
    static D_CONSTEXPR_VAR bool value =
        has_import_url_method<Type>::value;
};

// is_less_stylesheet
//   trait: true if `Type` satisfies the CSS stylesheet
// protocol AND exposes a Less dialect accessor.
template<typename Type>
struct is_less_stylesheet
{
    static D_CONSTEXPR_VAR bool value =
        ( (::djinterp::css::is_css_stylesheet<Type>::value) &&
          (has_less_dialect_access<Type>::value) );
};

// is_less_stylesheet_loose
//   trait: looser variant - any CSS stylesheet qualifies.
template<typename Type>
struct is_less_stylesheet_loose
{
    static D_CONSTEXPR_VAR bool value =
        ::djinterp::css::is_css_stylesheet<Type>::value;
};


//==============================================================================
// 11. CLASSIFICATION STRUCTS
//==============================================================================

// DLessRuleClass
//   struct: comprehensive classification of a Less-rule-shaped
// type.
template<typename Type>
struct DLessRuleClass
{
    static D_CONSTEXPR_VAR bool is_less_rule_  = is_less_rule<Type>::value;
    static D_CONSTEXPR_VAR bool is_css_rule_   =
        ::djinterp::css::is_css_rule<Type>::value;

    static D_CONSTEXPR_VAR bool has_kind        =
        has_less_rule_kind_access<Type>::value;

    static D_CONSTEXPR_VAR bool is_variable     =
        is_less_variable_declaration<Type>::value;
    static D_CONSTEXPR_VAR bool is_mixin        =
        is_less_mixin<Type>::value;
    static D_CONSTEXPR_VAR bool is_guarded      =
        is_less_guarded_rule<Type>::value;
    static D_CONSTEXPR_VAR bool is_extend       =
        is_less_extend_statement<Type>::value;
    static D_CONSTEXPR_VAR bool is_import       =
        is_less_import_rule<Type>::value;

    static D_CONSTEXPR_VAR bool has_params      =
        has_parameters_access<Type>::value;
    static D_CONSTEXPR_VAR bool has_arguments   =
        has_arguments_method<Type>::value;
    static D_CONSTEXPR_VAR bool has_guard       =
        has_guard_clause_access<Type>::value;
    static D_CONSTEXPR_VAR bool has_namespace_  =
        has_namespace_path_method<Type>::value;
    static D_CONSTEXPR_VAR bool has_detached    =
        has_detached_ruleset_body_method<Type>::value;
    static D_CONSTEXPR_VAR bool has_plugin_url  =
        has_plugin_url_method<Type>::value;
};

// DLessStylesheetClass
//   struct: comprehensive classification of a Less-stylesheet-
// shaped type.
template<typename Type>
struct DLessStylesheetClass
{
    static D_CONSTEXPR_VAR bool is_less_sheet  =
        is_less_stylesheet<Type>::value;
    static D_CONSTEXPR_VAR bool is_css_sheet   =
        ::djinterp::css::is_css_stylesheet<Type>::value;
    static D_CONSTEXPR_VAR bool has_dialect    =
        has_less_dialect_access<Type>::value;
    static D_CONSTEXPR_VAR bool can_render_less =
        has_render_to_less_source_method<Type>::value;
    static D_CONSTEXPR_VAR bool can_compile    =
        has_compile_less_to_css_method<Type>::value;
};


//==============================================================================
// 12. BACKEND COMPLETENESS
//==============================================================================

// has_less_rule_type_alias
template<typename Type,
         typename = void>
struct has_less_rule_type_alias : std::false_type
{};
template<typename Type>
struct has_less_rule_type_alias<Type, void_t<
    typename clean_t<Type>::less_rule_type
>> : std::true_type
{};

// has_less_stylesheet_type_alias
template<typename Type,
         typename = void>
struct has_less_stylesheet_type_alias : std::false_type
{};
template<typename Type>
struct has_less_stylesheet_type_alias<Type, void_t<
    typename clean_t<Type>::less_stylesheet_type
>> : std::true_type
{};

// has_make_less_stylesheet_method
template<typename Type,
         typename = void>
struct has_make_less_stylesheet_method : std::false_type
{};
template<typename Type>
struct has_make_less_stylesheet_method<Type, void_t<
    decltype(clean_t<Type>::make_less_stylesheet())
>> : std::true_type
{};

// is_less_backend_complete
template<typename Type>
struct is_less_backend_complete
{
    static D_CONSTEXPR_VAR bool value =
        ( (has_less_rule_type_alias<Type>::value)        &&
          (has_less_stylesheet_type_alias<Type>::value)  &&
          (has_make_less_stylesheet_method<Type>::value) );
};


//==============================================================================
// 13. VARIABLE TEMPLATES
//==============================================================================

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES

    template<typename Type>
    D_CONSTEXPR_VAR bool has_less_rule_kind_access_v =
        has_less_rule_kind_access<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool has_variable_name_access_v =
        has_variable_name_access<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool has_mixin_selector_access_v =
        has_mixin_selector_access<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool has_parameters_access_v =
        has_parameters_access<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool has_guard_clause_access_v =
        has_guard_clause_access<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool has_import_url_method_v =
        has_import_url_method<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool is_less_rule_v =
        is_less_rule<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool is_less_rule_loose_v =
        is_less_rule_loose<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool is_less_variable_declaration_v =
        is_less_variable_declaration<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool is_less_mixin_v =
        is_less_mixin<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool is_less_guarded_rule_v =
        is_less_guarded_rule<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool is_less_extend_statement_v =
        is_less_extend_statement<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool is_less_import_rule_v =
        is_less_import_rule<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool is_less_stylesheet_v =
        is_less_stylesheet<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool is_less_stylesheet_loose_v =
        is_less_stylesheet_loose<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool is_less_backend_complete_v =
        is_less_backend_complete<Type>::value;

#endif  // variable templates

NS_END  // less
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_TEXT_CSS_LESS_TEMPLATE_TRAITS_HPP
