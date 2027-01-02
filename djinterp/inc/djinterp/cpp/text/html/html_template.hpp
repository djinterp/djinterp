/*******************************************************************************
* djinterp [text]                                              html_template.hpp
*
* Templated HTML element / document facades and the bundled default backend.
*   The facades inherit from their XML counterparts so that memory layout is
* identical - `DHtmlElement<Backend>` adds no members beyond
* `DXmlNode<Backend>`, and `DHtmlDocument<Backend>` adds only an `DHtmlVersion`
* byte and a `std::string` doctype to `DXmlDocument<Backend>`. All HTML-specific
* behaviour (DOCTYPE emission, void-element shorthand, class/id helpers,
* head/body shortcuts) lives in methods and free functions; never in storage.
*
*   Zero overhead invariant. sizeof(DHtmlElement<B>) == sizeof(DXmlNode<B>) for
* every backend B. The HTML methods are non-virtual and resolve at compile time.
*
*   Default backend reuse. `DHtmlDefaultBackend` reuses XML's
* `xml::internal::DDefaultNode` and `xml::internal::DDefaultDocument` types
* verbatim. The backend exposes both `backend_tag = DXmlDefaultBackendTag` (so
* XML traits classify it as a complete XML backend) and `DHtmlBackendTag =
* DHtmlDefaultBackendTag` (so HTML traits classify it as a complete HTML
* backend).
*
* HOW TO USE
* ----------
*   Make a document, build under its body, and write it:
*
*     auto doc = html::make_html5_document<html::DHtmlDefaultBackend>("Report");
*     auto div = html::make_div<html::DHtmlDefaultBackend>("main");
*
*     div->adopt(html::make_paragraph<html::DHtmlDefaultBackend>("Hi"));
*     doc.body_element().adopt(std::move(div));
*     std::string out = doc.write();
*
* OPTIONS
* -------
*   The HTML version and doctype, given to the factory or set later
* (set_doctype).
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++20 <--> C++26
* path:      /inc/djinterp/cpp/text/html/html_template.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.08
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  HTML DEFAULT BACKEND
    --------------------
2.  ELEMENTS (DHtmlElement<Backend>)
    --------------------------------
3.  INTERNAL: HTML EMISSION HELPERS
    -------------------------------
4.  DOCUMENTS (DHtmlDocument<Backend>)
    ----------------------------------
5.  FREE HELPERS / FACTORIES
    ------------------------
*/

#ifndef DJINTERP_TEXT_HTML_TEMPLATE_HPP
#define DJINTERP_TEXT_HTML_TEMPLATE_HPP 1

// FLOOR, FOR NOW: below C++20 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP20_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <memory>   // std::unique_ptr
#include <ostream>  // std::ostream
#include <sstream>  // std::ostringstream
#include <utility>  // std::move
#include <vector>   // std::vector
// djinterp
#include "../../djinterp.hpp"       // framework root
#include "../detached.hpp"          // DDetached, the factories' handle
#include "../xml/xml_template.hpp"  // the XML node / document templates
#include "./html.hpp"               // DHtmlDefaultBackendTag,
                                    // the HTML vocabulary and backend traits


NS_DJINTERP

NS_HTML


//==============================================================================
// 1.  HTML DEFAULT BACKEND
//==============================================================================

// DHtmlDefaultBackend
//   struct: bundled in-memory backend for the HTML facades.
// Reuses the XML default backend's storage types verbatim -
// `xml::internal::DDefaultNode` and `xml::internal::DDefaultDocument` are
// already perfect for HTML's tag/attribute/child/text shape, so
// no parallel storage hierarchy is needed. Exposes BOTH the XML
// backend tag (for XML-trait classification) and the HTML backend
// tag (for HTML-trait classification) so the same type satisfies
// both protocols simultaneously.
struct DHtmlDefaultBackend
{
    // backend_tag
    //   type: XML backend identifier; lets `is_xml_backend` classify
    // this type as a complete XML backend.
    using backend_tag      = DXmlDefaultBackendTag;

    // DHtmlBackendTag
    //   type: HTML backend identifier; lets `is_html_backend`
    // classify this type as a complete HTML backend.
    using html_backend_tag = DHtmlDefaultBackendTag;

    // node_type
    //   type: storage type for nodes - shared with XML.
    using node_type        = xml::internal::DDefaultNode;

    // attribute_type
    //   type: storage type for attributes - shared with XML.
    using attribute_type   = xml::DXmlAttribute;

