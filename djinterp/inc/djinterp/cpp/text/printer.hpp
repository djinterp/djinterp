/*******************************************************************************
* djinterp [text]                                                    printer.hpp
*
* Common, protocol-generic pretty-printer for document node trees.
*   The printer walks any type that satisfies the XML node protocol detected in
* `xml.hpp` (a name accessor plus an iterable child accessor) and emits a
* serialised, optionally indented form to a caller-supplied sink. It is "common"
* in the sense the previous design notes intended: the parts that do not vary by
* format - tree traversal, indentation, the output destination, and the
* rendering options - live here once, while the parts that do vary by format -
* escaping rules and the empty-element convention - are supplied by a `Policy`
* (default `DXmlPrintPolicy`).
*
*   Generic over the node protocol. The printer never names a concrete node
* class. Every read goes through the structural traits: `name()` or
* `get_name()`, `children()` or `get_children()`, `attributes()` or
* `get_attributes()`, `text()` or `get_text()`, `kind()` or `node_type()`. A
* type produced by our own `xml_template.hpp`, by pugixml, by libxml++, or by a
* hand-rolled struct prints identically as long as it exposes the protocol.
* Dispatch between the two naming conventions is resolved at compile time with
* `if constexpr`, so there is no runtime cost and no virtual indirection.
*
*   Destination. The sink is a template parameter whose only requirement is to
* be callable as `sink(const char*, std::size_t)`. writer.hpp provides three -
* `DStringSink` (append into an `DXmlString`), `DStreamSink` (write into a
* `std::ostream`) and `DOutputStreamSink` (write into any output stream) - so
* file, console, string, and in-memory buffer destinations are all just
* different sinks, not different printers. Any callable with that signature
* (including a functional-style consumer) works directly.
*   Those three write through an output stream (cpp/util/output), which keeps a
* failed write: a sink returns nothing, so its ok() is where a failure shows.
* `DFilePrinter` writes through one it opens, and its print(), close() and
* print_document_to_file() report whether the whole document reached the file.
*
* HOW TO USE
* ----------
*   Render a node tree to a string, a sink or a file; a policy chooses the
* format. A DDocumentWriter's document() is such a tree:
*
*     DDocumentWriter w;
*     w.root("report").append_child("item").text("first");
*
*     std::string xml  = node_to_string(w.document());
*     std::string html = render(w.document(), html_policy());
*     print_document_to_file("out.xml", w.document());
*
*   DDocumentPrinter<Sink, Policy> does the same as an object kept for several
* documents.
*
* OPTIONS
* -------
*   The policy: a type at compile time, or a value boxed by box_policy
* (DBoxedPrintPolicy) at run time. The DPrintOptions (indent, newline, pretty),
* at each call.
*   Rendering options are a small typed struct (`DPrintOptions`: indent string,
* newline, pretty flag) rather than a type-erased key/value bag, because the
* printer's own knobs are fixed and benefit from being checked and inlined. A
* dynamic option set (DKvPair / option_set) can populate a `DPrintOptions` at
* the boundary if open-ended configuration is wanted.
*   Requires C++17 (`if constexpr`); self-suppresses below it.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* path:      /inc/djinterp/cpp/text/printer.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.18
*                                                            revised: 2026.12.15
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PRINT OPTIONS
    -------------
2.  OUTPUT SINKS
    ------------
3.  PROTOCOL ACCESS (internal)
    --------------------------
4.  PRINT POLICY
    ------------
5.  DOCUMENT PRINTER
    ----------------
6.  CONVENIENCE FUNCTIONS
    ---------------------
7.  FILE PRINTER
    ------------
*/

#ifndef DJINTERP_TEXT_PRINTER_HPP
#define DJINTERP_TEXT_PRINTER_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <memory>       // std::shared_ptr: DBoxedPrintPolicy
#include <ostream>      // std::ostream
#include <string>       // std::string, std::char_traits
#include <type_traits>  // std::enable_if, std::is_same
// djinterp
#include "../djinterp.hpp"                   // framework root
#include "./writer.hpp"                      // the sinks: DStringSink,
                                             // DStreamSink, DOutputStreamSink
#include "./xml/xml.hpp"                     // node protocol traits,
                                             // DXmlNodeKind
