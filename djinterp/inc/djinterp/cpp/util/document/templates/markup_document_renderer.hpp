/*******************************************************************************
* djinterp [utility]                                markup_document_renderer.hpp
*
* The XML / HTML realisation of DDocumentRenderer - the angle-bracket half of
* the dialect set.
*   Where DPlainDocumentRenderer turns the semantic calls into aligned monospace
* and pdf_document_renderer turns them into a DPdfTemplate flow, this one turns
* them into well-formed markup: a heading becomes an <h2> (or a <heading
* level="2">), a table becomes a real <table>, and every hint the dialect can
* honour becomes a CSS declaration or an attribute.
*
*   The one invariant. Tags raw, values escaped. Element names and attribute
* names come from the profile and are emitted verbatim - they are ours. Every
* string that came from a template (text, cell contents, attribute values) goes
* through the escape policy first. That is the same contract the emit layer's
* escaping_sink held, lifted to the renderer so a caller can no longer get it
* wrong by picking the plain sink for a markup layout. The policies themselves
* are DMarkupStringTemplate's (DXmlEscapePolicy / DHtmlEscapePolicy), and this
* header adds one thing alone: DXmlEscapePolicy, which cannot tell an element's
* text from an attribute's value, writes the tabs and newlines of both by their
* numbers, and an element's stand here as they are.
*
*   One class, two dialects. XML and HTML differ in their element vocabulary and
* in how presentation is spelled (a class + inline CSS versus plain attributes),
* not in their structure - so the difference is data, a DMarkupProfile, and not
* a second class. The escape policy picks the default profile through
* DMarkupProfileFor<>; pass a profile explicitly to retarget the renderer at a
* third angle-bracket dialect (DocBook, TEI, a house schema) without touching
* this file.
*
*   It streams. Nothing is buffered: markup nests, so begin_table can emit
* <table> immediately, the first table_column opens <thead>, and the first
* begin_row closes it and opens <tbody>. DPlainDocumentRenderer must hold a
* whole table to compute column widths; this one never does, so a large report
* costs one pass and no row storage.
*
*   Hints. A column's `align` is remembered and merged into that column's cells,
* which is what a reader expects and what the plain renderer already does. Every
* other hint is realised per the profile: under `use_css_style` (HTML) `style`
* becomes a class and align / color / background / font / size / bold / italic /
* width become one inline `style` declaration; otherwise (XML) each hint becomes
* an attribute of the same name. `colspan` and `locator` are structural in HTML
* (colspan= / id=) and plain attributes in XML. A hint the profile cannot spell
* is dropped, per the subframework's rule.
*
*   Portability. C++11 baseline (matches DDocumentRenderer). The escape policies
* write to a std::ostream, so a value is escaped through a std::ostringstream -
* once per value, on the cold assembly path, exactly as the emit layer's sink
* did.
*
* HOW TO USE
* ----------
*   Render a template through DXmlDocumentRenderer or DHtmlDocumentRenderer and
* read the markup:
*
*     DHtmlDocumentRenderer html;
*
*     table.render(html);
*     std::string text = html.str();
*
*   A DMarkupProfile given to the constructor retargets it at another
* angle-bracket dialect.
*
* OPTIONS
* -------
*   The escape policy, a template argument; the profile, given at construction;
* the hints each call carries.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/util/document/templates/markup_document_renderer.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.23
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PROFILES (DMarkupProfile)
    -------------------------
2.  PROFILE SELECTION
    -----------------
3.  THE RENDERER (DMarkupDocumentRenderer)
    --------------------------------------
4.  ALIASES
    -------
*/

#ifndef DJINTERP_UTIL_DOCUMENT_TEMPLATES_MARKUP_DOCUMENT_RENDERER_HPP
#define DJINTERP_UTIL_DOCUMENT_TEMPLATES_MARKUP_DOCUMENT_RENDERER_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <ostream>  // std::ostream
#include <sstream>  // std::ostringstream
#include <string>   // std::string, std::to_string
#include <utility>  // std::move
#include <vector>   // std::vector
// djinterp
#include "../../../djinterp.hpp"                     // framework root
#include "./document_attributes.hpp"                 // DDocAttributes, attr_*,
                                                     // DTextAlignment
#include "./document_renderer.hpp"                   // DDocumentRenderer,
                                                     // D_OVERRIDE
#include "../../../text/markup_string_template.hpp"  // DXmlEscapePolicy,
                                                     // DHtmlEscapePolicy
#include "../../../text/xml/xml_escape.hpp"          // xml_escape_append
#include "../../output/output_stream.hpp"            // DOutputStream: write_to


NS_DJINTERP


//==============================================================================
// 1.  PROFILES (DMarkupProfile)
//==============================================================================

// DMarkupProfile
//   struct: an angle-bracket dialect expressed as data - which element spells
// each semantic block, and how a presentation hint is written.  The renderer
// reads it and names no element of its own, so retargeting at a new schema is
// filling this in rather than deriving a class.
//
//   An empty element name means "this dialect has no element for that block";
// the renderer then falls back (a headingless dialect emits a paragraph) or
// drops it, never emitting `<>`.
struct DMarkupProfile
{
    // document frame

    // emit_xml_declaration
    //   whether begin_document writes `<?xml version="1.0" encoding="UTF-8"?>`.
    bool        emit_xml_declaration;

    // emit_html_shell
    //   whether begin_document writes a DOCTYPE + <html><head><title>..</head>
    // <body> frame (and end_document closes it).  The document's `title` hint
    // supplies the <title> when present.
    bool        emit_html_shell;

    // root_element
    //   the element wrapping the whole body, or empty for none.  An HTML shell
    // supplies <body> and leaves this empty.
    std::string root_element;

    // blocks

    // heading_element
    //   empty selects the HTML `h1`..`h6` family, chosen by level and clamped
    // to 6.  Non-empty names one element carrying a `level` attribute.
    std::string heading_element;
    std::string paragraph_element;

