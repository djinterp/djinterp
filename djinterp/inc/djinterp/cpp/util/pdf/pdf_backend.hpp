/*******************************************************************************
* djinterp [utility]                                             pdf_backend.hpp
*
* The backend protocol of the PDF subsystem: the capabilities a backend reports,
* and the abstract DPdfBackend a backend implements.
*   It depends only on the drawing vocabulary in pdf_primitives.hpp. pdf_env
* reports which PDF libraries the build found and which it prefers;
* DBackendAdapter adapts a type that has the protocol's members but does not
* derive from DPdfBackend.
*
* HOW TO USE
* ----------
*   A backend derives from DPdfBackend and overrides its drawing and output
* calls; a caller hands one to DPdfDocument, and asks capabilities() before an
* optional operation.
*
* OPTIONS
* -------
*   The backend, chosen at run time; the compression (DPdfCompression) and its
* level, set on a backend.
*
* CONFIGURATION
* -------------
*   D_CFG_PDF_COMPRESS (on by default) and D_CFG_PDF_COMPRESS_LEVEL (9), in
* config/cpp/util/pdf/cfg_pdf.h: whether page content is flate-compressed, and
* how hard, when a document does not say. D_CFG_PDF_COMPRESS_VIRTUAL (on):
* whether DPdfBackend declares set_compression and set_compression_level; off,
* neither is in the interface.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/util/pdf/pdf_backend.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.25
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CAPABILITIES
    ------------
2.  BACKEND TAXONOMY (env_pdf.h reflection)
    ---------------------------------------
3.  BACKEND PROTOCOL
    ----------------
*/

#ifndef DJINTERP_UTIL_PDF_BACKEND_HPP
#define DJINTERP_UTIL_PDF_BACKEND_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <string>       // std::string
#include <type_traits>  // std::true_type, std::false_type
#include <utility>      // std::declval
#include <vector>       // std::vector

// djinterp
#include "../../../env/env_pdf.h"  // external PDF library detection + preferred-backend hint
#include "./pdf_primitives.hpp"         // DPdfPoint, DPdfSize, DPdfRect, ...
#include "../output/output_stream.hpp"  // DOutputStream: save_to
#include "../../../config/cpp/util/pdf/cfg_pdf.h"  // D_INTERNAL_PDF_COMPRESS_VIRTUAL


NS_DJINTERP


//==============================================================================
// 1.  CAPABILITIES
//==============================================================================

// DPdfCapabilities
//   struct: a backend's self-reported feature set beyond the
// common subset.  Higher layers query this before attempting an
// optional operation so they can degrade gracefully.
struct DPdfCapabilities
{
    bool text;             // positioned text (always true)
    bool vector_graphics;  // lines and rectangles
    bool metadata;         // document information dictionary
    bool images;           // raster image XObjects
    bool custom_fonts;     // TrueType / Type0 embedding
    bool outlines;         // document outline / bookmarks
    bool annotations;      // link / text annotations
    bool encryption;       // document encryption
    bool compression;      // stream compression (deflate)

    /**
     * @brief Constructs the common subset's feature set: positioned text,
     *        nothing more.
     */
    DPdfCapabilities()
        : text(true),
          vector_graphics(false),
          metadata(false),
          images(false),
          custom_fonts(false),
          outlines(false),
          annotations(false),
          encryption(false),
          compression(false)
    {}
};

// DPdfCompression
//   enum: how a backend writes its streams. by_default follows the build's
// knob (D_CFG_PDF_COMPRESS, on unless a build turns it off); flate writes
// each stream with FlateDecode, where the build has zlib; none writes each
// raw, as for a diff.
enum class DPdfCompression
{
    by_default = 0,
    flate      = 1,
    none       = 2
};


//==============================================================================
// 2.  BACKEND TAXONOMY (env_pdf.h reflection)
//==============================================================================

