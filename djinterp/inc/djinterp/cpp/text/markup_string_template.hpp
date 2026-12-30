/*******************************************************************************
* djinterp [text]                                     markup_string_template.hpp
*
* Delimiter-agnostic string-templating engine for producing markup (XML, HTML,
* or any other format) via variable interpolation, partial inclusion, and simple
* sectioning. Inspired by handlebars / mustache but with the delimiter strings
* made fully configurable so the same engine can drive any syntactic style:
*
*     default:     "Hello {name}!"
*     handlebars:  "Hello {{name}}!"
*     erb:         "Hello <%= name %>!"
*     dollar:      "Hello $name$!"
*     angle:       "Hello <<name>>!"
*     square:      "Hello [[name]]!"
*     custom:      "Hello |START| name |END|!"
*
*   The engine is the shared core for both `DXmlStringTemplate` and
* `DHtmlStringTemplate`. Those types are thin facades layered on top of
* `DMarkupStringTemplate<EscapePolicy>` - they bind a specific escape policy and
* inherit the rest. The split exists because the only meaningful difference
* between XML and HTML interpolation is the entity reference for the apostrophe
* (`&apos;` for XML, `&#39;` for HTML, since older HTML versions did not define
* `&apos;`).
*
*   Escape policy. The class template's first parameter is a struct exposing a
* single static method:
*
*     struct my_escape_policy {
*         static void escape(std::ostream& _out,
*                            const std::string& _in);
*     };
*
*   Three policies are provided here:
*     - `DXmlEscapePolicy`   - canonical XML entity references, and U+FFFD
*                              for what XML cannot hold
*     - `DHtmlEscapePolicy`  - HTML-compatible entity references
*     - `DNullEscapePolicy` - no escaping (raw substitution)
*
*   Features:
*     - variable interpolation        {name}
*     - partial inclusion             {>partial_name}
*     - section open / close          {#section_name} ... {/section_name}
*     - comments                      {!ignored content}
*     - raw (un-escaped) variable     {&name}
*     - context with scalar / list / partial bindings
*     - arbitrary nesting depth via partials calling partials
*
*   Zero coupling to markup ASTs. The engine produces a `std::string`. That
* string can be written to disk, sent over the wire, set as the text content of
* a markup node, or fed back into a parser. This header has no dependency on
* `xml_template.hpp` or `html_template.hpp`, so those headers may include this
* one (directly or via the facade headers) freely.
*
* HOW TO USE
* ----------
*   Compile a template once, bind values in a context, and render it as often as
* needed; the XML and HTML facades are the usual way in:
*
*     auto t = make_markup_string_template<DHtmlEscapePolicy>(
*                  "<p>{name}</p>",
*                  DMarkupStringTemplateSyntaxDefault());
*     DMarkupStringTemplateContext<DHtmlEscapePolicy> ctx;
*
*     ctx.set("name", "Hello & World");
*     std::string out = t.render(ctx);   // <p>Hello &amp; World</p>
*
*   Another syntax tag (DMarkupStringTemplateSyntaxHandlebars, ...) chooses
* other delimiters.
*
* OPTIONS
* -------
*   The escape policy, a template argument; the delimiter syntax, chosen by tag
* at construction; the bindings, at each render.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/text/markup_string_template.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.09
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SYNTAX POLICY STRUCTS
    ---------------------
2.  ESCAPE POLICY STRUCTS
    ---------------------
3.  INTERNAL TOKEN TYPES & PARSE HELPERS
    ------------------------------------
4.  THE CONTEXT (DMarkupStringTemplateContext)
    ------------------------------------------
5.  THE TEMPLATE (DMarkupStringTemplate)
    ------------------------------------
6.  FREE HELPERS / FACTORIES
    ------------------------
*/

#ifndef DJINTERP_TEXT_MARKUP_STRING_TEMPLATE_HPP
#define DJINTERP_TEXT_MARKUP_STRING_TEMPLATE_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <map>      // std::map
#include <memory>   // std::shared_ptr, std::make_shared
#include <ostream>  // std::ostream
#include <sstream>  // std::ostringstream
#include <string>   // std::string, std::to_string
#include <utility>  // std::move
#include <vector>   // std::vector
// djinterp
#include "../djinterp.hpp"       // framework root
#include "./xml/xml_escape.hpp"  // xml_escape_append
// re_std
#include "../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint8_t


NS_DJINTERP

// forward declarations
template<typename EscapePolicy>
class DMarkupStringTemplate;


//==============================================================================
// 1.  SYNTAX POLICY STRUCTS
//==============================================================================

// DMarkupStringTemplateSyntaxTag
//   struct: empty base for all syntax policy tags. Lets traits
// detect a syntax-policy type via inheritance.
struct DMarkupStringTemplateSyntaxTag
{};

// DMarkupStringTemplateSyntaxDefault
//   struct: bundled default delimiter set - single curly braces.
//   Variable    : {name}
//   Raw var     : {&name}
//   Partial     : {>partial_name}
//   Section open: {#section_name}
//   Section end : {/section_name}
//   Comment     : {!commented out}
struct DMarkupStringTemplateSyntaxDefault : DMarkupStringTemplateSyntaxTag
{
    static D_CONSTEXPR_VAR const char*  open_tag             = "{";
    static D_CONSTEXPR_VAR const char*  close_tag            = "}";
    static D_CONSTEXPR_VAR const char*  raw_marker           = "&";
    static D_CONSTEXPR_VAR const char*  partial_marker       = ">";
    static D_CONSTEXPR_VAR const char*  section_open_marker  = "#";
    static D_CONSTEXPR_VAR const char*  section_close_marker = "/";
    static D_CONSTEXPR_VAR const char*  comment_marker       = "!";
};

