/*******************************************************************************
* djinterp [utility]                                 pdf_stream_tests_parity.cpp
*
*   The two built-in PDF writers, C's (c/util/pdf/pdf_builtin_writer.h) and
* C++'s (DBuiltinPdfBackend), give one file. The compression suite's scene,
* raw and compressed, written through each tier's facade, compares byte for
* byte with the creation date masked; then documents made at random, from a
* fixed seed (pages of any size, text in every face and colour space with any
* bytes, lines, rectangles, paths of every verb, graphics state, images of
* every format and odd sizes, metadata set, set again and unknown), each
* written by both, both ways. The two tiers' compression settings share their
* values and their knob.
*   Below C++17, the PDF module's floor, the groups are skipped; where the
* build has no zlib, the compressed comparisons are, and say why.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/util/pdf/pdf_stream_tests_parity.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "./pdf_stream_tests.hpp"  // corresponding header
// std
#include <cstddef>  // std::size_t
#include <cstdlib>  // std::free
#include <cstring>  // std::memset
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../../inc/djinterp/c/util/compress/compress_common.h"  // d_codec_can_compress
#include "../../../../../inc/djinterp/c/util/pdf/pdf_builtin_writer.h"  // the C writer
#include "../../../../../inc/djinterp/cpp/util/pdf/pdf_options.hpp"  // the C++ writer


// g_parity_suite
//   the suite being built, for the checks; set by d_tests_pdf_parity_block.
static dj_test_suite* g_parity_suite = NULL;

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// D_TESTS_PDF_P_CHECK
//   macro: one check, recorded against the test open in the suite.
#define D_TESTS_PDF_P_CHECK(expr)                                              \
    (void)d_test_suite_check(g_parity_suite, ((expr) ? true : false), #expr,  \
                             __FILE__, __LINE__)

// how many random documents are written, by each tier, each way
static const int d_tests_pdf_parity_documents = 400;

/*
DTestsPdfColor
  A colour in one of the three spaces, with four channels the space reads
as many of as it has.
*/
struct DTestsPdfColor
{
    int    space;
    double a;
    double b;
    double c;
    double d;
};

/*
DTestsPdfPaint
  A paint: stroke and fill colours, a width, and whether each is on.
*/
struct DTestsPdfPaint
{
    DTestsPdfColor stroke;
    DTestsPdfColor fill;
    double         width;
    bool           do_stroke;
    bool           do_fill;
};

/*
DTestsPdfOp
  One call, made the same way of each tier: what kind, and everything any
kind reads.
*/
struct DTestsPdfOp
{
    int                                     kind;
    double                                  x;
    double                                  y;
    double                                  w;
    double                                  h;
    std::string                             text;
    int                                     font;
    double                                  size;
    DTestsPdfColor                          color;
    DTestsPdfPaint                          paint;
    std::vector<djinterp::DPdfPathSegment>  segments;
    djinterp::DPdfImage                     image;
    std::string                             key;
    std::string                             value;
};

/*
DTestsPdfRandom
  xorshift64: the documents' source, the same on every platform.
*/
struct DTestsPdfRandom
{
    unsigned long long state;

    unsigned long long next()
    {
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;

        return state;
    }

    // a number of the kinds a document holds: zero, whole, negative,
    // fractional, tiny and huge, and an A4 page's width
    double number()
    {
        switch (next() % 8u)
        {
            case 0:  return 0.0;
            case 1:  return static_cast<double>(next() % 1000u);
            case 2:  return -static_cast<double>(next() % 1000u) / 7.0;
            case 3:  return static_cast<double>(next() % 100000u) / 1000.0;
            case 4:  return 1e-7 * static_cast<double>(next() % 100u);
            case 5:  return 1e9 * static_cast<double>(next() % 100u);
            case 6:  return 595.28;
            default: return static_cast<double>(next() % 2000u) / 3.0;
        }
    }

    DTestsPdfColor color()
    {
        DTestsPdfColor k;

        k.space = static_cast<int>(next() % 3u);
        k.a     = number();
        k.b     = number();
        k.c     = number();
        k.d     = number();

        return k;
    }

