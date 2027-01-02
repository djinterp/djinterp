/*******************************************************************************
* djinterp [render]                                     render2d_tests_letters.c
*
* The 2D renderer's suite, block "letters": the module's own letters, and a
* TrueType file's.
*   The file is made here, table by table, so that what each letter should be is
* known: four glyphs, one of straight lines, one of curves with no point on
* them, and one made of the other two.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/render/c/render2d_tests_letters.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "./render2d_tests.h"  // corresponding header

// std
#include <math.h>    // isfinite
#include <stdlib.h>  // free, malloc
#include <string.h>  // memcpy, memset


// D_INTERNAL_RENDER2D_FONT
//   constant: the most bytes the font made here takes.
#define D_INTERNAL_RENDER2D_FONT 1024u

// dj_internal_render2d_font
//   struct: a font being made, and where each of its tables begins.
struct dj_internal_render2d_font
{
    uint8_t bytes[D_INTERNAL_RENDER2D_FONT];
    size_t  length;
    size_t  tables;  // how many have been begun
};

/**
 * @brief Adds a number to a font, its high byte first.
 *
 * @param[in,out] _font   the font.
 * @param[in]     _value  the number; one below 0 as its two's complement.
 * @param[in]     _bytes  how many bytes it takes.
 */
static
void
d_internal_render2d_put(
    struct dj_internal_render2d_font* _font,
    long                              _value,
    unsigned                          _bytes
)
{
    for (unsigned at = _bytes; at > 0u; --at)
    {
        _font->bytes[_font->length++] =
            (uint8_t)(((unsigned long)_value >> (8u * (at - 1u))) & 0xFFu);
    }

    return;
}

/**
 * @brief Adds numbers of two bytes to a font.
 *
 * @param[in,out] _font    the font.
 * @param[in]     _values  the numbers.
 * @param[in]     _count   how many.
 */
static
void
d_internal_render2d_words(
    struct dj_internal_render2d_font* _font,
    const long*                       _values,
    size_t                            _count
)
{
    for (size_t at = 0u; at < _count; ++at)
    {
        d_internal_render2d_put(_font,
                                _values[at],
                                2u);
    }

    return;
}

/**
 * @brief Begins a table where the font ends, and notes the one before's
 *        length in the font's list of them.
 *
 * @param[in,out] _font  the font.
 * @param[in]     _name  the table's four letters; NULL to end the last.
 */
static
void
d_internal_render2d_table(
    struct dj_internal_render2d_font* _font,
    const char*                       _name
)
{
    const size_t end = _font->length;

    while ((_font->length % 4u) != 0u)
    {
        _font->bytes[_font->length++] = 0u;
    }

    if (_font->tables > 0u)
    {
        uint8_t*     row   = _font->bytes + 12u + (16u * (_font->tables - 1u));
        const size_t begun = ((size_t)row[10] << 8) | row[11];

        row[14] = (uint8_t)((end - begun) >> 8);
        row[15] = (uint8_t)((end - begun) & 0xFFu);
    }

    if (_name)
    {
        uint8_t* row = _font->bytes + 12u + (16u * _font->tables);

        memcpy(row,
               _name,
               4u);
        row[10]        = (uint8_t)(_font->length >> 8);
        row[11]        = (uint8_t)(_font->length & 0xFFu);
        _font->tables += 1u;
    }

    return;
}

/**
 * @brief Makes the font.
 *
 * @param[out] _font  receives it.
 *
 * Of 1000 units to an em: a box (0), a triangle 600 wide and 700 high (1), a
 * round letter whose four points are all off it, in a square of 500 (2), and
 * the triangle with half the round letter over it (3). The first two are 500
 * and 600 wide, and the rest as the last. A is 1, o is 2, and A with a ring
 * is 3; a face past the first 65536 letters is 2 too. A before o is set 50
 * nearer.
 */
