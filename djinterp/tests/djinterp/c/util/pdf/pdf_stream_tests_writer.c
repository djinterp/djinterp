/*******************************************************************************
* djinterp [utility]                                   pdf_stream_tests_writer.c
*
*   The C tier's built-in PDF backend (pdf_builtin_writer.h), in DTest's C
* face. Its table and options, then one scene, two pages of text in two
* faces with escapes, a line, a rectangle, a circle and three images, the
* scene the C++ suite writes. Raw, it is the C++ writer's file: the same
* length and CRC-32, with the creation date masked. Compressed, each stream
* is FlateDecode, and inflates, and for an image un-predicts, back to the raw
* file's stream exactly. Then a document's parts (the blank page an empty
* document gets, metadata in place, the faces once each), what it refuses,
* and its file and stream output.
*   Where the build has no zlib, the compressed group is skipped, and says
* why. The comparison with the C++ writer, call for call, is the C++ suite's
* (pdf_stream_tests_parity.cpp), which can build both.
*
*
* requires:  C17
* path:      /tests/djinterp/c/util/pdf/pdf_stream_tests_writer.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "./pdf_stream_tests.h"  // corresponding header
// std
#include <stddef.h>  // size_t, offsetof
#include <stdio.h>   // FILE, fread
#include <stdlib.h>  // malloc, free, strtoul
#include <string.h>  // memcmp, memcpy, memset, strlen, strstr
// djinterp
#include "../../../../../inc/djinterp/c/filesys/file_desc.h"  // d_file_close_fd
#include "../../../../../inc/djinterp/c/filesys/file_open.h"  // d_file_open_stream
#include "../../../../../inc/djinterp/c/filesys/file_ops.h"  // d_file_remove
#include "../../../../../inc/djinterp/c/filesys/file_temp.h"  // d_file_temp_create
#include "../../../../../inc/djinterp/c/util/compress/compress_common.h"  // d_decompress
#include "../../../../../inc/djinterp/c/util/ostream/ostream.h"  // dj_ostream
#include "../../../../../inc/djinterp/c/util/pdf/pdf_builtin_writer.h"  // dj_pdf_backend
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // dj_test_suite
#include "../../../../../inc/djinterp/c/util/pdf/pdf_primitives.h"  // dj_pdf_path_segment
#include "../../../../../inc/djinterp/c/util/pdf/pdf_document.h"  // dj_pdf_document
#include "../../../../../inc/djinterp/config/c/util/pdf/cfg_pdf.h"  // D_INTERNAL_PDF_COMPRESS_LEVEL
#include "../../../../../inc/djinterp/c/util/pdf/pdf_backend.h"  // dj_pdf_capabilities
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t, uint8_t


// D_TESTS_PDF_W_CHECK
//   macro: one check, recorded against the test open in the suite.
#define D_TESTS_PDF_W_CHECK(expr)                                              \
    (void)d_test_suite_check(dj_internal_tests_pdf_w_suite,                    \
                             ((expr) ? 1 : 0),                                 \
                             #expr,                                            \
                             __FILE__,                                         \
                             __LINE__)

// the scene's file, raw, as the C++ writer wrote it before it compressed:
// its length and CRC-32 with the creation date masked (the C++ suite's pins)

// D_TESTS_PDF_W_RAW_LENGTH
//   constant: the raw file's length, 3363 bytes.
#define D_TESTS_PDF_W_RAW_LENGTH  3363u

// D_TESTS_PDF_W_RAW_CRC
//   constant: the raw file's CRC-32, its creation date masked.
#define D_TESTS_PDF_W_RAW_CRC     0x48F6EB12ul

// dj_internal_tests_pdf_w_suite
//   the suite being built, for the checks; set by d_tests_pdf_writer_block.
static struct dj_test_suite* dj_internal_tests_pdf_w_suite;

// dj_tests_pdf_w_images
//   struct: the scene's three images' samples: gray 5 x 3, an RGB gradient
// 16 x 8, a noisy RGBA 7 x 5.
struct dj_tests_pdf_w_images
{
    uint8_t gray[5 * 3];
    uint8_t ramp[16 * 8 * 3];
    uint8_t noise[7 * 5 * 4];
};

// dj_tests_pdf_w_stream
//   struct: one stream of a written file: its dictionary and its bytes.
struct dj_tests_pdf_w_stream
{
    const char* dictionary;
    size_t      dictionary_length;
    const char* data;
    size_t      length;
};

/**
 * @brief Opens a group's test, with its descriptor.
 *
 * @param[in] _name        the test's name.
 * @param[in] _descriptor  what the test checks.
 */
static
void
d_tests_pdf_w_open(
    const char* _name,
    const char* _descriptor
)
{
    (void)d_test_suite_test(dj_internal_tests_pdf_w_suite,
                            _name);
    (void)d_test_suite_describe(dj_internal_tests_pdf_w_suite,
                                _descriptor);

    return;
}

/**
 * @brief Finds the first place a text occurs in some bytes.
 *
 * @param[in] _hay     the bytes.
 * @param[in] _length  how many.
 * @param[in] _needle  the text, terminated.
 * @return the place; NULL when it does not occur.
 */
static
const char*
d_tests_pdf_w_find(
    const char* _hay,
    size_t      _length,
    const char* _needle
)
{
    const size_t n = strlen(_needle);

    for (size_t i = 0u;
         ( (n <= _length) &&
           (i <= _length - n) );
         ++i)
    {
        if (memcmp(_hay + i,
                   _needle,
                   n) == 0)
        {
            return _hay + i;
        }
    }

    return NULL;
}

/**
 * @brief Fills the scene's samples, as the C++ suite makes them.
 *
 * @param[out] _images  receives the samples.
 */
static
void
d_tests_pdf_w_fill(
    struct dj_tests_pdf_w_images* _images
)
{
    unsigned seed = 2026u;

    for (size_t i = 0u; i < sizeof(_images->gray); ++i)
    {
        _images->gray[i] = (uint8_t)((i * 17u) & 0xffu);
    }

    for (size_t y = 0u; y < 8u; ++y)
    {
        for (size_t x = 0u; x < 16u; ++x)
        {
            uint8_t* px = &_images->ramp[((y * 16u) + x) * 3u];

            px[0] = (uint8_t)(x * 16u);
            px[1] = (uint8_t)(y * 32u);
            px[2] = (uint8_t)((x + y) * 8u);
        }
    }

    for (size_t i = 0u; i < sizeof(_images->noise); ++i)
    {
        seed              = (seed * 1103515245u) + 12345u;
        _images->noise[i] = (uint8_t)((seed >> 16) & 0xffu);
    }

    return;
}

