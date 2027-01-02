/*******************************************************************************
* djinterp [text]                                               xml_template.hpp
*
* Templated, library-agnostic XML attribute / node / document types.
*   Each user-facing class is parameterised over a `Backend` type that provides
* the concrete underlying representation. A default in-memory backend
* (`DXmlDefaultBackend`) is supplied here; adapters for libxml++, pugixml,
* tinyxml2, and other libraries live in their own headers and specialise the
* template.
*
*   Design:
*     - `DXmlAttribute` is backend-agnostic and held by value: name +
*       value, both `DXmlString`. Trivially copyable, no library
*       coupling at the leaf.
*     - `DXmlNode<Backend>` wraps a backend handle and exposes the
*       standard structural protocol (name, kind, attributes, children,
*       text). Methods are thin pass-throughs to the backend; non-method
*       functionality (find_child, set_attribute, etc.) is provided by
*       free helper functions.
*     - `DXmlDocument<Backend>` owns the backend's document handle and
*       exposes the prolog (version, encoding, standalone) plus parse,
*       write, and save.
*     - The default backend uses std::vector for attributes and
*       std::vector<std::unique_ptr<...>> for children, giving stable
*       tree ownership without bringing in any library.
*
*   Adapter point. To bind libxml++ (or any other library) into this template:
*     1. Define a `xmlpp_backend` struct whose nested
*        `node_type` / `attribute_type` / `document_type` are the
*        library's native types (xmlpp::Element, xmlpp::Attribute,
*        xmlpp::Document).
*     2. Tag it with `using backend_tag = DXmlLibxmlppBackendTag;`.
*     3. Write a specialisation `DXmlNode<xmlpp_backend>` that
*        forwards to the library's API. The structural traits in
*        `xml_template_traits.hpp` will detect it automatically.
*
* HOW TO USE
* ----------
*   Make a document, build its tree, and write it:
*
*     auto doc  = xml::make_default_document("config");
*     auto item = doc.root_element().add_child("item");
*
*     item.set_attribute("id", "1");
*     item.set_text("first");
*     std::string out = doc.write();
*
*   save() writes it to a file. The default backend does not parse: parse()
* returns false, and a library backend reads.
*
* OPTIONS
* -------
*   The version, encoding and standalone flag of the prolog, set at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++20 <--> C++26
* path:      /inc/djinterp/cpp/text/xml/xml_template.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.08
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  XML ATTRIBUTE
    -------------
2.  DEFAULT BACKEND
    ---------------
3.  TEMPLATED NODE
    --------------
4.  TEMPLATED DOCUMENT
    ------------------
5.  FREE FUNCTIONS
    --------------
*/

#ifndef DJINTERP_TEXT_XML_TEMPLATE_HPP
#define DJINTERP_TEXT_XML_TEMPLATE_HPP 1

// FLOOR, FOR NOW: below C++20 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP20_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <memory>   // std::unique_ptr
#include <string>   // std::string
#include <utility>  // std::move
#include <vector>   // std::vector
// djinterp
#include "../../djinterp.hpp"  // framework root
#include "./xml_escape.hpp"    // xml_escape_append
#include "./xml.hpp"           // DXmlString, DXmlSize, DXmlNodeKind,
                               // DXmlStandalone, the backend tags


NS_DJINTERP

// The tree lives in djinterp::xml, beside its traits, as HTML's lives in
// djinterp::html; the vocabulary it uses (DXmlString, the enumerations, the
// backend tags) stays in djinterp.
NS_XML

// forward declarations
template<typename Backend>
class DXmlNode;
template<typename Backend>
class DXmlDocument;


//==============================================================================
// 1.  XML ATTRIBUTE
//==============================================================================

// DXmlAttribute
//   struct: backend-agnostic name/value pair representing a single
// XML attribute. Held by value; copyable and movable; trivially
// destructible. Backends that need a richer attribute (namespace,
// prefix, parent pointer) may carry their own type and be detected
// via `is_xml_attribute`.
struct DXmlAttribute
{
    DXmlString name;
    DXmlString value;

