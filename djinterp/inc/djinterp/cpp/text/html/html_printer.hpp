/*******************************************************************************
* djinterp [text]                                               html_printer.hpp
*
* The HTML serialisation policy - the format half of the printer retargeted from
* XML to HTML.
*   The single behavioural difference that matters is the empty-element rule:
* HTML has void elements (`<br>`, `<img>`, `<input>`, ...) that take no closing
* tag and no trailing slash, while every other element is paired even when empty
* (`<div></div>`, never `<div/>`). Void-ness is decided by tag name through
* `html::is_void_element_name`, so the policy needs no table of its own.
*
*   Compile-time and runtime:
*
*     compile-time   using DHtmlDocument = DDocument<DHtmlPrintPolicy>;
*                    render(node, DHtmlPrintPolicy{});
*     runtime        render(node, html_policy());        // boxed
*                    DDocument<DBoxedPrintPolicy> doc( html_policy() );
*
*   `DHtmlPrintPolicy` is an ordinary policy; `html_policy()` boxes it for
* runtime selection. Both plug into the same `DDocumentPrinter` / `render` /
* `document` as the XML policy does.
*
*   v1 limitation: `escape_text` escapes uniformly and has no element context,
* so it would (wrongly) escape the body of raw-text elements such as <script>
* and <style>. Those need context-aware handling and are out of scope here.
*
*   Requires C++17; self-suppresses below it.
*
* HOW TO USE
* ----------
*   Pass DHtmlPrintPolicy where a print policy is taken, or html_policy() where
* a boxed one is, as the description shows.
*
* OPTIONS
* -------
*   The policy, a type at compile time or html_policy() boxed at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/text/html/html_printer.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.18
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  HTML PRINT POLICY
    -----------------
*/

#ifndef DJINTERP_TEXT_HTML_PRINTER_HPP
#define DJINTERP_TEXT_HTML_PRINTER_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER


// std
// djinterp
#include "../../djinterp.hpp"                // framework root
#include "../../util/document/document.hpp"  // DDocument<>, DDocumentPrinter,
                                             // DElementForm
#include "./html.hpp"                        // html::is_void_element_name

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

NS_DJINTERP


//==============================================================================
// 1.  HTML PRINT POLICY
//==============================================================================

// DHtmlPrintPolicy
//   struct: HTML serialisation rules. Text/attribute escaping match XML's
// safe subset (`& < >`, plus `"` in attributes); the substance is `form_of`,
// which classifies void elements as `voidlike` (open tag only) and everything
// else as `paired` - HTML never self-closes a non-void element.
struct DHtmlPrintPolicy
{
    /**
     * @brief Escapes character data: &, < and >.
     *
     * @param[in] _in  the text.
     * @return the escaped text.
     */
    static
    DXmlString escape_text(
        const DXmlString& _in
    )
    {
        DXmlString _out;
        _out.reserve(_in.size());

        for (char _c : _in)
        {
            switch (_c)
            {
                case '&':  _out += "&amp;"; break;
                case '<':  _out += "&lt;";  break;
                case '>':  _out += "&gt;";  break;
                default:   _out += _c;      break;
            }
        }

        return _out;
    }

    /**
     * @brief Escapes character data and the double quote, for a value inside a
     *        double-quoted attribute.
     *
     * @param[in] _in  the text.
     * @return the escaped text.
     */
    static
    DXmlString escape_attribute(
        const DXmlString& _in
    )
    {
        DXmlString _out;
        _out.reserve(_in.size());

        for (char _c : _in)
        {
            switch (_c)
            {
                case '&':  _out += "&amp;";  break;
                case '<':  _out += "&lt;";   break;
                case '>':  _out += "&gt;";   break;
                case '"':  _out += "&quot;"; break;
                default:   _out += _c;       break;
            }
        }

        return _out;
    }

    /**
     * @brief Says how an element closes: a void element, by its tag's name, as
     *        a lone open tag; every other paired, empty or not.
     *
     * @param[in] _name  the element's name.
     * @return voidlike or paired.
     */
    static
    DElementForm form_of(
        const DXmlString& _name,
        bool              /*_is_empty*/
    )
    {
        return html::is_void_element_name(_name.c_str())
                   ? DElementForm::voidlike
                   : DElementForm::paired;
    }
};

/**
 * @brief Gives the HTML policy as a value for run time, as in `render(node,
 *        choose ? html_policy() : xml_policy())`.
 *
 * @return the boxed policy.
 */
D_NODISCARD inline
DBoxedPrintPolicy
html_policy()
{
    return DBoxedPrintPolicy(DHtmlPrintPolicy{});
}

// DHtmlDocument
//   type: the fluent façade fixed to HTML serialisation (compile-time policy).
using DHtmlDocument = DDocument<DHtmlPrintPolicy>;

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER

#endif  // floor, for now


#endif  // DJINTERP_TEXT_HTML_PRINTER_HPP