    DTestsPdfPaint paint()
    {
        DTestsPdfPaint p;

        p.stroke    = color();
        p.fill      = color();
        p.width     = number();
        p.do_stroke = ((next() % 3u) != 0u);
        p.do_fill   = ((next() % 2u) != 0u);

        return p;
    }
};

/*
d_tests_pdf_parity_mask
  The creation date's digits made zeros, so that two writers compare.

*/
static
void
d_tests_pdf_parity_mask(
    std::string& _pdf
)
{
    const std::size_t at = _pdf.find("/CreationDate (D:");

    if (at == std::string::npos)
    {
        return;
    }

    for (std::size_t i = at + 17u;
         ( (i < at + 31u) &&
           (i < _pdf.size()) );
         ++i)
    {
        _pdf[i] = '0';
    }

    return;
}

/*
d_tests_pdf_parity_cpp_color
  A test colour as the C++ writer takes it.

*/
static
djinterp::DPdfColor
d_tests_pdf_parity_cpp_color(
    const DTestsPdfColor& _k
)
{
    djinterp::DPdfColor out(_k.a,
                            _k.b,
                            _k.c);

    if (_k.space == 1)
    {
        out.space = djinterp::DPdfColorSpace::cmyk;
        out.c     = _k.a;
        out.m     = _k.b;
        out.y     = _k.c;
        out.k     = _k.d;
    }
    else if (_k.space == 2)
    {
        out = djinterp::DPdfColor::device_gray(_k.a);
    }

    return out;
}

/*
d_tests_pdf_parity_c_color
  A test colour as the C writer takes it.

*/
static
struct dj_pdf_color
d_tests_pdf_parity_c_color(
    const DTestsPdfColor& _k
)
{
    if (_k.space == 1)
    {
        return d_pdf_color_cmyk(_k.a,
                                _k.b,
                                _k.c,
                                _k.d);
    }

    return (_k.space == 2) ? d_pdf_color_gray(_k.a)
                           : d_pdf_color_rgb(_k.a,
                                             _k.b,
                                             _k.c);
}

static
djinterp::DPdfPaint
d_tests_pdf_parity_cpp_paint(
    const DTestsPdfPaint& _p
)
{
    djinterp::DPdfPaint q;

    q.stroke     = d_tests_pdf_parity_cpp_color(_p.stroke);
    q.fill       = d_tests_pdf_parity_cpp_color(_p.fill);
    q.line_width = _p.width;
    q.do_stroke  = _p.do_stroke;
    q.do_fill    = _p.do_fill;

    return q;
}

static
struct dj_pdf_paint
d_tests_pdf_parity_c_paint(
    const DTestsPdfPaint& _p
)
{
    struct dj_pdf_paint q = d_pdf_paint_init();

    q.stroke     = d_tests_pdf_parity_c_color(_p.stroke);
    q.fill       = d_tests_pdf_parity_c_color(_p.fill);
    q.line_width = _p.width;
    q.do_stroke  = _p.do_stroke ? 1 : 0;
    q.do_fill    = _p.do_fill ? 1 : 0;

    return q;
}