/**
 * @brief Makes the segments of the C++ DPdfPath::circle.
 *
 * @param[out] _out  receives the segments.
 * @param[in]  _cx   the centre's x.
 * @param[in]  _cy   the centre's y.
 * @param[in]  _r    the radius.
 *
 * Four cubic arcs and a close, from the same control offset.
 */
static
void
d_tests_pdf_w_circle(
    struct dj_pdf_path_segment _out[6],
    double                     _cx,
    double                     _cy,
    double                     _r
)
{
    const double k = 0.5522847498307936;
    const double o = _r * k;
    const double p[4][6] =
    {
        { _cx + _r, _cy + o,  _cx + o,  _cy + _r, _cx,      _cy + _r },
        { _cx - o,  _cy + _r, _cx - _r, _cy + o,  _cx - _r, _cy      },
        { _cx - _r, _cy - o,  _cx - o,  _cy - _r, _cx,      _cy - _r },
        { _cx + o,  _cy - _r, _cx + _r, _cy - o,  _cx + _r, _cy      }
    };

    memset(_out,
           0,
           6u * sizeof(*_out));
    _out[0].verb = (int32_t)D_PDF_PATH_MOVE_TO;
    _out[0].p0   = d_pdf_make_point(_cx + _r,
                                    _cy);

    for (size_t i = 0u; i < 4u; ++i)
    {
        _out[i + 1u].verb = (int32_t)D_PDF_PATH_CURVE_TO;
        _out[i + 1u].p0   = d_pdf_make_point(p[i][0],
                                             p[i][1]);
        _out[i + 1u].p1   = d_pdf_make_point(p[i][2],
                                             p[i][3]);
        _out[i + 1u].p2   = d_pdf_make_point(p[i][4],
                                             p[i][5]);
    }

    _out[5].verb = (int32_t)D_PDF_PATH_CLOSE;

    return;
}

/**
 * @brief Draws the scene through the facade on an open document.
 *
 * @param[in,out] _doc     the document.
 * @param[in]     _images  the samples.
 */
static
void
d_tests_pdf_w_scene(
    struct dj_pdf_document*             _doc,
    const struct dj_tests_pdf_w_images* _images
)
{
    const struct dj_pdf_font  plain = d_pdf_font_init();
    const struct dj_pdf_font  sans  =
        d_pdf_make_font((int32_t)D_PDF_FONT_HELVETICA_BOLD,
                        14.0);
    const struct dj_pdf_color black = d_pdf_color_rgb(0.0,
                                                      0.0,
                                                      0.0);
    const struct dj_pdf_color blue  = d_pdf_color_rgb(0.2,
                                                      0.4,
                                                      0.6);
    const char*               hello = "Hello, (PDF) \\ world";
    struct dj_pdf_paint       paint = d_pdf_paint_init();

    struct dj_pdf_path_segment segments[6];  // filled before it is read
    d_tests_pdf_w_circle(segments,
                         300.0,
                         630.0,
                         25.0);
    struct dj_pdf_path  circle = d_pdf_make_path(segments,
                                                 6u);
    struct dj_pdf_image gray   = d_pdf_make_image(5u,
                                                  3u,
                                                  (int32_t)D_PDF_IMAGE_GRAY,
                                                  _images->gray,
                                                  sizeof(_images->gray));
    struct dj_pdf_image ramp   = d_pdf_make_image(16u,
                                                  8u,
                                                  (int32_t)D_PDF_IMAGE_RGB,
                                                  _images->ramp,
                                                  sizeof(_images->ramp));
    struct dj_pdf_image noise  = d_pdf_make_image(7u,
                                                  5u,
                                                  (int32_t)D_PDF_IMAGE_RGBA,
                                                  _images->noise,
                                                  sizeof(_images->noise));

    (void)d_pdf_document_set_metadata(_doc,
                                      "title",
                                      "Flate (and raw) \\ streams");
    (void)d_pdf_document_add_page(_doc,
                                  d_pdf_page_size((int32_t)D_PDF_PAGE_LETTER));
    (void)d_pdf_document_text(_doc,
                              d_pdf_make_point(72.0,
                                               720.0),
                              hello,
                              strlen(hello),
                              &plain,
                              &black);
    (void)d_pdf_document_text(_doc,
                              d_pdf_make_point(72.0,
                                               700.0),
                              "Sans bold 14",
                              12u,
                              &sans,
                              &blue);
    paint.line_width = 1.5;
    (void)d_pdf_document_line(_doc,
                              d_pdf_make_point(72.0,
                                               690.0),
                              d_pdf_make_point(540.0,
                                               690.0),
                              &paint);
    paint.do_fill = 1;
    paint.fill    = d_pdf_color_rgb(0.9,
                                    0.1,
                                    0.1);
    (void)d_pdf_document_rect(_doc,
                              d_pdf_make_rect(72.0,
                                              600.0,
                                              120.0,
                                              60.0),
                              &paint);
    (void)d_pdf_document_path(_doc,
                              &circle,
                              &paint);
    (void)d_pdf_document_image(_doc,
                               &ramp,
                               d_pdf_make_rect(72.0,
                                               400.0,
                                               160.0,
                                               80.0));
    (void)d_pdf_document_image(_doc,
                               &gray,
                               d_pdf_make_rect(250.0,
                                               400.0,
                                               50.0,
                                               30.0));
    (void)d_pdf_document_add_page(_doc,
                                  d_pdf_page_size((int32_t)D_PDF_PAGE_A4));
    (void)d_pdf_document_text(_doc,
                              d_pdf_make_point(50.0,
                                               800.0),
                              "Page two",
                              8u,
                              &plain,
                              &black);
    (void)d_pdf_document_image(_doc,
                               &noise,
                               d_pdf_make_rect(50.0,
                                               600.0,
                                               70.0,
                                               50.0));
    (void)d_pdf_document_image(_doc,
                               &ramp,
                               d_pdf_make_rect(150.0,
                                               600.0,
                                               80.0,
                                               40.0));

    return;
}

/**
 * @brief Makes the creation date's digits zeros, so that two runs compare.
 *
 * @param[in,out] _pdf     the file's bytes.
 * @param[in]     _length  how many.
 */
static
void
d_tests_pdf_w_mask(
    char*  _pdf,
    size_t _length
)
{
    char* at = (char*)d_tests_pdf_w_find(_pdf,
                                         _length,
                                         "/CreationDate (D:");

    if (!at)
    {
        return;
    }

    for (char* end = at + 17;
         ( (end < at + 31) &&
           (end < _pdf + _length) );
         ++end)
    {
        *end = '0';
    }

    return;
}

/**
 * @brief Writes the scene under a compression, its date masked.
 *
 * @param[in]  _compression  the backend's compression option.
 * @param[out] _length       receives the bytes' count.
 * @return the bytes, for the caller to free; NULL when the backend refused.
 */
