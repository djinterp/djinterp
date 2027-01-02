/*******************************************************************************
* djinterp [utility]                                     pdf_builtin_backend.hpp
*
* The built-in PDF backend: DBuiltinPdfBackend, which writes a PDF with no
* third-party library.
*   It emits the color operators (rg/RG, k/K, g/G) and the base-14 font names,
* and compresses page content through the compress module when asked. The
* content-stream helpers it uses are in internal::. It depends on the backend
* protocol in pdf_backend.hpp.
*
* HOW TO USE
* ----------
*   DPdfDocument makes one when given no backend; construct one directly only to
* hand it to a DPdfDocument or to drive the protocol by hand.
*
* OPTIONS
* -------
*   The compression and its level, set_compression and set_compression_level.
*
* CONFIGURATION
* -------------
*   D_CFG_PDF_COMPRESS (on by default) and D_CFG_PDF_COMPRESS_LEVEL (9), in
* config/cpp/util/pdf/cfg_pdf.h: whether page content is flate-compressed, and
* how hard, when a document does not say.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/util/pdf/pdf_builtin_backend.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.25
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INTERNAL: SERIALIZATION PRIMITIVES
    ----------------------------------
2.  BUILT-IN BACKEND
    ----------------
*/

#ifndef DJINTERP_UTIL_PDF_BUILTIN_BACKEND_HPP
#define DJINTERP_UTIL_PDF_BUILTIN_BACKEND_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// std
#include <cstddef>  // std::size_t
#include <cstdio>   // std::snprintf, std::FILE, std::fopen, std::fclose
#include <ctime>    // std::time_t, std::tm, std::localtime, std::strftime
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// djinterp
#include "./pdf_backend.hpp"                       // DPdfBackend,
                                                   // DPdfCompression
#include "../../../c/util/compress/compress.h"     // d_compress,
                                                   // D_CODEC_ID_ZLIB
#include "../../../c/util/ostream/ostream.h"       // d_ostream_init_fixed
#include "../../../c/text/ostream_format.h"        // d_ostream_write_double
#include "../../../config/cpp/util/pdf/cfg_pdf.h"  // D_INTERNAL_PDF_COMPRESS


NS_DJINTERP


//==============================================================================
// 1.  INTERNAL: SERIALIZATION PRIMITIVES
//==============================================================================

NS_INTERNAL

    /**
     * @brief Escapes a run of text for a PDF literal string: '(', ')' and '\'
     *        take a backslash, printable ASCII passes through, and any other
     *        byte becomes a three-digit octal escape.
     *
     * @param[in] _in  the run.
     * @return the escaped run, without the enclosing parentheses.
     */
    inline
    std::string
    pdf_escape_text(
        const std::string& _in
    )
    {
        std::string out;
        out.reserve(_in.size() + 8);

        for (std::size_t i = 0; i < _in.size(); ++i)
        {
            unsigned char c = static_cast<unsigned char>(_in[i]);

            if ( (c == '(')  ||
                 (c == ')')  ||
                 (c == '\\') )
            {
                out.push_back('\\');
                out.push_back(static_cast<char>(c));

                continue;
            }

            if ( (c >= 0x20) &&
                 (c <= 0x7e) )
            {
                out.push_back(static_cast<char>(c));

                continue;
            }

            char buf[8];  // filled before it is read

            std::snprintf(buf,
                          sizeof(buf),
                          "\\%03o",
                          static_cast<unsigned int>(c));

            out += buf;
        }

        return out;
    }

    /**
     * @brief Writes a coordinate or scalar for a content stream as "%g" writes
     *        it in the C locale, whatever the program's locale.
     *
     * @note The C tier's d_pdf_num, byte for byte, through the same
     *       d_ostream_write_double. "%g" under a German locale wrote "1,5",
     *       which no PDF reader takes as a number.
     *
     * @param[in] _v  the number.
     * @return its text.
     */
    inline
    std::string
    pdf_num(
        double _v
    )
    {
        dj_ostream       os;       // filled before it is read
        dj_ostream_fixed fixed;    // filled before it is read
        char             buf[64];  // filled before it is read

        (void)d_ostream_init_fixed(&os,
                                   &fixed,
                                   buf,
                                   sizeof(buf),
                                   1);
        (void)d_ostream_write_double(&os,
                                     _v,
                                     'g',
                                     -1);
        (void)d_ostream_close(&os);

        return std::string(buf);
    }

    /**
     * @brief Writes the operators that select a colour for filling or stroking,
     *        in the colour's own device space: DeviceGray, DeviceRGB or
     *        DeviceCMYK.
     *
     * @param[in] _color  the colour.
     * @param[in] _fill   true for the fill colour (lower-case operators), false
     *                    for the stroke colour (upper-case).
     * @return the operators, ending in a newline.
     */
    inline
    std::string
    pdf_set_color(
        const DPdfColor& _color,
        bool             _fill
    )
    {
        switch (_color.space)
        {
        case DPdfColorSpace::gray:
            return pdf_num(_color.r) + (_fill ? " g\n" : " G\n");

        case DPdfColorSpace::cmyk:
            return pdf_num(_color.c) + " " + pdf_num(_color.m) + " " +
                   pdf_num(_color.y) + " " + pdf_num(_color.k) +
                   (_fill ? " k\n" : " K\n");

        case DPdfColorSpace::rgb:
        default:
            return pdf_num(_color.r) + " " + pdf_num(_color.g) + " " +
                   pdf_num(_color.b) + (_fill ? " rg\n" : " RG\n");
        }
    }

#if D_INTERNAL_PDF_OS_WINDOWS

    /**
     * @brief Breaks a time down into local time, with localtime_s.
     *
     * @param[in]  _time   the time.
     * @param[out] _parts  receives its parts.
     * @return true if the C library could break it down.
     */
    inline
    bool
    pdf_local_time(
        const std::time_t& _time,
        std::tm&           _parts
    )
    {
        return (::localtime_s(&_parts,
                              &_time) == 0);
    }

#else  // !D_INTERNAL_PDF_OS_WINDOWS

    /**
     * @brief Breaks a time down into local time, with std::localtime.
     *
     * @param[in]  _time   the time.
     * @param[out] _parts  receives its parts.
     * @return true if the C library could break it down.
     */
    inline
    bool
    pdf_local_time(
        const std::time_t& _time,
        std::tm&           _parts
    )
    {
        const std::tm* const local = std::localtime(&_time);

        if (local == D_NULLPTR)
        {
            return false;
        }

        _parts = *local;

        return true;
    }