/*
d_tests_pdf_parity_op
  One random call: a page, text, a line, a rectangle, a path, a save, a
restore, an image, metadata, or a letter page.

*/
static
DTestsPdfOp
d_tests_pdf_parity_op(
    DTestsPdfRandom& _r
)
{
    static const char* const keys[8] =
    {
        "title", "author", "subject", "keywords", "creator", "producer",
        "Title", "x"
    };
    DTestsPdfOp       op;
    const std::size_t text_length  = _r.next() % 12u;
    const std::size_t segments     = _r.next() % 6u;
    const std::size_t value_length = _r.next() % 10u;
    const int         pattern      = static_cast<int>(_r.next() % 3u);

    op.kind = static_cast<int>(_r.next() % 10u);
    op.x    = _r.number();
    op.y    = _r.number();
    op.w    = _r.number();
    op.h    = _r.number();

    for (std::size_t i = 0; i < text_length; ++i)
    {
        op.text.push_back(static_cast<char>(_r.next() % 256u));
    }

    op.font  = static_cast<int>(_r.next() % 14u);
    op.size  = _r.number();
    op.color = _r.color();
    op.paint = _r.paint();

    for (std::size_t i = 0; i < segments; ++i)
    {
        djinterp::DPdfPathSegment s;

        s.verb = static_cast<djinterp::DPdfPathVerb>(_r.next() % 4u);
        s.p0   = djinterp::DPdfPoint(_r.number(),
                                     _r.number());
        s.p1   = djinterp::DPdfPoint(_r.number(),
                                     _r.number());
        s.p2   = djinterp::DPdfPoint(_r.number(),
                                     _r.number());
        op.segments.push_back(s);
    }

    op.image = djinterp::DPdfImage(
        1u + (_r.next() % 9u),
        1u + (_r.next() % 7u),
        static_cast<djinterp::DPdfImageFormat>(_r.next() % 3u));

    for (std::size_t i = 0; i < op.image.samples.size(); ++i)
    {
        op.image.samples[i] = static_cast<unsigned char>(
            (pattern == 0) ? _r.next()
          : (pattern == 1) ? (i * 3u)
          : ((i % 5u) == 0u ? 255u : 0u));
    }

    op.key = keys[_r.next() % 8u];

    for (std::size_t i = 0; i < value_length; ++i)
    {
        op.value.push_back(static_cast<char>(32u + (_r.next() % 95u)));
    }

    return op;
}

/*
d_tests_pdf_parity_cpp
  The calls through the C++ facade, under _compression: the masked bytes.

*/
static
std::string
d_tests_pdf_parity_cpp(
    const std::vector<DTestsPdfOp>& _ops,
    djinterp::DPdfCompression       _compression,
    int                             _level = 0
)
{
    using namespace djinterp;

    DPdfDocument doc;
    std::string  pdf;

    doc.set_compression(_compression);
    (void)doc.set_compression_level(_level);

    for (const DTestsPdfOp& o : _ops)
    {
        switch (o.kind)
        {
            case 0:
                doc.add_page(DPdfPageSize(o.w,
                                          o.h));
                break;
            case 1:
            {
                DPdfTextOptions t;

                t.font  = DPdfFont(static_cast<DPdfBaseFont>(o.font),
                                   o.size);
                t.color = d_tests_pdf_parity_cpp_color(o.color);
                doc.text(DPdfPoint(o.x,
                                   o.y),
                         o.text,
                         t);
                break;
            }
            case 2:
                doc.line(DPdfPoint(o.x,
                                   o.y),
                         DPdfPoint(o.w,
                                   o.h),
                         d_tests_pdf_parity_cpp_paint(o.paint));
                break;
            case 3:
                doc.rect(DPdfRect(o.x,
                                  o.y,
                                  o.w,
                                  o.h),
                         d_tests_pdf_parity_cpp_paint(o.paint));
                break;
            case 4:
            {
                DPdfPath p;

                for (const DPdfPathSegment& s : o.segments)
                {
                    if (s.verb == DPdfPathVerb::move_to)
                    {
                        p.move_to(s.p0);
                    }
                    else if (s.verb == DPdfPathVerb::line_to)
                    {
                        p.line_to(s.p0);
                    }
                    else if (s.verb == DPdfPathVerb::curve_to)
                    {
                        p.curve_to(s.p0,
                                   s.p1,
                                   s.p2);
                    }
                    else
                    {
                        p.close();
                    }
                }

                doc.path(p,
                         d_tests_pdf_parity_cpp_paint(o.paint));
                break;
            }
            case 5:  doc.save_state();                             break;
            case 6:  doc.restore_state();                          break;
            case 7:  doc.image(o.image,
                               DPdfRect(o.x,
                                        o.y,
                                        o.w,
                                        o.h)); break;
            case 8:  doc.metadata(o.key,
                                  o.value);                 break;
            default: doc.add_page();                               break;
        }
    }

    pdf = doc.to_bytes();
    d_tests_pdf_parity_mask(pdf);

    return pdf;
}