static
char*
d_tests_pdf_w_write(
    int32_t _compression,
    size_t* _length
)
{
    struct dj_pdf_builtin_options options = d_pdf_builtin_options_init();
    char*                         bytes   = NULL;

    *_length            = 0u;
    options.compression = _compression;
    struct dj_tests_pdf_w_images images;  // filled before it is read
    d_tests_pdf_w_fill(&images);

    struct dj_pdf_backend  backend;  // filled before it is read
    struct dj_pdf_builtin  context;  // filled before it is read
    struct dj_pdf_document doc;  // filled before it is read
    if ( (!d_pdf_builtin_init(&backend,
                              &context,
                              &options))   ||
         (!d_pdf_document_init(&doc,
                               &backend))  ||
         (!d_pdf_document_open(&doc)) )
    {
        return NULL;
    }

    d_tests_pdf_w_scene(&doc,
                        &images);
    (void)d_pdf_document_close(&doc);

    if (d_pdf_builtin_write(&context,
                            &bytes,
                            _length))
    {
        d_tests_pdf_w_mask(bytes,
                           *_length);
    }

    d_pdf_builtin_dispose(&context);

    return bytes;
}

/**
 * @brief Finds up to _max streams of a written file, in order.
 *
 * @param[in]  _pdf     the file's bytes.
 * @param[in]  _length  how many.
 * @param[out] _out     receives the streams.
 * @param[in]  _max     how many _out holds.
 * @return the count found.
 *
 * Each is its dictionary and as many bytes as its /Length says. A stream whose
 * length runs past the file ends the walk.
 */
static
size_t
d_tests_pdf_w_streams(
    const char*                   _pdf,
    size_t                        _length,
    struct dj_tests_pdf_w_stream* _out,
    size_t                        _max
)
{
    const char* at    = _pdf;
    const char* end   = _pdf + _length;
    size_t      count = 0u;

    while (count < _max)
    {
        const char* dict = d_tests_pdf_w_find(at,
                                              (size_t)(end - at),
                                              "<< ");

        const char* body = d_tests_pdf_w_find(at,
                                              (size_t)(end - at),
                                              ">>\nstream\n");

        if (!body)
        {
            break;
        }

        // the dictionary that opens nearest the stream
        while ( (dict) &&
                (dict < body) )
        {
            const char* next = d_tests_pdf_w_find(dict + 3,
                                                  (size_t)(body - dict - 3),
                                                  "obj\n<< ");

            if (!next)
            {
                break;
            }

            dict = next + 4;
        }

        const char* key = (dict) ? d_tests_pdf_w_find(dict,
                                                      (size_t)(body - dict),
                                                      "/Length ")
                                 : NULL;

        if (!key)
        {
            break;
        }

        _out[count].dictionary        = dict;
        _out[count].dictionary_length = (size_t)(body + 2 - dict);
        _out[count].data              = body + 10;
        _out[count].length            = (size_t)strtoul(key + 8,
                                                        NULL,
                                                        10);

        if (_out[count].length > (size_t)(end - _out[count].data))
        {
            break;
        }

        at = _out[count].data + _out[count].length;
        count++;
    }

    return count;
}

/**
 * @brief Reads the number after a key in a stream's dictionary.
 *
 * @param[in] _stream  the stream.
 * @param[in] _key     the key.
 * @return the number; 0 when the key is not there.
 */
static
size_t
d_tests_pdf_w_number(
    const struct dj_tests_pdf_w_stream* _stream,
    const char*                         _key
)
{
    const char* at = d_tests_pdf_w_find(_stream->dictionary,
                                        _stream->dictionary_length,
                                        _key);

    return (at) ? (size_t)strtoul(at + strlen(_key),
                                  NULL,
                                  10) : 0u;
}

/**
 * @brief Inflates a stream.
 *
 * @param[in]  _stream    the stream.
 * @param[out] _out       receives the bytes.
 * @param[in]  _capacity  how many bytes _out holds.
 * @return the count; (size_t)-1 when it does not inflate.
 */
static
size_t
d_tests_pdf_w_inflate(
    const struct dj_tests_pdf_w_stream* _stream,
    uint8_t*                            _out,
    size_t                              _capacity
)
{
    size_t size = 0u;

    return (d_decompress(D_CODEC_ID_ZLIB,
                         _stream->data,
                         _stream->length,
                         _out,
                         _capacity,
                         &size) == D_PACK_STATUS_OK)
        ? size
        : (size_t)-1;
}

/**
 * @brief Undoes PNG prediction on rows of samples.
 *
 * @param[in]  _in       the predicted rows.
 * @param[in]  _length   how many bytes.
 * @param[in]  _columns  the pixels in a row.
 * @param[in]  _colors   the bytes in a pixel.
 * @param[out] _out      receives the samples.
 * @return the samples' count; (size_t)-1 for a filter that is not PNG's.
 *
 * Each row is a filter byte and then _columns pixels of _colors bytes each; the
 * samples go into _out.
 */
static
size_t
d_tests_pdf_w_unpredict(
    const uint8_t* _in,
    size_t         _length,
    size_t         _columns,
    size_t         _colors,
    uint8_t*       _out
)
{
    const size_t stride = _columns * _colors;
    size_t       rows   = (stride > 0u) ? _length / (stride + 1u) : 0u;

    for (size_t y = 0u; y < rows; ++y)
    {
        const uint8_t  filter = _in[y * (stride + 1u)];
        const uint8_t* row    = &_in[(y * (stride + 1u)) + 1u];
        uint8_t*       now    = &_out[y * stride];
        const uint8_t* above  = (y > 0u) ? &_out[(y - 1u) * stride] : NULL;

        for (size_t i = 0u; i < stride; ++i)
        {
            const int a         = (i >= _colors) ? now[i - _colors] : 0;
            const int b         = (above) ? above[i] : 0;
            const int c         = ( (above) &&
                                    (i >= _colors) ) ? above[i - _colors] : 0;
            const int p         = a + b - c;
            const int pa        = (p > a) ? (p - a) : (a - p);
            const int pb        = (p > b) ? (p - b) : (b - p);
            const int pc        = (p > c) ? (p - c) : (c - p);
            int       predicted = 0;

            // the filter's prediction: none, left, up, their mean, Paeth
            switch (filter)
            {
                case 0:
                    predicted = 0;
                    break;

                case 1:
                    predicted = a;
                    break;

                case 2:
                    predicted = b;
                    break;

                case 3:
                    predicted = (a + b) / 2;
                    break;

                case 4:
                    predicted = ( (pa <= pb) &&
                                  (pa <= pc) ) ? a
                              : (pb <= pc)     ? b
                                               : c;
                    break;

                default:
                    return (size_t)-1;
            }

            now[i] = (uint8_t)((row[i] + predicted) & 0xff);
        }
    }

    return rows * stride;
}