// DPdfBackendKind
//   enum: identifies a PDF generation backend.  Values mirror the
// D_ENV_PDF_BACKEND_* selector constants from env_pdf.h, so a detected
// or preferred backend round-trips between the macro layer and this
// enum.  `builtin` (== D_ENV_PDF_BACKEND_NONE) is the always-available
// djinterp serializer used when no external generation library exists.
enum class DPdfBackendKind : unsigned
{
    builtin   = D_ENV_PDF_BACKEND_NONE,
    libharu   = D_ENV_PDF_BACKEND_LIBHARU,
    pdfhummus = D_ENV_PDF_BACKEND_PDFHUMMUS,
    podofo    = D_ENV_PDF_BACKEND_PODOFO,
    cairo     = D_ENV_PDF_BACKEND_CAIRO
};

// pdf_env
//   namespace: a C++ surface over env_pdf.h's compile-time detection,
// lifting the D_ENV_PDF_* macros into djinterp::pdf so backend
// selection can be expressed in ordinary constexpr C++ rather than the
// preprocessor.
namespace pdf_env
{
    // generation libraries
    static D_CONSTEXPR_VAR bool has_libharu   = (D_ENV_PDF_HAS_LIBHARU   != 0);
    static D_CONSTEXPR_VAR bool has_pdfhummus = (D_ENV_PDF_HAS_PDFHUMMUS != 0);
    static D_CONSTEXPR_VAR bool has_podofo    = (D_ENV_PDF_HAS_PODOFO    != 0);
    static D_CONSTEXPR_VAR bool has_cairo_pdf = (D_ENV_PDF_HAS_CAIRO_PDF != 0);

    // render / parse libraries
    static D_CONSTEXPR_VAR bool has_poppler   = (D_ENV_PDF_HAS_POPPLER   != 0);
    static D_CONSTEXPR_VAR bool has_mupdf     = (D_ENV_PDF_HAS_MUPDF     != 0);
    static D_CONSTEXPR_VAR bool has_pdfium    = (D_ENV_PDF_HAS_PDFIUM    != 0);

    // aggregates
    static D_CONSTEXPR_VAR bool has_generation_lib =
        ( D_ENV_PDF_HAS_GENERATION_LIB != 0 );
    static D_CONSTEXPR_VAR bool has_render_lib =
        ( D_ENV_PDF_HAS_RENDER_LIB != 0 );
    static D_CONSTEXPR_VAR bool has_any_lib =
        ( D_ENV_PDF_HAS_ANY_LIB != 0 );
    static D_CONSTEXPR_VAR int  generation_lib_count =
        D_ENV_PDF_GENERATION_LIB_COUNT;

    // preferred generation backend (a hint); `builtin` when none detected
    static D_CONSTEXPR_VAR DPdfBackendKind preferred =
        static_cast<DPdfBackendKind>(D_ENV_PDF_PREFERRED_BACKEND);

    /**
     * @brief Names the PDF backend this build prefers, as env_pdf.h detected
     *        it.
     *
     * @return the name, a static string.
     */
    inline
    const char*
    preferred_name()
    {
        return D_ENV_PDF_PREFERRED_BACKEND_NAME;
    }
}   // namespace pdf_env


//==============================================================================
// 3.  BACKEND PROTOCOL
//==============================================================================

// DPdfBackend
//   class: the abstract common-subset PDF backend.  A concrete
// backend (the built-in writer, or an adapter wrapping libHaru,
// PDFHummus, etc.) implements these operations; DPdfDocument
// drives them.  The protocol is deliberately minimal - it is the
// intersection of what every PDF engine supports.
//
//   Lifecycle contract:
//     begin_document()                once, first
//     begin_page(size) ... end_page() per page, in order
//     draw_* between begin_page / end_page only
//     end_document()                  once, last
//     serialize() / save()            after end_document()
class DPdfBackend
{
public:
    /**
     * @brief Destroys the backend.
     */
    virtual
    ~DPdfBackend()
    {}