    /**
     * @brief Constructs an attribute with an empty name and value.
     */
    D_CONSTEXPR
    DXmlAttribute()
        : name(),
          value()
    {}

    /**
     * @brief Constructs an attribute from a name and a value.
     *
     * @param[in] _name   the name.
     * @param[in] _value  the value.
     */
    DXmlAttribute(
        const DXmlString& _name,
        const DXmlString& _value
    )
        : name(_name),
          value(_value)
    {}

    /**
     * @brief Compares two attributes by name and value.
     *
     * @param[in] _other  the other attribute.
     * @return true if both match.
     */
    bool operator==(
        const DXmlAttribute& _other
    ) const
    {
        return ( (name  == _other.name) &&
                 (value == _other.value) );
    }
};


//==============================================================================
// 2.  DEFAULT BACKEND
//==============================================================================

NS_INTERNAL

    /**
     * @brief Whether an encoding's name is UTF-8's, in letters of either case.
     *
     * @param[in] _name  the name, as a prolog has it.
     * @return whether it is.
     */
    inline
    bool
    xml_encoding_is_utf8(
        const DXmlString& _name
    )
    {
        static const char lower[] = "utf-8";
        static const char upper[] = "UTF-8";

        // no other name is as long and as near
        if (_name.size() != (sizeof(lower) - 1))
        {
            return false;
        }

        for (std::size_t at = 0; at < _name.size(); ++at)
        {
            if ( (_name[at] != lower[at]) &&
                 (_name[at] != upper[at]) )
            {
                return false;
            }
        }

        return true;
    }

    // DDefaultNode
    //   struct: internal in-memory node used by the default
    // backend. Owns its attributes by value and its children by
    // unique_ptr to keep tree-shaped ownership cycle-free.
    struct DDefaultNode
    {
        DXmlNodeKind                               kind;
        DXmlString                                 name;
        DXmlString                                 text;
        std::vector<DXmlAttribute>                 attributes;
        std::vector<std::unique_ptr<DDefaultNode>> children;
        DDefaultNode*                              parent;

        /**
         * @brief Constructs an element with an empty name and no parent.
         */
        DDefaultNode()
            : kind(DXmlNodeKind::element),
              name(),
              text(),
              attributes(),
              children(),
              parent(D_NULLPTR)
        {}

        /**
         * @brief Constructs a node of a kind and name, with no parent.
         *
         * @param[in] _kind  its kind.
         * @param[in] _name  its name.
         */
        DDefaultNode(
            DXmlNodeKind      _kind,
            const DXmlString& _name
        )
            : kind(_kind),
              name(_name),
              text(),
              attributes(),
              children(),
              parent(D_NULLPTR)
        {}
    };

    // DDefaultDocument
    //   struct: internal in-memory document used by the default
    // backend. Owns the root node and carries the prolog fields.
    struct DDefaultDocument
    {
        std::unique_ptr<DDefaultNode> root;
        DXmlString                    version;
        DXmlString                    encoding;
        DXmlStandalone                standalone;

        /**
         * @brief Constructs an empty document, with no root and the default
         *        prolog: version "1.0", encoding "UTF-8", standalone
         *        unspecified.
         */
        DDefaultDocument()
            : root(),
              version(D_XML_DEFAULT_VERSION),
              encoding(D_XML_DEFAULT_ENCODING),
              standalone(DXmlStandalone::unspecified)
        {}
    };

NS_END  // internal

// DXmlDefaultBackend
//   struct: bundled in-memory backend. Satisfies `is_xml_backend`
// (carries `backend_tag`) and `is_xml_backend_complete` (exposes
// every nested type alias and `make_document`).
struct DXmlDefaultBackend
{
    using backend_tag    = DXmlDefaultBackendTag;
    using node_type      = internal::DDefaultNode;
    using attribute_type = DXmlAttribute;
    using document_type  = internal::DDefaultDocument;

    /**
     * @brief Makes an empty default-backend document.
     *
     * @return the document.
     */
    static
    document_type make_document()
    {
        return document_type();
    }
};