    // document_type
    //   type: storage type for documents - shared with XML.
    using document_type    = xml::internal::DDefaultDocument;

    // element_type
    //   type: alias for node_type. Satisfies the
    // `has_html_element_type_alias` trait.
    using element_type     = node_type;

    /**
     * @brief Makes an empty document, so the backend meets the XML backend
     *        protocol too.
     *
     * @return the document.
     */
    static
    document_type make_document()
    {
        return document_type();
    }

    /**
     * @brief Makes an empty HTML document: an <html> root with empty <head> and
     *        <body> children, ready to fill.
     *
     * @note This is the raw storage document, not the DHtmlDocument facade;
     *       make_html5_document, below, gives a wrapped document with its
     *       version set.
     *
     * @return the document.
     */
    static
    document_type make_html_document()
    {
        document_type   doc;
        doc.version    = "1.0";
        doc.encoding   = xml_encoding_name(DXmlEncoding::utf_8);
        doc.standalone = DXmlStandalone::unspecified;

        // Build <html><head/><body/></html> skeleton.
        std::unique_ptr<node_type> html_root_node(new node_type);
        html_root_node->kind = DXmlNodeKind::element;
        html_root_node->name = tags::html_root;

        std::unique_ptr<node_type> head_node(new node_type);
        head_node->kind   = DXmlNodeKind::element;
        head_node->name   = tags::head;
        head_node->parent = html_root_node.get();
        html_root_node->children.push_back(std::move(head_node));

        std::unique_ptr<node_type> body_node(new node_type);
        body_node->kind   = DXmlNodeKind::element;
        body_node->name   = tags::body;
        body_node->parent = html_root_node.get();
        html_root_node->children.push_back(std::move(body_node));

        doc.root = std::move(html_root_node);

        return doc;
    }
};


//==============================================================================
// 2.  ELEMENTS (DHtmlElement<Backend>)
//==============================================================================

// DHtmlElement
//   class: thin facade over `DXmlNode<Backend>` adding HTML
// semantics (kind enum, class-list manipulation, id accessors,
// void/block/inline queries). Inherits from `DXmlNode<Backend>`
// so memory layout is unchanged - `sizeof(DHtmlElement<B>) ==
// sizeof(DXmlNode<B>)`.
template<typename Backend>
class DHtmlElement : public xml::DXmlNode<Backend>
{
public:
    // base_type
    //   type: alias for the underlying XML node facade.
    using base_type      = xml::DXmlNode<Backend>;

    // node_type
    //   type: backend storage node type, inherited from base.
    using node_type      = typename base_type::node_type;

    // attribute_type
    //   type: backend storage attribute type, inherited from base.
    using attribute_type = typename base_type::attribute_type;

    /// constructors

    /**
     * @brief Constructs an empty element, over no node.
     */
    D_CONSTEXPR
    DHtmlElement()
        : base_type()
    {}

    /**
     * @brief Constructs an element over a backend node, which it does not own.
     *
     * @param[in] _node  the node.
     */
    explicit
    DHtmlElement(
        node_type* _node
    )
        : base_type(_node)
    {}

    /**
     * @brief Constructs an element over a DXmlNode's node, at no cost, as the
     *        layouts are the same.
     *
     * @param[in] _node  the node facade.
     */
    explicit
    DHtmlElement(
        const base_type& _node
    )
        : base_type(_node)
    {}

    /// HTML kind queries

    /**
     * @brief Gives the element's kind, looked up by its tag's name.
     *
     * @return the kind; unknown for a node that is not an element, or a tag
     *         outside HTML5's registry.
     */
    DHtmlElementKind html_kind() const
    {
        if (!this->valid())
        {
            return DHtmlElementKind::unknown;
        }

        return html_kind_from_name(this->name().c_str());
    }

    /**
     * @brief Gives the element's kind, as html_kind() does, so the type meets
     *        has_get_html_kind_method too.
     *
     * @return the kind.
     */
    DHtmlElementKind get_html_kind() const
    {
        return this->html_kind();
    }

    /**
     * @brief Tells whether the element has no end tag, as <br> and <img> have
     *        not.
     *
     * @return true if it has none.
     */
    bool is_void() const
    {
        return is_void_element_kind(this->html_kind());
    }

    /**
     * @brief Tells whether the element is block-level.
     *
     * @return true if it is.
     */
    bool is_block() const
    {
        return is_block_element_kind(this->html_kind());
    }

    /**
     * @brief Tells whether the element is inline-level.
     *
     * @return true if it is.
     */
    bool is_inline() const
    {
        return is_inline_element_kind(this->html_kind());
    }