    // document lifecycle

    /**
     * @brief Begins the document; called once, before anything else.
     */
    virtual
    void begin_document() = 0;

    /**
     * @brief Ends the document; called once, after the last page.
     */
    virtual
    void end_document() = 0;

    // page lifecycle

    /**
     * @brief Begins a page; the draw_* calls that follow land on it.
     *
     * @param[in] _size  the page's size, in points.
     */
    virtual
    void begin_page(
        const DPdfSize& _size
    ) = 0;

    /**
     * @brief Ends the current page.
     */
    virtual
    void end_page() = 0;

    // text

    /**
     * @brief Draws a line of text on the current page.
     *
     * @param[in] _at     where its baseline starts.
     * @param[in] _text   the text, in UTF-8.
     * @param[in] _font   the font.
     * @param[in] _color  the colour.
     */
    virtual
    void draw_text(
        const DPdfPoint&   _at,
        const std::string& _text,
        const DPdfFont&    _font,
        const DPdfColor&   _color
    ) = 0;

    // vector graphics

    /**
     * @brief Draws a straight line on the current page.
     *
     * @param[in] _from   where it starts.
     * @param[in] _to     where it ends.
     * @param[in] _paint  the stroke.
     */
    virtual
    void draw_line(
        const DPdfPoint& _from,
        const DPdfPoint& _to,
        const DPdfPaint& _paint
    ) = 0;

    /**
     * @brief Draws a rectangle on the current page, stroked, filled or both as
     *        the paint says.
     *
     * @param[in] _rect   the rectangle.
     * @param[in] _paint  the paint.
     */
    virtual
    void draw_rect(
        const DPdfRect&  _rect,
        const DPdfPaint& _paint
    ) = 0;

    // metadata

    /**
     * @brief Sets one entry of the document information dictionary.
     *
     * @param[in] _key    the entry's key, such as "Title".
     * @param[in] _value  its value.
     */
    virtual
    void set_metadata(
        const std::string& _key,
        const std::string& _value
    ) = 0;

    // optional richer surface (virtual with fallbacks)
    // These extend the pure-virtual common subset above with vector
    // paths and graphics-state nesting.  They are NOT pure virtual so
    // that a minimal backend still satisfies the protocol; the base
    // provides reasonable fallbacks (path flattening to line strokes,
    // no-op state save/restore).  A capable backend overrides them for
    // native curves and proper graphics-state handling.

    /**
     * @brief Draws a vector path.
     *
     * @note The default flattens the path to its straight segments and strokes
     *       them through draw_line: fills are dropped and curves become their
     *       endpoints, enough to stay visible on a backend without paths.
     *       Override it to draw paths as they are.
     *
     * @param[in] _path   the path.
     * @param[in] _paint  the paint.
     */
    virtual
    void draw_path(
        const DPdfPath&  _path,
        const DPdfPaint& _paint
    )
    {
        DPdfPoint cur;
        DPdfPoint start;
        bool      have_cur = false;

        const std::vector<DPdfPathSegment>& segs = _path.segments();

        // replay each segment as a straight stroke from the current
        // point; curves degrade to a line to their endpoint
        for (std::size_t i = 0; i < segs.size(); ++i)
        {
            const DPdfPathSegment& s = segs[i];

            if (s.verb == DPdfPathVerb::move_to)
            {
                cur      = s.p0;
                start    = s.p0;
                have_cur = true;

                continue;
            }

            if (s.verb == DPdfPathVerb::line_to)
            {
                if (have_cur)
                {
                    draw_line(cur,
                              s.p0,
                              _paint);
                }

                cur = s.p0;

                continue;
            }

            if (s.verb == DPdfPathVerb::curve_to)
            {
                if (have_cur)
                {
                    draw_line(cur,
                              s.p2,
                              _paint);
                }

                cur = s.p2;

                continue;
            }

            // close
            if (have_cur)
            {
                draw_line(cur,
                          start,
                          _paint);
                cur = start;
            }
        }

        return;
    }