// DMarkupStringTemplateSyntaxHandlebars
//   struct: handlebars-style double-curly delimiters.
struct DMarkupStringTemplateSyntaxHandlebars : DMarkupStringTemplateSyntaxTag
{
    static D_CONSTEXPR_VAR const char*  open_tag             = "{{";
    static D_CONSTEXPR_VAR const char*  close_tag            = "}}";
    static D_CONSTEXPR_VAR const char*  raw_marker           = "&";
    static D_CONSTEXPR_VAR const char*  partial_marker       = ">";
    static D_CONSTEXPR_VAR const char*  section_open_marker  = "#";
    static D_CONSTEXPR_VAR const char*  section_close_marker = "/";
    static D_CONSTEXPR_VAR const char*  comment_marker       = "!";
};

// DMarkupStringTemplateSyntaxErb
//   struct: ERB-style angle-percent delimiters.
struct DMarkupStringTemplateSyntaxErb : DMarkupStringTemplateSyntaxTag
{
    static D_CONSTEXPR_VAR const char*  open_tag             = "<%=";
    static D_CONSTEXPR_VAR const char*  close_tag            = "%>";
    static D_CONSTEXPR_VAR const char*  raw_marker           = "==";
    static D_CONSTEXPR_VAR const char*  partial_marker       = "include ";
    static D_CONSTEXPR_VAR const char*  section_open_marker  = "begin ";
    static D_CONSTEXPR_VAR const char*  section_close_marker = "end ";
    static D_CONSTEXPR_VAR const char*  comment_marker       = "#";
};

// DMarkupStringTemplateSyntaxDollar
//   struct: dollar-delimited (open and close are the same).
struct DMarkupStringTemplateSyntaxDollar : DMarkupStringTemplateSyntaxTag
{
    static D_CONSTEXPR_VAR const char*  open_tag             = "$";
    static D_CONSTEXPR_VAR const char*  close_tag            = "$";
    static D_CONSTEXPR_VAR const char*  raw_marker           = "&";
    static D_CONSTEXPR_VAR const char*  partial_marker       = ">";
    static D_CONSTEXPR_VAR const char*  section_open_marker  = "#";
    static D_CONSTEXPR_VAR const char*  section_close_marker = "/";
    static D_CONSTEXPR_VAR const char*  comment_marker       = "!";
};

// DMarkupStringTemplateSyntaxAngle
//   struct: double-angle delimiters (avoids tag conflicts).
struct DMarkupStringTemplateSyntaxAngle : DMarkupStringTemplateSyntaxTag
{
    static D_CONSTEXPR_VAR const char*  open_tag             = "<<";
    static D_CONSTEXPR_VAR const char*  close_tag            = ">>";
    static D_CONSTEXPR_VAR const char*  raw_marker           = "&";
    static D_CONSTEXPR_VAR const char*  partial_marker       = ">";
    static D_CONSTEXPR_VAR const char*  section_open_marker  = "#";
    static D_CONSTEXPR_VAR const char*  section_close_marker = "/";
    static D_CONSTEXPR_VAR const char*  comment_marker       = "!";
};

// DMarkupStringTemplateSyntaxSquare
//   struct: double-square delimiters.
struct DMarkupStringTemplateSyntaxSquare : DMarkupStringTemplateSyntaxTag
{
    static D_CONSTEXPR_VAR const char*  open_tag             = "[[";
    static D_CONSTEXPR_VAR const char*  close_tag            = "]]";
    static D_CONSTEXPR_VAR const char*  raw_marker           = "&";
    static D_CONSTEXPR_VAR const char*  partial_marker       = ">";
    static D_CONSTEXPR_VAR const char*  section_open_marker  = "#";
    static D_CONSTEXPR_VAR const char*  section_close_marker = "/";
    static D_CONSTEXPR_VAR const char*  comment_marker       = "!";
};

// DMarkupStringTemplateSyntaxPhp
//   struct: PHP-style short-tag delimiters.
struct DMarkupStringTemplateSyntaxPhp : DMarkupStringTemplateSyntaxTag
{
    static D_CONSTEXPR_VAR const char*  open_tag             = "<?=";
    static D_CONSTEXPR_VAR const char*  close_tag            = "?>";
    static D_CONSTEXPR_VAR const char*  raw_marker           = "&";
    static D_CONSTEXPR_VAR const char*  partial_marker       = "include ";
    static D_CONSTEXPR_VAR const char*  section_open_marker  = "if ";
    static D_CONSTEXPR_VAR const char*  section_close_marker = "endif ";
    static D_CONSTEXPR_VAR const char*  comment_marker       = "//";
};

// DMarkupStringTemplateSyntaxCurlyDollar
//   struct: shell-style `${name}` delimiters. Convenient when
// the source contains literal `{` / `}` but `${...}` is rare.
struct DMarkupStringTemplateSyntaxCurlyDollar : DMarkupStringTemplateSyntaxTag
{
    static D_CONSTEXPR_VAR const char*  open_tag             = "${";
    static D_CONSTEXPR_VAR const char*  close_tag            = "}";
    static D_CONSTEXPR_VAR const char*  raw_marker           = "&";
    static D_CONSTEXPR_VAR const char*  partial_marker       = ">";
    static D_CONSTEXPR_VAR const char*  section_open_marker  = "#";
    static D_CONSTEXPR_VAR const char*  section_close_marker = "/";
    static D_CONSTEXPR_VAR const char*  comment_marker       = "!";
};

