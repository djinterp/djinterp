/*******************************************************************************
* djinterp [cpp][utility]                                        pdf_backend.hpp
*
*
* path:      /inc/djinterp/cpp/util/pdf/pdf_backend.hpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.06.25
*                                                            revised: 2026.12.02
*******************************************************************************/
#ifndef DJINTERP_UTIL_PDF_PDF_BACKEND_HPP
#define DJINTERP_UTIL_PDF_PDF_BACKEND_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

///////////////////////////////////////////////////////////////////////////////
// pdf_backend.hpp
//
// Backend capabilities and the abstract DPdfBackend protocol - the
// runtime-virtual interface a PDF backend implements.  Depends only on
// the drawing vocabulary in pdf_primitives.hpp.
///////////////////////////////////////////////////////////////////////////////

// djinterp
#include "../../../env/env_pdf.h"   // external PDF library detection + preferred-backend hint
#include "./pdf_primitives.hpp"     // DPdfPoint, DPdfSize, DPdfRect, ...
#include "../output/output_stream.hpp"  // DOutputStream: save_to

NS_DJINTERP

///////////////////////////////////////////////////////////////////////////////
///                VII. CAPABILITIES                                         ///
///////////////////////////////////////////////////////////////////////////////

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


///////////////////////////////////////////////////////////////////////////////
///                VII-b. BACKEND TAXONOMY (env_pdf.h reflection)             ///
///////////////////////////////////////////////////////////////////////////////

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
    D_STATIC_CONSTEXPR bool has_libharu   = ( D_ENV_PDF_HAS_LIBHARU   != 0 );
    D_STATIC_CONSTEXPR bool has_pdfhummus = ( D_ENV_PDF_HAS_PDFHUMMUS != 0 );
    D_STATIC_CONSTEXPR bool has_podofo    = ( D_ENV_PDF_HAS_PODOFO    != 0 );
    D_STATIC_CONSTEXPR bool has_cairo_pdf = ( D_ENV_PDF_HAS_CAIRO_PDF != 0 );

    // render / parse libraries
    D_STATIC_CONSTEXPR bool has_poppler   = ( D_ENV_PDF_HAS_POPPLER   != 0 );
    D_STATIC_CONSTEXPR bool has_mupdf     = ( D_ENV_PDF_HAS_MUPDF     != 0 );
    D_STATIC_CONSTEXPR bool has_pdfium    = ( D_ENV_PDF_HAS_PDFIUM    != 0 );

    // aggregates
    D_STATIC_CONSTEXPR bool has_generation_lib   = ( D_ENV_PDF_HAS_GENERATION_LIB != 0 );
    D_STATIC_CONSTEXPR bool has_render_lib       = ( D_ENV_PDF_HAS_RENDER_LIB     != 0 );
    D_STATIC_CONSTEXPR bool has_any_lib          = ( D_ENV_PDF_HAS_ANY_LIB        != 0 );
    D_STATIC_CONSTEXPR int  generation_lib_count = D_ENV_PDF_GENERATION_LIB_COUNT;

    // preferred generation backend (a hint); `builtin` when none detected
    D_STATIC_CONSTEXPR DPdfBackendKind preferred =
        static_cast<DPdfBackendKind>(D_ENV_PDF_PREFERRED_BACKEND);

    // preferred_name
    //   function: human-readable name of the preferred backend.
    inline
    const char* preferred_name()
    {
        return D_ENV_PDF_PREFERRED_BACKEND_NAME;
    }
}   // namespace pdf_env