    /**
     * @brief Tells whether the element holds raw text, as script and style do:
     *        its text must not be escaped on emission.
     *
     * @return true if it does.
     */
    bool is_raw_text() const
    {
        return is_raw_text_element_kind(this->html_kind());
    }

    /// id helpers

    /**
     * @brief Gives the `id` attribute's value.
     *
     * @return the value, or the empty string where it is absent.
     */
    DXmlString get_id() const
    {
        const attribute_type* a = this->find_attribute(attrs::id);

        return (a != D_NULLPTR) ? a->value : DXmlString();
    }

    /**
     * @brief Sets the `id` attribute.
     *
     * @param[in] _id  the value.
     */
    void set_id(
        const DXmlString& _id
    )
    {
        this->set_attribute(attrs::id,
                            _id);

        return;
    }

    /// class-list helpers

    /**
     * @brief Splits the `class` attribute into its class names.
     *
     * @return the names.
     */
    std::vector<DXmlString> class_list() const
    {
        std::vector<DXmlString>     out;
        const attribute_type*       a = this->find_attribute(attrs::class_);
        if (a == D_NULLPTR)
        {
            return out;
        }

        const DXmlString&       v = a->value;
        std::size_t             i = 0;
        const std::size_t       n = v.size();
        while (i < n)
        {
            // skip whitespace.
            while ( (i < n) &&
                    ( (v[i] == ' ')   ||
                      (v[i] == '\t')  ||
                      (v[i] == '\n')  ||
                      (v[i] == '\r') ) )
            {
                ++i;
            }

            if (i >= n)
            {
                break;
            }

            const std::size_t   start = i;
            while ( (i < n)         &&
                    (v[i] != ' ')   &&
                    (v[i] != '\t')  &&
                    (v[i] != '\n')  &&
                    (v[i] != '\r') )
            {
                ++i;
            }

            out.push_back(v.substr(start,
                                   i - start));
        }

        return out;
    }

    /**
     * @brief Tells whether a class is in the element's class list.
     *
     * @param[in] _class  the class.
     * @return true if it is.
     */
    bool has_class(
        const DXmlString& _class
    ) const
    {
        const std::vector<DXmlString> cs = this->class_list();
        for (std::size_t i = 0; i < cs.size(); ++i)
        {
            if (cs[i] == _class)
            {
                return true;
            }
        }

        return false;
    }

    /**
     * @brief Appends a class to the class list, if it is not there already.
     *
     * @param[in] _class  the class.
     */
    void add_class(
        const DXmlString& _class
    )
    {
        if (this->has_class(_class))
        {
            return;
        }

        const attribute_type*   a = this->find_attribute(attrs::class_);
        DXmlString              joined = (a != D_NULLPTR) ? a->value
                                                          : DXmlString();
        if (!joined.empty())
        {
            joined += ' ';
        }

        joined += _class;
        this->set_attribute(attrs::class_,
                            joined);

        return;
    }

    /**
     * @brief Removes a class from the class list.
     *
     * @param[in] _class  the class.
     */
    void remove_class(
        const DXmlString& _class
    )
    {
        const std::vector<DXmlString>   cs = this->class_list();
        DXmlString                      joined;
        for (std::size_t i = 0; i < cs.size(); ++i)
        {
            if (cs[i] == _class)
            {
                continue;
            }

            if (!joined.empty())
            {
                joined += ' ';
            }

            joined += cs[i];
        }

        this->set_attribute(attrs::class_,
                            joined);

        return;
    }

    /// adoption

    /**
     * @brief Makes the node a factory made this element's last child, taking it
     *        from its handle.
     *
     * @note Only a handle is taken, so a node already in a tree cannot be given
     *       a second parent.
     *
     * @param[in,out] _child  the handle, left empty on success.
     * @return the child's facade; empty, the handle keeping its node, where
     *         this element or the handle is empty, or this element is the
     *         handle's node or lies under it.
     */
    DHtmlElement adopt(
        DDetached<DHtmlElement>&& _child
    )
    {
        return DHtmlElement(
            ::djinterp::internal::detached_access::adopt(this->backend_handle(),
                                                         _child));
    }
};

// DHtmlDetached
//   type: the handle HTML's factories return, owning an element made
// outside a tree until DHtmlElement::adopt takes it.
template<typename Backend>
using DHtmlDetached = DDetached<DHtmlElement<Backend>>;


//==============================================================================
// 3.  INTERNAL: HTML EMISSION HELPERS
//==============================================================================