    /**
     * @brief Pushes the graphics state (q).
     *
     * @note The default does nothing; a capable backend overrides it to nest
     *       clipping, transforms and paint state.
     */
    virtual
    void save_state()
    {
        return;
    }

    /**
     * @brief Pops the graphics state (Q).
     *
     * @note The default does nothing; a capable backend overrides it with
     *       save_state().
     */
    virtual
    void restore_state()
    {
        return;
    }

    /**
     * @brief Draws a raster image, scaled into a rectangle.
     *
     * @note The default does nothing, so a backend without raster support still
     *       conforms; check capabilities().images before relying on it.
     *       Override it to embed image XObjects.
     *
     * @param[in] _image  the image.
     * @param[in] _dest   the rectangle, in user space.
     */
    virtual
    void draw_image(
        const DPdfImage& _image,
        const DPdfRect&  _dest
    )
    {
        (void)_image;
        (void)_dest;

        return;
    }

#if (D_INTERNAL_PDF_COMPRESS_VIRTUAL == 1)
    /**
     * @brief Sets how the backend writes its streams from here on.
     *
     * @note The default does nothing, for a backend that never compresses;
     *       capabilities().compression says whether its streams will be. Not in
     *       the interface where D_CFG_PDF_COMPRESS_VIRTUAL is 0.
     *
     * @param[in] _compression  compressed or not.
     */
    virtual
    void set_compression(
        DPdfCompression _compression
    )
    {
        (void)_compression;

        return;
    }

    /**
     * @brief Sets Flate's level for the streams from here on.
     *
     * @note The default refuses, for a backend that never compresses and so has
     *       no level. Not in the interface where D_CFG_PDF_COMPRESS_VIRTUAL is
     *       0.
     *
     * @param[in] _level  1 (fastest) to 9 (smallest), or 0 for the build's
     *                    knob, D_CFG_PDF_COMPRESS_LEVEL.
     * @return true if the backend takes the level.
     */
    virtual
    bool set_compression_level(
        int _level
    )
    {
        (void)_level;

        return false;
    }
#endif  // D_INTERNAL_PDF_COMPRESS_VIRTUAL

    // introspection

    /**
     * @brief Reports what the backend can do beyond the common subset.
     *
     * @return the feature set.
     */
    virtual
    DPdfCapabilities capabilities() const = 0;

    /**
     * @brief Tells which backend implementation this is, in env_pdf.h's
     *        taxonomy.
     *
     * @note Not pure, so existing and adapter backends need not change; the
     *       default is the built-in writer.
     *
     * @return the kind.
     */
    virtual
    DPdfBackendKind kind() const
    {
        return DPdfBackendKind::builtin;
    }

    // output

    /**
     * @brief Writes the finished document to a string; called after
     *        end_document().
     *
     * @return the PDF's bytes.
     */
    virtual
    std::string serialize() = 0;

    /**
     * @brief Writes the finished document to a file; called after
     *        end_document().
     *
     * @param[in] _path  the file's path.
     * @return true if the file was written.
     */
    virtual
    bool save(
        const char* _path
    ) = 0;

    /**
     * @brief Writes the finished document to a stream: a string, the console, a
     *        caller's array, a file, several at once.
     *
     * @note The default writes serialize()'s bytes, so every backend has it;
     *       one that can write as it goes overrides it. The C table's save_to
     *       slot is the same.
     *
     * @param[in,out] _os  the stream, which keeps why it fell short.
     * @return true only if the stream took every byte.
     */
    virtual
    bool save_to(
        DOutputStream& _os
    )
    {
        const std::string bytes = serialize();

        return _os.write(bytes.data(),
                         bytes.size());
    }
};