///////////////////////////////////////////////////////////////////////////////
///                VII. BACKEND PROTOCOL                                     ///
///////////////////////////////////////////////////////////////////////////////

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
    virtual ~DPdfBackend()
    {}

    // document lifecycle
    virtual
    void begin_document() = 0;
    virtual
    void end_document() = 0;

    // page lifecycle
    virtual
    void begin_page(
        const DPdfSize& _size
    ) = 0;
    virtual
    void end_page() = 0;

    // text
    virtual
    void draw_text(
        const DPdfPoint&   _at,
        const std::string& _text,
        const pdf_font&    _font,
        const pdf_color&   _color
    ) = 0;

    // vector graphics
    virtual
    void draw_line(
        const DPdfPoint& _from,
        const DPdfPoint& _to,
        const DPdfPaint& _paint
    ) = 0;

    virtual
    void draw_rect(
        const DPdfRect&  _rect,
        const DPdfPaint& _paint
    ) = 0;

    // metadata
    virtual
    void set_metadata(
        const std::string& _key,
        const std::string& _value
    ) = 0;

    // -----------------------------------------------------------------
    //  optional richer surface (virtual with fallbacks)
    // -----------------------------------------------------------------
    // These extend the pure-virtual common subset above with vector
    // paths and graphics-state nesting.  They are NOT pure virtual so
    // that a minimal backend still satisfies the protocol; the base
    // provides reasonable fallbacks (path flattening to line strokes,
    // no-op state save/restore).  A capable backend overrides them for
    // native curves and proper graphics-state handling.

    // draw_path
    //   draws a vector path.  The default flattens the path to its
    // straight segments and strokes them via draw_line, dropping
    // fills and approximating curves by their endpoints - enough to
    // remain visible on a backend that does not implement paths
    // natively.  Override for accurate rendering.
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
                    draw_line(cur, s.p0, _paint);
                }

                cur = s.p0;

                continue;
            }

            if (s.verb == DPdfPathVerb::curve_to)
            {
                if (have_cur)
                {
                    draw_line(cur, s.p2, _paint);
                }

                cur = s.p2;

                continue;
            }

            // close
            if (have_cur)
            {
                draw_line(cur, start, _paint);
                cur = start;
            }
        }

        return;
    }

    // save_state / restore_state
    //   push and pop the graphics state (q / Q).  Default no-ops; a
    // capable backend overrides to nest clipping, transforms, and
    // paint state.
    virtual void save_state()    {}
    virtual void restore_state() {}

    // draw_image
    //   draws a raster image scaled into the destination rectangle
    // _dest (in user space).  Default no-op so a backend without
    // raster support still conforms; query capabilities().images
    // before relying on it.  Override to embed image XObjects.
    virtual
    void draw_image(
        const DPdfImage& _image,
        const DPdfRect&  _dest
    )
    {
        (void)_image;
        (void)_dest;
    }

    // set_compression
    //   function: how the backend writes its streams from here on. Default
    // no-op, for a backend that never compresses; capabilities().compression
    // says whether its streams will be.
    virtual
    void set_compression(
        DPdfCompression _compression
    )
    {
        (void)_compression;
    }

    // set_compression_level
    //   function: Flate's level for the streams from here on, 1 (fastest) to
    // 9 (smallest), or 0 for the build's knob (D_CFG_PDF_COMPRESS_LEVEL).
    // True when the backend takes it. Default false, for a backend that
    // never compresses and so has no level.
    virtual
    bool set_compression_level(
        int _level
    )
    {
        (void)_level;

        return false;
    }

    // introspection
    virtual
    DPdfCapabilities capabilities() const = 0;

    // kind
    //   function: which backend implementation this is.  Non-pure
    // so existing/adapter backends need not change; defaults to the
    // built-in serializer.  Mirrors env_pdf.h's backend taxonomy.
    virtual DPdfBackendKind kind() const { return DPdfBackendKind::builtin; }

    // output
    virtual
    std::string serialize() = 0;
    virtual
    bool save(
        const char* _path
    ) = 0;

    // save_to
    //   writes the document to a stream - a string, the console, a caller's
    // array, a file, several at once - and returns true only when the
    // stream took every byte; the stream keeps why it did not. The default
    // writes serialize()'s bytes, so every backend has it; one that can
    // write as it goes overrides it. The C table's save_to slot is the same.
    virtual
    bool save_to(
        DOutputStream& _os
    )
    {
        const std::string bytes = serialize();

        return _os.write(bytes.data(), bytes.size());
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
    template<typename Type, typename = void>
    struct adapter_has_draw_path : std::false_type {};

    template<typename Type>
    struct adapter_has_draw_path<Type, void_t<
        decltype(std::declval<Type&>().draw_path(
            std::declval<const DPdfPath&>(),
            std::declval<const DPdfPaint&>()))
    >> : std::true_type {};

    // adapter_has_save_state
    template<typename Type, typename = void>
    struct adapter_has_save_state : std::false_type {};

    template<typename Type>
    struct adapter_has_save_state<Type, void_t<
        decltype(std::declval<Type&>().save_state())
    >> : std::true_type {};

    // adapter_has_restore_state
    template<typename Type, typename = void>
    struct adapter_has_restore_state : std::false_type {};

    template<typename Type>
    struct adapter_has_restore_state<Type, void_t<
        decltype(std::declval<Type&>().restore_state())
    >> : std::true_type {};

    // adapter_has_draw_image
    template<typename Type, typename = void>
    struct adapter_has_draw_image : std::false_type {};

    template<typename Type>
    struct adapter_has_draw_image<Type, void_t<
        decltype(std::declval<Type&>().draw_image(
            std::declval<const DPdfImage&>(),
            std::declval<const DPdfRect&>()))
    >> : std::true_type {};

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
    explicit DBackendAdapter(
        Backend& _backend
    ) D_NOEXCEPT
        : m_backend(&_backend)
    {}

    void begin_document() D_OVERRIDE
    {
        m_backend->begin_document();

        return;
    }

    void end_document() D_OVERRIDE
    {
        m_backend->end_document();

        return;
    }

    void begin_page(
        const DPdfSize& _size
    ) D_OVERRIDE
    {
        m_backend->begin_page(_size);

        return;
    }

    void end_page() D_OVERRIDE
    {
        m_backend->end_page();

        return;
    }

    void draw_text(
        const DPdfPoint&   _at,
        const std::string& _text,
        const pdf_font&    _font,
        const pdf_color&   _color
    ) D_OVERRIDE
    {
        m_backend->draw_text(_at, _text, _font, _color);

        return;
    }

    void draw_line(
        const DPdfPoint& _from,
        const DPdfPoint& _to,
        const DPdfPaint& _paint
    ) D_OVERRIDE
    {
        m_backend->draw_line(_from, _to, _paint);

        return;
    }

    void draw_rect(
        const DPdfRect&  _rect,
        const DPdfPaint& _paint
    ) D_OVERRIDE
    {
        m_backend->draw_rect(_rect, _paint);

        return;
    }

    void set_metadata(
        const std::string& _key,
        const std::string& _value
    ) D_OVERRIDE
    {
        m_backend->set_metadata(_key, _value);

        return;
    }

    // The optional surface (paths, graphics state, images) is
    // forwarded only when the wrapped backend actually provides the
    // method; otherwise the DPdfBackend base default is used.  This
    // lets a common-subset-only backend be adapted without having to
    // implement the whole optional surface.  Dispatch is by tag on
    // the internal::adapter_has_* detectors.

    void draw_path(
        const DPdfPath&  _path,
        const DPdfPaint& _paint
    ) D_OVERRIDE
    {
        forward_draw_path(
            _path, _paint,
            internal::adapter_has_draw_path<Backend>());

        return;
    }

    void save_state() D_OVERRIDE
    {
        forward_save_state(
            internal::adapter_has_save_state<Backend>());

        return;
    }

    void restore_state() D_OVERRIDE
    {
        forward_restore_state(
            internal::adapter_has_restore_state<Backend>());

        return;
    }

    void draw_image(
        const DPdfImage& _image,
        const DPdfRect&  _dest
    ) D_OVERRIDE
    {
        forward_draw_image(
            _image, _dest,
            internal::adapter_has_draw_image<Backend>());

        return;
    }

    DPdfCapabilities capabilities() const D_OVERRIDE
    {
        return m_backend->capabilities();
    }

    std::string serialize() D_OVERRIDE
    {
        return m_backend->serialize();
    }

    bool save(
        const char* _path
    ) D_OVERRIDE
    {
        return m_backend->save(_path);
    }

private:
    // ---- optional-surface tag dispatch ----
    // present: forward to the wrapped backend.
    // absent:  defer to the DPdfBackend base implementation (path
    //          flattening to line strokes, no-op state, no-op image).

    void forward_draw_path(
        const DPdfPath&  _path,
        const DPdfPaint& _paint,
        std::true_type
    )
    {
        m_backend->draw_path(_path, _paint);

        return;
    }

    void forward_draw_path(
        const DPdfPath&  _path,
        const DPdfPaint& _paint,
        std::false_type
    )
    {
        DPdfBackend::draw_path(_path, _paint);

        return;
    }

    void forward_save_state(
        std::true_type
    )
    {
        m_backend->save_state();

        return;
    }

    void forward_save_state(
        std::false_type
    )
    {
        DPdfBackend::save_state();

        return;
    }

    void forward_restore_state(
        std::true_type
    )
    {
        m_backend->restore_state();

        return;
    }

    void forward_restore_state(
        std::false_type
    )
    {
        DPdfBackend::restore_state();

        return;
    }

    void forward_draw_image(
        const DPdfImage& _image,
        const DPdfRect&  _dest,
        std::true_type
    )
    {
        m_backend->draw_image(_image, _dest);

        return;
    }

    void forward_draw_image(
        const DPdfImage& _image,
        const DPdfRect&  _dest,
        std::false_type
    )
    {
        DPdfBackend::draw_image(_image, _dest);

        return;
    }

    Backend* m_backend;
};


NS_END  // djinterp

#endif  // floor, for now

#endif  // DJINTERP_UTIL_PDF_PDF_BACKEND_HPP