/*
d_tests_pdf_parity_c_call
  One call through the C facade.

*/
static
void
d_tests_pdf_parity_c_call(
    struct dj_pdf_document* _doc,
    const DTestsPdfOp&      _o
)
{
    const struct dj_pdf_paint paint = d_tests_pdf_parity_c_paint(_o.paint);

    if (_o.kind == 1)
    {
        const struct dj_pdf_font  f = d_pdf_make_font(_o.font,
                                                      _o.size);
        const struct dj_pdf_color k = d_tests_pdf_parity_c_color(_o.color);

        (void)d_pdf_document_text(_doc,
                                  d_pdf_make_point(_o.x,
                                                   _o.y),
                                  _o.text.data(),
                                  _o.text.size(),
                                  &f,
                                  &k);
    }
    else if (_o.kind == 4)
    {
        std::vector<struct dj_pdf_path_segment> v(_o.segments.size());
        struct dj_pdf_path                      path;

        for (std::size_t i = 0; i < v.size(); ++i)
        {
            std::memset(&v[i],
                        0,
                        sizeof(v[i]));
            v[i].verb = static_cast<int32_t>(_o.segments[i].verb);
            v[i].p0   = d_pdf_make_point(_o.segments[i].p0.x,
                                         _o.segments[i].p0.y);
            v[i].p1   = d_pdf_make_point(_o.segments[i].p1.x,
                                         _o.segments[i].p1.y);
            v[i].p2   = d_pdf_make_point(_o.segments[i].p2.x,
                                         _o.segments[i].p2.y);
        }

        path = d_pdf_make_path(v.empty() ? NULL : &v[0],
                               v.size());
        (void)d_pdf_document_path(_doc,
                                  &path,
                                  &paint);
    }
    else if (_o.kind == 7)
    {
        const struct dj_pdf_image image =
            d_pdf_make_image(_o.image.width,
                             _o.image.height,
                             static_cast<int32_t>(_o.image.format),
                             _o.image.samples.data(),
                             _o.image.samples.size());

        (void)d_pdf_document_image(_doc,
                                   &image,
                                   d_pdf_make_rect(_o.x,
                                                   _o.y,
                                                   _o.w,
                                                   _o.h));
    }

    switch (_o.kind)
    {
        case 0:
            (void)d_pdf_document_add_page(_doc,
                                          d_pdf_make_size(_o.w,
                                                          _o.h));
            break;
        case 2:
            (void)d_pdf_document_line(_doc,
                                      d_pdf_make_point(_o.x,
                                                       _o.y),
                                      d_pdf_make_point(_o.w,
                                                       _o.h),
                                      &paint);
            break;
        case 3:
            (void)d_pdf_document_rect(_doc,
                                      d_pdf_make_rect(_o.x,
                                                      _o.y,
                                                      _o.w,
                                                      _o.h),
                                      &paint);
            break;
        case 5:  (void)d_pdf_document_save_state(_doc);    break;
        case 6:  (void)d_pdf_document_restore_state(_doc); break;
        case 8:
            (void)d_pdf_document_set_metadata(_doc,
                                              _o.key.c_str(),
                                              _o.value.c_str());
            break;
        case 9:
            (void)d_pdf_document_add_page(
                      _doc,
                      d_pdf_page_size(static_cast<int32_t>(D_PDF_PAGE_LETTER)));
            break;
        default:
            break;
    }

    return;
}