NS_INTERNAL

    // The adapter forwards the OPTIONAL backend surface (paths,
    // graphics state, images) only when the wrapped type actually
    // provides each method; otherwise it falls back to the
    // DPdfBackend base default.  These detectors enable that
    // tag-dispatch without requiring the wrapped type to implement
    // the whole optional surface (the common subset is enough to be
    // a backend).  Kept here, in the foundation, so pdf.hpp stays
    // self-sufficient and does not depend on the traits header.

    // adapter_has_draw_path
    template<typename Type,
             typename = void>
    struct adapter_has_draw_path : std::false_type
    {};

    template<typename Type>
    struct adapter_has_draw_path<Type, void_t<
        decltype(std::declval<Type&>().draw_path(
                                           std::declval<const DPdfPath&>(),
                                           std::declval<const DPdfPaint&>()))
    >> : std::true_type
    {};

    // adapter_has_save_state
    template<typename Type,
             typename = void>
    struct adapter_has_save_state : std::false_type
    {};

    template<typename Type>
    struct adapter_has_save_state<Type, void_t<
        decltype(std::declval<Type&>().save_state())
    >> : std::true_type
    {};

    // adapter_has_restore_state
    template<typename Type,
             typename = void>
    struct adapter_has_restore_state : std::false_type
    {};

    template<typename Type>
    struct adapter_has_restore_state<Type, void_t<
        decltype(std::declval<Type&>().restore_state())
    >> : std::true_type
    {};

    // adapter_has_draw_image
    template<typename Type,
             typename = void>
    struct adapter_has_draw_image : std::false_type
    {};

    template<typename Type>
    struct adapter_has_draw_image<Type, void_t<
        decltype(std::declval<Type&>().draw_image(
                                           std::declval<const DPdfImage&>(),
                                           std::declval<const DPdfRect&>()))
    >> : std::true_type
    {};

NS_END  // internal

// DBackendAdapter
//   class: adapts any structurally-conforming backend - one that
// satisfies the common-subset protocol (see is_pdf_backend<> in
// pdf_template_traits.hpp) but does NOT derive from DPdfBackend -
// to the DPdfBackend interface by forwarding each operation.  This
// is what makes the structural detection actionable: a duck-typed
// backend can be driven by DPdfDocument without inheriting, simply
// by wrapping it.  The adapter borrows its target by reference; the
// target must outlive the adapter.
//
// Usage:
//   third_party_backend tp;            // does not derive DPdfBackend
//   DBackendAdapter<third_party_backend> a(tp);
//   DPdfDocument doc(a);
template<typename Backend>
class DBackendAdapter : public DPdfBackend
{
public:
    /**
     * @brief Wraps a backend that conforms to the protocol without deriving
     *        from DPdfBackend.
     *
     * @param[in,out] _backend  the backend, borrowed; it must outlive the
     *                          adapter.
     */
    explicit
    DBackendAdapter(
        Backend& _backend
    ) D_NOEXCEPT
        : m_backend(&_backend)
    {}

    /**
     * @brief Forwards begin_document() to the wrapped backend.
     */
    void begin_document() D_OVERRIDE
    {
        m_backend->begin_document();

        return;
    }

    /**
     * @brief Forwards end_document() to the wrapped backend.
     */
    void end_document() D_OVERRIDE
    {
        m_backend->end_document();

        return;
    }

    /**
     * @brief Forwards begin_page() to the wrapped backend.
     *
     * @param[in] _size  the page's size, in points.
     */
    void begin_page(
        const DPdfSize& _size
    ) D_OVERRIDE
    {
        m_backend->begin_page(_size);

        return;
    }

    /**
     * @brief Forwards end_page() to the wrapped backend.
     */
    void end_page() D_OVERRIDE
    {
        m_backend->end_page();

        return;
    }

