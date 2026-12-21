/*******************************************************************************
* djinterp [utility]                                            pdf_document.hpp
*
* The PDF document facade: DPdfDocument, which draws through a backend in PDF
* user space.
*   It opens and closes a document, adds pages, draws text, lines, rectangles,
* paths and images, and saves. It owns a built-in backend unless given one, so
* this header pulls in the whole module through pdf_builtin_backend.hpp.
*
* HOW TO USE
* ----------
*   Open, add a page, draw, close, save:
*
*     DPdfDocument doc;                       // built-in backend
*
*     doc.open();
*     doc.add_page(DPdfPageSize::letter());
*     doc.text(DPdfPoint(72, 720), "Hello", DPdfTextOptions());
*     doc.close();
*     doc.save("out.pdf");
*
* OPTIONS
* -------
*   The backend, given at construction; the compression and its level
* (set_compression, set_compression_level).
*
* CONFIGURATION
* -------------
*   D_CFG_PDF_COMPRESS (on by default) and D_CFG_PDF_COMPRESS_LEVEL (9), in
* config/cpp/util/pdf/cfg_pdf.h: whether page content is flate-compressed, and
* how hard, when a document does not say. D_CFG_PDF_COMPRESS_VIRTUAL (on):
* off, a document sets both on the built-in backend it owns by a direct call,
* and on a borrowed backend not at all.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/util/pdf/pdf_document.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.25
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DOCUMENT FACADE
    ---------------
*/

#ifndef DJINTERP_UTIL_PDF_DOCUMENT_HPP
#define DJINTERP_UTIL_PDF_DOCUMENT_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// std
#include <memory>  // std::unique_ptr
#include <string>  // std::string
#include <vector>  // std::vector
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// djinterp
#include "./pdf_builtin_backend.hpp"  // DBuiltinPdfBackend, rect, path


NS_DJINTERP


//==============================================================================
// 1.  DOCUMENT FACADE
//==============================================================================

// DPdfDocument
//   class: the agnostic document façade.  Holds a DPdfBackend
// (owning a built-in one by default, or borrowing a caller-supplied
// adapter) and exposes the common-subset drawing API in PDF user
// space.  Page state is tracked so add_page() closes the previous
// page automatically.
//
// Usage:
//   DPdfDocument doc;                       // built-in backend
//   doc.open();
//   doc.add_page(DPdfPageSize::letter());
//   doc.text(DPdfPoint(72, 720), "Hello", DPdfTextOptions());
//   doc.close();
//   doc.save("out.pdf");
//
//   // with a custom backend:
//   libharu_pdf_backend hb;                 // derives DPdfBackend
//   DPdfDocument doc2(hb);
class DPdfDocument
{
public:
    // construction

    /**
     * @brief Constructs a document that owns a built-in backend.
     */
    DPdfDocument()
        : m_owned(),
          m_backend(D_NULLPTR),
          m_builtin(new DBuiltinPdfBackend()),
          m_open(false),
          m_has_page(false)
    {
        m_owned.reset(m_builtin);
        m_backend = m_builtin;
    }

    /**
     * @brief Constructs a document that drives a caller's backend, such as a
     *        libHaru adapter.
     *
     * @param[in,out] _backend  the backend, borrowed; it must outlive the
     *                          document.
     */
    explicit
    DPdfDocument(
        DPdfBackend& _backend
    )
        : m_owned(),
          m_backend(&_backend),
          m_builtin(D_NULLPTR),
          m_open(false),
          m_has_page(false)
    {}

    // document lifecycle

    /**
     * @brief Begins the document; once open, a second call does nothing.
     */
    void open()
    {
        if (!m_open)
        {
            m_backend->begin_document();
            m_open     = true;
            m_has_page = false;
        }

        return;
    }

    /**
     * @brief Ends the document, after its last page; once closed, a second call
     *        does nothing.
     */
    void close()
    {
        if (m_open)
        {
            m_backend->end_document();
            m_open     = false;
            m_has_page = false;
        }

        return;
    }

    // page management

    /**
     * @brief Begins a new page, opening the document first if it is not, and
     *        ending any page before.
     *
     * @param[in] _size  the page size.
     */
    void add_page(
        const DPdfPageSize& _size = DPdfPageSize::letter()
    )
    {
        if (!m_open)
        {
            open();
        }

        if (m_has_page)
        {
            m_backend->end_page();
        }

        m_backend->begin_page(_size.size);
        m_has_page = true;

        return;
    }