//==============================================================================
// 3.  TEMPLATED NODE
//==============================================================================

// DXmlNode
//   class: templated facade over a backend node handle. The
// primary template targets the default backend's `DDefaultNode`;
// adapters for other libraries should specialise this template
// for their own backend type. Methods are kept structurally
// compatible with the trait detection in
// `xml_template_traits.hpp`.
template<typename Backend>
class DXmlNode
{
public:
    using backend_type   = Backend;
    using node_type      = typename Backend::node_type;
    using attribute_type = typename Backend::attribute_type;
    using size_type      = DXmlSize;

    /**
     * @brief Constructs an empty facade, over no node.
     */
    DXmlNode()
        : m_node(D_NULLPTR)
    {}

    /**
     * @brief Constructs a facade over a backend node, which it does not own:
     *        the document does.
     *
     * @param[in] _node  the node.
     */
    explicit
    DXmlNode(
        node_type* _node
    )
        : m_node(_node)
    {}

    /**
     * @brief Gives the backend node, for adapter code that drops down to the
     *        native API.
     *
     * @return the node.
     */
    node_type* backend_handle() const
    {
        return m_node;
    }

    /**
     * @brief Tells whether the facade is over a node.
     *
     * @return true if it is.
     */
    bool valid() const
    {
        return (m_node != D_NULLPTR);
    }

    // accessors

    /**
     * @brief Gives the node's name: an element's, an attribute's or a
     *        processing instruction's target.
     *
     * @return the name; empty for a kind with none, such as text or a comment.
     */
    const DXmlString& name() const
    {
        return m_node->name;
    }

    /**
     * @brief Gives the node's kind.
     *
     * @return the kind.
     */
    DXmlNodeKind kind() const
    {
        return m_node->kind;
    }

    /**
     * @brief Gives the node's own text; collect_text gathers the text of a
     *        whole subtree.
     *
     * @return the text.
     */
    const DXmlString& text() const
    {
        return m_node->text;
    }

    /**
     * @brief Gives the node's attributes, for range-for.
     *
     * @return the attributes.
     */
    const std::vector<attribute_type>& attributes() const
    {
        return m_node->attributes;
    }

    /**
     * @brief Counts the node's attributes.
     *
     * @return how many.
     */
    size_type attribute_count() const
    {
        return m_node->attributes.size();
    }

    /**
     * @brief Counts the node's direct children.
     *
     * @return how many.
     */
    size_type child_count() const
    {
        return m_node->children.size();
    }

    /**
     * @brief Gives a facade over the node's parent.
     *
     * @return the facade; empty for the root.
     */
    DXmlNode parent() const
    {
        return DXmlNode(m_node->parent);
    }

    // attribute lookup / mutation

    /**
     * @brief Finds an attribute by name.
     *
     * @param[in] _name  the name.
     * @return the attribute, or nullptr where it is absent.
     */
    const attribute_type* find_attribute(
        const DXmlString& _name
    ) const
    {
        for (const attribute_type& a : m_node->attributes)
        {
            if (a.name == _name)
            {
                return &a;
            }
        }

        return D_NULLPTR;
    }

    /**
     * @brief Sets an attribute, or replaces its value.
     *
     * @param[in] _name   the name.
     * @param[in] _value  the value.
     * @return true if the attribute was added; false if one was overwritten.
     */
    bool set_attribute(
        const DXmlString& _name,
        const DXmlString& _value
    )
    {
        for (attribute_type& a : m_node->attributes)
        {
            if (a.name == _name)
            {
                a.value = _value;

                return false;
            }
        }

        m_node->attributes.push_back(
            attribute_type(_name,
                           _value));

        return true;
    }

    /**
     * @brief Removes an attribute by name.
     *
     * @param[in] _name  the name.
     * @return true if one was removed.
     */
    bool remove_attribute(
        const DXmlString& _name
    )
    {
        for (auto it  = m_node->attributes.begin();
             it      != m_node->attributes.end();
             ++it)
        {
            if (it->name == _name)
            {
                m_node->attributes.erase(it);

                return true;
            }
        }

        return false;
    }