// DMarkupStringTemplateSyntaxXmlPi
//   struct: XML-processing-instruction-style delimiters -
// `<?tpl name ?>`. The templated source remains valid XML even
// before substitution (PIs are syntactically legal anywhere
// text content is), so half-rendered templates still parse.
struct DMarkupStringTemplateSyntaxXmlPi : DMarkupStringTemplateSyntaxTag
{
    static D_CONSTEXPR_VAR const char*  open_tag             = "<?tpl";
    static D_CONSTEXPR_VAR const char*  close_tag            = "?>";
    static D_CONSTEXPR_VAR const char*  raw_marker           = "raw ";
    static D_CONSTEXPR_VAR const char*  partial_marker       = "include ";
    static D_CONSTEXPR_VAR const char*  section_open_marker  = "begin ";
    static D_CONSTEXPR_VAR const char*  section_close_marker = "end ";
    static D_CONSTEXPR_VAR const char*  comment_marker       = "rem ";
};


//==============================================================================
// 2.  ESCAPE POLICY STRUCTS
//==============================================================================

// DMarkupEscapePolicyTag
//   struct: empty base for all escape policy tags. Lets traits
// detect an escape-policy type via inheritance.
struct DMarkupEscapePolicyTag
{};

// DXmlEscapePolicy
//   struct: escape policy producing the five XML-canonical
// entity references:
//   &amp; &lt; &gt; &quot; &apos;
// and, for what XML cannot hold or a parser would change, what
// xml/xml_escape.hpp says.
struct DXmlEscapePolicy : DMarkupEscapePolicyTag
{
    /**
     * @brief Writes text that may stand anywhere in a document, in an element
     *        or in an attribute's value between quotes of either kind: the five
     *        entity references in place, a tab and a line's ends as &#9;,
     *        &#10; and &#13;, and U+FFFD for what XML has no character for or
     *        is not UTF-8.
     *
     * @param[in,out] _out  the stream.
     * @param[in]     _in   the text.
     */
    static
    void escape(
        std::ostream&      _out,
        const std::string& _in
    )
    {
        std::string text;
        xml::internal::xml_escape_append(text,
                                         _in,
                                         xml::internal::xml_escape_anywhere);
        _out << text;

        return;
    }
};

// DHtmlEscapePolicy
//   struct: escape policy producing HTML-compatible entity
// references. The five are `DXmlEscapePolicy`'s except that
// the apostrophe becomes `&#39;` (a numeric character
// reference) rather than `&apos;`, since `&apos;` is undefined
// in HTML4 / pre-HTML5 documents.
struct DHtmlEscapePolicy : DMarkupEscapePolicyTag
{
    /**
     * @brief Writes text with HTML's entity references in place: as XML's, but
     *        the apostrophe becomes &#39;, as &apos; is not defined before
     *        HTML5.
     *
     * @param[in,out] _out  the stream.
     * @param[in]     _in   the text.
     */
    static
    void escape(
        std::ostream&      _out,
        const std::string& _in
    )
    {
        const std::size_t   n = _in.size();
        for (std::size_t i = 0; i < n; ++i)
        {
            const char c = _in[i];
            switch (c)
            {
                case '&':   _out << "&amp;";   break;
                case '<':   _out << "&lt;";    break;
                case '>':   _out << "&gt;";    break;
                case '"':   _out << "&quot;";  break;
                case '\'':  _out << "&#39;";   break;
                default:    _out << c;         break;
            }
        }

        return;
    }
};

// DNullEscapePolicy
//   struct: escape policy that performs no escaping. Useful
// for non-markup content (config files, code generation, plain
// text emails) where variable values should pass through
// verbatim.
struct DNullEscapePolicy : DMarkupEscapePolicyTag
{
    /**
     * @brief Writes text verbatim, for content that is not markup:
     *        configuration files, generated code, plain-text mail.
     *
     * @param[in,out] _out  the stream.
     * @param[in]     _in   the text.
     */
    static
    void escape(
        std::ostream&      _out,
        const std::string& _in
    )
    {
        _out << _in;

        return;
    }
};


//==============================================================================
// 3.  INTERNAL TOKEN TYPES & PARSE HELPERS
//==============================================================================

NS_INTERNAL

    // DMarkupStringTemplateTokenKind
    //   enum: discriminator for parsed template tokens.
    enum class DMarkupStringTemplateTokenKind : re_std::uint8_t
    {
        literal,            // plain text emitted verbatim
        variable_escaped,   // {name} - escaped on output
        variable_raw,       // {&name} - emitted as-is
        partial_include,    // {>name} - recursive partial render
        section,            // {#name}...{/name} - conditional / loop
        comment             // {!...} - consumed, no output
    };

    // DMarkupStringTemplateToken
    //   struct: a single parsed token. For sections, `children`
    // holds the body; for everything else `children` is empty.
    struct DMarkupStringTemplateToken
    {
        DMarkupStringTemplateTokenKind           kind =
            DMarkupStringTemplateTokenKind::literal;
        std::string                                 text;
        std::vector<DMarkupStringTemplateToken>     children;
    };

    /**
     * @brief Strips leading and trailing ASCII whitespace.
     *
     * @param[in] _in  the text.
     * @return the stripped text.
     */
    inline
    std::string
    markup_string_template_trim_helper(
        const std::string& _in
    )
    {
        const std::size_t   n = _in.size();
        std::size_t         a = 0;
        while ( (a < n) &&
                ( (_in[a] == ' ')   ||
                  (_in[a] == '\t')  ||
                  (_in[a] == '\n')  ||
                  (_in[a] == '\r') ) )
        {
            ++a;
        }

        std::size_t         b = n;
        while ( (b > a) &&
                ( (_in[b - 1] == ' ')   ||
                  (_in[b - 1] == '\t')  ||
                  (_in[b - 1] == '\n')  ||
                  (_in[b - 1] == '\r') ) )
        {
            --b;
        }

        return _in.substr(a,
                          b - a);
    }

    /**
     * @brief Tells whether a string begins with a prefix.
     *
     * @param[in] _s       the string.
     * @param[in] _prefix  the prefix; an empty prefix begins every string.
     * @return true if it does.
     */
    inline
    bool
    markup_string_template_starts_with_helper(
        const std::string& _s,
        const std::string& _prefix
    )
    {
        if (_prefix.empty())
        {
            return false;
        }

        if (_s.size() < _prefix.size())
        {
            return false;
        }

        return (_s.compare(0,
                           _prefix.size(),
                           _prefix) == 0);
    }