    // kv_element / kv_key_element / kv_value_element
    //   a labelled value.  With kv_element empty the pair degrades to one
    // paragraph of "key: value"; otherwise the key and value are wrapped.
    std::string kv_element;
    std::string kv_key_element;
    std::string kv_value_element;

    std::string rule_element;
    std::string space_element;
    std::string page_break_element;

    // lists

    std::string list_ordered_element;
    std::string list_unordered_element;
    std::string list_item_element;

    // tables

    std::string table_element;
    std::string table_head_element;    // empty: no <thead> grouping
    std::string table_body_element;    // empty: no <tbody> grouping
    std::string row_element;
    std::string header_cell_element;
    std::string cell_element;

    // spelling

    // use_css_style
    //   true  - presentation hints become one inline `style="..."` plus a
    //            `class="..."` from the `style` hint (the HTML spelling).
    //   false - every hint becomes an attribute of the same name (the XML
    //            spelling), which keeps a hint bag round-trippable.
    bool        use_css_style;

    // self_close_void
    //   whether a childless element closes as `<hr/>` (XHTML / XML) or `<hr>`.
    bool        self_close_void;

    // pretty
    //   whether blocks are indented by nesting depth.  Off produces one long
    // line, which is what a machine consumer wants.
    bool        pretty;

    // extra_attribute_keys
    //   dialect-specific hint keys to spell as attributes in addition to the
    // standard doc_attr_* vocabulary.  The hint bag is open, so a producer may
    // invent a key ("latex_env", "aria_role"); listing it here is how an
    // attribute-spelling dialect emits it.  Ignored under use_css_style, where
    // an unrecognised hint has no CSS meaning.
    std::vector<std::string> extra_attribute_keys;

    /**
     * @brief Constructs an XML-shaped profile: a declaration, a `document`
     *        root, generic element names, hints spelled as attributes.
     */
    DMarkupProfile()
        : emit_xml_declaration  (true),
          emit_html_shell       (false),
          root_element           ("document"),
          heading_element        ("heading"),
          paragraph_element      ("paragraph"),
          kv_element             ("entry"),
          kv_key_element         ("key"),
          kv_value_element       ("value"),
          rule_element           ("rule"),
          space_element          ("space"),
          page_break_element     ("page-break"),
          list_ordered_element   ("list"),
          list_unordered_element ("list"),
          list_item_element      ("item"),
          table_element          ("table"),
          table_head_element     ("columns"),
          table_body_element     ("rows"),
          row_element            ("row"),
          header_cell_element    ("column"),
          cell_element           ("cell"),
          use_css_style          (false),
          self_close_void        (true),
          pretty                 (true),
          extra_attribute_keys   ()
    {}
};

// markup_attr_height
//   key: this dialect's own hint for a CSS height, set by vertical_space when
// the profile spells presentation as CSS.  Private to the markup renderer -
// no other renderer reads it, which is exactly the open-vocabulary rule the
// hint bag is built on.  Follows document_attributes.hpp's linkage pattern.
D_CONSTEXPR_INLINE_VAR const char* markup_attr_height = "markup_height";

/**
 * @brief Makes the generic XML profile: a declaration, a `document` root,
 *        semantic element names, and hints spelled as attributes, so the hint
 *        bag round-trips.
 *
 * @return the profile, as the default constructor makes it.
 */
D_NODISCARD inline
DMarkupProfile
xml_markup_profile()
{
    // the default-constructed profile IS the XML one
    return DMarkupProfile();
}

/**
 * @brief Makes the HTML profile: a full document shell, the h1 to h6 headings,
 *        real table, thead, tr and td elements, and hints spelled as a class
 *        and inline CSS.
 *
 * @return the profile.
 */
D_NODISCARD inline
DMarkupProfile
html_markup_profile()
{
    DMarkupProfile p;

    p.emit_xml_declaration   = false;
    p.emit_html_shell        = true;
    p.root_element           = std::string();
    p.heading_element        = std::string();   // h1..h6 by level
    p.paragraph_element      = "p";
    p.kv_element             = "p";
    p.kv_key_element         = "strong";
    p.kv_value_element       = "span";
    p.rule_element           = "hr";
    p.space_element          = "div";
    p.page_break_element     = "div";
    p.list_ordered_element   = "ol";
    p.list_unordered_element = "ul";
    p.list_item_element      = "li";
    p.table_element          = "table";
    p.table_head_element     = "thead";
    p.table_body_element     = "tbody";
    p.row_element            = "tr";
    p.header_cell_element    = "th";
    p.cell_element           = "td";
    p.use_css_style          = true;
    p.self_close_void        = false;
    p.pretty                 = true;

    return p;
}


//==============================================================================
// 2.  PROFILE SELECTION
//==============================================================================

// DMarkupProfileFor
//   trait: the default profile paired with an escape policy, so the renderer
// aliases need no second parameter.  The primary template answers XML (the
// conservative choice for an unknown angle-bracket policy); the HTML policy
// specialises it.  A third dialect either specialises this or passes its
// profile to the constructor.
template<typename Policy>
struct DMarkupProfileFor
{
    /**
     * @brief Gives the default profile for an escape policy: XML, the cautious
     *        choice for an angle-bracket policy not known.
     *
     * @return the XML profile.
     */
    D_NODISCARD static
    DMarkupProfile get()
    {
        return xml_markup_profile();
    }
};

// DMarkupProfileFor<DHtmlEscapePolicy>
//   trait: the HTML policy selects the HTML profile.
template<>
struct DMarkupProfileFor<DHtmlEscapePolicy>
{
    /**
     * @brief Gives the default profile for the HTML escape policy.
     *
     * @return the HTML profile.
     */
    D_NODISCARD static
    DMarkupProfile get()
    {
        return html_markup_profile();
    }
};