/*
d_tests_pdf_writer_table
  Tests d_pdf_builtin_init's table and options.
  Tests the following:
  - d_pdf_builtin_init refuses a NULL table or context, and options out of
    range, filling nothing
  - it fills every slot, the size, the context, and owns_context 0
  - the options: by default the knobs; the level 0 is the knob's;
    d_pdf_builtin_set_compression refuses out of range and changes nothing
  - compressing: none never; flate where zlib is; by default as the knob
    says, where zlib is
*/
static
void
d_tests_pdf_writer_table(void)
{
    struct dj_pdf_builtin_options options = d_pdf_builtin_options_init();
    const int32_t                 zlib    = (d_codec_can_compress(
                                                 D_CODEC_ID_ZLIB) != 0);

    d_tests_pdf_w_open("table",
                       "init fills every slot and refuses bad options; the "
                       "settings follow the knobs and zlib");

    struct dj_pdf_builtin context;  // filled before it is read
    D_TESTS_PDF_W_CHECK(!d_pdf_builtin_init(NULL,
                                            &context,
                                            NULL));
    struct dj_pdf_backend backend;  // filled before it is read
    D_TESTS_PDF_W_CHECK(!d_pdf_builtin_init(&backend,
                                            NULL,
                                            NULL));
    options.compression = (int32_t)D_PDF_COMPRESSION_COUNT;
    D_TESTS_PDF_W_CHECK(!d_pdf_builtin_init(&backend,
                                            &context,
                                            &options));
    options.compression = (int32_t)D_PDF_COMPRESSION_NONE;
    options.level       = 10;
    D_TESTS_PDF_W_CHECK(!d_pdf_builtin_init(&backend,
                                            &context,
                                            &options));
    options.level       = -1;
    D_TESTS_PDF_W_CHECK(!d_pdf_builtin_options_valid(&options));
    D_TESTS_PDF_W_CHECK(d_pdf_builtin_options_valid(NULL));

    D_TESTS_PDF_W_CHECK(d_pdf_builtin_init(&backend,
                                           &context,
                                           NULL));
    D_TESTS_PDF_W_CHECK(backend.size == sizeof(struct dj_pdf_backend));
    D_TESTS_PDF_W_CHECK(backend.context == &context);
    D_TESTS_PDF_W_CHECK(backend.owns_context == 0);
    D_TESTS_PDF_W_CHECK( (backend.begin_document)   &&
                         (backend.end_document)     &&
                         (backend.begin_page)       &&
                         (backend.end_page)         &&
                         (backend.draw_text)        &&
                         (backend.draw_line)        &&
                         (backend.draw_rect)        &&
                         (backend.set_metadata)     &&
                         (backend.capabilities)     &&
                         (backend.save)             &&
                         (backend.save_state)       &&
                         (backend.restore_state)    &&
                         (backend.destroy)          &&
                         (backend.save_to)          &&
                         (backend.draw_path)        &&
                         (backend.draw_image)       &&
                         (backend.set_compression)  &&
                         (backend.set_compression_level) );
    D_TESTS_PDF_W_CHECK(context.options.compression ==
                        (int32_t)D_PDF_COMPRESSION_BY_DEFAULT);
    D_TESTS_PDF_W_CHECK(d_pdf_builtin_level(&context) ==
                        (int32_t)D_INTERNAL_PDF_COMPRESS_LEVEL);
    D_TESTS_PDF_W_CHECK(d_pdf_builtin_compressing(&context) ==
                        ( (D_INTERNAL_PDF_COMPRESS != 0) &&
                          (zlib) ));

    D_TESTS_PDF_W_CHECK(d_pdf_builtin_set_compression(
                            &context,
                            (int32_t)D_PDF_COMPRESSION_FLATE,
                            3));
    D_TESTS_PDF_W_CHECK(d_pdf_builtin_level(&context) == 3);
    D_TESTS_PDF_W_CHECK(d_pdf_builtin_compressing(&context) == zlib);
    D_TESTS_PDF_W_CHECK(!d_pdf_builtin_set_compression(&context,
                                                       7,
                                                       0));
    D_TESTS_PDF_W_CHECK(!d_pdf_builtin_set_compression(
                             &context,
                             (int32_t)D_PDF_COMPRESSION_NONE,
                             11));
    D_TESTS_PDF_W_CHECK(!d_pdf_builtin_set_compression(
                             NULL,
                             (int32_t)D_PDF_COMPRESSION_NONE,
                             0));
    D_TESTS_PDF_W_CHECK(d_pdf_builtin_level(&context) == 3);
    D_TESTS_PDF_W_CHECK(d_pdf_builtin_set_compression(
                            &context,
                            (int32_t)D_PDF_COMPRESSION_NONE,
                            0));
    D_TESTS_PDF_W_CHECK(!d_pdf_builtin_compressing(&context));
    D_TESTS_PDF_W_CHECK(!d_pdf_builtin_compressing(NULL));

    d_pdf_builtin_dispose(&context);
    d_pdf_builtin_dispose(NULL);

    return;
}