static
void
d_internal_render2d_make(
    struct dj_internal_render2d_font* _font
)
{
    // each as its table has it, two bytes a number
    static const long HEAD[27] =
        { 1, 0, 1, 0, 0, 0, 0x5F0F, 0x3CF5, 0, 1000, 0, 0, 0, 0, 0, 0, 0, 0, 0,
          0, 600, 1100, 0, 8, 2, 0, 0 };
    static const long HHEA[18] =
        { 1, 0, 800, -200, 90, 600, 0, 0, 600, 1, 0, 0, 0, 0, 0, 0, 0, 2 };
    static const long BOX[13] =
        { 1, 100, 0, 400, 500, 3, 0, 0x0101, 0x0101, 100, 0, 300, 0 };
    static const long TIP[8]   = { 1, 0, 0, 600, 700, 2, 0, 0x0101 };
    static const long ROUND[9] = { 1, 0, 0, 500, 500, 3, 0, 0, 0 };
    static const long BOTH[13] =
        { -1, 0, 0, 600, 1100, 0x0023, 1, 0, 0, 0x000B, 2, 175, 750 };
    static const long TWO_BYTES[24] =
        { 4, 48, 0, 8, 8, 2, 0, 65, 111, 0xC5, 0xFFFF, 0, 65, 111, 0xC5, 0xFFFF,
          -64, -109, -194, 1, 0, 0, 0, 0 };
    static const long KERN[12]  = { 0, 1, 0, 20, 1, 1, 6, 0, 0, 1, 2, -50 };
    size_t            places[5] = { 0u, 0u, 0u, 0u, 0u };
    size_t            glyf      = 0u;

    memset(_font,
           0,
           sizeof(*_font));
    d_internal_render2d_put(_font,
                            0x00010000,
                            4u);
    d_internal_render2d_put(_font,
                            8,
                            2u);
    _font->length = 12u + (16u * 8u);
    d_internal_render2d_table(_font,
                              "head");
    d_internal_render2d_words(_font,
                              HEAD,
                              27u);
    d_internal_render2d_table(_font,
                              "hhea");
    d_internal_render2d_words(_font,
                              HHEA,
                              18u);
    d_internal_render2d_table(_font,
                              "maxp");
    d_internal_render2d_put(_font,
                            0x00010000,
                            4u);
    d_internal_render2d_put(_font,
                            4,
                            2u);
    d_internal_render2d_table(_font,
                              "hmtx");
    d_internal_render2d_words(_font, (const long[6]){ 500, 100, 600, 0, 0, 0 }, 6u);

    // the letters: ends, no instructions, flags, then each way's steps
    d_internal_render2d_table(_font,
                              "glyf");
    glyf = _font->length;
    d_internal_render2d_words(_font,
                              BOX,
                              13u);
    d_internal_render2d_words(_font, (const long[4]){ 0, 500, 0, -500 }, 4u);
    places[1] = _font->length - glyf;
    d_internal_render2d_words(_font,
                              TIP,
                              8u);
    d_internal_render2d_put(_font,
                            1,
                            1u);
    d_internal_render2d_words(_font, (const long[6]){ 0, 300, 300, 0, 700, -700 }, 6u);
    d_internal_render2d_put(_font,
                            0,
                            1u);
    places[2] = _font->length - glyf;
    d_internal_render2d_words(_font,
                              ROUND,
                              9u);
    d_internal_render2d_words(_font, (const long[8]){ 0, 0, 500, 0, 0, 500, 0, -500 }, 8u);
    places[3] = _font->length - glyf;
    d_internal_render2d_words(_font,
                              BOTH,
                              13u);
    d_internal_render2d_put(_font,
                            0x2000,
                            2u);
    places[4] = _font->length - glyf;

    d_internal_render2d_table(_font,
                              "loca");

    for (size_t at = 0u; at < 5u; ++at)
    {
        d_internal_render2d_put(_font,
                                (long)(places[at] / 2u),
                                2u);
    }

    // two maps: of two bytes a letter, and of four
    d_internal_render2d_table(_font,
                              "cmap");
    d_internal_render2d_words(_font, (const long[2]){ 0, 2 }, 2u);
    d_internal_render2d_words(_font, (const long[8]){ 3, 1, 0, 20, 3, 10, 0, 68 }, 8u);
    d_internal_render2d_words(_font,
                              TWO_BYTES,
                              24u);
    d_internal_render2d_words(_font, (const long[2]){ 12, 0 }, 2u);

    static const long FOUR_BYTES[15] =
        { 64, 0, 4, 65, 65, 1, 111, 111, 2, 0xC5, 0xC5, 3, 0x1F600, 0x1F600,
          2 };

    for (size_t at = 0u; at < 15u; ++at)
    {
        d_internal_render2d_put(_font,
                                FOUR_BYTES[at],
                                4u);
    }

    d_internal_render2d_table(_font,
                              "kern");
    d_internal_render2d_words(_font,
                              KERN,
                              12u);
    d_internal_render2d_table(_font,
                              NULL);

    return;
}