NS_END  // internal


//==============================================================================
// 4.  THE CONTEXT (DMarkupStringTemplateContext)
//==============================================================================

// DMarkupStringTemplateContext
//   class: variable bindings, list bindings, and (optional)
// per-context partial overrides for a single render call.
// Contexts are value types; create child contexts for nested
// scopes (e.g. iterating over a list).
//
// Parameterised on `EscapePolicy` because the partial map
// holds shared pointers to templates with that same policy -
// templates with different escape policies are distinct types.
template<typename EscapePolicy>
class DMarkupStringTemplateContext
{
public:
    // template_t
    //   type: the template type the partial map holds.
    using template_t    = DMarkupStringTemplate<EscapePolicy>;

    // partial_ptr_t
    //   type: shared-ownership handle for a partial template.
    using partial_ptr_t = std::shared_ptr<template_t>;

    // value_map_t
    //   type: scalar variable bindings.
    using value_map_t   = std::map<std::string, std::string>;

    // list_map_t
    //   type: list bindings - each list entry is a child context
    // used when rendering a section that names this list.
    using list_map_t    = std::map<std::string,
                                   std::vector<DMarkupStringTemplateContext>>;

    // partial_map_t
    //   type: per-context partial overrides. Resolved BEFORE the
    // template's own partial registry.
    using partial_map_t = std::map<std::string, partial_ptr_t>;

    /// scalar bindings

    /**
     * @brief Binds a key to a string.
     *
     * @param[in] _key    the key.
     * @param[in] _value  the value.
     */
    void set(
        const std::string& _key,
        const std::string& _value
    )
    {
        m_values[_key] = _value;

        return;
    }

    /**
     * @brief Binds a key to an integer, spelled through std::to_string.
     *
     * @param[in] _key    the key.
     * @param[in] _value  the value.
     */
    void set(
        const std::string& _key,
        long long          _value
    )
    {
        m_values[_key] = std::to_string(_value);

        return;
    }

    /**
     * @brief Binds a key to a boolean, stored as "true" or "false" and usable
     *        as a section's condition.
     *
     * @param[in] _key    the key.
     * @param[in] _value  the value.
     */
    void set_bool(
        const std::string& _key,
        bool               _value
    )
    {
        m_values[_key] = _value ? "true" : "false";

        return;
    }

    /**
     * @brief Tells whether a key has a scalar binding.
     *
     * @param[in] _key  the key.
     * @return true if it has.
     */
    bool has(
        const std::string& _key
    ) const
    {
        return (m_values.find(_key) != m_values.end());
    }

    /**
     * @brief Gives a key's scalar value.
     *
     * @param[in] _key  the key.
     * @return the value, or the empty string where the key is not bound.
     */
    const std::string& get(
        const std::string& _key
    ) const
    {
        typename value_map_t::const_iterator    it = m_values.find(_key);
        if (it == m_values.end())
        {
            return m_empty();
        }

        return it->second;
    }

    /**
     * @brief Tells whether a key's value should open a section.
     *
     * @param[in] _key  the key.
     * @return false for a key not bound, and for "", "false" or "0"; true for
     *         everything else.
     */
    bool is_truthy(
        const std::string& _key
    ) const
    {
        if (!this->has(_key))
        {
            return false;
        }

        const std::string&  v = this->get(_key);

        return ( (!v.empty())    &&
                 (v != "false")  &&
                 (v != "0") );
    }

    /// list bindings

    /**
     * @brief Binds a key to a list of child contexts; a section of that name
     *        renders its body once for each.
     *
     * @param[in] _key    the key.
     * @param[in] _items  the contexts.
     */
    void set_list(
        const std::string&                               _key,
        const std::vector<DMarkupStringTemplateContext>& _items
    )
    {
        m_lists[_key] = _items;

        return;
    }

    /**
     * @brief Appends a child context to the list bound at a key, making the
     *        list if it is absent.
     *
     * @param[in] _key   the key.
     * @param[in] _item  the context.
     */
    void append_to_list(
        const std::string&                  _key,
        const DMarkupStringTemplateContext& _item
    )
    {
        m_lists[_key].push_back(_item);

        return;
    }

    /**
     * @brief Tells whether a key has a list binding.
     *
     * @param[in] _key  the key.
     * @return true if it has.
     */
    bool has_list(
        const std::string& _key
    ) const
    {
        return (m_lists.find(_key) != m_lists.end());
    }

    /**
     * @brief Gives the list bound at a key.
     *
     * @param[in] _key  the key.
     * @return the list, or an empty one where the key is not bound.
     */
    const std::vector<DMarkupStringTemplateContext>& get_list(
        const std::string& _key
    ) const
    {
        typename list_map_t::const_iterator     it = m_lists.find(_key);
        if (it == m_lists.end())
        {
            return m_empty_list();
        }

        return it->second;
    }

    /// partial overrides

    /**
     * @brief Registers, or overrides, a partial for this render, shared.
     *
     * @param[in] _name  the partial's name.
     * @param[in] _tpl   the partial.
     */
    void set_partial(
        const std::string&   _name,
        const partial_ptr_t& _tpl
    )
    {
        m_partials[_name] = _tpl;

        return;
    }