    // child traversal / mutation

    /**
     * @brief Gives a facade over the first child.
     *
     * @return the facade; empty where there are no children.
     */
    DXmlNode first_child() const
    {
        if (m_node->children.empty())
        {
            return DXmlNode();
        }

        return DXmlNode(m_node->children.front().get());
    }

    /**
     * @brief Finds the first child with a name.
     *
     * @param[in] _name  the name.
     * @return a facade over it, or an empty one where there is none.
     */
    DXmlNode find_child(
        const DXmlString& _name
    ) const
    {
        for (const std::unique_ptr<node_type>& c : m_node->children)
        {
            if (c->name == _name)
            {
                return DXmlNode(c.get());
            }
        }

        return DXmlNode();
    }

    /**
     * @brief Appends a new element child.
     *
     * @param[in] _name  its name.
     * @return a facade over it.
     */
    DXmlNode add_child(
        const DXmlString& _name
    )
    {
        std::unique_ptr<node_type> child(
            new node_type(DXmlNodeKind::element,
                          _name));
        child->parent = m_node;

        node_type* raw = child.get();
        m_node->children.push_back(std::move(child));

        return DXmlNode(raw);
    }

    /**
     * @brief Removes the first child with a name.
     *
     * @param[in] _name  the name.
     * @return true if one was removed.
     */
    bool remove_child(
        const DXmlString& _name
    )
    {
        for (auto it  = m_node->children.begin();
             it      != m_node->children.end();
             ++it)
        {
            if ((*it)->name == _name)
            {
                m_node->children.erase(it);

                return true;
            }
        }

        return false;
    }

    /**
     * @brief Replaces the node's own text.
     *
     * @param[in] _text  the text.
     */
    void set_text(
        const DXmlString& _text
    )
    {
        m_node->text = _text;

        return;
    }

private:
    node_type* m_node;
};


//==============================================================================
// 4.  TEMPLATED DOCUMENT
//==============================================================================

// DXmlDocument
//   class: templated facade over a backend document. Owns the
// backend's document instance by value and exposes the prolog
// plus parse / write / save. Adapters for other libraries should
// specialise this template for their own document type.
template<typename Backend>
class DXmlDocument
{
public:
    using backend_type   = Backend;
    using node_type      = typename Backend::node_type;
    using document_type  = typename Backend::document_type;
    using node_facade    = DXmlNode<Backend>;

    /**
     * @brief Constructs an empty document, through the backend's factory.
     */
    DXmlDocument()
        : m_doc(Backend::make_document())
    {}

    /**
     * @brief Constructs a document with a root element.
     *
     * @param[in] _root_name  the root's name.
     */
    explicit
    DXmlDocument(
        const DXmlString& _root_name
    )
        : m_doc(Backend::make_document())
    {
        m_doc.root.reset(new node_type(DXmlNodeKind::element,
                                       _root_name));
    }

    // prolog accessors

    /**
     * @brief Gives the XML version.
     *
     * @return the version.
     */
    const DXmlString& version() const
    {
        return m_doc.version;
    }

    /**
     * @brief Gives the encoding's name, such as "UTF-8".
     *
     * @return the name.
     */
    const DXmlString& encoding() const
    {
        return m_doc.encoding;
    }

    /**
     * @brief Gives the standalone declaration: yes, no, or unspecified.
     *
     * @return the value.
     */
    DXmlStandalone standalone() const
    {
        return m_doc.standalone;
    }

    /**
     * @brief Sets the XML version, in the prolog.
     *
     * @param[in] _v  the version.
     */
    void set_version(
        const DXmlString& _v
    )
    {
        m_doc.version = _v;

        return;
    }

    /**
     * @brief Sets the encoding's name, in the prolog.
     *
     * @param[in] _e  the name.
     */
    void set_encoding(
        const DXmlString& _e
    )
    {
        m_doc.encoding = _e;

        return;
    }