/*
d_tests_pdf_parity_c
  The calls through the C facade and the C writer, under _compression: the
masked bytes, or "(refused)".

*/
static
std::string
d_tests_pdf_parity_c(
    const std::vector<DTestsPdfOp>& _ops,
    int32_t                         _compression,
    int32_t                         _level = 0
)
{
    struct dj_pdf_backend         backend;
    struct dj_pdf_builtin         context;
    struct dj_pdf_builtin_options options = d_pdf_builtin_options_init();
    struct dj_pdf_document        doc;
    char*                         bytes   = NULL;
    std::size_t                   length  = 0u;
    std::string                   pdf("(refused)");

    options.compression = _compression;
    options.level       = _level;

    if ( (!d_pdf_builtin_init(&backend,
                              &context,
                              &options))   ||
         (!d_pdf_document_init(&doc,
                               &backend))  ||
         (!d_pdf_document_open(&doc)) )
    {
        return pdf;
    }

    for (const DTestsPdfOp& o : _ops)
    {
        d_tests_pdf_parity_c_call(&doc,
                                  o);
    }

    (void)d_pdf_document_close(&doc);

    if (d_pdf_builtin_write(&context,
                            &bytes,
                            &length))
    {
        pdf.assign(bytes,
                   length);
        d_tests_pdf_parity_mask(pdf);
    }

    std::free(bytes);
    d_pdf_builtin_dispose(&context);

    return pdf;
}

/*
d_tests_pdf_parity_scene
  The compression suite's scene as calls: its pages, text, line, rectangle,
circle and three images.

*/
static
std::vector<DTestsPdfOp>
d_tests_pdf_parity_scene(void)
{
    using namespace djinterp;

    std::vector<DTestsPdfOp> ops;
    DTestsPdfOp              op;
    DPdfImage                gray(5u,
                                  3u,
                                  DPdfImageFormat::gray);
    DPdfImage                ramp(16u,
                                  8u,
                                  DPdfImageFormat::rgb);
    DPdfImage                noise(7u,
                                   5u,
                                   DPdfImageFormat::rgba);
    unsigned                 seed   = 2026u;
    const DPdfPath           circle =
        DPdfPath::circle(DPdfPoint(300.0,
                                   630.0),
                         25.0);

    for (std::size_t i = 0; i < gray.samples.size(); ++i)
    {
        gray.samples[i] = static_cast<unsigned char>((i * 17u) & 0xffu);
    }

    for (std::size_t y = 0; y < ramp.height; ++y)
    {
        for (std::size_t x = 0; x < ramp.width; ++x)
        {
            unsigned char* px = &ramp.samples[((y * ramp.width) + x) * 3u];

            px[0] = static_cast<unsigned char>(x * 16u);
            px[1] = static_cast<unsigned char>(y * 32u);
            px[2] = static_cast<unsigned char>((x + y) * 8u);
        }
    }

    for (std::size_t i = 0; i < noise.samples.size(); ++i)
    {
        seed             = (seed * 1103515245u) + 12345u;
        noise.samples[i] = static_cast<unsigned char>((seed >> 16) & 0xffu);
    }

    op = DTestsPdfOp();
    op.kind = 8; op.key = "title"; op.value = "Flate (and raw) \\ streams";
    ops.push_back(op);
    op = DTestsPdfOp(); op.kind = 9; ops.push_back(op);
    op = DTestsPdfOp();
    op.kind = 1; op.x = 72.0; op.y = 720.0; op.text = "Hello, (PDF) \\ world";
    op.font = 0; op.size = 10.0; ops.push_back(op);
    op.y = 700.0; op.text = "Sans bold 14";
    op.font = static_cast<int>(DPdfBaseFont::helvetica_bold); op.size = 14.0;
    op.color.a = 0.2; op.color.b = 0.4; op.color.c = 0.6; ops.push_back(op);
    op = DTestsPdfOp();
    op.kind = 2; op.x = 72.0; op.y = 690.0; op.w = 540.0; op.h = 690.0;
    op.paint.width = 1.5; op.paint.do_stroke = true; ops.push_back(op);
    op.kind = 3; op.x = 72.0; op.y = 600.0; op.w = 120.0; op.h = 60.0;
    op.paint.do_fill = true;
    op.paint.fill.a = 0.9; op.paint.fill.b = 0.1; op.paint.fill.c = 0.1;
    ops.push_back(op);
    op.kind = 4; op.segments = circle.segments(); ops.push_back(op);
    op = DTestsPdfOp();
    op.kind = 7; op.image = ramp; op.x = 72.0; op.y = 400.0;
    op.w = 160.0; op.h = 80.0; ops.push_back(op);
    op.image = gray; op.x = 250.0; op.w = 50.0; op.h = 30.0; ops.push_back(op);
    op = DTestsPdfOp();
    op.kind = 0; op.w = 595.28; op.h = 841.89; ops.push_back(op);
    op = DTestsPdfOp();
    op.kind = 1; op.x = 50.0; op.y = 800.0; op.text = "Page two";
    op.size = 10.0; ops.push_back(op);
    op = DTestsPdfOp();
    op.kind = 7; op.image = noise; op.x = 50.0; op.y = 600.0;
    op.w = 70.0; op.h = 50.0; ops.push_back(op);
    op.image = ramp; op.x = 150.0; op.w = 80.0; op.h = 40.0; ops.push_back(op);

    return ops;
}