#include "../util/output/output_stream.hpp"  // DOutputStream: DFilePrinter


// `if constexpr` is the spine of the accessor dispatch; below C++17 this
// module contributes nothing rather than failing to compile.
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

NS_DJINTERP


//==============================================================================
// 1.  PRINT OPTIONS
//==============================================================================

// DPrintOptions
//   struct: the format-agnostic rendering knobs. `indent` is the string
// emitted once per nesting level, `newline` is the line terminator, and
// `pretty` gates both - when false the document is emitted compactly on a
// single line and `indent` / `newline` are ignored.
struct DPrintOptions
{
    DXmlString indent;     // per-level indent string
    DXmlString   newline;    // line terminator
    bool         pretty;     // indent + line breaks when true

    /**
     * @brief Constructs the default options: a two-space indent, LF line
     *        endings, pretty printing on.
     */
    DPrintOptions()
        : indent(D_XML_DEFAULT_INDENT),
          newline("\n"),
          pretty(true)
    {}
};


//==============================================================================
// 2.  OUTPUT SINKS
//==============================================================================

//   The output sinks (`DStringSink`, `DStreamSink`, `DOutputStreamSink`) live
// in `writer.hpp` - the generic IO foundation this header includes - because
// a sink is an IO concept, not a printing-a-document concept. They remain in
// the `djinterp` namespace, so existing references (e.g. in `node_to_string`
// below) are unchanged. Any callable `(const char*, std::size_t)` is equally
// a valid sink; each of the three keeps a failed write in its stream, read
// with ok().


//==============================================================================
// 3.  PROTOCOL ACCESS (internal)
//==============================================================================

//   These helpers read the node protocol uniformly, hiding the short-form
// vs getter-form naming split behind compile-time dispatch. Each is valid
// only when the corresponding accessor exists; callers guard with the same
// traits (or with the node-level contract enforced by DDocumentPrinter).

NS_INTERNAL

    /**
     * @brief Turns whatever an accessor returns, a string, a string_view, a
     *        const char* or a reference to one, into an owned DXmlString for
     *        emission or escaping.
     *
     * @tparam    Source   the accessor's result type.
     * @param[in] _source  the value.
     * @return the string.
     */
    template<typename Source>
    inline
    DXmlString
    to_string_value(
        const Source& _source
    )
    {
        return DXmlString(_source);
    }

    /**
     * @brief Reads a node's name, through name() or get_name().
     *
     * @tparam    Node   the node's type.
     * @param[in] _node  the node.
     * @return the name.
     */
    template<typename Node>
    inline
    DXmlString
    read_name(
        const Node& _node
    )
    {
        if constexpr (xml::has_name_method<Node>::value)
        {
            return to_string_value(_node.name());
        }
        else
        {
            return to_string_value(_node.get_name());
        }
    }

    /**
     * @brief Reads a node's text content, through text() or get_text().
     *
     * @tparam    Node   the node's type.
     * @param[in] _node  the node.
     * @return the text.
     */
    template<typename Node>
    inline
    DXmlString
    read_text(
        const Node& _node
    )
    {
        if constexpr (xml::has_text_method<Node>::value)
        {
            return to_string_value(_node.text());
        }
        else
        {
            return to_string_value(_node.get_text());
        }
    }

    /**
     * @brief Reads a node's kind, through kind() or node_type(), as a
     *        DXmlNodeKind.
     *
     * @note A backend whose discriminator is an enum of its own is taken to be
     *       numerically compatible with DXmlNodeKind.
     *
     * @tparam    Node   the node's type.
     * @param[in] _node  the node.
     * @return the kind.
     */
    template<typename Node>
    inline
    DXmlNodeKind
    read_kind(
        const Node& _node
    )
    {
        if constexpr (xml::has_kind_method<Node>::value)
        {
            return static_cast<DXmlNodeKind>(_node.kind());
        }
        else
        {
            return static_cast<DXmlNodeKind>(_node.node_type());
        }
    }

    /**
     * @brief Reads a node's attribute range, through attributes() or
     *        get_attributes().
     *
     * @tparam    Node   the node's type.
     * @param[in] _node  the node.
     * @return the range.
     */
    template<typename Node>
    inline
    decltype(auto)
    read_attributes(
        const Node& _node
    )
    {
        if constexpr (xml::has_attributes_method<Node>::value)
        {
            return _node.attributes();
        }
        else
        {
            return _node.get_attributes();
        }
    }

    /**
     * @brief Reads a node's child range, through children() or get_children().
     *
     * @tparam    Node   the node's type.
     * @param[in] _node  the node.
     * @return the range.
     */
    template<typename Node>
    inline
    decltype(auto)
    read_children(
        const Node& _node
    )
    {
        if constexpr (xml::has_children_method<Node>::value)
        {
            return _node.children();
        }
        else
        {
            return _node.get_children();
        }
    }

    /**
     * @brief Reads an attribute's name, through name() or get_name().
     *
     * @tparam    Attribute   the attribute's type.
     * @param[in] _attribute  the attribute.
     * @return the name.
     */
    template<typename Attribute>
    inline
    DXmlString
    read_attribute_name(
        const Attribute& _attribute
    )
    {
        if constexpr (xml::has_name_method<Attribute>::value)
        {
            return to_string_value(_attribute.name());
        }
        else
        {
            return to_string_value(_attribute.get_name());
        }
    }

    /**
     * @brief Reads an attribute's value, through value() or get_value().
     *
     * @tparam    Attribute   the attribute's type.
     * @param[in] _attribute  the attribute.
     * @return the value.
     */
    template<typename Attribute>
    inline
    DXmlString
    read_attribute_value(
        const Attribute& _attribute
    )
    {
        if constexpr (xml::has_value_method<Attribute>::value)
        {
            return to_string_value(_attribute.value());
        }
        else
        {
            return to_string_value(_attribute.get_value());
        }
    }