    /**
     * @brief Looks up a partial by name.
     *
     * @param[in] _name  the name.
     * @return the partial, or an empty pointer where this context does not
     *         override the name.
     */
    const partial_ptr_t& find_partial(
        const std::string& _name
    ) const
    {
        typename partial_map_t::const_iterator  it = m_partials.find(_name);
        if (it == m_partials.end())
        {
            return m_empty_partial();
        }

        return it->second;
    }

private:
    /**
     * @brief Gives the empty string get() returns for a key not bound.
     *
     * @return the empty string.
     */
    static
    const std::string& m_empty()
    {
        static const std::string e;

        return e;
    }

    /**
     * @brief Gives the empty list get_list() returns for a key not bound.
     *
     * @return the empty list.
     */
    static
    const std::vector<DMarkupStringTemplateContext>& m_empty_list()
    {
        static const std::vector<DMarkupStringTemplateContext> e;

        return e;
    }

    /**
     * @brief Gives the empty pointer find_partial() returns for a name not
     *        found.
     *
     * @return the empty pointer.
     */
    static
    const partial_ptr_t& m_empty_partial()
    {
        static const partial_ptr_t e;

        return e;
    }

    // m_values
    //   field: scalar variable bindings.
    value_map_t     m_values;

    // m_lists
    //   field: list bindings used by section iteration.
    list_map_t      m_lists;

    // m_partials
    //   field: per-context partial overrides.
    partial_map_t   m_partials;
};


//==============================================================================
// 5.  THE TEMPLATE (DMarkupStringTemplate)
//==============================================================================

// DMarkupStringTemplate
//   class: a parsed string template. Owns its source string,
// its delimiter configuration, and (optionally) a registry of
// named partial sub-templates. Renders to a `std::string` (or
// streams to an `std::ostream`) given a context of variable /
// list bindings.
//
// Parameterised on `EscapePolicy` - the only behavioural
// knob between formats. The bundled policies are
// `DXmlEscapePolicy`, `DHtmlEscapePolicy`, and
// `DNullEscapePolicy`; user code can supply any struct with a
// matching `static void escape(std::ostream&, const std::string&)`
// signature.
//
// The class is otherwise non-templated: the syntax policy only
// seeds initial delimiter values, after which everything lives
// at runtime. Heterogeneous templates (handlebars-style and
// angle-style) can sit in the same container without type
// erasure, provided they share the escape policy.
template<typename EscapePolicy>
class DMarkupStringTemplate
{
public:
    // escape_policy_t
    //   type: alias for the escape policy this template uses.
    using escape_policy_t = EscapePolicy;

    // context_t
    //   type: alias for the matching context type.
    using context_t       = DMarkupStringTemplateContext<EscapePolicy>;

    // partial_ptr_t
    //   type: shared-ownership handle for a partial template.
    using partial_ptr_t   = std::shared_ptr<DMarkupStringTemplate>;

    // partial_map_t
    //   type: name -> partial registry.
    using partial_map_t   = std::map<std::string, partial_ptr_t>;

    /// constructors

    /**
     * @brief Constructs a template with no source and the default delimiters,
     *        "{" and "}".
     */
    DMarkupStringTemplate()
        : m_open_tag(DMarkupStringTemplateSyntaxDefault::open_tag),
          m_close_tag(DMarkupStringTemplateSyntaxDefault::close_tag),
          m_raw_marker(DMarkupStringTemplateSyntaxDefault::raw_marker),
          m_partial_marker(
              DMarkupStringTemplateSyntaxDefault::partial_marker),
          m_section_open_marker(
              DMarkupStringTemplateSyntaxDefault::section_open_marker),
          m_section_close_marker(
              DMarkupStringTemplateSyntaxDefault::section_close_marker),
          m_comment_marker(
              DMarkupStringTemplateSyntaxDefault::comment_marker),
          m_source(),
          m_partials(),
          m_tokens()
    {}

    /**
     * @brief Constructs a template from source, with the default delimiters,
     *        and parses it.
     *
     * @param[in] _source  the source.
     */
    explicit
    DMarkupStringTemplate(
        const std::string& _source
    )
        : DMarkupStringTemplate()
    {
        m_source = _source;
        this->m_parse_now();
    }

    /**
     * @brief Constructs a template from source and a syntax policy, whose
     *        constants are copied into the template's delimiters, and parses
     *        it.
     *
     * @tparam    Syntax   a syntax policy, such as
     *                     DMarkupStringTemplateSyntaxDefault.
     * @param[in] _source  the source.
     */
    template<typename Syntax>
    DMarkupStringTemplate(
        const std::string& _source,
        Syntax             /*syntax_tag*/
    )
        : m_open_tag(Syntax::open_tag),
          m_close_tag(Syntax::close_tag),
          m_raw_marker(Syntax::raw_marker),
          m_partial_marker(Syntax::partial_marker),
          m_section_open_marker(Syntax::section_open_marker),
          m_section_close_marker(Syntax::section_close_marker),
          m_comment_marker(Syntax::comment_marker),
          m_source(_source),
          m_partials(),
          m_tokens()
    {
        this->m_parse_now();

        return;
    }

    /**
     * @brief Constructs a template from source and delimiters of the caller's,
     *        every marker at its default, and parses it.
     *
     * @param[in] _source     the source.
     * @param[in] _open_tag   what opens a directive.
     * @param[in] _close_tag  what closes one.
     */
    DMarkupStringTemplate(
        const std::string& _source,
        const std::string& _open_tag,
        const std::string& _close_tag
    )
        : DMarkupStringTemplate()
    {
        m_source    = _source;
        m_open_tag  = _open_tag;
        m_close_tag = _close_tag;
        this->m_parse_now();
    }