/*
d_tests_pdf_writer_compression
  Tests the facade's compression calls over the built-in's slots.
  Tests the following:
  - d_pdf_document_set_compression keeps a compression, with no open
    document, and the level stays; one it does not know is raw
  - d_pdf_document_set_compression_level takes 0 to 9, keeping the
    compression, and refuses others, changing nothing
  - a table that does not reach the slots, or leaves them null, is
    unsupported; no table is no backend; no facade does nothing
*/
static
void
d_tests_pdf_writer_compression(void)
{
    size_t full = 0u;

    d_tests_pdf_w_open("compression",
                       "the facade's compression calls reach the built-in's "
                       "slots, as the C++ document's do");

    struct dj_pdf_backend backend;  // filled before it is read
    struct dj_pdf_builtin context;  // filled before it is read
    D_TESTS_PDF_W_CHECK(d_pdf_builtin_init(&backend,
                                           &context,
                                           NULL));
    struct dj_pdf_document doc;  // filled before it is read
    D_TESTS_PDF_W_CHECK(d_pdf_document_init(&doc,
                                            &backend));

    // the compression, kept; the level stays
    D_TESTS_PDF_W_CHECK(d_pdf_builtin_set_compression(
                            &context,
                            (int32_t)D_PDF_COMPRESSION_BY_DEFAULT,
                            4));
    D_TESTS_PDF_W_CHECK(d_pdf_document_set_compression(
                            &doc,
                            (int32_t)D_PDF_COMPRESSION_FLATE));
    D_TESTS_PDF_W_CHECK(d_pdf_document_last_status(&doc) ==
                        (int32_t)D_PDF_DOC_OK);
    D_TESTS_PDF_W_CHECK(context.options.compression ==
                        (int32_t)D_PDF_COMPRESSION_FLATE);
    D_TESTS_PDF_W_CHECK(context.options.level == 4);
    D_TESTS_PDF_W_CHECK(!doc.is_open);

    // one it does not know: raw
    D_TESTS_PDF_W_CHECK(d_pdf_document_set_compression(&doc,
                                                       7));
    D_TESTS_PDF_W_CHECK(context.options.compression ==
                        (int32_t)D_PDF_COMPRESSION_NONE);
    D_TESTS_PDF_W_CHECK(d_pdf_document_set_compression(&doc,
                                                       -1));
    D_TESTS_PDF_W_CHECK(context.options.compression ==
                        (int32_t)D_PDF_COMPRESSION_NONE);

    // the level: 0 to 9, the compression kept; others refused
    D_TESTS_PDF_W_CHECK(d_pdf_document_set_compression(
                            &doc,
                            (int32_t)D_PDF_COMPRESSION_FLATE));
    D_TESTS_PDF_W_CHECK(d_pdf_document_set_compression_level(&doc,
                                                             9));
    D_TESTS_PDF_W_CHECK(context.options.level == 9);
    D_TESTS_PDF_W_CHECK(context.options.compression ==
                        (int32_t)D_PDF_COMPRESSION_FLATE);
    D_TESTS_PDF_W_CHECK(d_pdf_document_set_compression_level(&doc,
                                                             0));
    D_TESTS_PDF_W_CHECK(context.options.level == 0);
    D_TESTS_PDF_W_CHECK(!d_pdf_document_set_compression_level(&doc,
                                                              10));
    D_TESTS_PDF_W_CHECK(d_pdf_document_last_status(&doc) ==
                        (int32_t)D_PDF_DOC_BACKEND_FAILED);
    D_TESTS_PDF_W_CHECK(!d_pdf_document_set_compression_level(&doc,
                                                              -1));
    D_TESTS_PDF_W_CHECK(context.options.level == 0);

    // an older table, which does not reach the slots
    full         = backend.size;
    backend.size = offsetof(struct dj_pdf_backend,
                            set_compression);
    D_TESTS_PDF_W_CHECK(!d_pdf_document_set_compression(
                             &doc,
                             (int32_t)D_PDF_COMPRESSION_BY_DEFAULT));
    D_TESTS_PDF_W_CHECK(d_pdf_document_last_status(&doc) ==
                        (int32_t)D_PDF_DOC_UNSUPPORTED);
    D_TESTS_PDF_W_CHECK(context.options.compression ==
                        (int32_t)D_PDF_COMPRESSION_FLATE);
    backend.size = offsetof(struct dj_pdf_backend,
                            set_compression_level);
    D_TESTS_PDF_W_CHECK(!d_pdf_document_set_compression_level(&doc,
                                                              3));
    D_TESTS_PDF_W_CHECK(d_pdf_document_last_status(&doc) ==
                        (int32_t)D_PDF_DOC_UNSUPPORTED);
    backend.size = full;

    // a newer table that leaves them null
    backend.set_compression = NULL;
    D_TESTS_PDF_W_CHECK(!d_pdf_document_set_compression(
                             &doc,
                             (int32_t)D_PDF_COMPRESSION_NONE));
    D_TESTS_PDF_W_CHECK(d_pdf_document_last_status(&doc) ==
                        (int32_t)D_PDF_DOC_UNSUPPORTED);

    // no table, no facade
    doc.backend = NULL;
    D_TESTS_PDF_W_CHECK(!d_pdf_document_set_compression_level(&doc,
                                                              3));
    D_TESTS_PDF_W_CHECK(d_pdf_document_last_status(&doc) ==
                        (int32_t)D_PDF_DOC_NO_BACKEND);
    D_TESTS_PDF_W_CHECK(!d_pdf_document_set_compression(NULL,
                                                        0));
    D_TESTS_PDF_W_CHECK(!d_pdf_document_set_compression_level(NULL,
                                                              0));

    d_pdf_builtin_dispose(&context);

    return;
}

/*
d_tests_pdf_writer_raw
  Tests the built-in writer's uncompressed file.
  Tests the following:
  - the scene, raw, is the C++ writer's file: its length and CRC-32 with the
    creation date masked
  - no stream has a filter, and the capabilities say no compression
  - save_to writes the same bytes to a stream
*/
static
void
d_tests_pdf_writer_raw(void)
{
    size_t length = 0u;
    char*  raw    =
        d_tests_pdf_w_write((int32_t)D_PDF_COMPRESSION_NONE,
                            &length);

    d_tests_pdf_w_open("raw",
                       "none writes the C++ writer's file, byte for byte, "
                       "and save_to writes it too");

    D_TESTS_PDF_W_CHECK(raw != NULL);
    D_TESTS_PDF_W_CHECK(length == D_TESTS_PDF_W_RAW_LENGTH);
    D_TESTS_PDF_W_CHECK( (raw) &&
                         ((unsigned long)d_pack_crc32(
                                             0u,
                                             raw,
                                             length)
                          == D_TESTS_PDF_W_RAW_CRC) );
    D_TESTS_PDF_W_CHECK( (raw) &&
                         (!d_tests_pdf_w_find(raw,
                                              length,
                                              "/Filter")) );

    struct dj_pdf_backend backend;  // filled before it is read
    struct dj_pdf_builtin context;  // filled before it is read
    (void)d_pdf_builtin_init(&backend,
                             &context,
                             NULL);
    (void)d_pdf_builtin_set_compression(&context,
                                        (int32_t)D_PDF_COMPRESSION_NONE,
                                        0);
    struct dj_pdf_capabilities caps;  // filled before it is read
    D_TESTS_PDF_W_CHECK(backend.capabilities(&context,
                                             &caps));
    D_TESTS_PDF_W_CHECK( (caps.text == 1)             &&
                         (caps.vector_graphics == 1)  &&
                         (caps.metadata == 1)         &&
                         (caps.images == 1)           &&
                         (caps.custom_fonts == 0)     &&
                         (caps.outlines == 0)         &&
                         (caps.annotations == 0)      &&
                         (caps.encryption == 0)       &&
                         (caps.compression == 0) );
    D_TESTS_PDF_W_CHECK(!backend.capabilities(&context,
                                              NULL));

    // the same scene to a stream; its date masked as the bytes' was
    {
        static char sink[8192];

        struct dj_tests_pdf_w_images images;  // filled before it is read
        d_tests_pdf_w_fill(&images);
        struct dj_pdf_document doc;  // filled before it is read
        (void)d_pdf_document_init(&doc,
                                  &backend);
        (void)d_pdf_document_open(&doc);
        d_tests_pdf_w_scene(&doc,
                            &images);
        struct dj_ostream       os;  // filled before it is read
        struct dj_ostream_fixed fixed;  // filled before it is read
        (void)d_ostream_init_fixed(&os,
                                   &fixed,
                                   sink,
                                   sizeof(sink),
                                   0);
        D_TESTS_PDF_W_CHECK(d_pdf_document_save_to(&doc,
                                                   &os));
        (void)d_ostream_close(&os);
        d_tests_pdf_w_mask(sink,
                           d_ostream_fixed_length(&fixed));
        D_TESTS_PDF_W_CHECK( (raw)                                       &&
                             (d_ostream_fixed_length(&fixed) == length)  &&
                             (memcmp(sink,
                                     raw,
                                     length) == 0) );
    }

    d_pdf_builtin_dispose(&context);
    free(raw);

    return;
}