NS_END  // internal


//==============================================================================
// 4.  PRINT POLICY
//==============================================================================

// DElementForm
//   enum: how an element is closed - the one place markup dialects diverge.
//     paired       <name>...</name>   (or <name></name> when empty)
//     self_closing <name/>            (XML empty elements)
//     voidlike     <name>             (HTML void elements: no content, no
//                                       closing tag, and no trailing slash)
// A policy returns one of these from `form_of`; the printer renders to match.
enum class DElementForm
{
    paired,
    self_closing,
    voidlike
};

//   A PRINT POLICY supplies the three things a markup dialect varies:
// `escape_text` and `escape_attribute` (string -> escaped string) and
// `form_of(name, is_empty) -> DElementForm`. Methods may be static or
// instance (they are called on an instance). A policy can be a TYPE chosen at
// compile time (zero cost, inlined) or, via `DBoxedPrintPolicy` below, a
// VALUE chosen at runtime - both satisfy the same contract and plug into the
// same `DDocumentPrinter`.

// DXmlPrintPolicy
//   struct: the default format policy - XML serialisation rules. Supplies
// text and attribute escaping and the empty-element convention. Methods
// are stateless and callable on an instance, so a custom policy may use
// either static or non-static members. Swap this parameter to retarget the
// printer at another markup dialect (e.g. an HTML policy with void-element
// rules).
struct DXmlPrintPolicy
{
    /**
     * @brief Escapes the three characters significant in XML character data: &,
     *        < and >.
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
     * @brief Says how an element closes: in XML an empty element self-closes,
     *        `<tag/>`, and any other is paired; the name does not matter.
     *
     * @param[in] _is_empty  true if the element has no content.
     * @return self_closing for an empty element, else paired.
     */
    static
    DElementForm form_of(
        const DXmlString& /*_name*/,
        bool              _is_empty
    )
    {
        return _is_empty ? DElementForm::self_closing
                         : DElementForm::paired;
    }
};

