/*******************************************************************************
* djinterp [utility]                                                document.hpp
*
* A fluent facade over the build side (`DDocumentWriter`) and the print side
* (`DDocumentPrinter`): one object you build a tree into and then serialise,
* with the format carried as a policy. The façade adds ergonomics only - it runs
* once, before the serialisation loop - so it costs nothing per element.
*   One façade, both expressibilities. `DDocument<Policy>` is generic over the
* policy, so the same façade serves both selection modes:
*     compile-time   using DXmlDocument  = DDocument<DXmlPrintPolicy>;
*                    using DHtmlDocument = DDocument<DHtmlPrintPolicy>;
*       - the policy is a type, fully inlined, zero cost.
*     runtime        DDocument<DBoxedPrintPolicy> doc( html_policy() );
*       - the policy is a value chosen at runtime (XML vs HTML from a
*         config string, say), dispatched through `DBoxedPrintPolicy`.
*   Building the tree is identical either way; the format lives entirely in the
* policy at serialisation time.
*
*   Every destination says whether the document arrived. to_stream and to_file
* write through an output stream (cpp/util/output), which keeps the first
* failure - a file that would not open, a std::ostream gone bad, a full disk -
* and each returns true only when every byte reached its destination; to_file
* also counts the final flush and close, as fclose does. to_stream takes a
* std::ostream or any DOutputStream.
*
*   Requires C++17 (the writer and printer layers it composes are C++17);
* self-suppresses below it.
*
* HOW TO USE
* ----------
*   Build into a document, then serialise it:
*
*     DXmlDocument doc;
*
*     doc.root("report").append_child("item").text("first");
*     std::string out = doc.to_string();
*     bool        ok  = doc.to_file("report.xml");
*
* OPTIONS
* -------
*   The policy, a type or a boxed value chosen at run time; pretty and indent,
* at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/util/document/document.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.18
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DOCUMENT FACADE
    ---------------
    1.  The facade
         1.  DDocument
         2.  DXmlDocument
*/

#ifndef DJINTERP_UTIL_DOCUMENT_HPP
#define DJINTERP_UTIL_DOCUMENT_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <ostream>  // std::ostream
#include <string>   // std::string
// djinterp
#include "../../djinterp.hpp"           // framework root
#include "../../text/printer.hpp"       // DDocumentPrinter, render,
                                        // policies, the sinks
#include "../output/output_stream.hpp"  // DOutputStream
#include "./document_writer.hpp"        // DDocumentWriter, cursor

#if D_ENV_LANG_IS_CPP17_OR_HIGHER


NS_DJINTERP


//==============================================================================
// 1.  DOCUMENT FACADE
//==============================================================================

// 1.1    The facade
//------------------------------------------------------------------------------
// 1.1.1
// DDocument
//   class: build-and-serialise in one handle. Build the tree through
// `root(...)` and cursors exactly as with `DDocumentWriter`; configure
// rendering fluently (`pretty`, `indent`, `set_options`); then emit with
// `to_string` / `to_stream` / `to_file`. The policy is held as a member, so
// `DDocument<some_concrete_policy>` is a compile-time choice and
// `DDocument<DBoxedPrintPolicy>` (constructed with a runtime policy value) is
// a runtime choice.
template<typename Policy = DXmlPrintPolicy>
class DDocument
{
public:
    // document ()
    //   constructor: default - available when `Policy` is default-
    // constructible (the compile-time / concrete-policy case).
    DDocument() = default;

    /**
     * @brief Constructs a document with an escape policy's value: required for
     *        a boxed, run-time policy, which has no default.
     *
     * @param[in] _policy  the policy.
     */
    explicit
    DDocument(
        Policy _policy
    )
        : m_policy(static_cast<Policy&&>(_policy))
    {}

    // build