#endif  // D_INTERNAL_PDF_OS_WINDOWS

    /**
     * @brief Gives the local time now as a PDF date string, "D:YYYYMMDDHHmmSS".
     *
     * @return the date string; empty where the C library cannot break the time
     *         down or it does not take those 16 characters, as the C writer's
     *         d_pdf_creation_date.
     */
    inline
    std::string
    pdf_creation_date()
    {
        const std::time_t now   = std::time(D_NULLPTR);
        std::tm           parts = std::tm();
        char              buf[32];  // filled before it is read

        if ( (!pdf_local_time(now,
                              parts)) ||
             (std::strftime(buf,
                            sizeof(buf),
                            "D:%Y%m%d%H%M%S",
                            &parts) != 16u) )
        {
            return std::string();
        }

        return std::string(buf);
    }

#if D_ENV_COMPILER_MSVC_FAMILY

    /**
     * @brief Opens a file to write in binary, with fopen_s: the Microsoft
     *        runtime deprecates fopen (an error under /sdl).
     *
     * @param[in] _path  the file's path; not null.
     * @return the file, or nullptr if it will not open.
     */
    inline
    std::FILE*
    pdf_open_write(
        const char* _path
    )
    {
        std::FILE* fp = D_NULLPTR;

        if (::fopen_s(&fp,
                      _path,
                      "wb") != 0)
        {
            return D_NULLPTR;
        }

        return fp;
    }

#else  // !D_ENV_COMPILER_MSVC_FAMILY

    /**
     * @brief Opens a file to write in binary, with std::fopen.
     *
     * @param[in] _path  the file's path; not null.
     * @return the file, or nullptr if it will not open.
     */
    inline
    std::FILE*
    pdf_open_write(
        const char* _path
    )
    {
        return std::fopen(_path,
                          "wb");
    }

#endif  // D_ENV_COMPILER_MSVC_FAMILY

    /**
     * @brief Records where an object starts and writes its "N 0 obj" marker.
     *
     * @param[in,out] _out      the file so far.
     * @param[in,out] _offsets  each object's byte offset, by number.
     * @param[in]     _obj_num  the object's number.
     */
    inline
    void
    pdf_begin_object(
        std::string&              _out,
        std::vector<std::size_t>& _offsets,
        int                       _obj_num
    )
    {
        _offsets[static_cast<std::size_t>(_obj_num)] = _out.size();

        char buf[32];  // filled before it is read
        std::snprintf(buf,
                      sizeof(buf),
                      "%d 0 obj\n",
                      _obj_num);
        _out += buf;

        return;
    }

    /**
     * @brief Compresses bytes in zlib's framing, which FlateDecode reads.
     *
     * @param[in]  _in     the bytes.
     * @param[in]  _level  Flate's level, 1 to 9, or 0 for the build's knob.
     * @param[out] _out    the compressed bytes; empty on failure.
     * @return true if they compressed; false when the build has no zlib or the
     *         kernel fails, and the caller then writes the stream raw.
     */
    inline
    bool
    pdf_deflate(
        const std::string& _in,
        int                _level,
        std::string&       _out
    )
    {
        const struct dj_compress_options options =
            d_compress_at_level(static_cast<int32_t>(_level));
        std::size_t bound = 0;
        std::size_t size  = 0;

        _out.clear();

        if ( (d_compress_bound(D_CODEC_ID_ZLIB,
                               _in.size(),
                               &options,
                               &bound) != D_PACK_STATUS_OK) ||
             (bound == 0) )
        {
            return false;
        }

        _out.resize(bound);

        if (d_compress(D_CODEC_ID_ZLIB,
                       _in.data(),
                       _in.size(),
                       &options,
                       &_out[0],
                       _out.size(),
                       &size) != D_PACK_STATUS_OK)
        {
            _out.clear();

            return false;
        }

        _out.resize(size);

        return true;
    }

    /**
     * @brief PNG's Paeth predictor: of the left, upper and upper-left bytes,
     *        the one nearest their sum less the upper-left.
     *
     * @param[in] _a  the byte to the left.
     * @param[in] _b  the byte above.
     * @param[in] _c  the byte above and to the left.
     * @return the predicted byte.
     */
    inline
    unsigned
    pdf_png_paeth(
        unsigned _a,
        unsigned _b,
        unsigned _c
    )
    {
        const int p  = static_cast<int>(_a + _b) - static_cast<int>(_c);
        const int pa = (p > static_cast<int>(_a)) ? (p - static_cast<int>(_a))
                                                  : (static_cast<int>(_a) - p);
        const int pb = (p > static_cast<int>(_b)) ? (p - static_cast<int>(_b))
                                                  : (static_cast<int>(_b) - p);
        const int pc = (p > static_cast<int>(_c)) ? (p - static_cast<int>(_c))
                                                  : (static_cast<int>(_c) - p);

        if ( (pa <= pb) &&
             (pa <= pc) )
        {
            return _a;
        }

        return (pb <= pc) ? _b : _c;
    }

    /**
     * @brief Passes one row through one of PNG's five filters: 0 None, 1 Sub, 2
     *        Up, 3 Average, 4 Paeth.
     *
     * @param[in]  _filter  the filter, 0 to 4.
     * @param[in]  _row     the row's bytes.
     * @param[in]  _above   the row above's bytes; zeros for the first row.
     * @param[in]  _length  the row's length, in bytes.
     * @param[in]  _bpp     bytes a pixel.
     * @param[out] _out     the filtered row, _length bytes.
     * @return the sum of the filtered bytes' magnitudes as signed bytes, the
     *         measure a PNG writer chooses a filter by.
     */
    inline
    unsigned long
    pdf_png_filter_row(
        unsigned             _filter,
        const unsigned char* _row,
        const unsigned char* _above,
        std::size_t          _length,
        std::size_t          _bpp,
        unsigned char*       _out
    )
    {
        unsigned long sum = 0;

        for (std::size_t i = 0; i < _length; ++i)
        {
            const unsigned a         = (i >= _bpp) ? _row[i - _bpp] : 0u;
            const unsigned b         = _above[i];
            const unsigned c         = (i >= _bpp) ? _above[i - _bpp] : 0u;
            unsigned       predicted = 0u;

            switch (_filter)
            {
                case 1:  predicted = a;                           break;
                case 2:  predicted = b;                           break;
                case 3:  predicted = (a + b) / 2u;                break;
                case 4:  predicted = pdf_png_paeth(a,
                                                   b,
                                                   c);      break;
                default: predicted = 0u;                          break;
            }

            unsigned char value =
                static_cast<unsigned char>((_row[i] - predicted) & 0xffu);
            _out[i] = value;
            sum    += (value < 128u) ? value : (256u - value);
        }

        return sum;
    }

    /**
     * @brief Predicts samples as FlateDecode's /Predictor 15 reads them: each
     *        row led by the filter that gives it the least sum, then the row
     *        through it.
     *
     * @param[in] _samples  the samples, row by row.
     * @param[in] _width    pixels a row.
     * @param[in] _height   how many rows.
     * @param[in] _colors   bytes a pixel.
     * @return the predicted bytes, one filter byte more a row.
     */
    inline
    std::string
    pdf_png_predict(
        const std::string& _samples,
        std::size_t        _width,
        std::size_t        _height,
        std::size_t        _colors
    )
    {
        const std::size_t          stride = _width * _colors;
        std::vector<unsigned char> above(stride,
                                         0u);
        std::vector<unsigned char> trial(stride + 1u,
                                         0u);
        std::vector<unsigned char> best(stride + 1u,
                                        0u);
        std::string                out;

        out.reserve(_height * (stride + 1u));

        for (std::size_t y = 0; y < _height; ++y)
        {
            const unsigned char* row = reinterpret_cast<const unsigned char*>(
                                           _samples.data() + (y * stride));
            unsigned long        least = 0;

            for (unsigned filter = 0; filter < 5u; ++filter)
            {
                const unsigned long sum = pdf_png_filter_row(filter,
                                                             row,
                                                             above.data(),
                                                             stride,
                                                             _colors,
                                                             &trial[1]);

                if ( (filter == 0u) ||
                     (sum < least) )
                {
                    least    = sum;
                    trial[0] = static_cast<unsigned char>(filter);
                    best.swap(trial);
                }
            }

            out.append(reinterpret_cast<const char*>(best.data()),
                       best.size());
            above.assign(row,
                         row + stride);
        }

        return out;
    }