NS_END  // html
NS_INTERNAL

    /**
     * @brief Writes text with &, < and > escaped.
     *
     * @param[in,out] _out  the stream.
     * @param[in]     _in   the text.
     */
    inline
    void
    html_escape_text_helper(
        std::ostream&     _out,
        const DXmlString& _in
    )
    {
        const std::size_t   n = _in.size();
        for (std::size_t i = 0; i < n; ++i)
        {
            const char c = _in[i];
            switch (c)
            {
                case '&':  _out << "&amp;";  break;
                case '<':  _out << "&lt;";   break;
                case '>':  _out << "&gt;";   break;
                default:   _out << c;        break;
            }
        }

        return;
    }

    /**
     * @brief Writes text with &, <, > and the double quote escaped, for a value
     *        in double quotes.
     *
     * @param[in,out] _out  the stream.
     * @param[in]     _in   the text.
     */
    inline
    void
    html_escape_attr_helper(
        std::ostream&     _out,
        const DXmlString& _in
    )
    {
        const std::size_t   n = _in.size();
        for (std::size_t i = 0; i < n; ++i)
        {
            const char c = _in[i];
            switch (c)
            {
                case '&':   _out << "&amp;";  break;
                case '<':   _out << "&lt;";   break;
                case '>':   _out << "&gt;";   break;
                case '"':   _out << "&quot;"; break;
                default:    _out << c;        break;
            }
        }

        return;
    }

    /**
     * @brief Writes an indent once for each level of a depth.
     *
     * @param[in,out] _out     the stream.
     * @param[in]     _depth   the depth.
     * @param[in]     _indent  one level's indent.
     */
    inline
    void
    html_indent_helper(
        std::ostream& _out,
        std::size_t   _depth,
        const char*   _indent
    )
    {
        for (std::size_t i = 0; i < _depth; ++i)
        {
            _out << _indent;
        }

        return;
    }

    /**
     * @brief Writes an element's text: as it is inside a raw-text element,
     *        escaped inside any other.
     *
     * @param[in,out] _out   the stream.
     * @param[in]     _text  the text.
     * @param[in]     _raw   true inside script or style.
     */
    inline
    void
    html_emit_text_helper(
        std::ostream&     _out,
        const DXmlString& _text,
        bool              _raw
    )
    {
        if (_raw)
        {
            _out << _text;
        }
        else
        {
            html_escape_text_helper(_out,
                                    _text);
        }

        return;
    }

    /**
     * @brief Writes a node that is no element, on a line of its own: text,
     *        escaped, or a comment, as it stands; any other kind is skipped
     *        silently.
     *
     * @param[in,out] _out   the stream.
     * @param[in]     _node  the node.
     */
    inline
    void
    html_emit_leaf_helper(
        std::ostream&                      _out,
        const xml::internal::DDefaultNode& _node
    )
    {
        if (_node.kind == ::djinterp::DXmlNodeKind::text)
        {
            html_escape_text_helper(_out,
                                    _node.text);
            _out << '\n';
        }
        else if (_node.kind == ::djinterp::DXmlNodeKind::comment)
        {
            _out << "<!--" << _node.text << "-->\n";
        }

        return;
    }

    /**
     * @brief Writes an element's opening tag up to its end: the name and the
     *        attributes, their values escaped.
     *
     * @param[in,out] _out   the stream.
     * @param[in]     _node  the element.
     */
    inline
    void
    html_emit_open_tag_helper(
        std::ostream&                      _out,
        const xml::internal::DDefaultNode& _node
    )
    {
        _out << '<' << _node.name;

        // each attribute, its value in double quotes
        for (std::size_t i = 0; i < _node.attributes.size(); ++i)
        {
            const ::djinterp::xml::DXmlAttribute& a = _node.attributes[i];

            _out << ' ' << a.name << "=\"";
            html_escape_attr_helper(_out,
                                    a.value);
            _out << '"';
        }

        return;
    }

    /**
     * @brief Writes a node tree under HTML's rules.
     *
     * @param[in,out] _out     the stream.
     * @param[in]     _node    the node.
     * @param[in]     _xhtml   true to self-close void elements, `<br/>`, as
     *                         XHTML does; false to leave them open, `<br>`, as
     *                         HTML4 and 5 do.
     * @param[in]     _depth   the node's depth.
     * @param[in]     _indent  one level's indent.
     */
    inline
    void
    html_emit_node_helper(
        std::ostream&                      _out,
        const xml::internal::DDefaultNode& _node,
        bool                               _xhtml,
        std::size_t                        _depth,
        const char*                        _indent
    )
    {
        // indent for the opening tag.
        html_indent_helper(_out,
                           _depth,
                           _indent);

        // text, a comment, or what HTML has no form for
        if (_node.kind != ::djinterp::DXmlNodeKind::element)
        {
            html_emit_leaf_helper(_out,
                                  _node);

            return;
        }

        html_emit_open_tag_helper(_out,
                                  _node);

        // a void element has no content and no closing tag
        if (::djinterp::html::is_void_element_name(_node.name.c_str()))
        {
            _out << ( (_xhtml) ? " />\n" : ">\n" );

            return;
        }

        // raw-text element handling: emit text without escaping.
        const bool raw_text =
            ::djinterp::html::is_raw_text_element_name(_node.name.c_str());

        _out << ">";

        // text content or none, closed on the same line
        if (_node.children.empty())
        {
            html_emit_text_helper(_out,
                                  _node.text,
                                  raw_text);
            _out << "</" << _node.name << ">\n";

            return;
        }

        // mixed content: emit children, then close on its own line.
        _out << '\n';

        // the element's own text comes before its children
        if (!_node.text.empty())
        {
            html_indent_helper(_out,
                               _depth + 1,
                               _indent);
            html_emit_text_helper(_out,
                                  _node.text,
                                  raw_text);
            _out << '\n';
        }

        // each child, a level deeper
        for (std::size_t i = 0; i < _node.children.size(); ++i)
        {
            if (_node.children[i] != D_NULLPTR)
            {
                html_emit_node_helper(_out,
                                      *_node.children[i],
                                      _xhtml,
                                      _depth + 1,
                                      _indent);
            }
        }

        html_indent_helper(_out,
                           _depth,
                           _indent);
        _out << "</" << _node.name << ">\n";

        return;
    }