// DBoxedPrintPolicy
//   class: a type-erased print policy - the RUNTIME face of the contract.
// It holds any concrete policy behind a small interface and forwards
// `escape_text` / `escape_attribute` / `form_of` through it, so the format
// can be chosen as a value at runtime. Because it satisfies the same contract
// as a concrete policy, `DDocumentPrinter<Sink, DBoxedPrintPolicy>` and
// `render` accept it unchanged - the only difference from a compile-time
// policy is one indirection per call. Uses the same shared concept/model
// erasure as `DBoxedConsumer` / `DBoxedAccumulator`.
class DBoxedPrintPolicy
{
public:
    /**
     * @brief Constructs a boxed policy around any concrete policy, for a format
     *        chosen at run time.
     *
     * @tparam    Policy   the concrete policy's type, not DBoxedPrintPolicy
     *                     itself.
     * @param[in] _policy  the policy.
     */
    template<typename Policy,
             typename = typename std::enable_if<
                 !std::is_same<clean_t<Policy>,
                               DBoxedPrintPolicy>::value>::type>
    DBoxedPrintPolicy(
        Policy _policy
    )
        : m_self(std::make_shared<model_t<clean_t<Policy>>>(
              static_cast<Policy&&>(_policy)))
    {
        return;
    }

    /**
     * @brief Escapes character data, as the boxed policy does.
     *
     * @param[in] _in  the text.
     * @return the escaped text.
     */
    D_NODISCARD
    DXmlString escape_text(
        const DXmlString& _in
    ) const
    {
        return m_self->escape_text(_in);
    }

    /**
     * @brief Escapes an attribute's value, as the boxed policy does.
     *
     * @param[in] _in  the text.
     * @return the escaped text.
     */
    D_NODISCARD
    DXmlString escape_attribute(
        const DXmlString& _in
    ) const
    {
        return m_self->escape_attribute(_in);
    }

    /**
     * @brief Says how an element closes, as the boxed policy does.
     *
     * @param[in] _name      the element's name.
     * @param[in] _is_empty  true if the element has no content.
     * @return the form.
     */
    D_NODISCARD
    DElementForm form_of(
        const DXmlString& _name,
        bool              _is_empty
    ) const
    {
        return m_self->form_of(_name,
                               _is_empty);
    }

private:
    // concept_t - the erased policy interface.
    struct concept_t
    {
        virtual
        ~concept_t() = default;

        /**
         * @brief Escapes character data; each model forwards to its policy.
         *
         * @return the escaped text.
         */
        virtual
        DXmlString escape_text(
            const DXmlString&
        ) const = 0;

        /**
         * @brief Escapes an attribute's value; each model forwards to its
         *        policy.
         *
         * @return the escaped text.
         */
        virtual
        DXmlString escape_attribute(
            const DXmlString&
        ) const = 0;

        /**
         * @brief Says how an element closes; each model forwards to its policy.
         *
         * @return the form.
         */
        virtual
        DElementForm form_of(
            const DXmlString&,
            bool
        ) const = 0;
    };

    // model_t - a concrete policy wearing the interface.
    template<typename Policy>
    struct model_t final : concept_t
    {
        /**
         * @brief Constructs a model around a concrete policy.
         *
         * @param[in] _policy  the policy.
         */
        explicit
        model_t(
            Policy _policy
        )
            : m_policy(static_cast<Policy&&>(_policy))
        {}

        /**
         * @brief Escapes character data through the policy.
         *
         * @param[in] _in  the text.
         * @return the escaped text.
         */
        DXmlString escape_text(
            const DXmlString& _in
        ) const D_OVERRIDE
        {
            return m_policy.escape_text(_in);
        }

        /**
         * @brief Escapes an attribute's value through the policy.
         *
         * @param[in] _in  the text.
         * @return the escaped text.
         */
        DXmlString escape_attribute(
            const DXmlString& _in
        ) const D_OVERRIDE
        {
            return m_policy.escape_attribute(_in);
        }

        /**
         * @brief Says how an element closes, through the policy.
         *
         * @param[in] _name      the element's name.
         * @param[in] _is_empty  true if the element has no content.
         * @return the form.
         */
        DElementForm form_of(
            const DXmlString& _name,
            bool              _is_empty
        ) const D_OVERRIDE
        {
            return m_policy.form_of(_name,
                                    _is_empty);
        }

        Policy m_policy;
    };

    std::shared_ptr<const concept_t> m_self;
};

/**
 * @brief Wraps any concrete policy as a DBoxedPrintPolicy.
 *
 * @tparam    Policy   the policy's type.
 * @param[in] _policy  the policy.
 * @return the boxed policy.
 */
template<typename Policy>
D_NODISCARD inline
DBoxedPrintPolicy
box_policy(
    Policy _policy
)
{
    return DBoxedPrintPolicy(static_cast<Policy&&>(_policy));
}