/*
d_tests_pdf_parity_scene_group
  Tests the following:
  - the scene, raw, from each tier, is one file: the length and CRC-32 the
    compression suite pins
  - compressed, it is one file again, where the build has zlib

*/
static
void
d_tests_pdf_parity_scene_group(void)
{
    const std::vector<DTestsPdfOp> ops = d_tests_pdf_parity_scene();
    const std::string              cpp_raw =
        d_tests_pdf_parity_cpp(ops,
                               djinterp::DPdfCompression::none);
    const std::string              c_raw =
        d_tests_pdf_parity_c(ops,
                             D_PDF_COMPRESSION_NONE);

    D_TESTS_PDF_P_CHECK(cpp_raw.size() == 3363u);
    D_TESTS_PDF_P_CHECK(d_pack_crc32(0u,
                                     cpp_raw.data(),
                                     cpp_raw.size()) ==
                        0x48F6EB12ul);
    D_TESTS_PDF_P_CHECK(c_raw == cpp_raw);

    if (d_codec_can_compress(D_CODEC_ID_ZLIB))
    {
        const std::string cpp_z =
            d_tests_pdf_parity_cpp(ops,
                                   djinterp::DPdfCompression::flate);
        const std::string c_z = d_tests_pdf_parity_c(ops,
                                                     D_PDF_COMPRESSION_FLATE);

        D_TESTS_PDF_P_CHECK(cpp_z.find("/FlateDecode") != std::string::npos);
        D_TESTS_PDF_P_CHECK(c_z == cpp_z);
    }

    return;
}

/*
d_tests_pdf_parity_random_group
  Tests the following:
  - each random document, raw, is one file from both tiers
  - and compressed, where the build has zlib; the first that differs is
    named, with where

*/
static
void
d_tests_pdf_parity_random_group(void)
{
    DTestsPdfRandom r;
    const bool      zlib = (d_codec_can_compress(D_CODEC_ID_ZLIB) != 0);
    int             same = 0;
    int             all  = 0;

    r.state = 88172645463325252ull;

    for (int d = 0; d < d_tests_pdf_parity_documents; ++d)
    {
        std::vector<DTestsPdfOp> ops;
        const std::size_t        count = r.next() % 25u;

        for (std::size_t i = 0; i < count; ++i)
        {
            ops.push_back(d_tests_pdf_parity_op(r));
        }

        for (int z = 0; z < (zlib ? 2 : 1); ++z)
        {
            const std::string a =
                d_tests_pdf_parity_cpp(ops,
                                       z ? djinterp::DPdfCompression::flate
                                         : djinterp::DPdfCompression::none);
            const std::string b = d_tests_pdf_parity_c(
                ops,
                z ? D_PDF_COMPRESSION_FLATE : D_PDF_COMPRESSION_NONE);

            all++;

            if (a == b)
            {
                same++;
            }
            else if (same + 1 == all)
            {
                std::size_t at = 0;

                while ( (at < a.size())  &&
                        (at < b.size())  &&
                        (a[at] == b[at]) )
                {
                    ++at;
                }

                (void)d_test_suite_note(
                          g_parity_suite,
                          "the first document to differ: %d, "
                          "%s, at byte %zu",
                          d,
                          z ? "compressed" : "raw",
                          at);
            }
        }
    }

    D_TESTS_PDF_P_CHECK(all > 0);
    D_TESTS_PDF_P_CHECK(same == all);

    return;
}