NS_END  // internal


//==============================================================================
// 2.  BUILT-IN BACKEND
//==============================================================================

// DBuiltinPdfBackend
//   class: zero-dependency DPdfBackend producing an uncompressed
// PDF 1.4 document with the standard-14 fonts.  Drawing operations
// are recorded per page and serialized on demand.  This backend
// covers the common subset (text, lines, rectangles), vector paths,
// graphics state, raster images (RGB / RGBA / gray), and metadata.
// Its streams are FlateDecode, an image's after PNG's predictors,
// unless the build's knob (D_CFG_PDF_COMPRESS) or set_compression
// says raw, or the build has no zlib; it reports no font embedding,
// outline, annotation, or encryption support. Its C twin,
// c/util/pdf/pdf_builtin_writer.h, writes the same file, byte for byte, and
// reads the same knob.
class DBuiltinPdfBackend : public DPdfBackend
{
private:
    // op_kind
    //   enum: discriminator for a recorded drawing operation.
    enum class op_kind
    {
        text          = 0,
        line          = 1,
        rect          = 2,
        path          = 3,
        save_state    = 4,
        restore_state = 5,
        image         = 6
    };

    // DDrawOp
    //   struct: a single recorded drawing operation.  A flat record
    // (rather than a variant) keeps the type C++11-trivial to store.
    struct DDrawOp
    {
        op_kind kind;

        // text
        DPdfPoint    text_at;
        std::string  text;
        DPdfBaseFont font;
        DPdfUnit     font_size;
        DPdfColor    text_color;

        // line
        DPdfPoint a;
        DPdfPoint b;

        // rect
        DPdfRect rect;

        // path
        DPdfPath path;

        // image: index into the backend's image table, and the
        // destination rectangle the image is scaled into
        std::size_t image_index;
        DPdfRect    image_dest;

        // shared paint (line / rect / path)
        DPdfPaint paint;

        /**
         * @brief Constructs a text operation with nothing to draw: 10-point
         *        Courier, black.
         */
        DDrawOp()
            : kind(op_kind::text),
              text_at(),
              text(),
              font(DPdfBaseFont::courier),
              font_size(10.0),
              text_color(DPdfColor::black()),
              a(),
              b(),
              rect(),
              path(),
              image_index(0),
              image_dest(),
              paint()
        {}
    };

    // DPageRecord
    //   struct: a page's size and ordered drawing operations.
    struct DPageRecord
    {
        DPdfSize             size;
        std::vector<DDrawOp> ops;

        /**
         * @brief Constructs an empty US Letter page.
         */
        DPageRecord()
            : size(612.0,
                   792.0),
              ops()
        {}
    };

    // DMetaEntry
    //   struct: one document information key/value pair.
    struct DMetaEntry
    {
        std::string key;
        std::string value;
    };

public:
    /**
     * @brief Constructs a backend with no document, its compression left to the
     *        build's knobs.
     */
    DBuiltinPdfBackend()
        : m_pages(),
          m_meta(),
          m_images(),
          m_open(false),
          m_page_open(false),
          m_compression(DPdfCompression::by_default),
          m_level(0)
    {}

    // document lifecycle

    /**
     * @brief Begins a document, discarding any pages, metadata and images
     *        recorded before.
     */
    void begin_document() D_OVERRIDE
    {
        m_pages.clear();
        m_meta.clear();
        m_images.clear();
        m_open      = true;
        m_page_open = false;

        return;
    }

    /**
     * @brief Ends the document, closing a page still open.
     */
    void end_document() D_OVERRIDE
    {
        // close a still-open page defensively
        if (m_page_open)
        {
            end_page();
        }

        m_open = false;

        return;
    }

    // page lifecycle

    /**
     * @brief Begins a page, closing one still open.
     *
     * @param[in] _size  the page's size, in points.
     */
    void begin_page(
        const DPdfSize& _size
    ) D_OVERRIDE
    {
        // implicitly close a previous page if the caller forgot
        if (m_page_open)
        {
            end_page();
        }

        DPageRecord page;
        page.size = _size;

        m_pages.push_back(static_cast<DPageRecord&&>(page));
        m_page_open = true;

        return;
    }

    /**
     * @brief Ends the current page.
     */
    void end_page() D_OVERRIDE
    {
        m_page_open = false;

        return;
    }

    // text

    /**
     * @brief Records a line of text on the last page; with no page, does
     *        nothing.
     *
     * @param[in] _at     where its baseline starts.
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
        if (m_pages.empty())
        {
            return;
        }

        DDrawOp op;
        op.kind       = op_kind::text;
        op.text_at    = _at;
        op.text       = _text;
        op.font       = _font.family;
        op.font_size  = _font.size;
        op.text_color = _color;

        m_pages.back().ops.push_back(
            static_cast<DDrawOp&&>(op));

        return;
    }

    // vector graphics

    /**
     * @brief Records a straight line on the last page; with no page, does
     *        nothing.
     *
     * @param[in] _from   where it starts.
     * @param[in] _to     where it ends.
     * @param[in] _paint  the stroke.
     */
    void draw_line(
        const DPdfPoint& _from,
        const DPdfPoint& _to,
        const DPdfPaint& _paint
    ) D_OVERRIDE
    {
        if (m_pages.empty())
        {
            return;
        }

        DDrawOp op;
        op.kind  = op_kind::line;
        op.a     = _from;
        op.b     = _to;
        op.paint = _paint;

        m_pages.back().ops.push_back(
            static_cast<DDrawOp&&>(op));

        return;
    }