/*
d_tests_pdf_writer_flate
  Tests the built-in writer's compressed file.
  Tests the following:
  - compressed, the file has as many streams as raw, each FlateDecode
  - each content stream inflates to the raw one, byte for byte
  - each image inflates and un-predicts to the raw one, and says its colours
    and columns
  - the capabilities say compression
*/
static
void
d_tests_pdf_writer_flate(void)
{
    const int32_t  none       =
        (int32_t)D_PDF_COMPRESSION_NONE;
    const int32_t  flate      =
        (int32_t)D_PDF_COMPRESSION_FLATE;
    size_t         raw_length = 0u;
    size_t         z_length   = 0u;
    char*          raw        = d_tests_pdf_w_write(none,
                                                    &raw_length);
    char*          z          = d_tests_pdf_w_write(flate,
                                                    &z_length);
    static uint8_t inflated[65536];
    static uint8_t samples[65536];
    int            all        = 1;

    d_tests_pdf_w_open("flate",
                       "every stream FlateDecode; each inflates, and each "
                       "image un-predicts, to the raw file's stream");

    struct dj_tests_pdf_w_stream raw_s[16];  // filled before it is read
    size_t raw_n = (raw) ? d_tests_pdf_w_streams(raw,
                                                 raw_length,
                                                 raw_s,
                                                 16u) : 0u;
    struct dj_tests_pdf_w_stream z_s[16];  // filled before it is read
    size_t z_n   = (z) ? d_tests_pdf_w_streams(z,
                                               z_length,
                                               z_s,
                                               16u) : 0u;

    // four images and two pages' contents
    D_TESTS_PDF_W_CHECK(raw_n == 6u);
    D_TESTS_PDF_W_CHECK(z_n == raw_n);
    D_TESTS_PDF_W_CHECK( (z) &&
                         (z_length < raw_length) );

    for (size_t i = 0u;
         ( (i < z_n) &&
           (i < raw_n) );
         ++i)
    {
        const int image = (d_tests_pdf_w_find(z_s[i].dictionary,
                                              z_s[i].dictionary_length,
                                              "/Subtype /Image") != NULL);
        size_t    size  = d_tests_pdf_w_inflate(&z_s[i],
                                                inflated,
                                                sizeof(inflated));

        all &= (d_tests_pdf_w_find(z_s[i].dictionary,
                                   z_s[i].dictionary_length,
                                   "/Filter /FlateDecode") != NULL);

        if ( (image) &&
             (size != (size_t)-1) )
        {
            all &= (d_tests_pdf_w_number(&z_s[i],
                                         "/Predictor ") == 15u);
            size = d_tests_pdf_w_unpredict(inflated,
                                           size,
                                           d_tests_pdf_w_number(&z_s[i],
                                                                "/Columns "),
                                           d_tests_pdf_w_number(&z_s[i],
                                                                "/Colors "),
                                           samples);
            memcpy(inflated,
                   samples,
                   (size != (size_t)-1) ? size : 0u);
        }

        all &= ( (size == raw_s[i].length) &&
                 (memcmp(inflated,
                         raw_s[i].data,
                         raw_s[i].length) == 0) );
    }

    D_TESTS_PDF_W_CHECK(all);

    struct dj_pdf_backend backend;  // filled before it is read
    struct dj_pdf_builtin context;  // filled before it is read
    (void)d_pdf_builtin_init(&backend,
                             &context,
                             NULL);
    (void)d_pdf_builtin_set_compression(&context,
                                        flate,
                                        0);
    struct dj_pdf_capabilities caps;  // filled before it is read
    D_TESTS_PDF_W_CHECK( (backend.capabilities(&context,
                                               &caps)) &&
                         (caps.compression == 1) );
    d_pdf_builtin_dispose(&context);

    free(raw);
    free(z);

    return;
}