    /**
     * @brief Creates the root element; called once.
     *
     * @param[in] _name  the root's name.
     * @return a cursor at the root.
     */
    DCursor root(
        DXmlString _name
    )
    {
        return m_writer.root(static_cast<DXmlString&&>(_name));
    }

    /**
     * @brief Gives a cursor at a node by a stable index saved earlier.
     *
     * @param[in] _index  the node's index.
     * @return the cursor.
     */
    D_NODISCARD
    DCursor at(
        dj_index _index
    )
    {
        return m_writer.at(_index);
    }

    // configure (fluent)

    /**
     * @brief Sets whether the document prints with line breaks and indentation.
     *
     * @param[in] _pretty  true to print it pretty.
     * @return this document, for chaining.
     */
    DDocument& pretty(
        bool _pretty
    )
    {
        m_options.pretty = _pretty;

        return *this;
    }

    /**
     * @brief Sets one level's indentation, for pretty printing.
     *
     * @param[in] _indent  the indentation.
     * @return this document, for chaining.
     */
    DDocument& indent(
        DXmlString _indent
    )
    {
        m_options.indent = static_cast<DXmlString&&>(_indent);

        return *this;
    }

    /**
     * @brief Sets every print option at once.
     *
     * @param[in] _options  the options.
     * @return this document, for chaining.
     */
    DDocument& set_options(
        DPrintOptions _options
    )
    {
        m_options = static_cast<DPrintOptions&&>(_options);

        return *this;
    }

    // serialise

    /**
     * @brief Renders the document to a fresh string.
     *
     * @return the text.
     */
    D_NODISCARD
    DXmlString to_string() const
    {
        return render(m_writer.document(),
                      m_policy,
                      m_options);
    }

    /**
     * @brief Renders the document into a std::ostream.
     *
     * @param[in,out] _stream  the stream.
     * @return true if every byte reached it; false for a stream gone bad, or
     *         one that throws.
     */
    bool to_stream(
        std::ostream& _stream
    ) const
    {
        DDocumentPrinter<DStreamSink, Policy> _printer(DStreamSink(_stream),
                                                       m_options,
                                                       m_policy);
        _printer.print(m_writer.document());

        return _printer.sink().ok();
    }

    /**
     * @brief Renders the document into an output stream: the console, a file, a
     *        dj_string, a caller's array, several at once.
     *
     * @param[in,out] _stream  the stream, which keeps why it fell short.
     * @return true while the stream is healthy.
     */
    bool to_stream(
        DOutputStream& _stream
    ) const
    {
        DDocumentPrinter<DOutputStreamSink, Policy> _printer(
            DOutputStreamSink(_stream),
            m_options,
            m_policy);
        _printer.print(m_writer.document());

        return _stream.is_valid();
    }

    /**
     * @brief Renders the document into a file, in binary mode, verbatim.
     *
     * @param[in] _path  the file's path.
     * @return true only if the file opened, every byte was written, and it
     *         closed.
     */
    bool to_file(
        const std::string& _path
    ) const
    {
        DOutputStream _file;

        (void)_file.open_file(_path.c_str());

        const bool written = to_stream(_file);

        return ( (_file.close()) &&
                 (written) );
    }

    // access

    /**
     * @brief Gives the writer that holds the document's nodes.
     *
     * @return the writer.
     */
    D_NODISCARD
    const DDocumentWriter& writer() const
    {
        return m_writer;
    }

    /**
     * @brief Gives the print options.
     *
     * @return the options.
     */
    D_NODISCARD
    const DPrintOptions& options() const
    {
        return m_options;
    }

private:
    DDocumentWriter m_writer;
    DPrintOptions   m_options;
    Policy          m_policy;
};

// 1.1.2
// DXmlDocument
//   type: the fluent façade fixed to XML serialisation (compile-time policy).
using DXmlDocument = DDocument<DXmlPrintPolicy>;

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER

#endif  // floor, for now


#endif  // DJINTERP_UTIL_DOCUMENT_HPP