    /**
     * @brief Records a rectangle on the last page; with no page, does nothing.
     *
     * @param[in] _rect   the rectangle.
     * @param[in] _paint  the paint.
     */
    void draw_rect(
        const DPdfRect&  _rect,
        const DPdfPaint& _paint
    ) D_OVERRIDE
    {
        if (m_pages.empty())
        {
            return;
        }

        DDrawOp op;
        op.kind  = op_kind::rect;
        op.rect  = _rect;
        op.paint = _paint;

        m_pages.back().ops.push_back(
            static_cast<DDrawOp&&>(op));

        return;
    }

    /**
     * @brief Records a vector path on the last page, curves and fills as they
     *        are; with no page, does nothing.
     *
     * @param[in] _path   the path.
     * @param[in] _paint  the paint.
     */
    void draw_path(
        const DPdfPath&  _path,
        const DPdfPaint& _paint
    ) D_OVERRIDE
    {
        if (m_pages.empty())
        {
            return;
        }

        DDrawOp op;
        op.kind  = op_kind::path;
        op.path  = _path;
        op.paint = _paint;

        m_pages.back().ops.push_back(
            static_cast<DDrawOp&&>(op));

        return;
    }

    /**
     * @brief Records a push of the graphics state (q) on the last page; with no
     *        page, does nothing.
     */
    void save_state() D_OVERRIDE
    {
        if (m_pages.empty())
        {
            return;
        }

        DDrawOp op;
        op.kind = op_kind::save_state;

        m_pages.back().ops.push_back(
            static_cast<DDrawOp&&>(op));

        return;
    }

    /**
     * @brief Records a pop of the graphics state (Q) on the last page; with no
     *        page, does nothing.
     */
    void restore_state() D_OVERRIDE
    {
        if (m_pages.empty())
        {
            return;
        }

        DDrawOp op;
        op.kind = op_kind::restore_state;

        m_pages.back().ops.push_back(
            static_cast<DDrawOp&&>(op));

        return;
    }

    /**
     * @brief Records a raster image on the last page, to be embedded once as an
     *        XObject; with no page, or an image that is not valid(), does
     *        nothing.
     *
     * @param[in] _image  the image.
     * @param[in] _dest   the rectangle it is scaled into, in user space.
     */
    void draw_image(
        const DPdfImage& _image,
        const DPdfRect&  _dest
    ) D_OVERRIDE
    {
        if ( (m_pages.empty()) ||
             (!_image.valid()) )
        {
            return;
        }

        // store the image and record an op referencing it by index
        m_images.push_back(_image);

        DDrawOp op;
        op.kind        = op_kind::image;
        op.image_index = (m_images.size() - 1);
        op.image_dest  = _dest;

        m_pages.back().ops.push_back(
            static_cast<DDrawOp&&>(op));

        return;
    }

    // metadata

    /**
     * @brief Sets a metadata key's value.
     *
     * @note A recognized key is kept by its PDF name, whichever of its two
     *       names it was given ("title" or "Title"), so either replaces the
     *       other in its place; any other key is kept as given, and left out of
     *       the file.
     *
     * @param[in] _key    the key.
     * @param[in] _value  its value.
     */
    void set_metadata(
        const std::string& _key,
        const std::string& _value
    ) D_OVERRIDE
    {
        const std::string pdfkey = m_info_key_name(_key);
        const std::string key    = pdfkey.empty() ? _key : pdfkey;

        for (std::size_t i = 0; i < m_meta.size(); ++i)
        {
            if (m_meta[i].key == key)
            {
                m_meta[i].value = _value;

                return;
            }
        }

        DMetaEntry e;
        e.key   = key;
        e.value = _value;

        m_meta.push_back(static_cast<DMetaEntry&&>(e));

        return;
    }

    // introspection

    /**
     * @brief Reports text, vector graphics, metadata and images; compression as
     *        m_compressing() says; no custom fonts, outlines, annotations or
     *        encryption.
     *
     * @return the feature set.
     */
    DPdfCapabilities capabilities() const D_OVERRIDE
    {
        DPdfCapabilities caps;

        caps.text            = true;
        caps.vector_graphics = true;
        caps.metadata        = true;
        caps.images          = true;
        caps.custom_fonts    = false;
        caps.outlines        = false;
        caps.annotations     = false;
        caps.encryption      = false;
        caps.compression     = m_compressing();

        return caps;
    }

    /**
     * @brief Sets how the next document's streams are written: as the build's
     *        knob says (by_default), FlateDecode (flate), or raw (none).
     *
     * @note FlateDecode needs zlib in the build; without it the streams are
     *       raw, and capabilities().compression says so.
     *
     * @param[in] _compression  the setting.
     */
    void set_compression(
        DPdfCompression _compression
    )
#if (D_INTERNAL_PDF_COMPRESS_VIRTUAL == 1)
        D_OVERRIDE
#endif  // D_INTERNAL_PDF_COMPRESS_VIRTUAL
    {
        m_compression = _compression;

        return;
    }

    /**
     * @brief Sets Flate's level for the next document's streams.
     *
     * @param[in] _level  1 to 9, or 0 for the build's knob,
     *                    D_CFG_PDF_COMPRESS_LEVEL.
     * @return true if the level is taken; false, changing nothing, for any
     *         other level.
     */
    bool set_compression_level(
        int _level
    )
#if (D_INTERNAL_PDF_COMPRESS_VIRTUAL == 1)
        D_OVERRIDE
#endif  // D_INTERNAL_PDF_COMPRESS_VIRTUAL
    {
        if ( (_level < 0) ||
             (_level > 9) )
        {
            return false;
        }

        m_level = _level;

        return true;
    }

    /**
     * @brief Gives the level the streams are written at.
     *
     * @return the level set, or the knob's where it is 0.
     */
    int compression_level() const D_NOEXCEPT
    {
        return (m_level > 0) ? m_level
                             : static_cast<int>(D_INTERNAL_PDF_COMPRESS_LEVEL);
    }

    // output

    /**
     * @brief Writes the document to a string.
     *
     * @return the PDF's bytes.
     */
    std::string serialize() D_OVERRIDE
    {
        return m_build_document();
    }

    /**
     * @brief Writes the document to a file.
     *
     * @param[in] _path  the file's path.
     * @return true if every byte was written; false for a null path or a file
     *         that will not open.
     */
    bool save(
        const char* _path
    ) D_OVERRIDE
    {
        if (!_path)
        {
            return false;
        }

        std::FILE* const fp = internal::pdf_open_write(_path);

        if (!fp)
        {
            return false;
        }

        std::string pdf     = m_build_document();
        std::size_t written =
            std::fwrite(pdf.data(),
                        1,
                        pdf.size(),
                        fp);

        std::fclose(fp);

        return (written == pdf.size());
    }

private:
    // internal: font collection