//==============================================================================
// 3.  THE RENDERER (DMarkupDocumentRenderer)
//==============================================================================

NS_INTERNAL

    // DMarkupTextEscape
    //   struct: how an escape policy writes an element's text: as it writes any
    // other, by its one escape.
    template<typename Policy>
    struct DMarkupTextEscape
    {
        /**
         * @brief Writes an element's text, escaped.
         *
         * @param[in,out] _out   the stream.
         * @param[in]     _text  the text.
         */
        static
        void write(
            std::ostream&      _out,
            const std::string& _text
        )
        {
            Policy::escape(_out,
                           _text);

            return;
        }
    };

    // DMarkupTextEscape specialization (DXmlEscapePolicy)
    //   struct: XML's text, whose tabs and newlines a parser gives back as they
    // stand: only a value needs their numbers, which the policy's escape writes
    // since it may be either.
    template<>
    struct DMarkupTextEscape<DXmlEscapePolicy>
    {
        /**
         * @brief Writes an element's text, escaped.
         *
         * @param[in,out] _out   the stream.
         * @param[in]     _text  the text.
         */
        static
        void write(
            std::ostream&      _out,
            const std::string& _text
        )
        {
            std::string text;

            xml::internal::xml_escape_append(
                text,
                _text,
                xml::internal::xml_escape_quote |
                    xml::internal::xml_escape_apostrophe);
            _out << text;

            return;
        }
    };

NS_END  // internal

// DMarkupDocumentRenderer
//   class: the streaming XML / HTML realisation of DDocumentRenderer.  It
// accumulates a byte buffer of well-formed markup, escaping every value it is
// handed through Policy and emitting every element name from its profile
// verbatim.  Structure nests as the calls nest; nothing is buffered.
//
// Usage:
//   DHtmlDocumentRenderer r;
//   table.render(r);
//   const std::string& bytes = r.str();
template<typename Policy>
class DMarkupDocumentRenderer : public DDocumentRenderer
{
public:
    // public type aliases

    using size_type   = std::size_t;
    using policy_type = Policy;

    // construction

    /**
     * @brief Constructs a renderer with the profile DMarkupProfileFor<Policy>
     *        selects.
     */
    DMarkupDocumentRenderer()
        : m_out(),
          m_profile(DMarkupProfileFor<Policy>::get()),
          m_depth(size_type(0)),
          m_lists(),
          m_item_open(),
          m_item_inline(false),
          m_col_aligns(),
          m_cell_index(size_type(0)),
          m_in_head(false),
          m_in_body(false),
          m_open_root(false),
          m_open_shell(false)
    {}

    /**
     * @brief Constructs a renderer against a profile of the caller's: the
     *        retargeting constructor.
     *
     * @param[in] _profile  the profile.
     */
    explicit
    DMarkupDocumentRenderer(
        DMarkupProfile _profile
    )
        : m_out(),
          m_profile(std::move(_profile)),
          m_depth(size_type(0)),
          m_lists(),
          m_item_open(),
          m_item_inline(false),
          m_col_aligns(),
          m_cell_index(size_type(0)),
          m_in_head(false),
          m_in_body(false),
          m_open_root(false),
          m_open_shell(false)
    {}

    // result

    /**
     * @brief Gives the document written so far.
     *
     * @return the markup.
     */
    D_NODISCARD
    const std::string& str() const D_NOEXCEPT
    {
        return m_out;
    }

    /**
     * @brief Writes the document so far to a stream: the console, a file, a
     *        dj_string, a caller's array, several at once.
     *
     * @param[in,out] _os  the stream, which keeps why it fell short.
     * @return true only if every byte arrived.
     */
    bool write_to(
        DOutputStream& _os
    ) const D_NOEXCEPT
    {
        return _os.write(m_out.data(),
                         m_out.size());
    }

    /**
     * @brief Gives the dialect's vocabulary in force.
     *
     * @return the profile.
     */
    D_NODISCARD
    const DMarkupProfile& profile() const D_NOEXCEPT
    {
        return m_profile;
    }

    /**
     * @brief Discards the document written so far, and any list or table still
     *        open.
     */
    void clear()
    {
        m_out.clear();
        m_depth      = size_type(0);
        m_cell_index = size_type(0);
        m_in_head    = false;
        m_in_body    = false;
        m_open_root   = false;
        m_open_shell  = false;
        m_item_inline = false;
        m_lists.clear();
        m_item_open.clear();
        m_col_aligns.clear();

        return;
    }

    // document frame

    /**
     * @brief Opens the document: an XML dialect's declaration, an HTML
     *        dialect's full shell, its <title> from the `title` hint, then the
     *        root element where the dialect has one.
     *
     * @param[in] _attrs  the document's hints.
     */
    void begin_document(
        const DDocAttributes& _attrs
    ) D_OVERRIDE
    {
        // an XML dialect leads with its declaration
        if (m_profile.emit_xml_declaration)
        {
            m_out += "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
        }

        // an HTML dialect leads with a full shell; the `title` hint, when
        // present, supplies the <title> element
        if (m_profile.emit_html_shell)
        {
            const std::string title = attr_or(_attrs,
                                              "title",
                                              std::string());

            m_out += "<!DOCTYPE html>\n<html>\n<head>\n";
            m_out += "<meta charset=\"utf-8\">\n";
            m_out += "<title>";
            m_out += m_escaped(title);
            m_out += "</title>\n</head>\n<body>\n";

            m_open_shell = true;
            m_depth      = size_type(1);
        }

        // a root element wraps the body where the dialect has one
        if (!m_profile.root_element.empty())
        {
            m_open_element(m_profile.root_element,
                           _attrs);

            m_open_root = true;
        }

        return;
    }