NS_END  // internal
NS_HTML


//==============================================================================
// 4.  DOCUMENTS (DHtmlDocument<Backend>)
//==============================================================================

// DHtmlDocument
//   class: facade over `DXmlDocument<Backend>` adding HTML
// document semantics (DOCTYPE declaration, version stamping,
// head/body/title shortcuts, HTML-aware emission).
template<typename Backend>
class DHtmlDocument : public xml::DXmlDocument<Backend>
{
public:
    // base_type
    //   type: alias for the underlying XML document facade.
    using base_type     = xml::DXmlDocument<Backend>;

    // backend_type
    //   type: alias for the backend.
    using backend_type  = Backend;

    // node_type
    //   type: backend storage node type.
    using node_type     = typename base_type::node_type;

    // document_type
    //   type: backend storage document type.
    using document_type = typename base_type::document_type;

    // element_facade
    //   type: HTML facade returned by head_element / body_element.
    using element_facade = DHtmlElement<Backend>;

    /// constructors

    /**
     * @brief Constructs an empty HTML5 document, with an empty <html> tree and
     *        the HTML5 DOCTYPE.
     */
    DHtmlDocument()
        : base_type(),
          m_version(html::DHtmlVersion::html5),
          m_doctype(D_HTML_DEFAULT_DOCTYPE)
    {}

    /**
     * @brief Constructs an empty document for a version, with its DOCTYPE.
     *
     * @param[in] _v  the version.
     */
    explicit
    DHtmlDocument(
        html::DHtmlVersion _v
    )
        : base_type(),
          m_version(_v),
          m_doctype(html_doctype_string(_v))
    {}

    /**
     * @brief Constructs a document over a storage document already built.
     *
     * @param[in] _doc  the storage document, taken over.
     * @param[in] _v    the version.
     */
    explicit
    DHtmlDocument(
        document_type&&    _doc,
        html::DHtmlVersion _v = html::DHtmlVersion::html5
    )
        : base_type(),
          m_version(_v),
          m_doctype(html_doctype_string(_v))
    {
        // the base holds the storage document by value: move the
        // given one into it
        this->backend_document() = std::move(_doc);
    }

    /// version / doctype accessors

    /**
     * @brief Gives the HTML or XHTML version the document targets.
     *
     * @return the version.
     */
    enum DHtmlVersion html_version() const
    {
        return m_version;
    }

    /**
     * @brief Sets the version, and the DOCTYPE to match it.
     *
     * @param[in] _v  the version.
     */
    void set_html_version(
        enum DHtmlVersion _v
    )
    {
        m_version = _v;
        m_doctype = html_doctype_string(_v);

        return;
    }