    /**
     * @brief Gathers the distinct base-font names the text operations of every
     *        page use.
     *
     * @return the names; Courier always first, so every page has a usable font
     *         resource.
     */
    std::vector<std::string> m_collect_fonts() const
    {
        std::vector<std::string> names;

        names.push_back(base_font_name(DPdfBaseFont::courier));

        for (std::size_t p = 0; p < m_pages.size(); ++p)
        {
            const std::vector<DDrawOp>& ops = m_pages[p].ops;

            for (std::size_t i = 0; i < ops.size(); ++i)
            {
                if (ops[i].kind != op_kind::text)
                {
                    continue;
                }

                std::string nm = base_font_name(ops[i].font);
                bool        seen = false;

                for (std::size_t k = 0; k < names.size(); ++k)
                {
                    if (names[k] == nm)
                    {
                        seen = true;
                        break;
                    }
                }

                if (!seen)
                {
                    names.push_back(nm);
                }
            }
        }

        return names;
    }

    /**
     * @brief Gives a base font's resource index, /F1, /F2 and so on, in the
     *        collected list.
     *
     * @param[in] _names  the collected names.
     * @param[in] _name   the font's name.
     * @return the 1-based index, or 1 where the name is not in the list.
     */
    static
    std::size_t m_font_index(
        const std::vector<std::string>& _names,
        const std::string&              _name
    )
    {
        for (std::size_t i = 0; i < _names.size(); ++i)
        {
            if (_names[i] == _name)
            {
                return (i + 1);
            }
        }

        return 1;
    }

    // internal: content stream

    /**
     * @brief Writes one page's recorded operations, in order, as a content
     *        stream.
     *
     * @param[in] _page   the page.
     * @param[in] _fonts  the collected font names.
     * @return the content stream's bytes.
     */
    std::string m_build_content_stream(
        const DPageRecord&              _page,
        const std::vector<std::string>& _fonts
    ) const
    {
        std::string s;

        for (std::size_t i = 0; i < _page.ops.size(); ++i)
        {
            m_emit_op(s,
                      _page.ops[i],
                      _fonts);
        }

        return s;
    }

    /**
     * @brief Writes one recorded operation's operators.
     *
     * @param[in,out] _s      the content stream so far.
     * @param[in]     _op     the operation.
     * @param[in]     _fonts  the collected font names.
     */
    static
    void m_emit_op(
        std::string&                    _s,
        const DDrawOp&                  _op,
        const std::vector<std::string>& _fonts
    )
    {
        switch (_op.kind)
        {
            case op_kind::text:
                m_emit_text_op(_s,
                               _op,
                               _fonts);
                break;
            case op_kind::line:
                m_emit_line_op(_s,
                               _op);
                break;
            case op_kind::save_state:
                _s += "q\n";
                break;
            case op_kind::restore_state:
                _s += "Q\n";
                break;
            case op_kind::path:
                m_emit_paint_setup(_s,
                                   _op.paint);
                m_emit_path_geometry(_s,
                                     _op.path);
                _s += m_paint_suffix(_op.paint);
                break;
            case op_kind::image:
                m_emit_image_op(_s,
                                _op);
                break;
            default:
                m_emit_rect_op(_s,
                               _op);
                break;
        }

        return;
    }

    /**
     * @brief Writes a text run: BT, its font and size, its colour, its position
     *        as a text matrix, the escaped string, ET.
     *
     * @param[in,out] _s      the content stream so far.
     * @param[in]     _op     the text operation.
     * @param[in]     _fonts  the collected font names.
     */
    static
    void m_emit_text_op(
        std::string&                    _s,
        const DDrawOp&                  _op,
        const std::vector<std::string>& _fonts
    )
    {
        std::size_t fidx = m_font_index(_fonts,
                                        base_font_name(_op.font));

        _s += "BT\n";
        _s += "/F" + internal::pdf_num(static_cast<double>(fidx)) + " " +
              internal::pdf_num(_op.font_size) + " Tf\n";
        _s += internal::pdf_set_color(_op.text_color,
                                      true);
        _s += "1 0 0 1 " +
              internal::pdf_num(_op.text_at.x) + " " +
              internal::pdf_num(_op.text_at.y) + " Tm\n";
        _s += "(" + internal::pdf_escape_text(_op.text) + ") Tj\n";
        _s += "ET\n";

        return;
    }

    /**
     * @brief Writes a stroked segment with its width and colour.
     *
     * @param[in,out] _s   the content stream so far.
     * @param[in]     _op  the line operation.
     */
    static
    void m_emit_line_op(
        std::string&   _s,
        const DDrawOp& _op
    )
    {
        _s += internal::pdf_num(_op.paint.line_width) + " w\n";
        _s += internal::pdf_set_color(_op.paint.stroke,
                                      false);
        _s += internal::pdf_num(_op.a.x) + " " +
              internal::pdf_num(_op.a.y) + " m " +
              internal::pdf_num(_op.b.x) + " " +
              internal::pdf_num(_op.b.y) + " l S\n";

        return;
    }

    /**
     * @brief Places an image: q, a cm matrix that maps the unit square to the
     *        destination rectangle, the XObject's Do, Q.
     *
     * @param[in,out] _s   the content stream so far.
     * @param[in]     _op  the image operation.
     */
    static
    void m_emit_image_op(
        std::string&   _s,
        const DDrawOp& _op
    )
    {
        const DPdfRect& d = _op.image_dest;

        _s += "q\n";
        _s += internal::pdf_num(d.width) + " 0 0 " +
              internal::pdf_num(d.height) + " " +
              internal::pdf_num(d.x) + " " +
              internal::pdf_num(d.y) + " cm\n";
        _s += "/Im" +
              internal::pdf_num(static_cast<double>(_op.image_index)) +
              " Do\n";
        _s += "Q\n";

        return;
    }

    /**
     * @brief Writes a rectangle with its paint's fill and stroke state.
     *
     * @param[in,out] _s   the content stream so far.
     * @param[in]     _op  the rectangle operation.
     */
    static
    void m_emit_rect_op(
        std::string&   _s,
        const DDrawOp& _op
    )
    {
        m_emit_paint_setup(_s,
                           _op.paint);
        _s += internal::pdf_num(_op.rect.x) + " " +
              internal::pdf_num(_op.rect.y) + " " +
              internal::pdf_num(_op.rect.width) + " " +
              internal::pdf_num(_op.rect.height) + " re";
        _s += m_paint_suffix(_op.paint);

        return;
    }

