/*******************************************************************************
* djinterp [utility]                                        document_dialect.hpp
*
* The join between the format selector and the dialect set: given a
* `DDocumentFormat`, hand back the DDocumentRenderer that realises it, together
* with the one thing the abstract interface cannot expose - how to get the bytes
* back out. This is what turns "the configuration asked for html" into a
* renderer a template can stream into, without every call site growing its own
* switch over the format enum.
*
*   Why a wrapper and not a bare unique_ptr. `DDocumentRenderer` is a write-only
* semantic sink: it has no `str()`, deliberately, because a PDF back end has no
* string to give and a streaming back end may have written its bytes away
* already. The concrete string dialects all do have one, so DDocumentDialect
* carries the accessor alongside the renderer - bound at construction, when the
* concrete type is still known. A caller gets one movable value that answers
* both "where do I render?" and "what came out?".
*
*   What is served. text -> plain, markdown -> markdown, xml / html -> markup
* with the matching escape policy. `pdf` is not served here and returns an
* invalid dialect on purpose: pdf_document_renderer pulls in the whole pdf.hpp
* tree, and this header is included by text-only builds that must not pay for
* it. A PDF-capable caller checks `format_is_binary(fmt)` first and constructs
* pdf_document_renderer itself - the same opt-in split document_renderer.hpp and
* pdf_document_renderer.hpp already keep. `tex` and `wiki` are unserved until a
* renderer for them exists.
*
*   Always check valid(). An unserved format yields a dialect whose valid() is
* false; renderer() on it would have nothing to return, so the accessor family
* is documented as callable only after the check. This mirrors
* make_print_policy's std::nullopt rather than inventing a second failure idiom.
*
*   Portability. C++11 baseline (matches the renderers it selects between).
* Move-only, since it owns the renderer.
*
* HOW TO USE
* ----------
*   Ask for a format's dialect, check it, render into it, and take the bytes; or
* let render_to_string do all of it:
*
*     DDocumentDialect d = make_document_dialect(DDocumentFormat::html);
*
*     if (d.valid())
*     {
*         table.render(d.renderer());
*         std::string html = d.str();
*     }
*     std::string md = render_to_string(DDocumentFormat::markdown, table);
*
* OPTIONS
* -------
*   The format, a value at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/util/document/templates/document_dialect.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.23
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE DIALECT (DDocumentDialect)
    ------------------------------
2.  MAKING ONE (make_document_dialect)
    ----------------------------------
3.  RENDERING TO A STRING (render_to_string)
    ----------------------------------------
*/

#ifndef DJINTERP_UTIL_DOCUMENT_TEMPLATES_DOCUMENT_DIALECT_HPP
#define DJINTERP_UTIL_DOCUMENT_TEMPLATES_DOCUMENT_DIALECT_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <functional>  // std::function
#include <memory>      // std::unique_ptr
#include <string>      // std::string
#include <utility>     // std::move
// djinterp
#include "../../../djinterp.hpp"             // framework root
#include "../document_format.hpp"            // DDocumentFormat, format_is_*
#include "./document_renderer.hpp"           // DDocumentRenderer,
                                             // DPlainDocumentRenderer
#include "./markdown_document_renderer.hpp"  // DMarkdownDocumentRenderer
#include "./markup_document_renderer.hpp"    // xml_ / DHtmlDocumentRenderer


NS_DJINTERP


//==============================================================================
// 1.  THE DIALECT (DDocumentDialect)
//==============================================================================

// DDocumentDialect
//   class: an owned DDocumentRenderer plus the accessors its concrete type
// provides - the value make_document_dialect hands back.  Move-only; the
// renderer lives on the heap, so the bound accessors stay valid across a move.
//
// Usage:
//   DDocumentDialect _d = make_document_dialect(DDocumentFormat::html);
//
//   if (_d.valid())
//   {
//       _table.render(_d.renderer());
//
//       const std::string& _bytes = _d.str();
//   }
class DDocumentDialect
{
public:
    // public type aliases

    using renderer_type = DDocumentRenderer;
    using str_fn        = std::function<const std::string&()>;
    using clear_fn      = std::function<void()>;

    // construction

    /**
     * @brief Constructs the invalid dialect, what a format not served here
     *        gives.
     */
    DDocumentDialect()
        : m_renderer(),
          m_str(),
          m_clear(),
          m_format(DDocumentFormat::text)
    {}

    /**
     * @brief Constructs a dialect that owns a renderer and the accessors bound
     *        to it: what make_document_dialect builds, open to a caller wiring
     *        a renderer of its own.
     *
     * @param[in] _renderer  the renderer, taken over.
     * @param[in] _str       what gives the bytes rendered so far.
     * @param[in] _clear     what discards them.
     * @param[in] _format    the format the renderer realises.
     */
    DDocumentDialect(
        std::unique_ptr<DDocumentRenderer> _renderer,
        str_fn                             _str,
        clear_fn                           _clear,
        DDocumentFormat                    _format
    )
        : m_renderer(std::move(_renderer)),
          m_str(std::move(_str)),
          m_clear(std::move(_clear)),
          m_format(_format)
    {}

    // queries

    /**
     * @brief Tells whether a renderer was made; the accessors below may be
     *        called only when it was.
     *
     * @return false for a format not served.
     */
    D_NODISCARD
    bool valid() const D_NOEXCEPT
    {
        return (m_renderer != D_NULLPTR);
    }