    /**
     * @brief Gives the DOCTYPE written at the top of the document.
     *
     * @return the declaration.
     */
    const DXmlString& doctype() const
    {
        return m_doctype;
    }

    /**
     * @brief Gives the DOCTYPE, as doctype() does.
     *
     * @return the declaration.
     */
    const DXmlString& get_doctype() const
    {
        return m_doctype;
    }

    /**
     * @brief Overrides the DOCTYPE, and sets the version to custom so the
     *        override holds when the document is written again.
     *
     * @param[in] _doctype  the declaration.
     */
    void set_doctype(
        const DXmlString& _doctype
    )
    {
        m_doctype = _doctype;
        m_version = html::DHtmlVersion::custom;

        return;
    }

    /// head / body / title shortcuts

    /**
     * @brief Gives a facade over the document's <head>.
     *
     * @return the facade; empty where there is no <head>.
     */
    element_facade head_element() const
    {
        node_type* root = const_cast<node_type*>(
            this->root_element_node());
        if (root == D_NULLPTR)
        {
            return element_facade();
        }

        for (std::size_t i = 0; i < root->children.size(); ++i)
        {
            node_type* c = root->children[i].get();
            if ( (c != D_NULLPTR) &&
                 (c->name == tags::head) )
            {
                return element_facade(c);
            }
        }

        return element_facade();
    }

    /**
     * @brief Gives a facade over the document's <body>.
     *
     * @return the facade; empty where there is no <body>.
     */
    element_facade body_element() const
    {
        node_type* root = const_cast<node_type*>(
            this->root_element_node());
        if (root == D_NULLPTR)
        {
            return element_facade();
        }

        for (std::size_t i = 0; i < root->children.size(); ++i)
        {
            node_type* c = root->children[i].get();
            if ( (c != D_NULLPTR) &&
                 (c->name == tags::body) )
            {
                return element_facade(c);
            }
        }

        return element_facade();
    }

    /**
     * @brief Gives the text of the <title> in <head>.
     *
     * @return the title, or the empty string where there is none.
     */
    DXmlString title() const
    {
        element_facade  head = this->head_element();
        if (!head.valid())
        {
            return DXmlString();
        }

        node_type*  head_node = head.backend_handle();
        for (std::size_t i = 0; i < head_node->children.size(); ++i)
        {
            node_type*  c = head_node->children[i].get();
            if ( (c != D_NULLPTR) &&
                 (c->name == tags::title) )
            {
                return c->text;
            }
        }

        return DXmlString();
    }

    /**
     * @brief Sets the document's <title>, making <head> and <title> where they
     *        are missing.
     *
     * @param[in] _title  the title.
     */
    void set_title(
        const DXmlString& _title
    )
    {
        node_type*  root = const_cast<node_type*>(
            this->root_element_node());
        if (root == D_NULLPTR)
        {
            return;
        }

        // locate or create <head>.
        node_type*  head_node = D_NULLPTR;
        for (std::size_t i = 0; i < root->children.size(); ++i)
        {
            node_type* c = root->children[i].get();
            if ( (c != D_NULLPTR) &&
                 (c->name == tags::head) )
            {
                head_node = c;
                break;
            }
        }

        if (head_node == D_NULLPTR)
        {
            std::unique_ptr<node_type> nh(new node_type);
            nh->kind   = ::djinterp::DXmlNodeKind::element;
            nh->name   = tags::head;
            nh->parent = root;
            head_node  = nh.get();
            root->children.insert(root->children.begin(),
                                  std::move(nh));
        }

        // locate or create <title>.
        node_type*  title_node = D_NULLPTR;
        for (std::size_t i = 0; i < head_node->children.size(); ++i)
        {
            node_type* c = head_node->children[i].get();
            if ( (c != D_NULLPTR) &&
                 (c->name == tags::title) )
            {
                title_node = c;
                break;
            }
        }

        if (title_node == D_NULLPTR)
        {
            std::unique_ptr<node_type> nt(new node_type);
            nt->kind   = ::djinterp::DXmlNodeKind::element;
            nt->name   = tags::title;
            nt->parent = head_node;
            title_node = nt.get();
            head_node->children.push_back(std::move(nt));
        }

        title_node->text = _title;

        return;
    }

    /// HTML emission