    /// configuration

    /**
     * @brief Replaces the source, and parses it.
     *
     * @param[in] _source  the source.
     */
    void set_source(
        const std::string& _source
    )
    {
        m_source = _source;
        this->m_parse_now();

        return;
    }

    /**
     * @brief Gives the source.
     *
     * @return the source.
     */
    const std::string& source() const
    {
        return m_source;
    }

    /**
     * @brief Overrides the delimiters, and parses the source again.
     *
     * @param[in] _open_tag   what opens a directive; empty turns interpolation
     *                        off, so the template renders verbatim.
     * @param[in] _close_tag  what closes one.
     */
    void set_delimiters(
        const std::string& _open_tag,
        const std::string& _close_tag
    )
    {
        m_open_tag  = _open_tag;
        m_close_tag = _close_tag;
        this->m_parse_now();

        return;
    }

    /**
     * @brief Overrides the markers that tell directives apart, and parses the
     *        source again; an empty marker turns its class of directive off.
     *
     * @param[in] _raw_marker            what marks a variable not escaped.
     * @param[in] _partial_marker        what marks a partial's include.
     * @param[in] _section_open_marker   what opens a section.
     * @param[in] _section_close_marker  what closes one.
     * @param[in] _comment_marker        what marks a comment.
     */
    void set_markers(
        const std::string& _raw_marker,
        const std::string& _partial_marker,
        const std::string& _section_open_marker,
        const std::string& _section_close_marker,
        const std::string& _comment_marker
    )
    {
        m_raw_marker           = _raw_marker;
        m_partial_marker       = _partial_marker;
        m_section_open_marker  = _section_open_marker;
        m_section_close_marker = _section_close_marker;
        m_comment_marker       = _comment_marker;
        this->m_parse_now();

        return;
    }

    /// partial registry

    /**
     * @brief Registers a partial under a name, shared, so one partial may serve
     *        several names or parents.
     *
     * @param[in] _name     the name.
     * @param[in] _partial  the partial.
     */
    void add_partial(
        const std::string&   _name,
        const partial_ptr_t& _partial
    )
    {
        m_partials[_name] = _partial;

        return;
    }

    /**
     * @brief Registers a copy of a partial under a name, in a new shared
     *        handle.
     *
     * @param[in] _name     the name.
     * @param[in] _partial  the partial.
     */
    void add_partial(
        const std::string&           _name,
        const DMarkupStringTemplate& _partial
    )
    {
        m_partials[_name] =
            std::make_shared<DMarkupStringTemplate>(_partial);

        return;
    }

    /**
     * @brief Removes the partial registered under a name.
     *
     * @param[in] _name  the name.
     */
    void remove_partial(
        const std::string& _name
    )
    {
        m_partials.erase(_name);

        return;
    }

    /**
     * @brief Counts the partials registered.
     *
     * @return how many.
     */
    std::size_t partial_count() const
    {
        return m_partials.size();
    }

    /// rendering

    /**
     * @brief Renders the template against a context.
     *
     * @param[in] _ctx  the context.
     * @return the text.
     */
    std::string render(
        const context_t& _ctx
    ) const
    {
        std::ostringstream  oss;
        this->render_to(oss,
                        _ctx);

        return oss.str();
    }

    /**
     * @brief Renders the template against an empty context.
     *
     * @return the text.
     */
    std::string render() const
    {
        context_t empty_ctx;

        return this->render(empty_ctx);
    }

    /**
     * @brief Streams the template, rendered against a context, to a stream.
     *
     * @param[in,out] _out  the stream.
     * @param[in]     _ctx  the context.
     */
    void render_to(
        std::ostream&    _out,
        const context_t& _ctx
    ) const
    {
        this->m_render_token_list_to(_out,
                                     m_tokens,
                                     _ctx);

        return;
    }

private:
    /// parsing

    /**
     * @brief Parses the source into tokens again.
     *
     * @note Every change to the source, the delimiters or the markers calls it,
     *       so the tokens are always current and rendering, which only reads
     *       them, is truly const: one template may render on several threads at
     *       once.
     */
    void m_parse_now()
    {
        m_tokens.clear();
        if (!m_open_tag.empty())
        {
            std::size_t pos = 0;
            m_tokens = this->m_parse_token_list(pos,
                                                std::string(),
                                                false);
        }
        else
        {
            // no interpolation - entire source is one literal.
            internal::DMarkupStringTemplateToken    t;
            t.kind = internal::DMarkupStringTemplateTokenKind::literal;
            t.text = m_source;
            m_tokens.push_back(std::move(t));
        }

        return;
    }