    /**
     * @brief Writes the fill-colour, stroke-colour and line-width operators a
     *        paint implies, ahead of a path's geometry.
     *
     * @param[in,out] _s      the content stream so far.
     * @param[in]     _paint  the paint.
     */
    static
    void m_emit_paint_setup(
        std::string&     _s,
        const DPdfPaint& _paint
    )
    {
        if (_paint.do_fill)
        {
            _s += internal::pdf_set_color(_paint.fill,
                                          true);
        }

        if (_paint.do_stroke)
        {
            _s += internal::pdf_num(_paint.line_width) + " w\n";
            _s += internal::pdf_set_color(_paint.stroke,
                                          false);
        }

        return;
    }

    /**
     * @brief Writes a path's construction operators: m, l, c and h.
     *
     * @param[in,out] _s     the content stream so far.
     * @param[in]     _path  the path.
     */
    static
    void m_emit_path_geometry(
        std::string&    _s,
        const DPdfPath& _path
    )
    {
        const std::vector<DPdfPathSegment>& segs = _path.segments();

        for (std::size_t i = 0; i < segs.size(); ++i)
        {
            const DPdfPathSegment& seg = segs[i];

            if (seg.verb == DPdfPathVerb::move_to)
            {
                _s += internal::pdf_num(seg.p0.x) + " " +
                      internal::pdf_num(seg.p0.y) + " m\n";

                continue;
            }

            if (seg.verb == DPdfPathVerb::line_to)
            {
                _s += internal::pdf_num(seg.p0.x) + " " +
                      internal::pdf_num(seg.p0.y) + " l\n";

                continue;
            }

            if (seg.verb == DPdfPathVerb::curve_to)
            {
                _s += internal::pdf_num(seg.p0.x) + " " +
                      internal::pdf_num(seg.p0.y) + " " +
                      internal::pdf_num(seg.p1.x) + " " +
                      internal::pdf_num(seg.p1.y) + " " +
                      internal::pdf_num(seg.p2.x) + " " +
                      internal::pdf_num(seg.p2.y) + " c\n";

                continue;
            }

            // close
            _s += "h\n";
        }

        return;
    }

    /**
     * @brief Gives the path-painting operator a paint implies.
     *
     * @param[in] _paint  the paint.
     * @return "B" to fill and stroke, "f" to fill, "S" to stroke, "n" for
     *         neither.
     */
    static
    std::string m_paint_suffix(
        const DPdfPaint& _paint
    )
    {
        if ( (_paint.do_fill) &&
             (_paint.do_stroke) )
        {
            return " B\n";
        }

        if (_paint.do_fill)
        {
            return " f\n";
        }

        if (_paint.do_stroke)
        {
            return " S\n";
        }

        return " n\n";
    }

    /**
     * @brief Tells whether this document's streams are written with
     *        FlateDecode.
     *
     * @return true if the setting asks for it, or leaves it to the knob and the
     *         knob does, and the build has zlib.
     */
    bool m_compressing() const
    {
        const bool wanted =
            ( (m_compression == DPdfCompression::flate) ||
              ( (m_compression == DPdfCompression::by_default) &&
                (D_INTERNAL_PDF_COMPRESS != 0) ) );

        return ( (wanted) &&
                 (d_codec_can_compress(D_CODEC_ID_ZLIB) != 0) );
    }

    /**
     * @brief Gives an image's samples as its stream holds them.
     *
     * @note Gray and RGB embed as they are; RGBA is composited over white into
     *       RGB, as this backend writes no soft mask. A richer backend can
     *       override draw_image for true alpha.
     *
     * @param[in]  _img     the image.
     * @param[out] _colors  the stream's samples per pixel.
     * @param[out] _space   the stream's colour space, such as "/DeviceRGB".
     * @return the samples.
     */
    static
    std::string m_image_samples(
        const DPdfImage& _img,
        std::size_t&     _colors,
        const char*&     _space
    )
    {
        std::string data;
        std::size_t px = _img.width * _img.height;

        _colors = 3;
        _space  = "/DeviceRGB";

        if (_img.format == DPdfImageFormat::gray)
        {
            _colors = 1;
            _space  = "/DeviceGray";
            data.assign(reinterpret_cast<const char*>(_img.samples.data()),
                        px);

            return data;
        }

        if (_img.format == DPdfImageFormat::rgb)
        {
            data.assign(reinterpret_cast<const char*>(_img.samples.data()),
                        px * 3);

            return data;
        }

        data.reserve(px * 3);

        for (std::size_t i = 0; i < px; ++i)
        {
            unsigned r = _img.samples[(i * 4) + 0];
            unsigned g = _img.samples[(i * 4) + 1];
            unsigned b = _img.samples[(i * 4) + 2];
            unsigned a = _img.samples[(i * 4) + 3];

            // out = src*a + white*(1-a), all in 0..255
            unsigned cr = (r * a + 255 * (255 - a)) / 255;
            unsigned cg = (g * a + 255 * (255 - a)) / 255;
            unsigned cb = (b * a + 255 * (255 - a)) / 255;

            data.push_back(static_cast<char>(cr & 0xff));
            data.push_back(static_cast<char>(cg & 0xff));
            data.push_back(static_cast<char>(cb & 0xff));
        }

        return data;
    }

    /**
     * @brief Writes one image XObject.
     *
     * @note With Flate, its samples go through PNG's predictors, a filter
     *       chosen a row, then Flate, and its dictionary says how to undo both;
     *       without it, or where Flate fails, the samples are written raw.
     *
     * @param[in,out] _out      the file so far.
     * @param[in,out] _offsets  each object's byte offset, by number.
     * @param[in]     _obj_num  the object's number.
     * @param[in]     _img      the image.
     * @param[in]     _flate    true to compress.
     * @param[in]     _level    Flate's level.
     */
    static
    void m_emit_image_object(
        std::string&              _out,
        std::vector<std::size_t>& _offsets,
        int                       _obj_num,
        const DPdfImage&          _img,
        bool                      _flate,
        int                       _level
    )
    {
        std::size_t colors = 3;
        const char* cs     = "/DeviceRGB";
        std::string data   = m_image_samples(_img,
                                             colors,
                                             cs);
        std::string packed;

        _flate = ( (_flate) &&
                   (internal::pdf_deflate(internal::pdf_png_predict(data,
                                                                    _img.width,
                                                                    _img.height,
                                                                    colors),
                                          _level,
                                          packed)) );

        internal::pdf_begin_object(_out,
                                   _offsets,
                                   _obj_num);
        _out += "<< /Type /XObject /Subtype /Image";
        char buf[160];  // filled before it is read
        std::snprintf(buf,
                      sizeof(buf),
                      " /Width %zu /Height %zu",
                      _img.width,
                      _img.height);
        _out += buf;
        _out += " /ColorSpace ";
        _out += cs;
        _out += " /BitsPerComponent 8";

        if (_flate)
        {
            std::snprintf(
                     buf,
                     sizeof(buf),
                     " /Filter /FlateDecode /DecodeParms << /Predictor"
                     " 15 /Colors %zu /BitsPerComponent 8 /Columns %zu"
                     " >>",
                     colors,
                     _img.width);
            _out += buf;
            data.swap(packed);
        }

        _out += " /Length ";
        std::snprintf(buf,
                      sizeof(buf),
                      "%zu",
                      data.size());
        _out += buf;
        _out += " >>\n";
        _out += "stream\n";
        _out += data;
        _out += "\nendstream\n";
        _out += "endobj\n";

        return;
    }