    /**
     * @brief Forwards draw_text() to the wrapped backend.
     *
     * @param[in] _at     where the baseline starts.
     * @param[in] _text   the text, in UTF-8.
     * @param[in] _font   the font.
     * @param[in] _color  the colour.
     */
    void draw_text(
        const DPdfPoint&   _at,
        const std::string& _text,
        const DPdfFont&    _font,
        const DPdfColor&   _color
    ) D_OVERRIDE
    {
        m_backend->draw_text(_at,
                             _text,
                             _font,
                             _color);

        return;
    }

    /**
     * @brief Forwards draw_line() to the wrapped backend.
     *
     * @param[in] _from   where the line starts.
     * @param[in] _to     where it ends.
     * @param[in] _paint  the stroke.
     */
    void draw_line(
        const DPdfPoint& _from,
        const DPdfPoint& _to,
        const DPdfPaint& _paint
    ) D_OVERRIDE
    {
        m_backend->draw_line(_from,
                             _to,
                             _paint);

        return;
    }

    /**
     * @brief Forwards draw_rect() to the wrapped backend.
     *
     * @param[in] _rect   the rectangle.
     * @param[in] _paint  the paint.
     */
    void draw_rect(
        const DPdfRect&  _rect,
        const DPdfPaint& _paint
    ) D_OVERRIDE
    {
        m_backend->draw_rect(_rect,
                             _paint);

        return;
    }

    /**
     * @brief Forwards set_metadata() to the wrapped backend.
     *
     * @param[in] _key    the entry's key.
     * @param[in] _value  its value.
     */
    void set_metadata(
        const std::string& _key,
        const std::string& _value
    ) D_OVERRIDE
    {
        m_backend->set_metadata(_key,
                                _value);

        return;
    }

    // The optional surface (paths, graphics state, images) is
    // forwarded only when the wrapped backend actually provides the
    // method; otherwise the DPdfBackend base default is used.  This
    // lets a common-subset-only backend be adapted without having to
    // implement the whole optional surface.  Dispatch is by tag on
    // the internal::adapter_has_* detectors.

    /**
     * @brief Forwards draw_path() to the wrapped backend if it has one, else
     *        flattens the path as DPdfBackend's default does.
     *
     * @param[in] _path   the path.
     * @param[in] _paint  the paint.
     */
    void draw_path(
        const DPdfPath&  _path,
        const DPdfPaint& _paint
    ) D_OVERRIDE
    {
        m_forward_draw_path(_path,
                            _paint,
                            internal::adapter_has_draw_path<Backend>());

        return;
    }

    /**
     * @brief Forwards save_state() to the wrapped backend if it has one, else
     *        does nothing.
     */
    void save_state() D_OVERRIDE
    {
        m_forward_save_state(
            internal::adapter_has_save_state<Backend>());

        return;
    }

    /**
     * @brief Forwards restore_state() to the wrapped backend if it has one,
     *        else does nothing.
     */
    void restore_state() D_OVERRIDE
    {
        m_forward_restore_state(
            internal::adapter_has_restore_state<Backend>());

        return;
    }

    /**
     * @brief Forwards draw_image() to the wrapped backend if it has one, else
     *        does nothing.
     *
     * @param[in] _image  the image.
     * @param[in] _dest   the rectangle, in user space.
     */
    void draw_image(
        const DPdfImage& _image,
        const DPdfRect&  _dest
    ) D_OVERRIDE
    {
        m_forward_draw_image(_image,
                             _dest,
                             internal::adapter_has_draw_image<Backend>());

        return;
    }

    /**
     * @brief Forwards capabilities() to the wrapped backend.
     *
     * @return its feature set.
     */
    DPdfCapabilities capabilities() const D_OVERRIDE
    {
        return m_backend->capabilities();
    }

    /**
     * @brief Forwards serialize() to the wrapped backend.
     *
     * @return the PDF's bytes.
     */
    std::string serialize() D_OVERRIDE
    {
        return m_backend->serialize();
    }