/*
d_tests_pdf_writer_document
  Tests the built-in writer's document and metadata.
  Tests the following:
  - an empty document is one blank letter page
  - metadata: a key set again keeps its place, by either of its names
    ("author" or "Author"); an unknown key is left out; the producer is
    first and the date last; values are escaped
  - the faces: Courier first, then each face in the order of its first use,
    once; a byte outside printable ASCII is an octal escape
  - graphics state is q and Q; a paint with neither fill nor stroke ends n
*/
static
void
d_tests_pdf_writer_document(void)
{
    struct dj_pdf_font  times =
        d_pdf_make_font((int32_t)D_PDF_FONT_TIMES_ROMAN,
                        9.0);
    struct dj_pdf_paint none  = d_pdf_paint_init();
    char*               pdf   = NULL;
    size_t              n     = 0u;

    d_tests_pdf_w_open("document",
                       "an empty document's page, metadata in place, faces "
                       "once each, escapes, state, and paint's n");

    struct dj_pdf_backend backend;  // filled before it is read
    struct dj_pdf_builtin context;  // filled before it is read
    (void)d_pdf_builtin_init(&backend,
                             &context,
                             NULL);
    (void)d_pdf_builtin_set_compression(&context,
                                        (int32_t)D_PDF_COMPRESSION_NONE,
                                        0);
    struct dj_pdf_document doc;  // filled before it is read
    (void)d_pdf_document_init(&doc,
                              &backend);
    (void)d_pdf_document_open(&doc);
    (void)d_pdf_document_close(&doc);
    D_TESTS_PDF_W_CHECK(d_pdf_builtin_write(&context,
                                            &pdf,
                                            &n));
    D_TESTS_PDF_W_CHECK( (pdf)                                   &&
                         (pdf[n] == '\0')                        &&
                         (strstr(pdf,
                                 "/Kids [5 0 R ] /Count 1 >>"))  &&
                         (strstr(pdf,
                                 "/MediaBox [0 0 612 792]"))     &&
                         (strstr(pdf,
                                 "<< /Length 0 >>\nstream\nendstream")) );
    free(pdf);

    (void)d_pdf_document_open(&doc);
    (void)d_pdf_document_set_metadata(&doc,
                                      "author",
                                      "a");
    (void)d_pdf_document_set_metadata(&doc,
                                      "colour",
                                      "x");
    (void)d_pdf_document_set_metadata(&doc,
                                      "Title",
                                      "(t)");
    (void)d_pdf_document_set_metadata(&doc,
                                      "Author",
                                      "b");
    (void)d_pdf_document_set_metadata(&doc,
                                      "Keywords",
                                      "k");
    (void)d_pdf_document_add_page(&doc,
                                  d_pdf_make_size(100.0,
                                                  50.5));
    (void)d_pdf_document_text(&doc,
                              d_pdf_make_point(1.0,
                                               2.0),
                              "\xe9t\xe9",
                              3u,
                              &times,
                              NULL);
    (void)d_pdf_document_text(&doc,
                              d_pdf_make_point(1.0,
                                               2.0),
                              "",
                              0u,
                              NULL,
                              NULL);
    (void)d_pdf_document_text(&doc,
                              d_pdf_make_point(1.0,
                                               2.0),
                              "x",
                              1u,
                              &times,
                              NULL);
    (void)d_pdf_document_save_state(&doc);
    none.do_stroke = 0;
    (void)d_pdf_document_rect(&doc,
                              d_pdf_make_rect(1.0,
                                              2.0,
                                              3.0,
                                              4.0),
                              &none);
    (void)d_pdf_document_restore_state(&doc);
    (void)d_pdf_document_close(&doc);
    D_TESTS_PDF_W_CHECK(d_pdf_builtin_write(&context,
                                            &pdf,
                                            &n));
    D_TESTS_PDF_W_CHECK( (pdf) &&
                         (strstr(
                              pdf,
                              "<< /Producer (djinterp pdf) /Author "
                              "(b) /Title (\\(t\\)) /Keywords (k) "
                              "/CreationDate (D:")) );
    D_TESTS_PDF_W_CHECK( (pdf)                                &&
                         (strstr(pdf,
                                 "/F1 4 0 R /F2 5 0 R >>"))   &&
                         (strstr(pdf,
                                 "/BaseFont /Courier "))      &&
                         (strstr(pdf,
                                 "/BaseFont /Times-Roman "))  &&
                         (!strstr(pdf,
                                  "/F3 ")) );
    D_TESTS_PDF_W_CHECK( (pdf) &&
                         (strstr(
                              pdf,
                              "BT\n/F2 9 Tf\n0 0 0 rg\n1 0 0 1 1 2 "
                              "Tm\n(\\351t\\351) Tj\nET\n")) );
    D_TESTS_PDF_W_CHECK( (pdf)                             &&
                         (strstr(pdf,
                                 "q\n1 2 3 4 re n\nQ\n"))  &&
                         (strstr(pdf,
                                 "/MediaBox [0 0 100 50.5]")) );
    free(pdf);

    d_pdf_builtin_dispose(&context);

    return;
}

/*
d_tests_pdf_writer_refusals
  Tests what the built-in writer and the facade refuse.
  Tests the following:
  - a slot called with no page records nothing, and fails
  - an image with no pixels, too few samples or an unknown format; a path
    with segments missing; text missing; each fails, and the document is
    as it was
  - the facade refuses path and image on a table from before them
  - d_pdf_builtin_write refuses NULL arguments
*/
static
void
d_tests_pdf_writer_refusals(void)
{
    const uint8_t            px[4]  = { 1u, 2u, 3u, 4u };
    struct dj_pdf_image      image  = d_pdf_make_image(2u,
                                                       1u,
                                                       (int32_t)D_PDF_IMAGE_RGB,
                                                       px,
                                                       sizeof(px));
    struct dj_pdf_path       path   = d_pdf_make_path(NULL,
                                                      0u);
    const struct dj_pdf_rect at     = d_pdf_make_rect(0.0,
                                                      0.0,
                                                      1.0,
                                                      1.0);
    char*                    bytes  = (char*)"x";
    size_t                   length = 0u;

    d_tests_pdf_w_open("refusals",
                       "no page, bad images, paths and text; an older "
                       "table; NULL arguments");

    struct dj_pdf_backend backend;  // filled before it is read
    struct dj_pdf_builtin context;  // filled before it is read
    (void)d_pdf_builtin_init(&backend,
                             &context,
                             NULL);
    D_TESTS_PDF_W_CHECK(!backend.draw_rect(&context,
                                           at,
                                           NULL));
    D_TESTS_PDF_W_CHECK(!backend.save_state(&context));
    D_TESTS_PDF_W_CHECK(!backend.draw_text(&context,
                                           d_pdf_make_point(0,
                                                            0),
                                           "x",
                                           1u,
                                           NULL,
                                           NULL));
    D_TESTS_PDF_W_CHECK(backend.begin_page(&context,
                                           d_pdf_make_size(1,
                                                           1)));

    // two RGB pixels need six samples, and there are four
    D_TESTS_PDF_W_CHECK(!backend.draw_image(&context,
                                            &image,
                                            at));
    image.length = 6u;
    image.format = 9;
    D_TESTS_PDF_W_CHECK(!d_pdf_image_is_valid(&image));
    image.format = (int32_t)D_PDF_IMAGE_GRAY;
    image.width  = 0u;
    D_TESTS_PDF_W_CHECK(!backend.draw_image(&context,
                                            &image,
                                            at));
    D_TESTS_PDF_W_CHECK(!backend.draw_image(&context,
                                            NULL,
                                            at));
    path.count = 3u;
    D_TESTS_PDF_W_CHECK(!backend.draw_path(&context,
                                           &path,
                                           NULL));
    D_TESTS_PDF_W_CHECK(!backend.draw_path(&context,
                                           NULL,
                                           NULL));
    D_TESTS_PDF_W_CHECK(!backend.draw_text(&context,
                                           d_pdf_make_point(0,
                                                            0),
                                           NULL,
                                           2u,
                                           NULL,
                                           NULL));
    D_TESTS_PDF_W_CHECK(!backend.set_metadata(&context,
                                              NULL,
                                              "v"));
    D_TESTS_PDF_W_CHECK( (context.page_count == 1u)   &&
                         (context.pages != NULL)      &&
                         (context.image_count == 0u)  &&
                         (context.meta_count == 0u) );

    struct dj_pdf_document doc;  // filled before it is read
    // a table from before draw_path and draw_image
    (void)d_pdf_document_init(&doc,
                              &backend);
    (void)d_pdf_document_open(&doc);
    (void)d_pdf_document_add_page(&doc,
                                  d_pdf_make_size(1.0,
                                                  1.0));
    backend.size = offsetof(struct dj_pdf_backend,
                            draw_path);
    image.width  = 1u;
    path.count   = 0u;
    D_TESTS_PDF_W_CHECK(!d_pdf_document_path(&doc,
                                             &path,
                                             NULL));
    D_TESTS_PDF_W_CHECK(d_pdf_document_last_status(&doc) ==
                        (int32_t)D_PDF_DOC_UNSUPPORTED);
    D_TESTS_PDF_W_CHECK(!d_pdf_document_image(&doc,
                                              &image,
                                              at));
    D_TESTS_PDF_W_CHECK(d_pdf_document_last_status(&doc) ==
                        (int32_t)D_PDF_DOC_UNSUPPORTED);
    backend.size = sizeof(backend);
    D_TESTS_PDF_W_CHECK(d_pdf_document_path(&doc,
                                            &path,
                                            NULL));
    D_TESTS_PDF_W_CHECK(d_pdf_document_image(&doc,
                                             &image,
                                             at));
    backend.save_state = NULL;
    D_TESTS_PDF_W_CHECK(!d_pdf_document_save_state(&doc));
    D_TESTS_PDF_W_CHECK(d_pdf_document_last_status(&doc) ==
                        (int32_t)D_PDF_DOC_UNSUPPORTED);

    D_TESTS_PDF_W_CHECK(!d_pdf_builtin_write(NULL,
                                             &bytes,
                                             &length));
    D_TESTS_PDF_W_CHECK(bytes == NULL);
    D_TESTS_PDF_W_CHECK(!d_pdf_builtin_write(&context,
                                             NULL,
                                             &length));
    D_TESTS_PDF_W_CHECK(!d_pdf_builtin_write(&context,
                                             &bytes,
                                             NULL));

    d_pdf_builtin_dispose(&context);

    return;
}