    /**
     * @brief Writes a page's content stream object.
     *
     * @note With Flate it is compressed, and ends with an end-of-line before
     *       endstream, as compressed bytes need; raw, it is written as it
     *       always was.
     *
     * @param[in,out] _out      the file so far.
     * @param[in,out] _offsets  each object's byte offset, by number.
     * @param[in]     _obj_num  the object's number.
     * @param[in]     _content  the content stream.
     * @param[in]     _flate    true to compress.
     * @param[in]     _level    Flate's level.
     */
    static
    void m_emit_content_object(
        std::string&              _out,
        std::vector<std::size_t>& _offsets,
        int                       _obj_num,
        const std::string&        _content,
        bool                      _flate,
        int                       _level
    )
    {
        std::string packed;

        _flate = ( (_flate) &&
                   (internal::pdf_deflate(_content,
                                          _level,
                                          packed)) );

        internal::pdf_begin_object(_out,
                                   _offsets,
                                   _obj_num);
        _out += "<< /Length ";
        char buf[64];  // filled before it is read
        std::snprintf(buf,
                      sizeof(buf),
                      "%zu",
                      _flate ? packed.size() : _content.size());
        _out += buf;
        _out += _flate ? " /Filter /FlateDecode >>\n" : " >>\n";
        _out += "stream\n";
        _out += _flate ? packed : _content;
        _out += _flate ? "\nendstream\n" : "endstream\n";
        _out += "endobj\n";

        return;
    }

    // internal: document assembly

    // DLayout
    //   struct: a document's object numbering and its shared resource
    // dictionaries.  Object layout: 1 Catalog, 2 Pages, 3 Info, then F
    // font objects, then I image XObjects, then a (page-dict, content)
    // pair per page.
    struct DLayout
    {
        std::size_t font_count;
        std::size_t image_count;
        std::size_t page_count;
        bool        synth_page;
        int         first_font_obj;
        int         first_image_obj;
        int         first_page_obj;
        std::size_t total_objs;
        std::string res_fonts;
        std::string res_xobjects;
    };

    /**
     * @brief Numbers the objects and builds the Font and XObject resource
     *        sub-dictionaries every page shares.
     *
     * @note An image's name matches the /ImN its content stream uses, N being
     *       its index in the document. A document with no pages gets one blank
     *       Letter page.
     *
     * @param[in] _fonts  the collected font names.
     * @return the layout.
     */
    DLayout m_plan_layout(
        const std::vector<std::string>& _fonts
    ) const
    {
        DLayout layout = DLayout();

        layout.font_count      = _fonts.size();
        layout.image_count     = m_images.size();
        layout.synth_page      = m_pages.empty();
        layout.page_count      = layout.synth_page ? 1 : m_pages.size();
        layout.first_font_obj  = 4;
        layout.first_image_obj = static_cast<int>(4 + layout.font_count);
        layout.first_page_obj  =
            static_cast<int>(4 + layout.font_count + layout.image_count);
        layout.total_objs = 3 + layout.font_count + layout.image_count +
                            (2 * layout.page_count);

        char buf[64];  // filled before it is read
        for (std::size_t f = 0; f < layout.font_count; ++f)
        {
            std::snprintf(buf,
                          sizeof(buf),
                          "/F%zu %d 0 R ",
                          (f + 1),
                          layout.first_font_obj + static_cast<int>(f));
            layout.res_fonts += buf;
        }

        for (std::size_t im = 0; im < layout.image_count; ++im)
        {
            std::snprintf(buf,
                          sizeof(buf),
                          "/Im%zu %d 0 R ",
                          im,
                          layout.first_image_obj + static_cast<int>(im));
            layout.res_xobjects += buf;
        }

        return layout;
    }

    /**
     * @brief Writes object 1, the catalog, and object 2, the page tree, with a
     *        kid for each page dictionary.
     *
     * @param[in,out] _out      the file so far.
     * @param[in,out] _offsets  each object's byte offset, by number.
     * @param[in]     _layout   the layout.
     */
    static
    void m_emit_catalog_and_tree(
        std::string&              _out,
        std::vector<std::size_t>& _offsets,
        const DLayout&            _layout
    )
    {
        std::string kids;

        internal::pdf_begin_object(_out,
                                   _offsets,
                                   1);
        _out += "<< /Type /Catalog /Pages 2 0 R >>\n";
        _out += "endobj\n";

        char buf[64];  // filled before it is read
        for (std::size_t p = 0; p < _layout.page_count; ++p)
        {
            std::snprintf(buf,
                          sizeof(buf),
                          "%d 0 R ",
                          _layout.first_page_obj + static_cast<int>(2 * p));
            kids += buf;
        }

        internal::pdf_begin_object(_out,
                                   _offsets,
                                   2);
        _out += "<< /Type /Pages /Kids [";
        _out += kids;
        _out += "] /Count ";
        std::snprintf(buf,
                      sizeof(buf),
                      "%zu",
                      _layout.page_count);
        _out += buf;
        _out += " >>\n";
        _out += "endobj\n";

        return;
    }

    /**
     * @brief Writes object 3, the document information dictionary: the
     *        producer, each recognized metadata key by its PDF name, and the
     *        creation date.
     *
     * @note A key not recognized is left out, to keep the dictionary
     *       well-formed.
     *
     * @param[in,out] _out      the file so far.
     * @param[in,out] _offsets  each object's byte offset, by number.
     */
    void m_emit_info(
        std::string&              _out,
        std::vector<std::size_t>& _offsets
    ) const
    {
        internal::pdf_begin_object(_out,
                                   _offsets,
                                   3);
        _out += "<< /Producer (djinterp pdf)";

        for (std::size_t i = 0; i < m_meta.size(); ++i)
        {
            std::string pdfkey = m_info_key_name(m_meta[i].key);

            if (pdfkey.empty())
            {
                continue;
            }

            _out += " /" + pdfkey + " (" +
                    internal::pdf_escape_text(m_meta[i].value) + ")";
        }

        _out += " /CreationDate (" +
                internal::pdf_creation_date() + ") >>\n";
        _out += "endobj\n";

        return;
    }