    /**
     * @brief Closes whatever the frame opened, innermost first.
     */
    void end_document() D_OVERRIDE
    {
        // close whatever the frame opened, innermost first
        if (m_open_root)
        {
            m_close_element(m_profile.root_element);

            m_open_root = false;
        }

        if (m_open_shell)
        {
            m_depth      = size_type(0);
            m_out       += "</body>\n</html>\n";
            m_open_shell = false;
        }

        return;
    }

    // blocks

    /**
     * @brief Writes a heading: in the h1 to h6 family, clamped, where the
     *        profile names no heading element; else in the one it names, with
     *        the level as an attribute.
     *
     * @param[in] _level  the level, 1 for the outermost.
     * @param[in] _text   the title.
     * @param[in] _attrs  the block's hints.
     */
    void heading(
        size_type             _level,
        const std::string&    _text,
        const DDocAttributes& _attrs
    ) D_OVERRIDE
    {
        // an empty heading_element selects the h1..h6 family, clamped
        if (m_profile.heading_element.empty())
        {
            size_type l = (_level < size_type(1)) ? size_type(1) : _level;

            if (l > size_type(6))
            {
                l = size_type(6);
            }

            const std::string tag = "h" + std::to_string(l);

            m_block_element(tag,
                            _text,
                            _attrs);

            return;
        }

        // a named heading element carries the level as an attribute instead
        DDocAttributes with_level = _attrs;

        with_level.set("level",
                       std::to_string(_level));

        m_block_element(m_profile.heading_element,
                        _text,
                        with_level);

        return;
    }

    /**
     * @brief Writes a paragraph as one element.
     *
     * @param[in] _text   the text.
     * @param[in] _attrs  the block's hints.
     */
    void paragraph(
        const std::string&    _text,
        const DDocAttributes& _attrs
    ) D_OVERRIDE
    {
        m_block_element(m_profile.paragraph_element,
                        _text,
                        _attrs);

        return;
    }

    /**
     * @brief Writes a labelled value in the profile's pair elements; with no
     *        pair element, as one "key: value" paragraph.
     *
     * @param[in] _key    the label.
     * @param[in] _value  the value.
     * @param[in] _attrs  the block's hints.
     */
    void key_value(
        const std::string&    _key,
        const std::string&    _value,
        const DDocAttributes& _attrs
    ) D_OVERRIDE
    {
        // no pair element: degrade to one "key: value" paragraph
        if (m_profile.kv_element.empty())
        {
            m_block_element(m_profile.paragraph_element,
                            _key + ": " + _value,
                            _attrs);

            return;
        }

        m_indent();
        m_out += m_open_tag(m_profile.kv_element,
                            _attrs);
        m_out += m_inline_element(m_profile.kv_key_element,
                                  _key);

        // the key/value separator is markup in HTML, structural in XML
        if (m_profile.use_css_style)
        {
            m_out += ": ";
        }

        m_out += m_inline_element(m_profile.kv_value_element,
                                  _value);
        m_out += m_close_tag(m_profile.kv_element);
        m_newline();

        return;
    }

    /**
     * @brief Writes the profile's rule element, childless.
     *
     * @param[in] _attrs  the block's hints.
     */
    void rule(
        const DDocAttributes& _attrs
    ) D_OVERRIDE
    {
        m_void_element(m_profile.rule_element,
                       _attrs,
                       true);

        return;
    }

    /**
     * @brief Writes the profile's space element: HTML spends the amount as a
     *        CSS height, XML keeps it as data; a dialect with no space element
     *        drops it.
     *
     * @param[in] _amount  the amount.
     * @param[in] _attrs   the block's hints.
     */
    void vertical_space(
        double                _amount,
        const DDocAttributes& _attrs
    ) D_OVERRIDE
    {
        // nothing to spell: a dialect with no space element drops it
        if (m_profile.space_element.empty())
        {
            return;
        }

        DDocAttributes with_amount = _attrs;

        // HTML spends the amount as a CSS height; XML keeps it as data
        if (m_profile.use_css_style)
        {
            with_amount.set(doc_attr_style,
                            "vspace");
            with_amount.set(markup_attr_height,
                            m_trimmed_number(_amount) + "pt");
        }
        else
        {
            with_amount.set("amount",
                            m_trimmed_number(_amount));
        }

        m_void_element(m_profile.space_element,
                       with_amount,
                       false);

        return;
    }

    /**
     * @brief Writes the profile's page-break element, with CSS's page-break
     *        property in HTML, which has no such element; a continuous dialect
     *        drops it.
     */
    void page_break() D_OVERRIDE
    {
        DDocAttributes attrs;

        // nothing to spell: a continuous dialect drops the break
        if (m_profile.page_break_element.empty())
        {
            return;
        }

        // HTML has no page break element; the CSS property is the convention
        if (m_profile.use_css_style)
        {
            attrs.set(doc_attr_style,
                      "page-break");
        }

        m_void_element(m_profile.page_break_element,
                       attrs,
                       false);

        return;
    }

    // lists

    /**
     * @brief Opens a list, inside the open item of any list around it; a
     *        profile with one element for both kinds marks which this is as
     *        data.
     *
     * @param[in] _ordered  true for a numbered list.
     * @param[in] _attrs    the list's hints.
     */
    void begin_list(
        bool                  _ordered,
        const DDocAttributes& _attrs
    ) D_OVERRIDE
    {
        const std::string& tag = _ordered ? m_profile.list_ordered_element
                                          : m_profile.list_unordered_element;

        DDocAttributes with_order = _attrs;

        // one shared element for both kinds needs the distinction as data
        if (m_profile.list_ordered_element ==
            m_profile.list_unordered_element)
        {
            with_order.set("ordered",
                           _ordered ? "true" : "false");
        }

        // a nested list belongs INSIDE its parent's item, not beside it - so
        // the enclosing item is deliberately left open here (m_open_element's
        // m_break_item_line moves it off its opening line first)
        m_lists.push_back(tag);
        m_item_open.push_back(false);

        m_open_element(tag,
                       with_order);

        return;
    }