/*
d_tests_pdf_writer_output
  Tests the built-in writer's save and save_to.
  Tests the following:
  - save writes the bytes d_pdf_builtin_write gives, to a file
  - save to a path that cannot be opened fails
  - save_to a fixed array too small for the file: the stream takes the
    bytes, as the C++ save_to's does, and the array's record says they were
    cut
  - with owns_context set, disposing the facade frees what the context
    held
*/
static
void
d_tests_pdf_writer_output(void)
{
    char   path[] = "djinterp_pdf_XXXXXX";
    char*  bytes  = NULL;
    size_t length = 0u;

    d_tests_pdf_w_open("output",
                       "save writes write's bytes; an unopenable path fails, "
                       "a full array says so; owns_context frees");

    struct dj_pdf_backend backend;  // filled before it is read
    struct dj_pdf_builtin context;  // filled before it is read
    (void)d_pdf_builtin_init(&backend,
                             &context,
                             NULL);
    struct dj_pdf_document doc;  // filled before it is read
    (void)d_pdf_document_init(&doc,
                              &backend);
    (void)d_pdf_document_open(&doc);
    (void)d_pdf_document_add_page(&doc,
                                  d_pdf_make_size(10.0,
                                                  10.0));
    (void)d_pdf_document_line(&doc,
                              d_pdf_make_point(0,
                                               0),
                              d_pdf_make_point(5,
                                               5),
                              NULL);
    (void)d_pdf_document_close(&doc);
    D_TESTS_PDF_W_CHECK(d_pdf_builtin_write(&context,
                                            &bytes,
                                            &length));

    int fd = d_file_temp_create(path);
    D_TESTS_PDF_W_CHECK(fd >= 0);

    if (fd >= 0)
    {
        static char back[16384];
        size_t      got = 0u;

        (void)d_file_close_fd(fd);
        D_TESTS_PDF_W_CHECK(d_pdf_document_save(&doc,
                                                path));
        FILE* file = d_file_open_stream(path,
                                        "rb");

        if (file)
        {
            got = fread(back,
                        1u,
                        sizeof(back),
                        file);
            (void)d_file_close_stream(file);
        }

        // the date may have ticked between the two writes; it is masked
        d_tests_pdf_w_mask(back,
                           got);
        d_tests_pdf_w_mask(bytes,
                           length);
        D_TESTS_PDF_W_CHECK( (bytes)          &&
                             (got == length)  &&
                             (memcmp(back,
                                     bytes,
                                     length) == 0) );
        (void)d_file_remove(path);
    }

    D_TESTS_PDF_W_CHECK(!backend.save(&context,
                                      NULL));
    D_TESTS_PDF_W_CHECK(!backend.save(&context,
                                      "no_such_directory/at_all/x.pdf"));
    struct dj_ostream       os;  // filled before it is read
    struct dj_ostream_fixed fixed;  // filled before it is read
    char                    small[64];  // filled before it is read
    (void)d_ostream_init_fixed(&os,
                               &fixed,
                               small,
                               sizeof(small),
                               0);
    D_TESTS_PDF_W_CHECK(backend.save_to(&context,
                                        &os));
    (void)d_ostream_close(&os);
    D_TESTS_PDF_W_CHECK(d_ostream_fixed_truncated(&fixed));
    D_TESTS_PDF_W_CHECK(d_ostream_fixed_length(&fixed) == sizeof(small));
    D_TESTS_PDF_W_CHECK(!backend.save_to(&context,
                                         NULL));
    free(bytes);

    backend.owns_context = 1;
    D_TESTS_PDF_W_CHECK(context.page_count == 1u);
    d_pdf_document_dispose(&doc);
    D_TESTS_PDF_W_CHECK( (context.page_count == 0u) &&
                         (context.pages == NULL) );

    return;
}

/*
d_tests_pdf_writer_block
  The block for pdf_builtin_writer.h, after the module's first.
*/
void
d_tests_pdf_writer_block(
    struct dj_test_suite* _suite
)
{
    dj_internal_tests_pdf_w_suite = _suite;

    (void)d_test_suite_block(_suite,
                             "pdf_builtin_writer.h");

    d_tests_pdf_writer_table();
    d_tests_pdf_writer_compression();
    d_tests_pdf_writer_raw();

    if (d_codec_can_compress(D_CODEC_ID_ZLIB))
    {
        d_tests_pdf_writer_flate();
    }
    else
    {
        (void)d_test_suite_test(_suite,
                                "flate");
        (void)d_test_suite_skip(_suite,
                                "this build has no zlib, so every stream is "
                                "raw");
    }

    d_tests_pdf_writer_document();
    d_tests_pdf_writer_refusals();
    d_tests_pdf_writer_output();

    dj_internal_tests_pdf_w_suite = NULL;

    return;
}