    /**
     * @brief Writes a Type1 font object for each collected base font.
     *
     * @param[in,out] _out      the file so far.
     * @param[in,out] _offsets  each object's byte offset, by number.
     * @param[in]     _layout   the layout.
     * @param[in]     _fonts    the collected font names.
     */
    static
    void m_emit_fonts(
        std::string&                    _out,
        std::vector<std::size_t>&       _offsets,
        const DLayout&                  _layout,
        const std::vector<std::string>& _fonts
    )
    {
        for (std::size_t f = 0; f < _layout.font_count; ++f)
        {
            internal::pdf_begin_object(
                          _out,
                          _offsets,
                          _layout.first_font_obj + static_cast<int>(f));
            _out += "<< /Type /Font /Subtype /Type1 /BaseFont /";
            _out += _fonts[f];
            _out += " /Encoding /WinAnsiEncoding >>\n";
            _out += "endobj\n";
        }

        return;
    }

    /**
     * @brief Writes a page's dictionary, sharing the layout's resources, and
     *        its content stream object after it.
     *
     * @param[in,out] _out      the file so far.
     * @param[in,out] _offsets  each object's byte offset, by number.
     * @param[in]     _layout   the layout.
     * @param[in]     _fonts    the collected font names.
     * @param[in]     _p        the page's index.
     * @param[in]     _flate    true to compress its content stream.
     */
    void m_emit_page(
        std::string&                    _out,
        std::vector<std::size_t>&       _offsets,
        const DLayout&                  _layout,
        const std::vector<std::string>& _fonts,
        std::size_t                     _p,
        bool                            _flate
    ) const
    {
        const int   page_obj    =
            _layout.first_page_obj + static_cast<int>(2 * _p);
        const int   content_obj = page_obj + 1;
        DPdfSize    sz          = _layout.synth_page
                                      ? DPdfSize(612.0, 792.0)
                                      : m_pages[_p].size;
        std::string content;

        if (!_layout.synth_page)
        {
            content = m_build_content_stream(m_pages[_p],
                                             _fonts);
        }

        internal::pdf_begin_object(_out,
                                   _offsets,
                                   page_obj);
        _out += "<< /Type /Page /Parent 2 0 R /MediaBox [0 0 ";
        _out += internal::pdf_num(sz.width) + " " +
                internal::pdf_num(sz.height);
        _out += "] /Resources << /Font << ";
        _out += _layout.res_fonts;
        _out += ">>";

        if (!_layout.res_xobjects.empty())
        {
            _out += " /XObject << ";
            _out += _layout.res_xobjects;
            _out += ">>";
        }

        _out += " >> /Contents ";
        char buf[64];  // filled before it is read
        std::snprintf(buf,
                      sizeof(buf),
                      "%d 0 R",
                      content_obj);
        _out += buf;
        _out += " >>\n";
        _out += "endobj\n";

        m_emit_content_object(_out,
                              _offsets,
                              content_obj,
                              content,
                              _flate,
                              compression_level());

        return;
    }

    /**
     * @brief Writes the cross-reference table from the recorded offsets, the
     *        trailer, and startxref.
     *
     * @param[in,out] _out         the file so far.
     * @param[in]     _offsets     each object's byte offset, by number.
     * @param[in]     _total_objs  how many objects, not counting the free
     *                             object 0.
     */
    static
    void m_emit_xref_and_trailer(
        std::string&                    _out,
        const std::vector<std::size_t>& _offsets,
        std::size_t                     _total_objs
    )
    {
        const std::size_t xref_offset = _out.size();

        _out += "xref\n";
        char buf[64];  // filled before it is read
        std::snprintf(buf,
                      sizeof(buf),
                      "0 %zu\n",
                      (_total_objs + 1));
        _out += buf;
        _out += "0000000000 65535 f \n";

        for (std::size_t n = 1; n <= _total_objs; ++n)
        {
            std::snprintf(buf,
                          sizeof(buf),
                          "%010zu 00000 n \n",
                          _offsets[n]);
            _out += buf;
        }

        _out += "trailer\n";
        _out += "<< /Size ";
        std::snprintf(buf,
                      sizeof(buf),
                      "%zu",
                      (_total_objs + 1));
        _out += buf;
        _out += " /Root 1 0 R /Info 3 0 R >>\n";
        _out += "startxref\n";
        std::snprintf(buf,
                      sizeof(buf),
                      "%zu\n",
                      xref_offset);
        _out += buf;
        _out += "%%EOF\n";

        return;
    }

    /**
     * @brief Assembles the whole PDF: the header with its binary marker, the
     *        catalog and page tree, the information dictionary, the fonts, the
     *        images, each page with its content, then the cross-reference table
     *        the recorded offsets feed.
     *
     * @return the PDF's bytes.
     */
    std::string m_build_document() const
    {
        const std::vector<std::string> fonts  = m_collect_fonts();
        const DLayout                  layout = m_plan_layout(fonts);
        const bool                     flate  = m_compressing();
        std::vector<std::size_t>       offsets(layout.total_objs + 1,
                                               0);
        std::string                    out;

        out += "%PDF-1.4\n";
        out += "%\xE2\xE3\xCF\xD3\n";

        m_emit_catalog_and_tree(out,
                                offsets,
                                layout);
        m_emit_info(out,
                    offsets);
        m_emit_fonts(out,
                     offsets,
                     layout,
                     fonts);

        for (std::size_t im = 0; im < layout.image_count; ++im)
        {
            m_emit_image_object(out,
                                offsets,
                                layout.first_image_obj + static_cast<int>(im),
                                m_images[im],
                                flate,
                                compression_level());
        }

        for (std::size_t p = 0; p < layout.page_count; ++p)
        {
            m_emit_page(out,
                        offsets,
                        layout,
                        fonts,
                        p,
                        flate);
        }

        m_emit_xref_and_trailer(out,
                                offsets,
                                layout.total_objs);

        return out;
    }

    /**
     * @brief Maps a metadata key, by its friendly name ("title") or its Info
     *        dictionary name ("Title"), to the PDF name.
     *
     * @note DPdfOptions and DPdfTemplate pass the PDF names; DPdfDocument's
     *       callers mostly the friendly ones.
     *
     * @param[in] _key  the key.
     * @return the PDF name, or "" if the key is not a recognized Info field.
     */
    static
    std::string m_info_key_name(
        const std::string& _key
    )
    {
        static const char* const names[5][2] =
        {
            { "title",    "Title"    }, { "author",   "Author"   },
            { "subject",  "Subject"  }, { "keywords", "Keywords" },
            { "creator",  "Creator"  }
        };

        for (std::size_t k = 0; k < 5u; ++k)
        {
            if ( (_key == names[k][0]) ||
                 (_key == names[k][1]) )
            {
                return names[k][1];
            }
        }

        return "";
    }

    // storage

    std::vector<DPageRecord> m_pages;
    std::vector<DMetaEntry>  m_meta;
    std::vector<DPdfImage>   m_images;
    bool                     m_open;
    bool                     m_page_open;
    DPdfCompression          m_compression;
    int                      m_level;
};

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_UTIL_PDF_BUILTIN_BACKEND_HPP
