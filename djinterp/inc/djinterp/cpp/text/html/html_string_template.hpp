/*******************************************************************************
* djinterp [text]                                       html_string_template.hpp
*
* HTML facade over `DMarkupStringTemplate<EscapePolicy>`.
*   Binds `DHtmlEscapePolicy` and re-exports the templating engine under
* HTML-flavoured names. All the actual parsing, rendering, partial resolution,
* section iteration, and context machinery lives in
* `markup_string_template.hpp`; this file is a thin subclass plus a matching
* context subclass plus convenience aliases.
*
*   Zero overhead. `DHtmlStringTemplate` adds no members beyond
* `DMarkupStringTemplate<DHtmlEscapePolicy>`, so memory layout is identical and
* slicing is harmless. Constructors are inherited via `using base::base`. The
* subclass exists for clean type names in error messages and to leave room for
* HTML-specific extensions later.
*
* HOW TO USE
* ----------
*   Compile a template, bind values, and render:
*
*     html::DHtmlStringTemplate t("<p>{name}</p>");
*     html::DHtmlStringTemplateContext ctx;
*     ctx.set("name", "Hello & World");
*     std::string out = t.render(ctx);   // <p>Hello &amp; World</p>
*
* OPTIONS
* -------
*   The delimiter syntax, chosen by tag at construction; the bindings, at each
* render.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/text/html/html_string_template.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.09
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  HTML STRING TEMPLATE FACADE
    ---------------------------
2.  HTML-FLAVOURED ALIASES
    ----------------------
3.  FACTORY HELPERS
    ---------------
*/

#ifndef DJINTERP_TEXT_HTML_STRING_TEMPLATE_HPP
#define DJINTERP_TEXT_HTML_STRING_TEMPLATE_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// std
#include <memory>  // std::shared_ptr, std::make_shared
#include <string>  // std::string
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../djinterp.hpp"             // framework root
#include "../markup_string_template.hpp"  // DMarkupStringTemplate,
                                          // DHtmlEscapePolicy
#include "./html.hpp"                     // the HTML vocabulary,
                                          // for this facade's users


NS_DJINTERP

NS_HTML


//==============================================================================
// 1.  HTML STRING TEMPLATE FACADE
//==============================================================================

// DHtmlStringTemplateContext
//   class: thin facade over
// `DMarkupStringTemplateContext<DHtmlEscapePolicy>`.
// Inherits every constructor and method via `using base::base`;
// adds nothing.
class DHtmlStringTemplateContext
:   public ::djinterp::DMarkupStringTemplateContext<
        ::djinterp::DHtmlEscapePolicy>
{
public:
    // base_type
    //   type: alias for the underlying template-context.
    using base_type = ::djinterp::DMarkupStringTemplateContext<
        ::djinterp::DHtmlEscapePolicy>;

    using base_type::base_type;
};

// DHtmlStringTemplate
//   class: thin facade over
// `DMarkupStringTemplate<DHtmlEscapePolicy>`. Inherits every
// constructor and method via `using base::base`; adds nothing.
class DHtmlStringTemplate : public ::djinterp::DMarkupStringTemplate<
                                ::djinterp::DHtmlEscapePolicy>
{
public:
    // base_type
    //   type: alias for the underlying template engine.
    using base_type = ::djinterp::DMarkupStringTemplate<
        ::djinterp::DHtmlEscapePolicy>;

    using base_type::base_type;
};


//==============================================================================
// 2.  HTML-FLAVOURED ALIASES
//==============================================================================

// Convenience aliases preserving the prior `html_string_template_*`
// naming for syntax policies. The underlying types are the shared
// `markup_string_template_syntax_*` structs from
// `markup_string_template.hpp`; using either name is equivalent.
using DHtmlStringTemplateSyntaxDefault      =
    ::djinterp::DMarkupStringTemplateSyntaxDefault;
using DHtmlStringTemplateSyntaxHandlebars   =
    ::djinterp::DMarkupStringTemplateSyntaxHandlebars;
using DHtmlStringTemplateSyntaxErb          =
    ::djinterp::DMarkupStringTemplateSyntaxErb;
using DHtmlStringTemplateSyntaxDollar       =
    ::djinterp::DMarkupStringTemplateSyntaxDollar;
using DHtmlStringTemplateSyntaxAngle        =
    ::djinterp::DMarkupStringTemplateSyntaxAngle;
using DHtmlStringTemplateSyntaxSquare       =
    ::djinterp::DMarkupStringTemplateSyntaxSquare;
using DHtmlStringTemplateSyntaxPhp          =
    ::djinterp::DMarkupStringTemplateSyntaxPhp;


//==============================================================================
// 3.  FACTORY HELPERS
//==============================================================================

/**
 * @brief Makes an HTML template from source and a syntax policy, in one
 *        expression.
 *
 * @tparam    Syntax       the syntax policy.
 * @param[in] _source      the source.
 * @param[in] _syntax_tag  the syntax policy's tag.
 * @return the template.
 */
template<typename Syntax>
inline
DHtmlStringTemplate
make_html_string_template(
    const std::string& _source,
    Syntax             _syntax_tag = Syntax()
)
{
    return DHtmlStringTemplate(_source,
                               _syntax_tag);
}

/**
 * @brief Makes a shared HTML template from source and a syntax policy, ready to
 *        register as a partial.
 *
 * @tparam    Syntax       the syntax policy.
 * @param[in] _source      the source.
 * @param[in] _syntax_tag  the syntax policy's tag.
 * @return the template.
 */
template<typename Syntax>
inline
std::shared_ptr<DHtmlStringTemplate>
make_shared_html_string_template(
    const std::string& _source,
    Syntax             _syntax_tag = Syntax()
)
{
    return std::make_shared<DHtmlStringTemplate>(_source,
                                                 _syntax_tag);
}

NS_END  // html
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_TEXT_HTML_STRING_TEMPLATE_HPP