/**
 * @brief Gives the XML policy as a value for run time.
 *
 * @return the boxed policy.
 */
D_NODISCARD inline
DBoxedPrintPolicy
xml_policy()
{
    return DBoxedPrintPolicy(DXmlPrintPolicy{});
}


//==============================================================================
// 5.  DOCUMENT PRINTER
//==============================================================================

// DDocumentPrinter
//   class: the protocol-generic printer. `Sink` is any callable
// `(const char*, std::size_t)`; `Policy` supplies the format-specific
// escaping and empty-element rules. Construct with a sink (and optionally
// options and a policy), then call `print` / `operator()` with any node
// that satisfies the node protocol.
template<typename Sink,
         typename Policy = DXmlPrintPolicy>
class DDocumentPrinter
{
public:
    using sink_type   = Sink;
    using policy_type = Policy;

    /**
     * @brief Constructs a printer around a sink, with the default options and
     *        policy.
     *
     * @param[in] _sink  the sink.
     */
    explicit
    DDocumentPrinter(
        Sink _sink
    )
        : m_sink(static_cast<Sink&&>(_sink))
        , m_options()
        , m_policy()
    {}

    /**
     * @brief Constructs a printer around a sink and rendering options.
     *
     * @param[in] _sink     the sink.
     * @param[in] _options  the options.
     */
    DDocumentPrinter(
        Sink          _sink,
        DPrintOptions _options
    )
        : m_sink(static_cast<Sink&&>(_sink))
        , m_options(static_cast<DPrintOptions&&>(_options))
        , m_policy()
    {}

    /**
     * @brief Constructs a printer around a sink, rendering options and a
     *        policy.
     *
     * @param[in] _sink     the sink.
     * @param[in] _options  the options.
     * @param[in] _policy   the policy.
     */
    DDocumentPrinter(
        Sink          _sink,
        DPrintOptions _options,
        Policy        _policy
    )
        : m_sink(static_cast<Sink&&>(_sink))
        , m_options(static_cast<DPrintOptions&&>(_options))
        , m_policy(static_cast<Policy&&>(_policy))
    {}

    /**
     * @brief Serialises a node and its subtree to the sink.
     *
     * @tparam    Node   any type that meets the node protocol.
     * @param[in] _node  the node.
     */
    template<typename Node>
    void print(
        const Node& _node
    )
    {
        D_STATIC_ASSERT(
            xml::is_xml_node<Node>::value,
            "DDocumentPrinter::print requires a type satisfying the XML node "
            "protocol (a name accessor and child traversal).");
        D_STATIC_ASSERT(( (xml::has_children_method<Node>::value) ||
                          (xml::has_get_children_method<Node>::value) ),
                        "DDocumentPrinter::print requires an iterable child "
                        "accessor (children() or get_children()).");

        m_print(_node,
                0);

        return;
    }

    /**
     * @brief Prints a node: the printer's call face.
     *
     * @tparam    Node   any type that meets the node protocol.
     * @param[in] _node  the node.
     */
    template<typename Node>
    void operator()(
        const Node& _node
    )
    {
        print(_node);

        return;
    }

    /**
     * @brief Gives the sink, to ask after printing whether every byte arrived;
     *        the sinks in writer.hpp answer with ok().
     *
     * @return the sink.
     */
    D_NODISCARD
    const Sink& sink() const
    {
        return m_sink;
    }

    /**
     * @brief Gives the rendering options, to change for reuse.
     *
     * @return the options.
     */
    D_NODISCARD
    DPrintOptions& options()
    {
        return m_options;
    }

private:
    /**
     * @brief Writes a NUL-terminated literal to the sink.
     *
     * @param[in] _literal  the literal.
     */
    void m_put(
        const char* _literal
    )
    {
        m_sink(_literal,
               std::char_traits<char>::length(_literal));

        return;
    }

    /**
     * @brief Writes a string to the sink.
     *
     * @param[in] _string  the string.
     */
    void m_put(
        const DXmlString& _string
    )
    {
        m_sink(_string.data(),
               _string.size());

        return;
    }