    /**
     * @brief Serialises the document under HTML's rules: the DOCTYPE first,
     *        void elements as `<br>` or `<br/>` as the version says, raw-text
     *        elements unescaped.
     *
     * @param[in,out] _out  the stream.
     * @return true, always.
     */
    bool write(
        std::ostream& _out
    ) const
    {
        const bool  xhtml = is_xhtml_version(m_version);

        if (!m_doctype.empty())
        {
            _out << m_doctype << '\n';
        }

        const node_type*    root = this->root_element_node();
        if (root != D_NULLPTR)
        {
            internal::html_emit_node_helper(_out,
                                            *root,
                                            xhtml,
                                            0,
                                            D_HTML_DEFAULT_INDENT);
        }

        return true;
    }

    /**
     * @brief Serialises the document to a string.
     *
     * @return the HTML.
     */
    DXmlString write() const
    {
        std::ostringstream  oss;
        this->write(oss);

        return oss.str();
    }

protected:
    /**
     * @brief Gives the document's root backend node: for the bundled backend,
     *        the payload of the storage document's unique_ptr<DDefaultNode>.
     *
     * @note A specialisation for a third-party backend overrides this in a
     *       partial specialisation.
     *
     * @return the node.
     */
    const node_type* root_element_node() const
    {
        const document_type& d = this->backend_document();

        return d.root.get();
    }

private:
    // m_version
    //   field: target HTML / XHTML version.
    enum DHtmlVersion   m_version;

    // m_doctype
    //   field: cached DOCTYPE declaration string.
    DXmlString        m_doctype;
};


//==============================================================================
// 5.  FREE HELPERS / FACTORIES
//==============================================================================

/**
 * @brief Makes an HTML5 document, an <html> root with <head> and <body>, and a
 *        <title> in <head> if a title is given.
 *
 * @tparam    Backend  the document's backend.
 * @param[in] _title   the title; empty for none.
 * @return the document.
 */
template<typename Backend>
inline
DHtmlDocument<Backend>
make_html5_document(
    const DXmlString& _title = DXmlString()
)
{
    DHtmlDocument<Backend>     doc(DHtmlVersion::html5);

    // The default ctor leaves the underlying storage document with
    // a null root; bootstrap a skeleton via the backend factory.
    using doc_t = typename Backend::document_type;
    doc_t skeleton = Backend::make_html_document();
    doc = DHtmlDocument<Backend>(std::move(skeleton),
                                 DHtmlVersion::html5);

    if (!_title.empty())
    {
        doc.set_title(_title);
    }

    return doc;
}

/**
 * @brief Makes an XHTML document for a variant, built as make_html5_document
 *        builds, with the variant's DOCTYPE and emission.
 *
 * @tparam    Backend  the document's backend.
 * @param[in] _v       the XHTML variant.
 * @param[in] _title   the title; empty for none.
 * @return the document.
 */
template<typename Backend>
inline
DHtmlDocument<Backend>
make_xhtml_document(
    DHtmlVersion      _v = DHtmlVersion::xhtml1_strict,
    const DXmlString& _title = DXmlString()
)
{
    using doc_t = typename Backend::document_type;
    doc_t skeleton = Backend::make_html_document();
    DHtmlDocument<Backend>     doc(std::move(skeleton),
                                   _v);
    if (!_title.empty())
    {
        doc.set_title(_title);
    }

    return doc;
}

/**
 * @brief Makes a free div element.
 *
 * @note Like every factory below, it gives the element in a handle,
 *       DHtmlDetached, which frees it unless an element adopts it through
 *       DHtmlElement::adopt; get() gives its facade, to build under it first.
 *
 * @tparam    Backend  the document's backend.
 * @param[in] _id      its id; empty for none.
 * @param[in] _class   its class; empty for none.
 * @return the handle.
 */
template<typename Backend>
inline
DHtmlDetached<Backend>
make_div(
    const DXmlString& _id = DXmlString(),
    const DXmlString& _class = DXmlString()
)
{
    using node_t = typename Backend::node_type;
    DHtmlDetached<Backend> made = DHtmlDetached<Backend>::make();
    node_t*                n    = made.backend_handle();
    n->kind   = ::djinterp::DXmlNodeKind::element;
    n->name   = tags::div_;

    DHtmlElement<Backend>  e = made.get();
    if (!_id.empty())
    {
        e.set_id(_id);
    }

    if (!_class.empty())
    {
        e.add_class(_class);
    }

    return made;
}

/**
 * @brief Makes a free span element.
 *
 * @tparam    Backend  the document's backend.
 * @param[in] _text    its text.
 * @param[in] _class   its class; empty for none.
 * @return the handle.
 */