/**
 * @brief Makes the A with a ring of a font eight glyphs: the triangle, and
 *        then itself seven times over.
 *
 * @param[in,out] _font  the font, made.
 */
static
void
d_internal_render2d_endless(
    struct dj_internal_render2d_font* _font
)
{
    static const long BEGIN[9]  =
        { -1, 0, 0, 600, 1100, 0x0023, 1, 0, 0 };
    static const long ITSELF[4] = { 0x0023, 3, 0, 0 };
    static const long LAST[4]   = { 0x0003, 3, 0, 0 };
    // the fifth table is of the letters, and the next of where each begins
    const uint8_t*    rows      = _font->bytes + 12u + (16u * 4u);
    const size_t      glyf      = ((size_t)rows[10] << 8) | rows[11];
    uint8_t*          places    =
        _font->bytes + (((size_t)rows[26] << 8) | rows[27]);
    const size_t      begin     = (_font->length - glyf) / 2u;

    d_internal_render2d_words(_font,
                              BEGIN,
                              9u);

    for (size_t part = 0u; part < 6u; ++part)
    {
        d_internal_render2d_words(_font,
                                  ITSELF,
                                  4u);
    }

    d_internal_render2d_words(_font,
                              LAST,
                              4u);

    const size_t end = (_font->length - glyf) / 2u;

    places[6] = (uint8_t)(begin >> 8);
    places[7] = (uint8_t)(begin & 0xFFu);
    places[8] = (uint8_t)(end >> 8);
    places[9] = (uint8_t)(end & 0xFFu);

    return;
}

/**
 * @brief How much ink a letter has: what it covers of a page, in pixels.
 *
 * @param[in] _font        the font.
 * @param[in] _code_point  the letter.
 * @param[in] _size        an em, in pixels; 200 or less.
 * @return the cover's sum.
 */
static
double
d_internal_render2d_ink(
    const struct dj_font2d* _font,
    uint32_t                _code_point,
    double                  _size
)
{
    const struct dj_paint2d white = d_paint2d_solid(d_paint2d_white());
    struct dj_surface2d     page;    // filled before it is read
    struct dj_raster2d      raster;  // filled before it is read
    struct dj_path2d        path;    // filled before it is read
    double                  sum   = 0.0;

    if (!d_surface2d_init(&page,
                          400u,
                          400u))
    {
        return -1.0;
    }

    d_path2d_init(&path);
    d_raster2d_init(&raster,
                    &page);
    d_font2d_add_glyph(_font,
                       _code_point,
                       _size,
                       100.0,
                       250.0,
                       &path);
    d_raster2d_fill(&raster,
                    &path,
                    NULL,
                    D_PATH2D_NONZERO,
                    &white,
                    1.0);

    for (size_t at = 0u; at < 160000u; ++at)
    {
        sum += (double)page.pixels[(4u * at) + 3u] / 255.0;
    }

    d_path2d_release(&path);
    d_raster2d_release(&raster);
    d_surface2d_release(&page);

    return sum;
}

/**
 * @brief A letter's box.
 *
 * @param[in] _font        the font.
 * @param[in] _code_point  the letter.
 * @param[in] _size        an em.
 * @param[in] _x           where it begins.
 * @param[in] _y           its baseline.
 * @return the box; one that holds nothing for a space.
 */