    /**
     * @brief Writes a depth's indentation, when printing pretty.
     *
     * @param[in] _depth  the depth.
     */
    void m_indent(
        DXmlSize _depth
    )
    {
        if (!m_options.pretty)
        {
            return;
        }

        for (DXmlSize _i = 0; _i < _depth; ++_i)
        {
            m_put(m_options.indent);
        }

        return;
    }

    /**
     * @brief Writes the line terminator, when printing pretty.
     */
    void m_newline()
    {
        if (m_options.pretty)
        {
            m_put(m_options.newline);
        }

        return;
    }

    /**
     * @brief Serialises a node by its kind: text, a comment, a CDATA section,
     *        or else an element.
     *
     * @tparam    Node    the node's type.
     * @param[in] _node   the node.
     * @param[in] _depth  its depth.
     */
    template<typename Node>
    void m_print(
        const Node& _node,
        DXmlSize    _depth
    )
    {
        const DXmlNodeKind _kind = m_kind_of(_node);

        switch (_kind)
        {
            case DXmlNodeKind::text:
            {
                m_indent(_depth);
                if constexpr ( (xml::has_text_method<Node>::value) ||
                               (xml::has_get_text_method<Node>::value) )
                {
                    m_put(m_policy.escape_text(internal::read_text(_node)));
                }

                m_newline();
                break;
            }

            case DXmlNodeKind::comment:
            {
                m_indent(_depth);
                m_put("<!--");
                if constexpr ( (xml::has_text_method<Node>::value) ||
                               (xml::has_get_text_method<Node>::value) )
                {
                    m_put(internal::read_text(_node));
                }

                m_put("-->");
                m_newline();
                break;
            }

            case DXmlNodeKind::cdata_section:
            {
                m_indent(_depth);
                m_put("<![CDATA[");
                if constexpr ( (xml::has_text_method<Node>::value) ||
                               (xml::has_get_text_method<Node>::value) )
                {
                    m_put(internal::read_text(_node));
                }

                m_put("]]>");
                m_newline();
                break;
            }

            case DXmlNodeKind::element:
            default:
            {
                m_print_element(_node,
                                _depth);
                break;
            }
        }

        return;
    }

    /**
     * @brief Serialises an element: the open tag and attributes, then a
     *        self-close, its text inline, or an indented block of children.
     *
     * @note Element children win over a text accessor: in mixed content the
     *       children are written and a node-level text member is dropped, the
     *       documented limitation of version 1. A void element, such as HTML's
     *       <br>, writes its open tag alone, and drops any children or text.
     *
     * @tparam    Node    the node's type.
     * @param[in] _node   the element.
     * @param[in] _depth  its depth.
     */
    template<typename Node>
    void m_print_element(
        const Node& _node,
        DXmlSize    _depth
    )
    {
        const DXmlString _name = internal::read_name(_node);

        m_indent(_depth);
        m_put("<");
        m_put(_name);
        m_print_attributes(_node);

        // resolve content: element children take precedence over a text
        // accessor (the mixed-content case emits children and drops a
        // node-level text member, which is the documented v1 limitation).
        auto&&     _children = internal::read_children(_node);
        const bool _has_children =
            ( m_begin(_children) != m_end(_children) );

        DXmlString   _text;
        bool         _has_text = false;
        if constexpr ( (xml::has_text_method<Node>::value) ||
                       (xml::has_get_text_method<Node>::value) )
        {
            if (!_has_children)
            {
                _text     = internal::read_text(_node);
                _has_text = !_text.empty();
            }
        }

        const bool         _empty = ( (!_has_children) &&
                                      (!_has_text) );
        const DElementForm _form  = m_policy.form_of(_name,
                                                     _empty);

        if (_form == DElementForm::voidlike)
        {
            // void element (HTML <br>, <img>, ...): open tag only - no
            // content and no closing tag. Any stray children/text are dropped.
            m_put(">");
            m_newline();

            return;
        }

        if (_empty)
        {
            if (_form == DElementForm::self_closing)
            {
                m_put("/>");
            }
            else
            {
                m_put("></");
                m_put(_name);
                m_put(">");
            }

            m_newline();

            return;
        }

        m_put(">");

        if (_has_children)
        {
            m_newline();
            for (auto _it = m_begin(_children);
                 _it != m_end(_children);
                 ++_it)
            {
                m_print(*_it,
                        _depth + 1);
            }

            m_indent(_depth);
            m_put("</");
            m_put(_name);
            m_put(">");
        }
        else
        {
            m_put(m_policy.escape_text(_text));
            m_put("</");
            m_put(_name);
            m_put(">");
        }

        m_newline();

        return;
    }