    /**
     * @brief Writes a list item, left open while a nested list may still
     *        arrive, after closing its previous sibling; an item outside any
     *        list writes as a paragraph.
     *
     * @param[in] _text   the item's text.
     * @param[in] _attrs  the item's hints.
     */
    void list_item(
        const std::string&    _text,
        const DDocAttributes& _attrs
    ) D_OVERRIDE
    {
        // an item outside any list still renders, as a paragraph
        if (m_lists.empty())
        {
            m_block_element(m_profile.paragraph_element,
                            _text,
                            _attrs);

            return;
        }

        // the previous sibling closes before this one opens
        m_close_open_item();

        // an item is emitted OPEN: a nested list may still arrive, and only
        // once the level closes do we know it did not.  m_close_open_item folds
        // the two cases back together.
        m_break_item_line();
        m_indent();

        m_out += m_open_tag(m_profile.list_item_element,
                            _attrs);
        m_out += m_escaped(_text);

        m_item_open.back() = true;
        m_item_inline      = true;

        return;
    }

    /**
     * @brief Closes the innermost list and its open item; with none open, does
     *        nothing.
     */
    void end_list() D_OVERRIDE
    {
        // close the innermost list, if any
        if (m_lists.empty())
        {
            return;
        }

        m_close_open_item();

        const std::string tag = m_lists.back();

        m_lists.pop_back();
        m_item_open.pop_back();

        m_close_element(tag);

        return;
    }

    // tables

    /**
     * @brief Opens a table.
     *
     * @param[in] _attrs  the table's hints.
     */
    void begin_table(
        const DDocAttributes& _attrs
    ) D_OVERRIDE
    {
        m_col_aligns.clear();
        m_cell_index = size_type(0);
        m_in_head    = false;
        m_in_body    = false;

        m_open_element(m_profile.table_element,
                       _attrs);

        return;
    }

    /**
     * @brief Declares a column, opening the header grouping and its row at the
     *        first, and remembers its alignment for its cells.
     *
     * @param[in] _header  the header's text.
     * @param[in] _attrs   the column's hints.
     */
    void table_column(
        const std::string&    _header,
        const DDocAttributes& _attrs
    ) D_OVERRIDE
    {
        // remember the column's alignment so its cells inherit it
        m_col_aligns.push_back(
            attr_or(_attrs,
                    doc_attr_align,
                    std::string()));

        // the first column opens the header grouping and its row
        if (!m_in_head)
        {
            if (!m_profile.table_head_element.empty())
            {
                m_open_element(m_profile.table_head_element,
                               DDocAttributes());
            }

            m_open_element(m_profile.row_element,
                           DDocAttributes());

            m_in_head = true;
        }

        m_block_element(m_profile.header_cell_element,
                        _header,
                        _attrs);

        return;
    }

    /**
     * @brief Opens a data row; the first closes the header grouping behind it.
     *
     * @param[in] _attrs  the row's hints.
     */
    void begin_row(
        const DDocAttributes& _attrs
    ) D_OVERRIDE
    {
        // the first data row closes the header grouping behind it
        m_close_head();

        if (!m_in_body)
        {
            if (!m_profile.table_body_element.empty())
            {
                m_open_element(m_profile.table_body_element,
                               DDocAttributes());
            }

            m_in_body = true;
        }

        m_cell_index = size_type(0);

        m_open_element(m_profile.row_element,
                       _attrs);

        return;
    }

    /**
     * @brief Writes a cell; one with no alignment of its own inherits its
     *        column's.
     *
     * @param[in] _text   the cell's text.
     * @param[in] _attrs  the cell's hints.
     */
    void cell(
        const std::string&    _text,
        const DDocAttributes& _attrs
    ) D_OVERRIDE
    {
        DDocAttributes merged = _attrs;

        // a cell with no alignment of its own inherits its column's
        if ( (!attr_has(_attrs,
                        doc_attr_align))           &&
             (m_cell_index < m_col_aligns.size())  &&
             (!m_col_aligns[m_cell_index].empty()) )
        {
            merged.set(doc_attr_align,
                       m_col_aligns[m_cell_index]);
        }

        ++m_cell_index;

        m_block_element(m_profile.cell_element,
                        _text,
                        merged);

        return;
    }

    /**
     * @brief Closes the open row.
     */
    void end_row() D_OVERRIDE
    {
        m_close_element(m_profile.row_element);

        return;
    }

    /**
     * @brief Closes the table, and a header grouping still open where no row
     *        came.
     */
    void end_table() D_OVERRIDE
    {
        // a table whose columns were declared but which carried no rows still
        // has an open header grouping to close
        m_close_head();

        if (m_in_body)
        {
            if (!m_profile.table_body_element.empty())
            {
                m_close_element(m_profile.table_body_element);
            }

            m_in_body = false;
        }

        m_close_element(m_profile.table_element);

        m_col_aligns.clear();
        m_cell_index = size_type(0);

        return;
    }

protected:
    /**
     * @brief Writes a bare line as one paragraph, so a template that calls only
     *        the defaults still makes valid markup.
     *
     * @param[in] _text   the line.
     * @param[in] _attrs  its hints.
     */
    void write_line(
        const std::string&    _text,
        const DDocAttributes& _attrs
    ) D_OVERRIDE
    {
        m_block_element(m_profile.paragraph_element,
                        _text,
                        _attrs);

        return;
    }

private:
    // emission helpers

    /**
     * @brief Runs an element's text through the escape policy: one
     *        ostringstream a value, on the cold assembly path, as the emit
     *        layer's sink cost.
     *
     * @param[in] _text  the text.
     * @return the escaped text.
     */
    D_NODISCARD
    std::string m_escaped(
        const std::string& _text
    ) const
    {
        std::ostringstream oss;

        internal::DMarkupTextEscape<Policy>::write(oss,
                                                   _text);

        return oss.str();
    }