    /**
     * @brief Sets the standalone declaration, in the prolog.
     *
     * @param[in] _s  the value.
     */
    void set_standalone(
        DXmlStandalone _s
    )
    {
        m_doc.standalone = _s;

        return;
    }

    // root access

    /**
     * @brief Gives the backend's document itself, for facades over this
     *        template, DHtmlDocument among them, and for adapters that work on
     *        the storage directly: the counterpart of a node's backend_handle.
     *
     * @return the document.
     */
    const document_type& backend_document() const
    {
        return m_doc;
    }

    /**
     * @brief Gives the backend's document itself, to change.
     *
     * @return the document.
     */
    document_type& backend_document()
    {
        return m_doc;
    }

    /**
     * @brief Gives a facade over the root element.
     *
     * @return the facade; empty where no root is attached.
     */
    node_facade root_element() const
    {
        return node_facade(m_doc.root.get());
    }

    /**
     * @brief Gives a facade over the root element: the DOM's name for
     *        root_element.
     *
     * @return the facade.
     */
    node_facade document_element() const
    {
        return root_element();
    }

    /**
     * @brief Replaces the root with a new element.
     *
     * @param[in] _name  its name.
     * @return a facade over it.
     */
    node_facade set_root(
        const DXmlString& _name
    )
    {
        m_doc.root.reset(new node_type(DXmlNodeKind::element,
                                       _name));

        return root_element();
    }

    // I/O

    /**
     * @brief Takes in serialised XML; the default backend has no parser, which
     *        is an adapted library backend's job.
     *
     * @param[in] _xml  the XML.
     * @return false for the default backend, the document left as it was.
     */
    bool parse(
        const DXmlString& _xml
    )
    {
        // default backend: not a real parser. Subclass / specialise
        // this template, or use a libxml++/pugixml backend, to get
        // a complete implementation.
        (void)_xml;

        return false;
    }

    /**
     * @brief Serialises the document to a string: a minimal well-formed
     *        document, whose text and values a parser gives back as they are
     *        here.
     *
     * @note U+FFFD stands for what XML cannot hold: a control character but for
     *       a tab and a line's ends, U+FFFE, U+FFFF, and a byte that is not
     *       UTF-8. In a document whose encoding is another, a byte past ASCII
     *       is that encoding's, and is written as it is.
     * @note Names are written as they are; checking them is the caller's or a
     *       dialect's job. An adapter's specialisation defers to its library.
     *
     * @return the XML.
     */
    DXmlString write() const
    {
        const unsigned past_ascii =
            (internal::xml_encoding_is_utf8(m_doc.encoding))
                ? 0u
                : internal::xml_escape_bytes;
        DXmlString out;
        out.reserve(256);

        out += "<?xml version=\"";
        internal::xml_escape_append(out,
                                    m_doc.version,
                                    internal::xml_escape_value);
        out += "\" encoding=\"";
        internal::xml_escape_append(out,
                                    m_doc.encoding,
                                    internal::xml_escape_value);
        out += "\"";

        if (m_doc.standalone == DXmlStandalone::yes)
        {
            out += " standalone=\"yes\"";
        }
        else if (m_doc.standalone == DXmlStandalone::no)
        {
            out += " standalone=\"no\"";
        }

        out += "?>\n";

        if (m_doc.root)
        {
            m_write_node_recursive(out,
                                   *m_doc.root,
                                   0,
                                   past_ascii);
        }

        return out;
    }