    /**
     * @brief Writes ` name="value"` for each attribute, where the node has an
     *        attribute container.
     *
     * @tparam    Node   the node's type.
     * @param[in] _node  the node.
     */
    template<typename Node>
    void m_print_attributes(
        const Node& _node
    )
    {
        if constexpr ( (xml::has_attributes_method<Node>::value) ||
                       (xml::has_get_attributes_method<Node>::value) )
        {
            auto&& _attributes = internal::read_attributes(_node);
            for (const auto& _attribute : _attributes)
            {
                using attribute_type = clean_t<decltype(_attribute)>;
                D_STATIC_ASSERT(
                    xml::is_xml_attribute<attribute_type>::value,
                    "DDocumentPrinter: the attribute type yielded by the node "
                    "must expose a name and a value accessor.");

                m_put(" ");
                m_put(internal::read_attribute_name(_attribute));
                m_put("=\"");
                m_put(m_policy.escape_attribute(
                    internal::read_attribute_value(_attribute)));
                m_put("\"");
            }
        }

        return;
    }

    /**
     * @brief Gives a node's kind; element where the node has no kind accessor,
     *        which the minimum protocol leaves out.
     *
     * @tparam    Node   the node's type.
     * @param[in] _node  the node.
     * @return the kind.
     */
    template<typename Node>
    static
    DXmlNodeKind m_kind_of(
        const Node& _node
    )
    {
        if constexpr ( (xml::has_kind_method<Node>::value) ||
                       (xml::has_get_kind_method<Node>::value) )
        {
            return internal::read_kind(_node);
        }
        else
        {
            return DXmlNodeKind::element;
        }
    }

    /**
     * @brief Begins a range through argument-dependent lookup, so any iterable
     *        range works, not only one with member begin().
     *
     * @tparam    Range   the range's type.
     * @param[in] _range  the range.
     * @return its first iterator.
     */
    template<typename Range>
    static
    auto m_begin(
        Range&& _range
    )
        -> decltype(std::begin(_range))
    {
        using std::begin;

        return begin(_range);
    }

    /**
     * @brief Ends a range through argument-dependent lookup.
     *
     * @tparam    Range   the range's type.
     * @param[in] _range  the range.
     * @return its end iterator.
     */
    template<typename Range>
    static
    auto m_end(
        Range&& _range
    )
        -> decltype(std::end(_range))
    {
        using std::end;

        return end(_range);
    }

    Sink          m_sink;
    DPrintOptions m_options;
    Policy        m_policy;
};


//==============================================================================
// 6.  CONVENIENCE FUNCTIONS
//==============================================================================

/**
 * @brief Prints a node to a sink with the default policy, through a printer
 *        made for the call.
 *
 * @tparam    Sink      the sink's type.
 * @tparam    Node      the node's type.
 * @param[in] _sink     the sink.
 * @param[in] _node     the node.
 * @param[in] _options  the options.
 */
template<typename Sink,
         typename Node>
inline
void
print_node(
    Sink          _sink,
    const Node&   _node,
    DPrintOptions _options = DPrintOptions()
)
{
    DDocumentPrinter<Sink> _printer(static_cast<Sink&&>(_sink),
                                    static_cast<DPrintOptions&&>(_options));
    _printer.print(_node);

    return;
}

/**
 * @brief Serialises a node to a fresh string, with the default policy.
 *
 * @tparam    Node      the node's type.
 * @param[in] _node     the node.
 * @param[in] _options  the options.
 * @return the text.
 */
template<typename Node>
D_NODISCARD inline
DXmlString
node_to_string(
    const Node&   _node,
    DPrintOptions _options = DPrintOptions()
)
{
    DXmlString _out;
    DDocumentPrinter<DStringSink> _printer(
                                      DStringSink(_out),
                                      static_cast<DPrintOptions&&>(_options));
    _printer.print(_node);

    return _out;
}