    /**
     * @brief Gives the format this dialect realises.
     *
     * @return the format.
     */
    D_NODISCARD
    DDocumentFormat format() const D_NOEXCEPT
    {
        return m_format;
    }

    // access

    /**
     * @brief Gives the owned renderer, to stream a template into; valid() must
     *        be true.
     *
     * @return the renderer.
     */
    D_NODISCARD
    DDocumentRenderer& renderer()
    {
        return *m_renderer;
    }

    /**
     * @brief Gives the owned renderer, read-only; valid() must be true.
     *
     * @return the renderer.
     */
    D_NODISCARD
    const DDocumentRenderer& renderer() const
    {
        return *m_renderer;
    }

    /**
     * @brief Gives the bytes rendered so far; valid() must be true.
     *
     * @return the bytes.
     */
    D_NODISCARD
    const std::string& str() const
    {
        return m_str();
    }

    /**
     * @brief Discards what has been rendered, keeping the renderer; does
     *        nothing on an invalid dialect, so it needs no guard.
     */
    void clear()
    {
        if (m_clear)
        {
            m_clear();
        }

        return;
    }

private:
    std::unique_ptr<DDocumentRenderer> m_renderer;
    str_fn                             m_str;
    clear_fn                           m_clear;
    DDocumentFormat                    m_format;
};


//==============================================================================
// 2.  MAKING ONE (make_document_dialect)
//==============================================================================

NS_INTERNAL

/**
 * @brief Wraps a new concrete renderer as a dialect, binding str() and clear()
 *        while its type is known.
 *
 * @note The pointer the accessors capture stays valid when the owning
 *       unique_ptr moves, as the renderer is on the heap and never moves.
 *
 * @tparam    Renderer  the concrete renderer's type.
 * @param[in] _format   the format it realises.
 * @return the dialect.
 */
template<typename Renderer>
D_NODISCARD inline
DDocumentDialect
bind_dialect_helper(
    DDocumentFormat _format
)
{
    std::unique_ptr<Renderer> _owned(new Renderer());
    Renderer*                 _raw = _owned.get();

    return DDocumentDialect(
               std::unique_ptr<DDocumentRenderer>(_owned.release()),
               [_raw]() -> const std::string&
               {
                   return _raw->str();
               },
               [_raw]() -> void
               {
                   _raw->clear();
               },
               _format);
}

NS_END  // internal

/**
 * @brief Makes the renderer that realises a format, or an invalid dialect for a
 *        format not served here: pdf, which is opt-in as the header's note
 *        says, and tex and wiki, not yet written.
 *
 * @param[in] _format  the format.
 * @return the dialect; check valid() before using it.
 */
D_NODISCARD inline
DDocumentDialect
make_document_dialect(
    DDocumentFormat _format
)
{
    switch (_format)
    {
        case DDocumentFormat::markdown:
        {
            return internal::bind_dialect_helper<
                       DMarkdownDocumentRenderer>(_format);
        }

        case DDocumentFormat::xml:
        {
            return internal::bind_dialect_helper<
                       DXmlDocumentRenderer>(_format);
        }

        case DDocumentFormat::html:
        {
            return internal::bind_dialect_helper<
                       DHtmlDocumentRenderer>(_format);
        }

        // pdf - served by pdf_document_renderer, which this header must not
        // pull in; tex / wiki - no renderer written yet.
        case DDocumentFormat::pdf:
        case DDocumentFormat::tex:
        case DDocumentFormat::wiki:
        {
            return DDocumentDialect();
        }

        case DDocumentFormat::text:
        {
            return internal::bind_dialect_helper<
                       DPlainDocumentRenderer>(_format);
        }
    }

    return internal::bind_dialect_helper<DPlainDocumentRenderer>(
               DDocumentFormat::text);
}


//==============================================================================
// 3.  RENDERING TO A STRING (render_to_string)
//==============================================================================

/**
 * @brief Renders any document template in any served dialect as a whole
 *        document: each template's own to_string(), which is fixed to the plain
 *        renderer, made general.
 *
 * @note The frame is opened and closed around the template, so the result
 *       stands alone: that is what gives an HTML dialect its shell and an XML
 *       one its declaration and root. A caller streaming several templates into
 *       one document drives the dialect itself, with begin_document and
 *       end_document once around the set.
 *
 * @tparam    Template   any type with `render(DDocumentRenderer&) const`:
 *                       DTitlePage, DDocumentTable, a caller's own.
 * @param[in] _format    the format.
 * @param[in] _template  the template.
 * @param[in] _frame     the document's hints.
 * @return the document; empty for a format not served, so a caller that does
 *         not branch gets nothing rather than undefined behaviour.
 */
template<typename Template>
D_NODISCARD inline
std::string
render_to_string(
    DDocumentFormat       _format,
    const Template&       _template,
    const DDocAttributes& _frame = DDocAttributes()
)
{
    DDocumentDialect _dialect = make_document_dialect(_format);

    // an unserved format renders to nothing, not to a wrong dialect
    if (!_dialect.valid())
    {
        return std::string();
    }

    _dialect.renderer().begin_document(_frame);

    _template.render(_dialect.renderer());

    _dialect.renderer().end_document();

    return _dialect.str();
}

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_UTIL_DOCUMENT_TEMPLATES_DOCUMENT_DIALECT_HPP