    /**
     * @brief Serialises the document to a file; the default backend's is a
     *        stub, and an adapter's specialisation does the I/O.
     *
     * @param[in] _path  the file's path.
     * @return false for the default backend.
     */
    bool save(
        const DXmlString& _path
    ) const
    {
        // default backend: no I/O. Specialise for backends that
        // do real disk writes.
        (void)_path;

        return false;
    }

private:
    /**
     * @brief Writes a default-backend node and its subtree into a string, as
     *        elements indented by depth; an element with no children or text
     *        self-closes.
     *
     * @param[in,out] _out         the string.
     * @param[in]     _n           the node.
     * @param[in]     _depth       its depth.
     * @param[in]     _past_ascii  xml_escape_bytes where a byte past ASCII is
     *                             written as it is, else 0.
     */
    static
    void m_write_node_recursive(
        DXmlString&      _out,
        const node_type& _n,
        int              _depth,
        unsigned         _past_ascii
    )
    {
        // indent
        for (int i = 0; i < _depth; ++i)
        {
            _out += D_XML_DEFAULT_INDENT;
        }

        _out += "<";
        _out += _n.name;

        // attributes
        for (const DXmlAttribute& a : _n.attributes)
        {
            _out += " ";
            _out += a.name;
            _out += "=\"";
            internal::xml_escape_append(_out,
                                        a.value,
                                        internal::xml_escape_value |
                                            _past_ascii);
            _out += "\"";
        }

        // empty-element shorthand when no children and no text
        if ( (_n.children.empty()) &&
             (_n.text.empty()) )
        {
            _out += "/>\n";

            return;
        }

        _out += ">";

        if (!_n.text.empty())
        {
            internal::xml_escape_append(_out,
                                        _n.text,
                                        internal::xml_escape_text |
                                            _past_ascii);
        }

        if (!_n.children.empty())
        {
            _out += "\n";

            for (const std::unique_ptr<node_type>& c : _n.children)
            {
                m_write_node_recursive(_out,
                                       *c,
                                       _depth + 1,
                                       _past_ascii);
            }

            for (int i = 0; i < _depth; ++i)
            {
                _out += D_XML_DEFAULT_INDENT;
            }
        }

        _out += "</";
        _out += _n.name;
        _out += ">\n";

        return;
    }

    document_type m_doc;
};


//==============================================================================
// 5.  FREE FUNCTIONS
//==============================================================================

/**
 * @brief Makes an attribute.
 *
 * @param[in] _name   the name.
 * @param[in] _value  the value.
 * @return the attribute.
 */
inline
DXmlAttribute
make_attribute(
    const DXmlString& _name,
    const DXmlString& _value
)
{
    return DXmlAttribute(_name,
                         _value);
}

/**
 * @brief Makes a default-backend document, with a root element if one is named.
 *
 * @param[in] _root_name  the root's name; empty for none.
 * @return the document.
 */
inline
DXmlDocument<DXmlDefaultBackend>
make_default_document(
    const DXmlString& _root_name = DXmlString()
)
{
    if (_root_name.empty())
    {
        return DXmlDocument<DXmlDefaultBackend>();
    }

    return DXmlDocument<DXmlDefaultBackend>(_root_name);
}

/**
 * @brief Walks a path of element names, separated by '/', from a node: a
 *        minimal subset of XPath, enough for the usual traversals.
 *
 * @note Leading, trailing and repeated separators are ignored.
 *
 * @tparam    Backend  the document's backend.
 * @param[in] _start   the node to start from.
 * @param[in] _path    the path.
 * @return the node reached, or an empty facade where a step finds none.
 */
template<typename Backend>
inline
DXmlNode<Backend>
find_child_by_path(
    DXmlNode<Backend> _start,
    const DXmlString& _path
)
{
    DXmlNode<Backend> current = _start;
    DXmlSize          pos     = 0;

    while (pos < _path.size())
    {
        // skip leading separators
        while ( (pos < _path.size()) &&
                (_path[pos] == '/') )
        {
            ++pos;
        }

        if (pos >= _path.size())
        {
            break;
        }

        // find next segment
        DXmlSize next = _path.find('/',
                                   pos);

        if (next == DXmlString::npos)
        {
            next = _path.size();
        }

        DXmlString segment = _path.substr(pos,
                                          next - pos);

        if (!current.valid())
        {
            return DXmlNode<Backend>();
        }

        current = current.find_child(segment);
        pos     = next;
    }

    return current;
}

NS_END  // xml

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_TEXT_XML_TEMPLATE_HPP