    /**
     * @brief Runs an attribute's value through the escape policy.
     *
     * @param[in] _value  the value.
     * @return the escaped value.
     */
    D_NODISCARD
    std::string m_escaped_value(
        const std::string& _value
    ) const
    {
        std::ostringstream oss;

        Policy::escape(oss,
                       _value);

        return oss.str();
    }

    /**
     * @brief Writes the current depth's leading whitespace, when the profile is
     *        pretty.
     */
    void m_indent()
    {
        if (m_profile.pretty)
        {
            m_out.append(m_depth * size_type(2),
                         ' ');
        }

        return;
    }

    /**
     * @brief Writes a line terminator, when the profile is pretty.
     */
    void m_newline()
    {
        if (m_profile.pretty)
        {
            m_out += '\n';
        }

        return;
    }

    /**
     * @brief Spells an opening tag, its hints realised as the profile says.
     *
     * @param[in] _name   the element's name.
     * @param[in] _attrs  the hints.
     * @return `<name attrs...>`.
     */
    D_NODISCARD
    std::string m_open_tag(
        const std::string&    _name,
        const DDocAttributes& _attrs
    ) const
    {
        return "<" + _name + m_attribute_text(_attrs) + ">";
    }

    /**
     * @brief Spells a closing tag.
     *
     * @param[in] _name  the element's name.
     * @return `</name>`.
     */
    D_NODISCARD
    std::string m_close_tag(
        const std::string& _name
    ) const
    {
        return "</" + _name + ">";
    }

    /**
     * @brief Moves an open list item off its opening line, so nested content
     *        can be indented beneath it; with no item still inline, does
     *        nothing, which keeps an item without nesting on one line.
     */
    void m_break_item_line()
    {
        if (m_item_inline)
        {
            m_newline();

            ++m_depth;

            m_item_inline = false;
        }

        return;
    }

    /**
     * @brief Closes the item open at the current list level, if any: on its
     *        opening line if it took no nested content, else on a line of its
     *        own at the parent's indent.
     */
    void m_close_open_item()
    {
        // no level open, or this level has no item in flight
        if ( (m_item_open.empty()) ||
             (!m_item_open.back()) )
        {
            return;
        }

        // still inline: `<li>text</li>` stays on one line
        if (m_item_inline)
        {
            m_out        += m_close_tag(m_profile.list_item_element);
            m_item_inline = false;

            m_newline();
        }
        else
        {
            // nested content intervened; close at the item's own indent
            if (m_depth > size_type(0))
            {
                --m_depth;
            }

            m_indent();

            m_out += m_close_tag(m_profile.list_item_element);

            m_newline();
        }

        m_item_open.back() = false;

        return;
    }

    /**
     * @brief Writes an opening tag on a line of its own and goes down a level;
     *        an unnamed element, a dialect's way to say it has none, writes
     *        nothing.
     *
     * @param[in] _name   the element's name.
     * @param[in] _attrs  the hints.
     */
    void m_open_element(
        const std::string&    _name,
        const DDocAttributes& _attrs
    )
    {
        // an unnamed element is a dialect saying "I have none"
        if (_name.empty())
        {
            return;
        }

        m_break_item_line();
        m_indent();
        m_out += m_open_tag(_name,
                            _attrs);
        m_newline();

        ++m_depth;

        return;
    }

    /**
     * @brief Goes up a level and writes the closing tag on a line of its own;
     *        an unnamed element writes nothing.
     *
     * @param[in] _name  the element's name.
     */
    void m_close_element(
        const std::string& _name
    )
    {
        if (_name.empty())
        {
            return;
        }

        // never let an unbalanced call drive the depth negative
        if (m_depth > size_type(0))
        {
            --m_depth;
        }

        m_indent();
        m_out += m_close_tag(_name);
        m_newline();

        return;
    }

    /**
     * @brief Spells an element with no indentation, for nesting inside a block
     *        already on one line.
     *
     * @param[in] _name  the element's name.
     * @param[in] _text  its text.
     * @return `<name>escaped</name>`, or the escaped text alone for an empty
     *         name.
     */
    D_NODISCARD
    std::string m_inline_element(
        const std::string& _name,
        const std::string& _text
    ) const
    {
        // no wrapper element: the escaped text stands alone
        if (_name.empty())
        {
            return m_escaped(_text);
        }

        return "<" + _name + ">" + m_escaped(_text) + m_close_tag(_name);
    }

    /**
     * @brief Writes one whole element on one line, `<name
     *        attrs>escaped</name>`; a dialect with no element for the block
     *        drops it.
     *
     * @param[in] _name   the element's name.
     * @param[in] _text   its text.
     * @param[in] _attrs  the hints.
     */
    void m_block_element(
        const std::string&    _name,
        const std::string&    _text,
        const DDocAttributes& _attrs
    )
    {
        // a dialect with no element for this block drops it rather than
        // emitting `<>`
        if (_name.empty())
        {
            return;
        }

        m_break_item_line();
        m_indent();
        m_out += m_open_tag(_name,
                            _attrs);
        m_out += m_escaped(_text);
        m_out += m_close_tag(_name);
        m_newline();

        return;
    }

    /**
     * @brief Writes a childless element, in one of three spellings, as
     *        childless and void differ.
     *
     * @note An XML dialect self-closes everything (`<rule/>`); HTML self-closes
     *       nothing but has a fixed set of void elements that take no closing
     *       tag (`<hr>`); and every other HTML element is closed even when
     *       empty (`<div></div>`), as an unclosed div swallows the rest of
     *       the document.
     *
     * @param[in] _name         the element's name.
     * @param[in] _attrs        the hints.
     * @param[in] _is_void_tag  true for an HTML void element.
     */
    void m_void_element(
        const std::string&    _name,
        const DDocAttributes& _attrs,
        bool                  _is_void_tag
    )
    {
        if (_name.empty())
        {
            return;
        }

        m_break_item_line();
        m_indent();

        m_out += "<" + _name + m_attribute_text(_attrs);

        // XML: self-close.  HTML void element: leave open.  Otherwise: close.
        if (m_profile.self_close_void)
        {
            m_out += "/>";
        }
        else if (_is_void_tag)
        {
            m_out += ">";
        }
        else
        {
            m_out += ">";
            m_out += m_close_tag(_name);
        }

        m_newline();

        return;
    }