    /**
     * @brief Parses tokens by recursive descent, to the end of the source or,
     *        inside a section, to the close that matches it, which it consumes.
     *
     * @note Outside every section a close directive closes nothing and is
     *       literal text, even one with an empty name, which a section named ""
     *       would otherwise share with the top level.
     *
     * @param[in,out] _pos                 where to start; where parsing
     *                                     stopped, after.
     * @param[in]     _section_terminator  the name of the section being closed.
     * @param[in]     _in_section          true inside a section.
     * @return the tokens.
     */
    std::vector<internal::DMarkupStringTemplateToken> m_parse_token_list(
        std::size_t&       _pos,
        const std::string& _section_terminator,
        bool               _in_section
    ) const
    {
        std::vector<internal::DMarkupStringTemplateToken>     out;
        const std::size_t   n = m_source.size();

        while (_pos < n)
        {
            const std::size_t   open_pos = m_source.find(m_open_tag,
                                                         _pos);
            if (open_pos == std::string::npos)
            {
                // remainder is literal text.
                this->m_push_literal(out,
                                     m_source.substr(_pos));
                _pos = n;
                break;
            }

            // emit literal prefix (if any).
            if (open_pos > _pos)
            {
                this->m_push_literal(out,
                                     m_source.substr(_pos,
                                                     open_pos - _pos));
            }

            // find matching close delimiter.
            const std::size_t   inner_start = open_pos + m_open_tag.size();
            const std::size_t   close_pos   = m_source.find(m_close_tag,
                                                            inner_start);
            if (close_pos == std::string::npos)
            {
                // unterminated; treat the rest (including the
                // open delimiter) as literal text and stop.
                this->m_push_literal(out,
                                     m_source.substr(open_pos));
                _pos = n;
                break;
            }

            // extract & trim the directive body.
            std::string         directive =
                internal::markup_string_template_trim_helper(
                    m_source.substr(inner_start,
                                    close_pos - inner_start));
            const std::size_t   after_close = close_pos + m_close_tag.size();

            std::string         name;

            // section close?
            if (m_read_marker(directive,
                              m_section_close_marker,
                              name))
            {
                // the close that matches ends the section
                if ( (_in_section) &&
                     (name == _section_terminator) )
                {
                    _pos = after_close;

                    return out;
                }

                // mismatched close - keep parsing as if literal.
                this->m_push_literal(out,
                                     m_source.substr(open_pos,
                                                     after_close - open_pos));
                _pos = after_close;
                continue;
            }

            // section open?
            if (m_read_marker(directive,
                              m_section_open_marker,
                              name))
            {
                internal::DMarkupStringTemplateToken t;

                t.kind     = internal::DMarkupStringTemplateTokenKind::section;
                t.text     = name;
                _pos       = after_close;
                t.children = this->m_parse_token_list(_pos,
                                                      name,
                                                      true);
                out.push_back(std::move(t));
                continue;
            }

            // a partial include, a comment, or a variable.
            out.push_back(this->m_directive_token(directive));
            _pos = after_close;
        }

        return out;
    }

    /**
     * @brief Makes the token for a directive that neither opens nor closes a
     *        section, trying its markers in order: a partial's include, a
     *        comment, whose text is dropped, a raw variable; anything else is
     *        an escaped variable.
     *
     * @param[in] _directive  the directive's text.
     * @return the token.
     */
    internal::DMarkupStringTemplateToken m_directive_token(
        const std::string& _directive
    ) const
    {
        internal::DMarkupStringTemplateToken t;
        std::string                          name;

        // the first of its markers that the directive begins with
        if (m_read_marker(_directive,
                          m_partial_marker,
                          name))
        {
            t.kind =
                internal::DMarkupStringTemplateTokenKind::partial_include;
            t.text = name;
        }
        else if (m_read_marker(_directive,
                               m_comment_marker,
                               name))
        {
            t.kind = internal::DMarkupStringTemplateTokenKind::comment;
        }
        else if (m_read_marker(_directive,
                               m_raw_marker,
                               name))
        {
            t.kind =
                internal::DMarkupStringTemplateTokenKind::variable_raw;
            t.text = name;
        }
        else
        {
            t.kind =
                internal::DMarkupStringTemplateTokenKind::variable_escaped;
            t.text = _directive;
        }

        return t;
    }

    /**
     * @brief Tells whether a directive begins with a marker, and reads what
     *        follows it.
     *
     * @param[in]  _directive  the directive's text.
     * @param[in]  _marker     the marker; an empty one begins nothing.
     * @param[out] _name       receives the text after the marker, trimmed,
     *                         where the directive begins with it.
     * @return true if it does.
     */
    static
    bool m_read_marker(
        const std::string& _directive,
        const std::string& _marker,
        std::string&       _name
    )
    {
        // no marker, or another
        if ( (_marker.empty()) ||
             (!internal::markup_string_template_starts_with_helper(
                              _directive,
                              _marker)) )
        {
            return false;
        }

        _name = internal::markup_string_template_trim_helper(
            _directive.substr(_marker.size()));

        return true;
    }

    /**
     * @brief Appends a literal token, merged into the one before if that is a
     *        literal too, to keep the stream compact; empty text adds nothing.
     *
     * @param[in,out] _out   the tokens.
     * @param[in]     _text  the text.
     */
    void m_push_literal(
        std::vector<internal::DMarkupStringTemplateToken>& _out,
        const std::string&                                 _text
    ) const
    {
        if (_text.empty())
        {
            return;
        }

        if ( (!_out.empty()) &&
             (_out.back().kind ==
              internal::DMarkupStringTemplateTokenKind::literal) )
        {
            _out.back().text += _text;

            return;
        }

        internal::DMarkupStringTemplateToken  t;
        t.kind = internal::DMarkupStringTemplateTokenKind::literal;
        t.text = _text;
        _out.push_back(std::move(t));

        return;
    }

    /// rendering

    /**
     * @brief Walks a token list and writes its rendering to a stream, recursing
     *        for sections and partials.
     *
     * @param[in,out] _out     the stream.
     * @param[in]     _tokens  the tokens.
     * @param[in]     _ctx     the context.
     */
    void m_render_token_list_to(
        std::ostream&                                            _out,
        const std::vector<internal::DMarkupStringTemplateToken>& _tokens,
        const context_t&                                         _ctx
    ) const
    {
        for (std::size_t i = 0; i < _tokens.size(); ++i)
        {
            this->m_render_token_to(_out,
                                    _tokens[i],
                                    _ctx);
        }

        return;
    }