static
struct dj_rect2d
d_internal_render2d_box(
    const struct dj_font2d* _font,
    uint32_t                _code_point,
    double                  _size,
    double                  _x,
    double                  _y
)
{
    struct dj_path2d path;  // filled before it is read

    d_path2d_init(&path);
    d_font2d_add_glyph(_font,
                       _code_point,
                       _size,
                       _x,
                       _y,
                       &path);

    const struct dj_rect2d box = d_path2d_bounds(&path);

    d_path2d_release(&path);

    return box;
}

/**
 * @brief Whether a box is another, each side to a thousandth.
 *
 * @param[in] _box  the box.
 * @param[in] _x0   the other's near corner.
 * @param[in] _y0   the other's near corner.
 * @param[in] _x1   its far one.
 * @param[in] _y1   its far one.
 * @return true if so.
 */
static
bool
d_internal_render2d_boxed(
    struct dj_rect2d _box,
    double           _x0,
    double           _y0,
    double           _x1,
    double           _y1
)
{
    return ( (d_tests_render2d_near(_box.x0,
                                    _x0,
                                    0.001))  &&
             (d_tests_render2d_near(_box.y0,
                                    _y0,
                                    0.001))  &&
             (d_tests_render2d_near(_box.x1,
                                    _x1,
                                    0.001))  &&
             (d_tests_render2d_near(_box.y1,
                                    _y1,
                                    0.001)) );
}

/*
d_tests_render2d_letters_builtin
  The module's own letters.
  Tests the following:
  - it has every letter of ASCII that prints, each with a width, each but the
    space with ink, none past its line's top or bottom, and none past its own
    sides by more than half the pen
  - a heading's pen leaves more ink than a hair's
  - an accent is over its letter, a letter with one is as wide, and a letter
    there is none of is a box
*/
bool
d_tests_render2d_letters_builtin(void)
{
    struct dj_font2d font;  // filled before it is read
    struct dj_font2d thin;  // filled before it is read
    struct dj_font2d bold;  // filled before it is read

    d_font2d_init_builtin(&font,
                          D_FONT2D_REGULAR);
    d_font2d_init_builtin(&thin,
                          0.0);
    d_font2d_init_builtin(&bold,
                          D_FONT2D_BOLD);
    D_TEST_EXPECT((font.ascent > font.x_height) && (font.x_height > 0.0) &&
                  (font.descent > 0.0));
    D_TEST_EXPECT((thin.weight > 0.0) && (thin.weight < font.weight));

    for (uint32_t letter = 0x21u; letter < 0x7Fu; ++letter)
    {
        const struct dj_rect2d box  = d_internal_render2d_box(&font,
                                                              letter,
                                                              1.0,
                                                              0.0,
                                                              0.0);
        const double           half = font.weight / 2.0;

        D_TEST_EXPECT(d_font2d_has(&font,
                                   letter));
        D_TEST_EXPECT(d_font2d_advance(&font,
                                       letter) > 0.1);
        D_TEST_EXPECT(!d_rect2d_is_none(box));
        D_TEST_EXPECT((box.y0 >= (-font.ascent - 1e-6)) &&
                      (box.y1 <= (font.descent + 1e-6)));
        D_TEST_EXPECT((box.x0 >= -half) && (box.x1 <= (d_font2d_advance(&font,
                                                                        letter) + half)));
    }

    D_TEST_EXPECT(d_font2d_has(&font,
                               0x20u));
    D_TEST_EXPECT(d_font2d_advance(&font,
                                   0x20u) > 0.1);
    D_TEST_EXPECT(d_rect2d_is_none(d_internal_render2d_box(&font,
                                                           0x20u,
                                                           1.0,
                                                           0.0,
                                                           0.0)));

    const double ink = d_internal_render2d_ink(&font,
                                               0x48u,
                                               100.0);

    D_TEST_EXPECT(d_internal_render2d_ink(&bold,
                                          0x48u,
                                          100.0) > (1.2 * ink));
    D_TEST_EXPECT(d_internal_render2d_ink(&thin,
                                          0x48u,
                                          100.0) < (0.5 * ink));

    // e, and e with an acute; a letter of a script it does not have
    const struct dj_rect2d plain = d_internal_render2d_box(&font,
                                                           0x65u,
                                                           1.0,
                                                           0.0,
                                                           0.0);
    const struct dj_rect2d acute = d_internal_render2d_box(&font,
                                                           0xE9u,
                                                           1.0,
                                                           0.0,
                                                           0.0);

    D_TEST_EXPECT(d_font2d_has(&font,
                               0xE9u));
    D_TEST_EXPECT(acute.y0 < (plain.y0 - 0.05));
    D_TEST_EXPECT(d_tests_render2d_near(acute.y1,
                                        plain.y1,
                                        1e-9));
    D_TEST_EXPECT(d_font2d_advance(&font,
                                   0xE9u) == d_font2d_advance(&font,
                                                              0x65u));
    D_TEST_EXPECT(!d_font2d_has(&font,
                                0x4E00u));
    D_TEST_EXPECT(!d_font2d_has(&font,
                                0x7Fu));
    D_TEST_EXPECT(!d_font2d_has(&font,
                                0xFFFFFFFFu));
    D_TEST_EXPECT(!d_rect2d_is_none(d_internal_render2d_box(&font,
                                                            0x4E00u,
                                                            1.0,
                                                            0.0,
                                                            0.0)));

    return true;
}