    /**
     * @brief Closes the header row and its grouping, if open; a second call
     *        does nothing, so begin_row and end_table may both call it.
     */
    void m_close_head()
    {
        if (!m_in_head)
        {
            return;
        }

        m_close_element(m_profile.row_element);

        if (!m_profile.table_head_element.empty())
        {
            m_close_element(m_profile.table_head_element);
        }

        m_in_head = false;

        return;
    }

    // hint realisation

    /**
     * @brief Spells a hint bag for this dialect, as a run of attributes each
     *        led by a space, ready to sit inside a tag.
     *
     * @note Under use_css_style, the presentation hints become one
     *       `style="..."` and the `style` hint becomes `class="..."`; otherwise
     *       each hint is an attribute of its own name. Values are always
     *       escaped.
     *
     * @param[in] _attrs  the hints.
     * @return the attributes.
     */
    D_NODISCARD
    std::string m_attribute_text(
        const DDocAttributes& _attrs
    ) const
    {
        if (m_profile.use_css_style)
        {
            return m_css_attribute_text(_attrs);
        }

        return m_plain_attribute_text(_attrs);
    }

    /**
     * @brief Spells a hint bag the XML way, each hint an attribute of its own
     *        name, so the bag round-trips through the markup.
     *
     * @note The standard vocabulary is spelled by name rather than by walking
     *       the bag, so this header depends only on DDocAttributes' lookup,
     *       find and contains, and not on its iterator. A key a producer
     *       invents is written by listing it in the profile's
     *       extra_attribute_keys: the vocabulary stays open, the dependency
     *       narrow.
     *
     * @param[in] _attrs  the hints.
     * @return the attributes.
     */
    D_NODISCARD
    std::string m_plain_attribute_text(
        const DDocAttributes& _attrs
    ) const
    {
        std::string out;

        // the standard hint keys, in a stable order
        for (size_type i = size_type(0); i < m_vocabulary_size(); ++i)
        {
            m_append_attribute(out,
                               _attrs,
                               m_vocabulary_key(i));
        }

        // the frame keys this renderer sets on its own elements
        m_append_attribute(out,
                           _attrs,
                           "level");
        m_append_attribute(out,
                           _attrs,
                           "ordered");
        m_append_attribute(out,
                           _attrs,
                           "amount");
        m_append_attribute(out,
                           _attrs,
                           "title");

        // whatever else the dialect declared
        for (size_type i = size_type(0);
             i < m_profile.extra_attribute_keys.size();
             ++i)
        {
            m_append_attribute(out,
                               _attrs,
                               m_profile.extra_attribute_keys[i]);
        }

        return out;
    }

    /**
     * @brief Appends ` key="escaped"` where a bag binds a key; an absent hint
     *        costs and writes nothing.
     *
     * @param[in,out] _out    the attributes so far.
     * @param[in]     _attrs  the hints.
     * @param[in]     _key    the key.
     */
    void m_append_attribute(
        std::string&          _out,
        const DDocAttributes& _attrs,
        const std::string&    _key
    ) const
    {
        // an unbound hint is simply not spelled
        if (!attr_has(_attrs,
                      _key))
        {
            return;
        }

        _out += " ";
        _out += _key;
        _out += "=\"";
        _out += m_escaped_value(attr_or(_attrs,
                                        _key,
                                        std::string()));
        _out += "\"";

        return;
    }

    /**
     * @brief Counts the standard doc_attr_* keys document_attributes.hpp
     *        documents.
     *
     * @return 14.
     */
    D_NODISCARD static
    size_type m_vocabulary_size() D_NOEXCEPT
    {
        return size_type(14);
    }

    /**
     * @brief Gives one standard doc_attr_* key, in a fixed order, so output is
     *        stable.
     *
     * @param[in] _index  the key's index, below m_vocabulary_size().
     * @return the key, or "" past the last.
     */
    D_NODISCARD static
    const char* m_vocabulary_key(
        size_type _index
    ) D_NOEXCEPT
    {
        switch (_index)
        {
            case size_type(0):
            {
                return doc_attr_style;
            }
            case size_type(1):
            {
                return doc_attr_align;
            }
            case size_type(2):
            {
                return doc_attr_font;
            }
            case size_type(3):
            {
                return doc_attr_size;
            }
            case size_type(4):
            {
                return doc_attr_bold;
            }
            case size_type(5):
            {
                return doc_attr_italic;
            }
            case size_type(6):
            {
                return doc_attr_color;
            }
            case size_type(7):
            {
                return doc_attr_background;
            }
            case size_type(8):
            {
                return doc_attr_width;
            }
            case size_type(9):
            {
                return doc_attr_wrap;
            }
            case size_type(10):
            {
                return doc_attr_indent;
            }
            case size_type(11):
            {
                return doc_attr_locator;
            }
            case size_type(12):
            {
                return doc_attr_colspan;
            }
            case size_type(13):
            {
                return doc_attr_rowspan;
            }
        }

        return "";
    }