template<typename Backend>
inline
DHtmlDetached<Backend>
make_span(
    const DXmlString& _text = DXmlString(),
    const DXmlString& _class = DXmlString()
)
{
    using node_t = typename Backend::node_type;
    DHtmlDetached<Backend> made = DHtmlDetached<Backend>::make();
    node_t*                n    = made.backend_handle();
    n->kind   = ::djinterp::DXmlNodeKind::element;
    n->name   = tags::span_;
    n->text   = _text;

    DHtmlElement<Backend>  e = made.get();
    if (!_class.empty())
    {
        e.add_class(_class);
    }

    return made;
}

/**
 * @brief Makes a free anchor, an a element.
 *
 * @tparam    Backend  the document's backend.
 * @param[in] _href    its href.
 * @param[in] _text    its text.
 * @return the handle.
 */
template<typename Backend>
inline
DHtmlDetached<Backend>
make_anchor(
    const DXmlString& _href,
    const DXmlString& _text
)
{
    using node_t = typename Backend::node_type;
    DHtmlDetached<Backend> made = DHtmlDetached<Backend>::make();
    node_t*                n    = made.backend_handle();
    n->kind   = ::djinterp::DXmlNodeKind::element;
    n->name   = tags::a;
    n->text   = _text;

    DHtmlElement<Backend>  e = made.get();
    e.set_attribute(attrs::href,
                    _href);

    return made;
}

/**
 * @brief Makes a free <img>, a void element.
 *
 * @tparam    Backend  the document's backend.
 * @param[in] _src     its src.
 * @param[in] _alt     its alt text; empty for none.
 * @return the handle.
 */
template<typename Backend>
inline
DHtmlDetached<Backend>
make_image(
    const DXmlString& _src,
    const DXmlString& _alt = DXmlString()
)
{
    using node_t = typename Backend::node_type;
    DHtmlDetached<Backend> made = DHtmlDetached<Backend>::make();
    node_t*                n    = made.backend_handle();
    n->kind   = ::djinterp::DXmlNodeKind::element;
    n->name   = tags::img;

    DHtmlElement<Backend>  e = made.get();
    e.set_attribute(attrs::src,
                    _src);
    if (!_alt.empty())
    {
        e.set_attribute(attrs::alt,
                        _alt);
    }

    return made;
}

/**
 * @brief Makes a free <p>.
 *
 * @tparam    Backend  the document's backend.
 * @param[in] _text    its text.
 * @return the handle.
 */
template<typename Backend>
inline
DHtmlDetached<Backend>
make_paragraph(
    const DXmlString& _text = DXmlString()
)
{
    using node_t = typename Backend::node_type;
    DHtmlDetached<Backend> made = DHtmlDetached<Backend>::make();
    node_t*                n    = made.backend_handle();
    n->kind   = ::djinterp::DXmlNodeKind::element;
    n->name   = tags::p;
    n->text   = _text;

    return made;
}

/**
 * @brief Makes a free heading, an h1 to h6 element.
 *
 * @tparam    Backend  the document's backend.
 * @param[in] _level   the level, 1 to 6; any other gives h1.
 * @param[in] _text    its text.
 * @return the handle.
 */
template<typename Backend>
inline
DHtmlDetached<Backend>
make_heading(
    int               _level,
    const DXmlString& _text = DXmlString()
)
{
    const char* tag = (_level == 2) ? tags::h2
                    : (_level == 3) ? tags::h3
                    : (_level == 4) ? tags::h4
                    : (_level == 5) ? tags::h5
                    : (_level == 6) ? tags::h6
                    :                 tags::h1;

    using node_t = typename Backend::node_type;
    DHtmlDetached<Backend> made = DHtmlDetached<Backend>::make();
    node_t*                n    = made.backend_handle();
    n->kind   = ::djinterp::DXmlNodeKind::element;
    n->name   = tag;
    n->text   = _text;

    return made;
}

/**
 * @brief Makes a free element of a kind, with no children, attributes or text,
 *        for builders that walk the kinds.
 *
 * @tparam    Backend  the document's backend.
 * @param[in] _kind    the kind.
 * @return the handle.
 */
template<typename Backend>
inline
DHtmlDetached<Backend>
make_element_by_kind(
    DHtmlElementKind _kind
)
{
    using node_t = typename Backend::node_type;
    DHtmlDetached<Backend> made = DHtmlDetached<Backend>::make();
    node_t*                n    = made.backend_handle();
    n->kind   = ::djinterp::DXmlNodeKind::element;
    n->name   = name_from_html_kind(_kind);

    return made;
}

NS_END  // html
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_TEXT_HTML_TEMPLATE_HPP