/*
d_tests_render2d_letters_width
  Lines.
  Tests the following:
  - a line's width is its letters' distances and what each pair adds, by the
    size, and drawing it gives the same
  - each letter is where the widths before it put it
  - UTF-8 that is broken, or cut, is walked over, a letter a byte
*/
bool
d_tests_render2d_letters_width(void)
{
    static const char LINE[] = "Wavy r\xC3\xA9sum\xC3\xA9 To";
    static const uint32_t LETTERS[14] =
        { 0x57u, 0x61u, 0x76u, 0x79u, 0x20u, 0x72u, 0xE9u, 0x73u, 0x75u, 0x6Du,
          0xE9u, 0x20u, 0x54u, 0x6Fu };
    struct dj_font2d font;   // filled before it is read
    struct dj_path2d line;   // filled before it is read
    struct dj_path2d apart;  // filled before it is read
    double           pen = 30.0;

    d_font2d_init_builtin(&font,
                          D_FONT2D_REGULAR);
    d_path2d_init(&line);
    d_path2d_init(&apart);

    for (size_t at = 0u; at < 14u; ++at)
    {
        pen += (at > 0u) ? (12.0 * d_font2d_kern(&font,
                                                 LETTERS[at - 1u],
                                                 LETTERS[at])) : 0.0;
        d_font2d_add_glyph(&font,
                           LETTERS[at],
                           12.0,
                           pen,
                           40.0,
                           &apart);
        pen += 12.0 * d_font2d_advance(&font,
                                       LETTERS[at]);
    }

    D_TEST_EXPECT(d_tests_render2d_near(d_font2d_text_width(&font,
                                                            LINE,
                                                            sizeof(LINE) - 1u,
                                                            12.0),
                                        pen - 30.0,
                                        1e-9));
    D_TEST_EXPECT(d_tests_render2d_near(d_font2d_add_text(&font,
                                                          LINE,
                                                          sizeof(LINE) - 1u,
                                                          12.0,
                                                          30.0,
                                                          40.0,
                                                          &line),
                                        pen - 30.0,
                                        1e-9));
    D_TEST_REQUIRE(line.point_count == apart.point_count);

    for (size_t at = 0u; at < line.point_count; ++at)
    {
        D_TEST_EXPECT((d_tests_render2d_near(line.points[at].x,
                                             apart.points[at].x,
                                             1e-9)) && (d_tests_render2d_near(
                                                            line.points[at].y,
                                                            apart.points[at].y,
                                                            1e-9)));
    }

    const double box = d_font2d_advance(&font,
                                        0x4E00u);

    D_TEST_EXPECT(d_font2d_text_width(&font,
                                      LINE,
                                      0u,
                                      12.0) == 0.0);
    D_TEST_EXPECT(d_tests_render2d_near(d_font2d_text_width(&font,
                                                            "\xFF\xC3",
                                                            2u,
                                                            1.0),
                                        2.0 * box,
                                        1e-9));
    D_TEST_EXPECT(d_tests_render2d_near(d_font2d_text_width(&font,
                                                            "\xE4\xB8\x80",
                                                            3u,
                                                            1.0),
                                        box,
                                        1e-9));
    D_TEST_EXPECT(d_tests_render2d_near(d_font2d_text_width(&font,
                                                            "\xE4\xB8",
                                                            2u,
                                                            1.0),
                                        2.0 * box,
                                        1e-9));
    d_path2d_release(&line);
    d_path2d_release(&apart);

    return true;
}