/**
 * @brief Serialises a node to a string with a policy: a concrete type, chosen
 *        at compile time at no cost, or a DBoxedPrintPolicy chosen at run time;
 *        one call serves both.
 *
 * @note This is where compile-time and run-time choices of format meet.
 *
 * @tparam    Node      the node's type.
 * @tparam    Policy    the policy's type.
 * @param[in] _node     the node.
 * @param[in] _policy   the policy.
 * @param[in] _options  the options.
 * @return the text.
 */
template<typename Node,
         typename Policy>
D_NODISCARD inline
DXmlString
render(
    const Node&   _node,
    Policy        _policy,
    DPrintOptions _options = DPrintOptions()
)
{
    DXmlString _out;
    DDocumentPrinter<DStringSink, Policy> _printer(
        DStringSink(_out),
        static_cast<DPrintOptions&&>(_options),
        static_cast<Policy&&>(_policy));
    _printer.print(_node);

    return _out;
}


//==============================================================================
// 7.  FILE PRINTER
//==============================================================================

// DFilePrinter
//   class: a byte sink targeting a file, with a convenience to print a whole
// document into it. As a sink it is text-agnostic - `operator()(const char*,
// std::size_t)` writes raw bytes - so it composes with anything that writes
// to a sink. `print(node)` serialises a document to the file via
// `DDocumentPrinter`. The file is opened in binary mode through an output
// stream (c/filesys underneath), which keeps the first failure - a file that
// would not open, a write that did not land - so good(), print() and close()
// all report it; close() also reports the last flush, as fclose does.
class DFilePrinter
{
public:
    /**
     * @brief Constructs a printer that writes to a file, opened here.
     *
     * @param[in] _path  the file's path.
     */
    explicit
    DFilePrinter(
        const std::string& _path
    ) D_NOEXCEPT
        : m_stream()
    {
        (void)m_stream.open_file(_path.c_str());
    }

    /**
     * @brief Writes raw bytes to the file: the sink's face.
     *
     * @param[in] _data  the bytes.
     * @param[in] _size  how many.
     */
    void operator()(
        const char* _data,
        std::size_t _size
    ) D_NOEXCEPT
    {
        (void)m_stream.write(_data,
                             _size);

        return;
    }

    /**
     * @brief Serialises a document, of any type that meets the node protocol,
     *        into the file.
     *
     * @tparam    Node      the node's type.
     * @param[in] _node     the document.
     * @param[in] _options  the options.
     * @return true while every byte so far has reached the file.
     */
    template<typename Node>
    bool print(
        const Node&   _node,
        DPrintOptions _options = DPrintOptions()
    )
    {
        DDocumentPrinter<DOutputStreamSink> _printer(
            DOutputStreamSink(m_stream),
            static_cast<DPrintOptions&&>(_options));
        _printer.print(_node);

        return m_stream.is_valid();
    }

    /**
     * @brief Tells whether the file opened and every write so far reached it.
     *
     * @return true if so.
     */
    D_NODISCARD
    bool good() const D_NOEXCEPT
    {
        return m_stream.is_valid();
    }

    /**
     * @brief Flushes and closes the file; the destructor closes it too,
     *        unreported.
     *
     * @return true only if nothing failed, the final flush included.
     */
    bool close() D_NOEXCEPT
    {
        return m_stream.close();
    }

    /**
     * @brief Gives the stream the printer writes through, for its status.
     *
     * @return the stream.
     */
    D_NODISCARD
    const DOutputStream& stream() const D_NOEXCEPT
    {
        return m_stream;
    }

private:
    DOutputStream m_stream;
};

/**
 * @brief Serialises a node to a file with the default policy, in one call.
 *
 * @tparam    Node      the node's type.
 * @param[in] _path     the file's path.
 * @param[in] _node     the node.
 * @param[in] _options  the options.
 * @return true only if the file opened, the whole document was written, and it
 *         closed cleanly.
 */
template<typename Node>
inline
bool
print_document_to_file(
    const std::string& _path,
    const Node&        _node,
    DPrintOptions      _options = DPrintOptions()
)
{
    DFilePrinter _printer(_path);

    const bool printed = _printer.print(_node,
                                        static_cast<DPrintOptions&&>(_options));

    return ( (_printer.close()) &&
             (printed) );
}

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER

#endif  // floor, for now

#endif  // DJINTERP_TEXT_PRINTER_HPP