    /**
     * @brief Spells a hint bag the HTML way: `style` names a class, the
     *        presentation hints become one inline declaration, and the
     *        structural hints colspan and locator their real HTML attributes; a
     *        hint with no CSS or HTML spelling is dropped.
     *
     * @param[in] _attrs  the hints.
     * @return the attributes.
     */
    D_NODISCARD
    std::string m_css_attribute_text(
        const DDocAttributes& _attrs
    ) const
    {
        // the hints that are a declaration each: key, property, unit
        static const char* const DECLARED[][3] =
        {
            { doc_attr_align,      "text-align",       ""   },
            { doc_attr_color,      "color",            ""   },
            { doc_attr_background, "background-color", ""   },
            { doc_attr_font,       "font-family",      ""   },
            { doc_attr_size,       "font-size",        "pt" },
            { doc_attr_width,      "width",            ""   }
        };

        std::string out;
        std::string css;

        // the style hint is a class name, not a declaration, and an anchor is
        // an id
        m_append_hint_attribute(out,
                                _attrs,
                                doc_attr_style,
                                "class");
        m_append_hint_attribute(out,
                                _attrs,
                                doc_attr_locator,
                                "id");

        // colspan / rowspan are real table attributes, not presentation -
        // this is where a model's merge cover lands in HTML
        m_append_hint_attribute(out,
                                _attrs,
                                doc_attr_colspan,
                                "colspan");
        m_append_hint_attribute(out,
                                _attrs,
                                doc_attr_rowspan,
                                "rowspan");

        // the presentation hints collapse into one declaration list
        for (const char* const (&hint)[3] : DECLARED)
        {
            m_append_hint_css(css,
                              _attrs,
                              hint[0],
                              hint[1],
                              hint[2]);
        }

        // the face flags are only spelled when actually set
        if (attr_flag(_attrs,
                      doc_attr_bold,
                      false))
        {
            m_append_css(css,
                         "font-weight",
                         "bold");
        }

        if (attr_flag(_attrs,
                      doc_attr_italic,
                      false))
        {
            m_append_css(css,
                         "font-style",
                         "italic");
        }

        // a hint this renderer introduces for its own frame elements
        m_append_hint_css(css,
                          _attrs,
                          markup_attr_height,
                          "height",
                          "");

        // a page break has no element; the CSS property is the convention
        if (attr_or(_attrs,
                    doc_attr_style,
                    std::string()) == "page-break")
        {
            m_append_css(css,
                         "page-break-after",
                         "always");
        }

        // no declaration, no attribute
        if (!css.empty())
        {
            out += " style=\"" + m_escaped_value(css) + "\"";
        }

        return out;
    }

    /**
     * @brief Appends one attribute holding a hint's value, where the hint is
     *        set.
     *
     * @param[in,out] _out    the attributes so far.
     * @param[in]     _attrs  the hints.
     * @param[in]     _key    the hint's key.
     * @param[in]     _name   the attribute's name.
     */
    void m_append_hint_attribute(
        std::string&          _out,
        const DDocAttributes& _attrs,
        const char*           _key,
        const char*           _name
    ) const
    {
        const std::string value = attr_or(_attrs,
                                          _key,
                                          std::string());

        // a hint not set, or set to nothing, has no attribute
        if (!value.empty())
        {
            _out += std::string(" ") + _name + "=\"" +
                    m_escaped_value(value) + "\"";
        }

        return;
    }

    /**
     * @brief Appends one declaration holding a hint's value, where the hint is
     *        set.
     *
     * @param[in,out] _css       the declarations so far.
     * @param[in]     _attrs     the hints.
     * @param[in]     _key       the hint's key.
     * @param[in]     _property  the property.
     * @param[in]     _unit      what follows the value: a unit, or "".
     */
    static
    void m_append_hint_css(
        std::string&          _css,
        const DDocAttributes& _attrs,
        const char*           _key,
        const char*           _property,
        const char*           _unit
    )
    {
        const std::string value = attr_or(_attrs,
                                          _key,
                                          std::string());

        // a hint not set, or set to nothing, has no declaration
        if (!value.empty())
        {
            m_append_css(_css,
                         _property,
                         value + _unit);
        }

        return;
    }

    /**
     * @brief Appends one `property: value;` declaration to a list.
     *
     * @param[in,out] _css       the declarations so far.
     * @param[in]     _property  the property.
     * @param[in]     _value     its value.
     */
    static
    void m_append_css(
        std::string&       _css,
        const std::string& _property,
        const std::string& _value
    )
    {
        // separate declarations only once there is something to separate from
        if (!_css.empty())
        {
            _css += " ";
        }

        _css += _property;
        _css += ": ";
        _css += _value;
        _css += ";";

        return;
    }

    /**
     * @brief Spells a double as the shortest sensible token, an integral value
     *        losing its ".000000", so a hint reads "12".
     *
     * @param[in] _value  the number.
     * @return the token.
     */
    D_NODISCARD static
    std::string m_trimmed_number(
        double _value
    )
    {
        std::ostringstream oss;

        oss << _value;

        return oss.str();
    }

    // state

    std::string               m_out;
    DMarkupProfile            m_profile;
    size_type                 m_depth;
    std::vector<std::string>  m_lists;       // open lists, innermost last
    std::vector<bool>         m_item_open;   // per level: an item in flight?
    bool                      m_item_inline; // innermost item still on its
                                             //   opening line?
    std::vector<std::string>  m_col_aligns;  // per-column align token
    size_type                 m_cell_index;  // column of the next cell
    bool                      m_in_head;
    bool                      m_in_body;
    bool                      m_open_root;
    bool                      m_open_shell;
};


//==============================================================================
// 4.  ALIASES
//==============================================================================

// DXmlDocumentRenderer
//   type: the XML dialect - entity-escaped values, semantic element names,
// hints spelled as attributes so a bag round-trips.
using DXmlDocumentRenderer = DMarkupDocumentRenderer<DXmlEscapePolicy>;

// DHtmlDocumentRenderer
//   type: the HTML dialect - a full document shell, h1..h6, real tables, and
// hints spelled as a class plus inline CSS.
using DHtmlDocumentRenderer = DMarkupDocumentRenderer<DHtmlEscapePolicy>;

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_UTIL_DOCUMENT_TEMPLATES_MARKUP_DOCUMENT_RENDERER_HPP