/*
d_tests_render2d_letters_file
  A TrueType file.
  Tests the following:
  - its measures, and the distances of letters it has and has not, a letter
    past the table of them having the last one's
  - a triangle, and a round letter whose points are all off it, where and as
    large as they should be; the letter made of both is both
  - letters are found by either map, of two bytes and of four
  - a pair is kerned one way round and not the other
  - bytes that are no font, a font of another kind, and a font of a collection
    there is not, are refused, with letters to draw all the same
*/
bool
d_tests_render2d_letters_file(void)
{
    struct dj_internal_render2d_font made;  // filled before it is read
    struct dj_font2d                 font;  // filled before it is read

    d_internal_render2d_make(&made);
    D_TEST_REQUIRE(d_font2d_init_truetype(&font,
                                          made.bytes,
                                          made.length,
                                          0u) == D_FONT2D_OK);
    D_TEST_EXPECT((font.ascent == 0.8) && (font.descent == 0.2) &&
                  (font.line_gap == 0.09));
    D_TEST_EXPECT((d_font2d_has(&font,
                                0x41u)) && (d_font2d_has(&font,
                                                         0x6Fu)) &&
                  (d_font2d_has(
                                                                         &font,
                                                                         0xC5u)) && (d_font2d_has(
                                                                                         &font,
                                                                                         0x1F600u)));
    D_TEST_EXPECT((!d_font2d_has(&font,
                                 0x42u)) && (!d_font2d_has(&font,
                                                           0x1F601u)));
    D_TEST_EXPECT(d_font2d_advance(&font,
                                   0x41u) == 0.6);
    D_TEST_EXPECT(d_font2d_advance(&font,
                                   0xC5u) == 0.6);
    D_TEST_EXPECT(d_font2d_advance(&font,
                                   0x42u) == 0.5);
    D_TEST_EXPECT(d_font2d_kern(&font,
                                0x41u,
                                0x6Fu) == -0.05);
    D_TEST_EXPECT(d_font2d_kern(&font,
                                0x6Fu,
                                0x41u) == 0.0);
    D_TEST_EXPECT(d_tests_render2d_near(d_font2d_text_width(&font,
                                                            "Ao",
                                                            2u,
                                                            10.0),
                                        11.5,
                                        1e-9));

    D_TEST_EXPECT(d_internal_render2d_boxed(d_internal_render2d_box(&font,
                                                                    0x41u,
                                                                    10.0,
                                                                    1.0,
                                                                    20.0),
                                            1.0,
                                            13.0,
                                            7.0,
                                            20.0));
    D_TEST_EXPECT(d_internal_render2d_boxed(d_internal_render2d_box(&font,
                                                                    0x6Fu,
                                                                    10.0,
                                                                    1.0,
                                                                    20.0),
                                            1.0,
                                            15.0,
                                            6.0,
                                            20.0));
    D_TEST_EXPECT(d_internal_render2d_boxed(d_internal_render2d_box(&font,
                                                                    0xC5u,
                                                                    10.0,
                                                                    0.0,
                                                                    0.0),
                                            0.0,
                                            -10.0,
                                            6.0,
                                            0.0));
    D_TEST_EXPECT(d_internal_render2d_boxed(d_internal_render2d_box(&font,
                                                                    0x42u,
                                                                    10.0,
                                                                    0.0,
                                                                    0.0),
                                            1.0,
                                            -5.0,
                                            4.0,
                                            0.0));

    // each corner loses a third of the triangle its curve is drawn in
    const double round = 1e4 * (0.25 - (4.0 * (0.25 * 0.25 * 0.5) / 3.0));

    D_TEST_EXPECT(d_tests_render2d_near(d_internal_render2d_ink(&font,
                                                                0x41u,
                                                                100.0),
                                        2100.0,
                                        3.0));
    D_TEST_EXPECT(d_tests_render2d_near(d_internal_render2d_ink(&font,
                                                                0x1F600u,
                                                                100.0),
                                        round,
                                        8.0));
    D_TEST_EXPECT(d_tests_render2d_near(d_internal_render2d_ink(&font,
                                                                0xC5u,
                                                                100.0),
                                        2100.0 + (round / 4.0),
                                        8.0));

    D_TEST_EXPECT(d_font2d_init_truetype(&font,
                                         made.bytes,
                                         made.length,
                                         1u) == D_FONT2D_NOT_A_FONT);
    D_TEST_EXPECT(d_font2d_init_truetype(&font,
                                         (const uint8_t*)"not a font at all",
                                         17u,
                                         0u) == D_FONT2D_NOT_A_FONT);
    D_TEST_EXPECT(d_font2d_init_truetype(&font,
                                         NULL,
                                         0u,
                                         0u) == D_FONT2D_NOT_A_FONT);
    memcpy(made.bytes,
           "OTTO",
           4u);
    D_TEST_EXPECT(d_font2d_init_truetype(&font,
                                         made.bytes,
                                         made.length,
                                         0u) == D_FONT2D_NO_OUTLINES);
    D_TEST_EXPECT(d_font2d_has(&font,
                               0x42u));
    D_TEST_EXPECT(font.weight > 0.0);

    return true;
}