    /**
     * @brief Forwards save() to the wrapped backend.
     *
     * @param[in] _path  the file's path.
     * @return true if the file was written.
     */
    bool save(
        const char* _path
    ) D_OVERRIDE
    {
        return m_backend->save(_path);
    }

private:
    // optional-surface tag dispatch
    // present: forward to the wrapped backend.
    // absent:  defer to the DPdfBackend base implementation (path
    //          flattening to line strokes, no-op state, no-op image).

    /**
     * @brief Draws a path through the wrapped backend, which has draw_path().
     *
     * @param[in] _path     the path.
     * @param[in] _paint    the paint.
     * @param[in] _has_own  the overload's tag.
     */
    void m_forward_draw_path(
        const DPdfPath&  _path,
        const DPdfPaint& _paint,
        std::true_type   _has_own
    )
    {
        static_cast<void>(_has_own);
        m_backend->draw_path(_path,
                             _paint);

        return;
    }

    /**
     * @brief Draws a path through DPdfBackend's default, for a wrapped backend
     *        without draw_path().
     *
     * @param[in] _path     the path.
     * @param[in] _paint    the paint.
     * @param[in] _has_own  the overload's tag.
     */
    void m_forward_draw_path(
        const DPdfPath&  _path,
        const DPdfPaint& _paint,
        std::false_type  _has_own
    )
    {
        static_cast<void>(_has_own);
        DPdfBackend::draw_path(_path,
                               _paint);

        return;
    }

    /**
     * @brief Pushes the graphics state through the wrapped backend, which has
     *        save_state().
     *
     * @param[in] _has_own  the overload's tag.
     */
    void m_forward_save_state(
        std::true_type _has_own
    )
    {
        static_cast<void>(_has_own);
        m_backend->save_state();

        return;
    }

    /**
     * @brief Does nothing, as DPdfBackend's default does, for a wrapped backend
     *        without save_state().
     *
     * @param[in] _has_own  the overload's tag.
     */
    void m_forward_save_state(
        std::false_type _has_own
    )
    {
        static_cast<void>(_has_own);
        DPdfBackend::save_state();

        return;
    }

    /**
     * @brief Pops the graphics state through the wrapped backend, which has
     *        restore_state().
     *
     * @param[in] _has_own  the overload's tag.
     */
    void m_forward_restore_state(
        std::true_type _has_own
    )
    {
        static_cast<void>(_has_own);
        m_backend->restore_state();

        return;
    }

    /**
     * @brief Does nothing, as DPdfBackend's default does, for a wrapped backend
     *        without restore_state().
     *
     * @param[in] _has_own  the overload's tag.
     */
    void m_forward_restore_state(
        std::false_type _has_own
    )
    {
        static_cast<void>(_has_own);
        DPdfBackend::restore_state();

        return;
    }

    /**
     * @brief Draws an image through the wrapped backend, which has
     *        draw_image().
     *
     * @param[in] _image    the image.
     * @param[in] _dest     the rectangle, in user space.
     * @param[in] _has_own  the overload's tag.
     */
    void m_forward_draw_image(
        const DPdfImage& _image,
        const DPdfRect&  _dest,
        std::true_type   _has_own
    )
    {
        static_cast<void>(_has_own);
        m_backend->draw_image(_image,
                              _dest);

        return;
    }

    /**
     * @brief Does nothing, as DPdfBackend's default does, for a wrapped backend
     *        without draw_image().
     *
     * @param[in] _image    the image, unused.
     * @param[in] _dest     the rectangle, unused.
     * @param[in] _has_own  the overload's tag.
     */
    void m_forward_draw_image(
        const DPdfImage& _image,
        const DPdfRect&  _dest,
        std::false_type  _has_own
    )
    {
        static_cast<void>(_has_own);
        DPdfBackend::draw_image(_image,
                                _dest);

        return;
    }

    Backend* m_backend;
};

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_UTIL_PDF_BACKEND_HPP