    /**
     * @brief Renders one token; a variable is escaped through
     *        EscapePolicy::escape.
     *
     * @param[in,out] _out  the stream.
     * @param[in]     _tok  the token.
     * @param[in]     _ctx  the context.
     */
    void m_render_token_to(
        std::ostream&                               _out,
        const internal::DMarkupStringTemplateToken& _tok,
        const context_t&                            _ctx
    ) const
    {
        using kind_t = internal::DMarkupStringTemplateTokenKind;

        switch (_tok.kind)
        {
            case kind_t::literal:
            {
                _out << _tok.text;
                break;
            }
            case kind_t::variable_escaped:
            {
                if (_ctx.has(_tok.text))
                {
                    EscapePolicy::escape(_out,
                                         _ctx.get(_tok.text));
                }

                break;
            }
            case kind_t::variable_raw:
            {
                if (_ctx.has(_tok.text))
                {
                    _out << _ctx.get(_tok.text);
                }

                break;
            }
            case kind_t::partial_include:
            {
                this->m_render_partial_to(_out,
                                          _tok.text,
                                          _ctx);
                break;
            }
            case kind_t::section:
            {
                this->m_render_section_to(_out,
                                          _tok,
                                          _ctx);
                break;
            }
            case kind_t::comment:
            {
                // intentionally empty
                break;
            }
        }

        return;
    }

    /**
     * @brief Renders a partial against the context: looked up first in the
     *        context, for an override at render time, then in this template's
     *        registry; a name that resolves to none writes nothing.
     *
     * @param[in,out] _out   the stream.
     * @param[in]     _name  the partial's name.
     * @param[in]     _ctx   the context.
     */
    void m_render_partial_to(
        std::ostream&      _out,
        const std::string& _name,
        const context_t&   _ctx
    ) const
    {
        const partial_ptr_t&    ctx_p = _ctx.find_partial(_name);
        if (ctx_p)
        {
            ctx_p->render_to(_out,
                             _ctx);

            return;
        }

        typename partial_map_t::const_iterator  it = m_partials.find(_name);
        if ( (it != m_partials.end()) &&
             (it->second) )
        {
            it->second->render_to(_out,
                                  _ctx);
        }

        return;
    }

    /**
     * @brief Renders a section, in the first of three modes that applies: a
     *        name bound to a list renders the body once for each entry, in the
     *        entry's context; a truthy scalar renders it once, in the parent's;
     *        otherwise nothing.
     *
     * @param[in,out] _out  the stream.
     * @param[in]     _tok  the section's token.
     * @param[in]     _ctx  the context.
     */
    void m_render_section_to(
        std::ostream&                               _out,
        const internal::DMarkupStringTemplateToken& _tok,
        const context_t&                            _ctx
    ) const
    {
        if (_ctx.has_list(_tok.text))
        {
            const std::vector<context_t>&   items = _ctx.get_list(_tok.text);
            for (std::size_t i = 0; i < items.size(); ++i)
            {
                this->m_render_token_list_to(_out,
                                             _tok.children,
                                             items[i]);
            }

            return;
        }

        if (_ctx.is_truthy(_tok.text))
        {
            this->m_render_token_list_to(_out,
                                         _tok.children,
                                         _ctx);
        }

        return;
    }

    /// state

    // m_open_tag, m_close_tag
    //   field: delimiter strings. Either may be empty - empty
    // open_tag disables interpolation entirely.
    std::string     m_open_tag;
    std::string     m_close_tag;

    // m_raw_marker, m_partial_marker, m_section_open_marker,
    // m_section_close_marker, m_comment_marker
    //   field: directive-classification markers. Each is matched
    // against the start of the trimmed directive body.
    std::string     m_raw_marker;
    std::string     m_partial_marker;
    std::string     m_section_open_marker;
    std::string     m_section_close_marker;
    std::string     m_comment_marker;

    // m_source
    //   field: the raw template text.
    std::string     m_source;

    // m_partials
    //   field: name -> partial registry consulted during render.
    partial_map_t   m_partials;

    // m_tokens
    //   field: the parsed token tree, rebuilt by m_parse_now on
    // every change to the source, the delimiters or the markers.
    std::vector<internal::DMarkupStringTemplateToken>     m_tokens;
};


//==============================================================================
// 6.  FREE HELPERS / FACTORIES
//==============================================================================

/**
 * @brief Makes a template from source and a syntax policy, in one expression.
 *
 * @tparam    EscapePolicy  the escape policy, given explicitly and first.
 * @tparam    Syntax        the syntax policy.
 * @param[in] _source       the source.
 * @param[in] _syntax_tag   the syntax policy's tag.
 * @return the template.
 */
template<typename EscapePolicy,
         typename Syntax>
inline
DMarkupStringTemplate<EscapePolicy>
make_markup_string_template(
    const std::string& _source,
    Syntax             _syntax_tag = Syntax()
)
{
    return DMarkupStringTemplate<EscapePolicy>(_source,
                                               _syntax_tag);
}

/**
 * @brief Makes a shared template from source and a syntax policy, ready to
 *        register as a partial.
 *
 * @tparam    EscapePolicy  the escape policy, given explicitly and first.
 * @tparam    Syntax        the syntax policy.
 * @param[in] _source       the source.
 * @param[in] _syntax_tag   the syntax policy's tag.
 * @return the template.
 */
template<typename EscapePolicy,
         typename Syntax>
inline
std::shared_ptr<DMarkupStringTemplate<EscapePolicy>>
make_shared_markup_string_template(
    const std::string& _source,
    Syntax             _syntax_tag = Syntax()
)
{
    return std::make_shared<DMarkupStringTemplate<EscapePolicy>>(_source,
                                                                 _syntax_tag);
}

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_TEXT_MARKUP_STRING_TEMPLATE_HPP