/*
d_tests_render2d_letters_damaged
  Damaged files.
  Tests the following:
  - the font cut short at every length, in memory of just that length, and with
    every byte in turn made 0, 255 and one more: whatever becomes of it, its
    letters are drawn and measured, and nothing outside it is read, as a
    sanitizer tells
  - a letter made of itself, many times over, has a few parts and no more
*/
bool
d_tests_render2d_letters_damaged(void)
{
    static const uint32_t            LETTERS[5] =
        { 0x41u, 0x6Fu, 0xC5u, 0x42u, 0x1F600u };
    struct dj_internal_render2d_font made;  // filled before it is read
    struct dj_path2d                 path;  // filled before it is read
    struct dj_font2d                 font;  // filled before it is read

    d_internal_render2d_make(&made);
    d_path2d_init(&path);

    const size_t rounds = made.length * 4u;

    for (size_t round = 0u; round < rounds; ++round)
    {
        const size_t at     = round / 4u;
        const size_t way    = round % 4u;
        const size_t length = (way == 0u) ? at : made.length;
        uint8_t*     bytes  = (uint8_t*)malloc((length > 0u) ? length : 1u);

        D_TEST_REQUIRE(bytes != NULL);
        memcpy(bytes,
               made.bytes,
               length);

        if (way > 0u)
        {
            bytes[at] =
                (way == 1u)
                ? (uint8_t)0u
                : (way == 2u)
                ? (uint8_t)255u
                : (uint8_t)(bytes[at] + 1u);
        }

        (void)d_font2d_init_truetype(&font,
                                     bytes,
                                     length,
                                     0u);
        d_path2d_clear(&path);

        for (size_t letter = 0u; letter < 5u; ++letter)
        {
            d_font2d_add_glyph(&font,
                               LETTERS[letter],
                               10.0,
                               0.0,
                               0.0,
                               &path);
        }

        D_TEST_EXPECT(isfinite(d_font2d_text_width(&font,
                                                   "AoB\xC3\x85",
                                                   5u,
                                                   10.0)));
        D_TEST_EXPECT(d_path2d_is_whole(&path));
        free(bytes);
    }

    d_internal_render2d_endless(&made);
    D_TEST_REQUIRE(d_font2d_init_truetype(&font,
                                          made.bytes,
                                          made.length,
                                          0u) == D_FONT2D_OK);
    d_path2d_clear(&path);
    d_font2d_add_glyph(&font,
                       0xC5u,
                       10.0,
                       0.0,
                       0.0,
                       &path);
    D_TEST_EXPECT( (path.verb_count > 0u) &&
                   (path.verb_count < 1000u) );
    d_path2d_release(&path);

    return true;
}