    // drawing

    /**
     * @brief Draws a run of text in the options' font and colour.
     *
     * @note Alignment is the caller's at this layer; DPdfTemplate lays text
     *       out.
     *
     * @param[in] _at    where its baseline starts.
     * @param[in] _text  the text, in UTF-8.
     * @param[in] _opts  the text options.
     */
    void text(
        const DPdfPoint&       _at,
        const std::string&     _text,
        const DPdfTextOptions& _opts = DPdfTextOptions()
    )
    {
        m_backend->draw_text(_at,
                             _text,
                             _opts.font,
                             _opts.color);

        return;
    }

    /**
     * @brief Draws a straight line.
     *
     * @param[in] _from   where it starts.
     * @param[in] _to     where it ends.
     * @param[in] _paint  the stroke.
     */
    void line(
        const DPdfPoint& _from,
        const DPdfPoint& _to,
        const DPdfPaint& _paint = DPdfPaint()
    )
    {
        m_backend->draw_line(_from,
                             _to,
                             _paint);

        return;
    }

    /**
     * @brief Draws a rectangle.
     *
     * @param[in] _rect   the rectangle.
     * @param[in] _paint  the paint.
     */
    void rect(
        const DPdfRect&  _rect,
        const DPdfPaint& _paint = DPdfPaint()
    )
    {
        m_backend->draw_rect(_rect,
                             _paint);

        return;
    }

    /**
     * @brief Draws a vector path.
     *
     * @param[in] _path   the path.
     * @param[in] _paint  the paint.
     */
    void path(
        const DPdfPath&  _path,
        const DPdfPaint& _paint = DPdfPaint()
    )
    {
        m_backend->draw_path(_path,
                             _paint);

        return;
    }

    /**
     * @brief Draws a circle.
     *
     * @param[in] _center  the centre.
     * @param[in] _radius  the radius, in points.
     * @param[in] _paint   the paint.
     */
    void circle(
        const DPdfPoint& _center,
        DPdfUnit         _radius,
        const DPdfPaint& _paint = DPdfPaint()
    )
    {
        m_backend->draw_path(DPdfPath::circle(_center,
                                              _radius),
                             _paint);

        return;
    }

    /**
     * @brief Draws an ellipse.
     *
     * @param[in] _center  the centre.
     * @param[in] _rx      the horizontal radius, in points.
     * @param[in] _ry      the vertical radius, in points.
     * @param[in] _paint   the paint.
     */
    void ellipse(
        const DPdfPoint& _center,
        DPdfUnit         _rx,
        DPdfUnit         _ry,
        const DPdfPaint& _paint = DPdfPaint()
    )
    {
        m_backend->draw_path(DPdfPath::ellipse(_center,
                                               _rx,
                                               _ry),
                             _paint);

        return;
    }

    /**
     * @brief Draws a rectangle with rounded corners.
     *
     * @param[in] _rect    the rectangle.
     * @param[in] _radius  the corners' radius, in points.
     * @param[in] _paint   the paint.
     */
    void rounded_rect(
        const DPdfRect&  _rect,
        DPdfUnit         _radius,
        const DPdfPaint& _paint = DPdfPaint()
    )
    {
        m_backend->draw_path(DPdfPath::rounded_rect(_rect,
                                                    _radius),
                             _paint);

        return;
    }

    /**
     * @brief Draws a closed path through points.
     *
     * @param[in] _points  the points.
     * @param[in] _paint   the paint.
     */
    void polygon(
        const std::vector<DPdfPoint>& _points,
        const DPdfPaint&              _paint = DPdfPaint()
    )
    {
        m_backend->draw_path(DPdfPath::polygon(_points),
                             _paint);

        return;
    }

    /**
     * @brief Draws an open path through points.
     *
     * @param[in] _points  the points.
     * @param[in] _paint   the paint.
     */
    void polyline(
        const std::vector<DPdfPoint>& _points,
        const DPdfPaint&              _paint = DPdfPaint()
    )
    {
        m_backend->draw_path(DPdfPath::polyline(_points),
                             _paint);

        return;
    }

    /**
     * @brief Pushes the graphics state on the backend.
     */
    void save_state()
    {
        m_backend->save_state();

        return;
    }

    /**
     * @brief Pops the graphics state on the backend.
     */
    void restore_state()
    {
        m_backend->restore_state();

        return;
    }