/*
d_tests_pdf_parity_setting_group
  Tests the following:
  - the two tiers' compression values are one enum's
  - both read one knob: a document left to it is compressed by both, or by
    neither
  - a level set at run time: level 1 is one file from both tiers, and not
    the default's; a level out of 0 to 9 is refused; pdf_options and
    pdf_template carry it
  - a document sets the level on the built-in backend it owns, and, where
    DPdfBackend declares the setters, on one it borrows; where it does not,
    a borrowed backend is left as it was

*/
static
void
d_tests_pdf_parity_setting_group(void)
{
    struct dj_pdf_backend backend;
    struct dj_pdf_builtin context;

    D_TESTS_PDF_P_CHECK(static_cast<int>(
                            djinterp::DPdfCompression::by_default) ==
                        D_PDF_COMPRESSION_BY_DEFAULT);
    D_TESTS_PDF_P_CHECK(static_cast<int>(djinterp::DPdfCompression::flate) ==
                        D_PDF_COMPRESSION_FLATE);
    D_TESTS_PDF_P_CHECK(static_cast<int>(djinterp::DPdfCompression::none) ==
                        D_PDF_COMPRESSION_NONE);

    (void)d_pdf_builtin_init(&backend,
                             &context,
                             NULL);
    D_TESTS_PDF_P_CHECK( (d_pdf_builtin_compressing(&context) != 0) ==
                         djinterp::DBuiltinPdfBackend().capabilities()
                             .compression );
    d_pdf_builtin_dispose(&context);

    {
        using namespace djinterp;

        const std::vector<DTestsPdfOp> ops = d_tests_pdf_parity_scene();
        DBuiltinPdfBackend              builtin;
        DPdfDocument                    doc;
        DPdfOptions                     options;
        DPdfTemplate                    tpl;

        D_TESTS_PDF_P_CHECK(builtin.compression_level() ==
                            D_INTERNAL_PDF_COMPRESS_LEVEL);
        D_TESTS_PDF_P_CHECK(!builtin.set_compression_level(10));
        D_TESTS_PDF_P_CHECK(!builtin.set_compression_level(-1));
        D_TESTS_PDF_P_CHECK(builtin.set_compression_level(4));
        D_TESTS_PDF_P_CHECK(builtin.compression_level() == 4);
        D_TESTS_PDF_P_CHECK(doc.set_compression_level(0));
        D_TESTS_PDF_P_CHECK(doc.set_compression_level(3));
        D_TESTS_PDF_P_CHECK(!doc.set_compression_level(10));

        {
            DPdfDocument borrowed(builtin);

#if (D_INTERNAL_PDF_COMPRESS_VIRTUAL == 1)
            D_TESTS_PDF_P_CHECK(borrowed.set_compression_level(5));
            D_TESTS_PDF_P_CHECK(builtin.compression_level() == 5);
#else
            D_TESTS_PDF_P_CHECK(!borrowed.set_compression_level(5));
            D_TESTS_PDF_P_CHECK(builtin.compression_level() == 4);
#endif  // D_INTERNAL_PDF_COMPRESS_VIRTUAL
        }

        options.set_compression_level(2);
        options.apply_to(tpl);
        D_TESTS_PDF_P_CHECK(tpl.compression_level() == 2);

        if (d_codec_can_compress(D_CODEC_ID_ZLIB))
        {
            const std::string one =
                d_tests_pdf_parity_cpp(ops,
                                       DPdfCompression::flate,
                                       1);

            D_TESTS_PDF_P_CHECK(one == d_tests_pdf_parity_c(
                                           ops,
                                           D_PDF_COMPRESSION_FLATE,
                                           1));
            D_TESTS_PDF_P_CHECK(one != d_tests_pdf_parity_cpp(
                                           ops,
                                           DPdfCompression::flate));
        }
    }

    return;
}