    /**
     * @brief Draws a raster image, scaled into a rectangle; on a backend whose
     *        capabilities().images is false, nothing happens.
     *
     * @param[in] _image  the image.
     * @param[in] _dest   the rectangle.
     */
    void image(
        const DPdfImage& _image,
        const DPdfRect&  _dest
    )
    {
        m_backend->draw_image(_image,
                              _dest);

        return;
    }

    /**
     * @brief Records a document information field.
     *
     * @note It opens the document first, as add_page does, so a field set
     *       before the first page is not lost.
     *
     * @param[in] _key    the field's key, such as "title".
     * @param[in] _value  its value.
     */
    void metadata(
        const std::string& _key,
        const std::string& _value
    )
    {
        if (!m_open)
        {
            open();
        }

        m_backend->set_metadata(_key,
                                _value);

        return;
    }

    /**
     * @brief Sets how the document's streams are written: as the build's knob
     *        says (by_default), FlateDecode (flate), or raw (none).
     *
     * @note The backend decides what it can do; on a built-in backend,
     *       capabilities().compression says whether its streams will be
     *       compressed. The document's own built-in backend is set by a direct
     *       call; a borrowed one through DPdfBackend, or, where
     *       D_CFG_PDF_COMPRESS_VIRTUAL is 0, not at all.
     *
     * @param[in] _compression  the setting.
     */
    void set_compression(
        DPdfCompression _compression
    )
    {
        if (m_builtin)
        {
            m_builtin->set_compression(_compression);

            return;
        }

#if (D_INTERNAL_PDF_COMPRESS_VIRTUAL == 1)
        m_backend->set_compression(_compression);
#endif  // D_INTERNAL_PDF_COMPRESS_VIRTUAL

        return;
    }

    /**
     * @brief Sets Flate's level for the document's streams.
     *
     * @param[in] _level  1 (fastest) to 9 (smallest), or 0 for the build's
     *                    knob, D_CFG_PDF_COMPRESS_LEVEL.
     * @return true if the backend takes it, as the built-in backend takes 0 to
     *         9; false for a borrowed backend where D_CFG_PDF_COMPRESS_VIRTUAL
     *         is 0.
     */
    bool set_compression_level(
        int _level
    )
    {
        if (m_builtin)
        {
            return m_builtin->set_compression_level(_level);
        }

#if (D_INTERNAL_PDF_COMPRESS_VIRTUAL == 1)
        return m_backend->set_compression_level(_level);
#else
        (void)_level;

        return false;
#endif  // D_INTERNAL_PDF_COMPRESS_VIRTUAL
    }

    // output

    /**
     * @brief Ends the document if it is open and gives its bytes.
     *
     * @return the PDF's bytes.
     */
    std::string to_bytes()
    {
        if (m_open)
        {
            close();
        }

        return m_backend->serialize();
    }

    /**
     * @brief Ends the document if it is open and writes it to a file.
     *
     * @param[in] _path  the file's path.
     * @return true if the file was written.
     */
    bool save(
        const char* _path
    )
    {
        if (m_open)
        {
            close();
        }

        return m_backend->save(_path);
    }

    /**
     * @brief Ends the document if it is open and writes it to a stream: a
     *        string, the console, a caller's array, several at once.
     *
     * @param[in,out] _os  the stream, which keeps why it fell short.
     * @return true only if the stream took every byte.
     */
    bool save_to(
        DOutputStream& _os
    )
    {
        if (m_open)
        {
            close();
        }

        return m_backend->save_to(_os);
    }

    // introspection

    /**
     * @brief Gives the backend the document drives.
     *
     * @return the backend.
     */
    DPdfBackend& backend() D_NOEXCEPT
    {
        return *m_backend;
    }

    /**
     * @brief Gives the backend the document drives, read-only.
     *
     * @return the backend.
     */
    const DPdfBackend& backend() const D_NOEXCEPT
    {
        return *m_backend;
    }

    /**
     * @brief Reports what the backend can do beyond the common subset.
     *
     * @return its feature set.
     */
    DPdfCapabilities capabilities() const
    {
        return m_backend->capabilities();
    }

private:
    // storage

    std::unique_ptr<DPdfBackend> m_owned;
    DPdfBackend*                 m_backend;
    DBuiltinPdfBackend*          m_builtin;  // the owned backend, or nullptr
    bool                         m_open;
    bool                         m_has_page;
};

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_UTIL_PDF_DOCUMENT_HPP