/*
d_tests_pdf_parity_metadata_group
  Tests the following:
  - a key by either of its names ("title", "Title") is one key, in both
    tiers, set again in its place
  - pdf_options' title, author, subject and creator, which it passes by
    their PDF names, reach the file

*/
static
void
d_tests_pdf_parity_metadata_group(void)
{
    using namespace djinterp;

    std::vector<DTestsPdfOp> ops;
    DTestsPdfOp              op;
    DPdfOptions              options;
    DPdfDocument             doc;
    std::string              cpp;
    std::string              c;

    const char* const calls[5][2] =
    {
        { "title", "a" }, { "Author", "b" }, { "Title", "c" },
        { "x", "d" },     { "author", "e" }
    };

    for (std::size_t i = 0; i < 5u; ++i)
    {
        op       = DTestsPdfOp();
        op.kind  = 8;
        op.key   = calls[i][0];
        op.value = calls[i][1];
        ops.push_back(op);
    }

    cpp = d_tests_pdf_parity_cpp(ops,
                                 DPdfCompression::none);
    c   = d_tests_pdf_parity_c(ops,
                               D_PDF_COMPRESSION_NONE);

    D_TESTS_PDF_P_CHECK(cpp.find("<< /Producer (djinterp pdf) /Title (c) "
                                 "/Author (e) /CreationDate (D:") !=
                        std::string::npos);
    D_TESTS_PDF_P_CHECK(c == cpp);

    options.title   = "T";
    options.author  = "A";
    options.subject = "S";
    options.creator = "C";
    options.apply_to(doc);
    doc.add_page();
    cpp = doc.to_bytes();

    D_TESTS_PDF_P_CHECK(cpp.find("/Title (T) /Author (A) /Subject (S) "
                                 "/Creator (C)") != std::string::npos);

    return;
}

#endif  // C++17

/*
d_tests_pdf_parity_run
  Opens a test, then runs its group, or skips it below C++17.

*/
static
void
d_tests_pdf_parity_run(
    dj_test_suite* _suite,
    const char*    _name,
    const char*    _description,
    void (*        _group)(void)
)
{
    (void)d_test_suite_test(_suite,
                            _name);
    (void)d_test_suite_describe(_suite,
                                _description);

    if (!_group)
    {
        (void)d_test_suite_skip(_suite,
                                "below C++17, the PDF module's floor");
    }
    else
    {
        _group();
    }

    return;
}

// D_TESTS_PDF_P_GROUP
//   macro: a group, or NULL below C++17.
#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    #define D_TESTS_PDF_P_GROUP(group) (group)
#else
    #define D_TESTS_PDF_P_GROUP(group) NULL
#endif

/*
d_tests_pdf_parity_block
  The block for the two writers, C's and C++'s, side by side.

*/
void
d_tests_pdf_parity_block(
    dj_test_suite* _suite
)
{
    g_parity_suite = _suite;

    (void)d_test_suite_block(_suite,
                             "pdf_builtin_writer.h and "
                             "pdf_builtin_backend.hpp");
    d_tests_pdf_parity_run(
        _suite,
        "scene",
        "the compression suite's scene is one file from both tiers, raw and "
        "compressed",
        D_TESTS_PDF_P_GROUP(d_tests_pdf_parity_scene_group));
    d_tests_pdf_parity_run(
        _suite,
        "random",
        "random documents, every call of both facades, are one file from "
        "both tiers, both ways",
        D_TESTS_PDF_P_GROUP(d_tests_pdf_parity_random_group));
    d_tests_pdf_parity_run(
        _suite,
        "metadata",
        "a key's two names are one key in both tiers; DPdfOptions' fields "
        "reach the file",
        D_TESTS_PDF_P_GROUP(d_tests_pdf_parity_metadata_group));
    d_tests_pdf_parity_run(
        _suite,
        "setting",
        "the tiers' compression values are one enum's, and they read one "
        "knob",
        D_TESTS_PDF_P_GROUP(d_tests_pdf_parity_setting_group));

    g_parity_suite = NULL;

    return;
}
