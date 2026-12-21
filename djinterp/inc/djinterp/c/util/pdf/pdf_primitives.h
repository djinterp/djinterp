/*******************************************************************************
* djinterp [utility]                                            pdf_primitives.h
*
* The leaf of the PDF kernel: geometry, page sizes, device colour and the
* standard-14 face enumeration.
*   These are the value types every other pdf module is expressed in terms of.
* In C++ the include graph runs pdf_metrics -> pdf -> DPdfDocument ->
* pdf_builtin_backend -> DPdfBackend -> pdf_primitives, so measuring a string
* drags in the document model and the backend writer. The C tier splits where
* the dependencies actually are rather than where the C++ headers happen to sit,
* and this file is what pdf_metrics.h depends on.
*
*   The face enum lives here and nowhere else. It was first declared in
* pdf_metrics.h - fourteen enumerators, correct, and a second declaration of a
* type belonging to this module. Two enums describing one set of faces agree
* until somebody adds a face to one, and the drift is silent because both
* compile. `d_pdf_font_is_monospaced` moved for the same reason: it was written
* there as a range test over the Courier block, which agrees with the C++ four
* comparisons only because those faces happen to be contiguous - agreement by
* coincidence of ordering rather than by shared derivation.
*
*   Units are points and the type is `double`. PDF user space is defined in
* points and the page presets are fractional (A4 is 595.28 x 841.89). This is
* the one place the framework's millipoint discipline does not apply: ruling D4
* moved document spacing to millipoints so two languages could byte-compare it,
* but a page size that is 595.28 by definition cannot be expressed exactly in
* any integer unit.
*
*   Colour channels are stored verbatim, not clamped. The C++ rgb constructor
* stores its arguments as given - measured, pdf_color(1.5, -0.2, 0.5) keeps 1.5
* and -0.2. Clamping here would mean the two tiers disagree on every
* out-of-range colour, silently, with the C side "more correct" - which is still
* a divergence. If clamping is wanted it belongs in both, as a ruling.
*
*   Paths and images are views. The C++ DPdfPath and DPdfImage own their
* segments and samples in vectors; here struct dj_pdf_path and struct
* dj_pdf_image point at the caller's arrays, as a C caller usually holds them
* already, and a backend that keeps either copies it when it is drawn.
*
*   PDF library detection does not load with this file, which reads no
* D_ENV_PDF_* fact: a pdf module that does includes env_pdf.h itself, as
* pdf_backend.h does (decision 2 of the register).
*
* HOW TO USE
* ----------
*   Build what a document draws with: lengths with d_pdf_inches and
* d_pdf_millimetres; points, sizes and rectangles with the d_pdf_make_*
* constructors; a page with d_pdf_page_size and d_pdf_landscape; colours with
* d_pdf_color_rgb, d_pdf_color_gray and d_pdf_color_cmyk; a font with
* d_pdf_make_font or d_pdf_base_font_from; a paint from d_pdf_paint_init; and a
* path or an image over the caller's memory with d_pdf_make_path and
* d_pdf_make_image.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. These are values.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/pdf/pdf_primitives.h
* link(s):   ch-pdf.tex
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.09
*                                                            revised: 2026.12.15
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  UNITS
    -----
2.  GEOMETRY
    --------
3.  PAGE SIZES
    ----------
4.  COLOUR
    ------
5.  FACES AND PAINT
    ---------------
6.  PATHS AND IMAGES
    ----------------
7.  LAYOUT ASSERTIONS
    -----------------
*/

#ifndef DJINTERP_C_UTIL_PDF_PRIMITIVES_H
#define DJINTERP_C_UTIL_PDF_PRIMITIVES_H 1

// std
#include <stddef.h>  // size_t, offsetof
// djinterp
#include "../../djinterp.h"  // framework root
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int32_t, uint8_t


D_EXTERN_C_BEGIN

// D_PDF_POINTS_PER_INCH / D_PDF_POINTS_PER_MM
//   constant: conversions into PDF points.

// D_PDF_POINTS_PER_INCH
//   constant: the PDF points in an inch.
#define D_PDF_POINTS_PER_INCH  72.0

// D_PDF_POINTS_PER_MM
//   constant: the PDF points in a millimetre.
#define D_PDF_POINTS_PER_MM    2.834645669291339

// dj_pdf_point
//   type: a coordinate in PDF user space. Origin is bottom-left with y
// increasing upward - the opposite of every screen coordinate system, so
// layout code ported from a raster target has the sign of every vertical
// offset to invert.
struct dj_pdf_point
{
    double x;
    double y;
};

// dj_pdf_size
//   type: a width / height extent in points.
struct dj_pdf_size
{
    double width;
    double height;
};

// dj_pdf_rect
//   type: an axis-aligned rectangle anchored at its lower-left corner. With y
// increasing upward, "the corner nearest the origin" and "the corner drawn
// first" are the same point, which is why PDF anchors there.
struct dj_pdf_rect
{
    double x;
    double y;
    double width;
    double height;
};

// dj_pdf_page_preset
//   type: the named page extents. An enum plus a lookup, where C++ has six
// static factories: the factories cannot be spelled in C, and fourteen callers
// each writing 595.28 by hand is fourteen places for A4 to be typed wrong with
// no detector, because a page 0.01pt off still renders.
enum dj_pdf_page_preset
{
    D_PDF_PAGE_LETTER  = 0,
    D_PDF_PAGE_LEGAL   = 1,
    D_PDF_PAGE_TABLOID = 2,
    D_PDF_PAGE_A3      = 3,
    D_PDF_PAGE_A4      = 4,
    D_PDF_PAGE_A5      = 5,

    D_PDF_PAGE_COUNT   = 6
};

// dj_pdf_color_space
//   type: the PDF device colour spaces. Values are the C++ enum's values.
enum dj_pdf_color_space
{
    D_PDF_COLOR_GRAY = 0,           // DeviceGray  (1 channel,  "g" / "G")
    D_PDF_COLOR_RGB  = 1,           // DeviceRGB   (3 channels, "rg" / "RG")
    D_PDF_COLOR_CMYK = 2,           // DeviceCMYK  (4 channels, "k" / "K")

    D_PDF_COLOR_SPACE_COUNT = 3
};

// dj_pdf_color
//   type: a device colour for content-stream emission. The r/g/b view is
// Always populated whatever the space, so an rgb-only backend keeps working
// when handed a cmyk colour; a caller emitting must still branch on `space`,
// because emitting rgb for a cmyk colour changes the output's colour model.
struct dj_pdf_color
{
    int32_t space;                  // enum dj_pdf_color_space
    int32_t reserved;               // pad; must be 0
    double  r;                      // rgb view - always valid
    double  g;
    double  b;
    double  c;                      // cmyk channels; meaningful when CMYK
    double  m;
    double  y;
    double  k;
};

// dj_pdf_base_font
//   type: the standard-14 faces. Values are the C++ enum's, 0..13 in the same
// order: a caller bridging the tiers casts between them, and a renumbering
// here would measure every string in the wrong face - producing plausible
// widths, which is the worst kind of wrong.
enum dj_pdf_base_font
{
    D_PDF_FONT_COURIER                = 0,
    D_PDF_FONT_COURIER_BOLD           = 1,
    D_PDF_FONT_COURIER_OBLIQUE        = 2,
    D_PDF_FONT_COURIER_BOLD_OBLIQUE   = 3,
    D_PDF_FONT_HELVETICA              = 4,
    D_PDF_FONT_HELVETICA_BOLD         = 5,
    D_PDF_FONT_HELVETICA_OBLIQUE      = 6,
    D_PDF_FONT_HELVETICA_BOLD_OBLIQUE = 7,
    D_PDF_FONT_TIMES_ROMAN            = 8,
    D_PDF_FONT_TIMES_BOLD             = 9,
    D_PDF_FONT_TIMES_ITALIC           = 10,
    D_PDF_FONT_TIMES_BOLD_ITALIC      = 11,
    D_PDF_FONT_SYMBOL                 = 12,
    D_PDF_FONT_ZAPF_DINGBATS          = 13,

    D_PDF_FONT_COUNT                  = 14
};

// dj_pdf_font
//   type: a base-14 face at a point size. Defaults are Courier at 10.0, which
// is the C++ default constructor's pair - a zeroed struct gives Courier at
// 0.0, an invisible font, so d_pdf_font_init exists rather than a comment
// saying zero is fine.
struct dj_pdf_font
{
    int32_t family;                 // enum dj_pdf_base_font
    int32_t reserved;               // pad; must be 0
    double  size;                   // points
};

// dj_pdf_paint
//   type: stroke and fill parameters for vector graphics. Defaults are black
// stroke, black fill, width 1.0, stroke on and fill off - a zeroed struct
// draws nothing at all, which reads as a broken backend rather than as an
// uninitialised paint.
struct dj_pdf_paint
{
    struct dj_pdf_color stroke;
    struct dj_pdf_color fill;
    double              line_width;
    int32_t             do_stroke;
    int32_t             do_fill;
};

// dj_pdf_path_verb
//   type: what one segment of a path does. Values are the C++ enum's,
// DPdfPathVerb, in the same order, so a caller bridging the tiers casts.
enum dj_pdf_path_verb
{
    D_PDF_PATH_MOVE_TO  = 0,        // start a subpath at p0
    D_PDF_PATH_LINE_TO  = 1,        // a straight segment to p0
    D_PDF_PATH_CURVE_TO = 2,        // a cubic Bezier: controls p0, p1; end p2
    D_PDF_PATH_CLOSE    = 3,        // close the current subpath

    D_PDF_PATH_VERB_COUNT = 4
};

// dj_pdf_path_segment
//   type: one segment and its points, up to three; the points a verb does
// not use are ignored. The C++ DPdfPathSegment, field for field.
struct dj_pdf_path_segment
{
    int32_t             verb;       // enum dj_pdf_path_verb
    int32_t             reserved;   // pad; must be 0
    struct dj_pdf_point p0;
    struct dj_pdf_point p1;
    struct dj_pdf_point p2;
};

// dj_pdf_path
//   type: a path, as a view of the caller's segments: borrowed, never
// freed. A backend that keeps a path copies the segments.
struct dj_pdf_path
{
    const struct dj_pdf_path_segment* segments;
    size_t                            count;
};

// dj_pdf_image_format
//   type: an image's samples: 8 bits each, one, three or four a pixel.
// Values are the C++ enum's, DPdfImageFormat, in the same order.
enum dj_pdf_image_format
{
    D_PDF_IMAGE_GRAY = 0,           // one sample a pixel
    D_PDF_IMAGE_RGB  = 1,           // three: R, G, B
    D_PDF_IMAGE_RGBA = 2,           // four: R, G, B, A

    D_PDF_IMAGE_FORMAT_COUNT = 3
};

// dj_pdf_image
//   type: a raster image as a view of the caller's samples: width by height
// pixels, rows top to bottom, 8-bit samples; borrowed, never freed. `length`
// is the bytes `samples` holds, at least width * height * the format's
// samples a pixel for the image to be valid.
struct dj_pdf_image
{
    size_t         width;
    size_t         height;
    int32_t        format;          // enum dj_pdf_image_format
    int32_t        reserved;        // pad; must be 0
    const uint8_t* samples;
    size_t         length;
};


//==============================================================================
// 1.  UNITS
//==============================================================================

/**
 * @brief Inches in points.
 *
 * @param[in] _inches  the length, in inches.
 * @return _inches times D_PDF_POINTS_PER_INCH.
 */
double
d_pdf_inches(
    double _inches
);

/**
 * @brief Millimetres in points.
 *
 * @param[in] _mm  the length, in millimetres.
 * @return _mm times D_PDF_POINTS_PER_MM.
 */
double
d_pdf_millimetres(
    double _mm
);


//==============================================================================
// 2.  GEOMETRY
//==============================================================================

/**
 * @brief A point.
 *
 * @param[in] _x  across, in points.
 * @param[in] _y  up, in points.
 * @return the point.
 */
struct dj_pdf_point
d_pdf_make_point(
    double _x,
    double _y
);

/**
 * @brief A size.
 *
 * @param[in] _w  the width, in points.
 * @param[in] _h  the height, in points.
 * @return the size.
 */
struct dj_pdf_size
d_pdf_make_size(
    double _w,
    double _h
);

/**
 * @brief A rectangle.
 *
 * @param[in] _x  its left edge, in points.
 * @param[in] _y  its bottom edge, in points.
 * @param[in] _w  its width.
 * @param[in] _h  its height.
 * @return the rectangle.
 */
struct dj_pdf_rect
d_pdf_make_rect(
    double _x,
    double _y,
    double _w,
    double _h
);


//==============================================================================
// 3.  PAGE SIZES
//==============================================================================

/**
 * @brief A preset page's size.
 *
 * @param[in] _preset  an enum dj_pdf_page_preset value.
 * @return the size, portrait, in points; Letter for an unknown preset.
 */
struct dj_pdf_size
d_pdf_page_size(
    int32_t _preset
);

/**
 * @brief A size turned on its side.
 *
 * @param[in] _size  the size.
 * @return the size with its extents swapped: applied twice, the size given.
 */
struct dj_pdf_size
d_pdf_landscape(
    struct dj_pdf_size _size
);


//==============================================================================
// 4.  COLOUR
//==============================================================================

/**
 * @brief A DeviceRGB colour.
 *
 * @param[in] _r  red, 0 to 1.
 * @param[in] _g  green, 0 to 1.
 * @param[in] _b  blue, 0 to 1.
 * @return the colour.
 */
struct dj_pdf_color
d_pdf_color_rgb(
    double _r,
    double _g,
    double _b
);

/**
 * @brief A DeviceGray colour.
 *
 * @param[in] _level  the level, 0 black to 1 white.
 * @return the colour, its rgb view the level on all three channels.
 */
struct dj_pdf_color
d_pdf_color_gray(
    double _level
);

/**
 * @brief A DeviceCMYK colour.
 *
 * @param[in] _c  cyan, 0 to 1.
 * @param[in] _m  magenta, 0 to 1.
 * @param[in] _y  yellow, 0 to 1.
 * @param[in] _k  black, 0 to 1.
 * @return the colour, its rgb view filled by the naive conversion for a reader
 *         that has only rgb.
 */
struct dj_pdf_color
d_pdf_color_cmyk(
    double _c,
    double _m,
    double _y,
    double _k
);

/**
 * @brief How many channels a colour space has.
 *
 * @param[in] _space  an enum dj_pdf_color_space value.
 * @return 1, 3 or 4; 0 for a space this header does not define.
 */
int32_t
d_pdf_color_channel_count(
    int32_t _space
);


//==============================================================================
// 5.  FACES AND PAINT
//==============================================================================

/**
 * @brief A standard face's PostScript name.
 *
 * @param[in] _font  the face, an enum dj_pdf_base_font value.
 * @return the name; "Courier" for an unknown face.
 */
const char*
d_pdf_base_font_name(
    int32_t _font
);

/**
 * @brief Whether a face is one of the four Courier faces.
 *
 * @param[in] _font  the face, an enum dj_pdf_base_font value.
 * @return 1 if it is, else 0.
 */
int32_t
d_pdf_font_is_monospaced(
    int32_t _font
);

/**
 * @brief A face's average advance, per em.
 *
 * @param[in] _font  the face, an enum dj_pdf_base_font value.
 * @return 0.6 for Courier, Symbol and ZapfDingbats, 0.5 for Times, 0.52 for
 *         Helvetica and any unknown face.
 */
double
d_pdf_average_advance_factor(
    int32_t _font
);

/**
 * @brief The standard face nearest a family name and a style.
 *
 * @param[in] _family  the family's name, as "sans-serif"; NULL is Helvetica.
 * @param[in] _bold    non-zero for bold.
 * @param[in] _italic  non-zero for italic or oblique.
 * @return an enum dj_pdf_base_font value.
 */
int32_t
d_pdf_base_font_from(
    const char* _family,
    int32_t     _bold,
    int32_t     _italic
);

/**
 * @brief The default font: Courier at 10 points.
 *
 * @return the font.
 */
struct dj_pdf_font
d_pdf_font_init(void);

/**
 * @brief A font.
 *
 * @param[in] _family  the face, an enum dj_pdf_base_font value.
 * @param[in] _size    its size, in points.
 * @return the font.
 */
struct dj_pdf_font
d_pdf_make_font(
    int32_t _family,
    double  _size
);

/**
 * @brief An estimate of text's width from its length alone.
 *
 * @param[in] _font        the font; NULL is the default.
 * @param[in] _char_count  how many characters.
 * @return the width, in points: exact for Courier, an estimate for the
 *         proportional faces, whose true widths are pdf_metrics.h's.
 */
double
d_pdf_font_estimated_width(
    const struct dj_pdf_font* _font,
    size_t                    _char_count
);

/**
 * @brief The default paint: black stroke and fill, width 1, stroking on and
 *        filling off.
 *
 * @return the paint, the C++ defaults.
 */
struct dj_pdf_paint
d_pdf_paint_init(void);


//==============================================================================
// 6.  PATHS AND IMAGES
//==============================================================================

/**
 * @brief A path over the caller's segments.
 *
 * @param[in] _segments  the segments; borrowed, not copied.
 * @param[in] _count     how many.
 * @return the path.
 */
struct dj_pdf_path
d_pdf_make_path(
    const struct dj_pdf_path_segment* _segments,
    size_t                            _count
);

/**
 * @brief An image over the caller's samples.
 *
 * @param[in] _width    its width, in pixels.
 * @param[in] _height   its height, in pixels.
 * @param[in] _format   an enum dj_pdf_image_format value.
 * @param[in] _samples  the samples, row by row; borrowed, not copied.
 * @param[in] _length   how many bytes.
 * @return the image.
 */
struct dj_pdf_image
d_pdf_make_image(
    size_t         _width,
    size_t         _height,
    int32_t        _format,
    const uint8_t* _samples,
    size_t         _length
);

/**
 * @brief How many samples a pixel takes in an image format.
 *
 * @param[in] _format  an enum dj_pdf_image_format value.
 * @return 1 gray, 3 RGB, 4 RGBA; 0 for any other value.
 */
int32_t
d_pdf_image_component_count(
    int32_t _format
);

/**
 * @brief The bytes an image's samples take.
 *
 * @param[in]  _image  the image.
 * @param[out] _out    receives width times height times the samples a pixel.
 * @return 1 on success; 0, and *_out 0, for an unknown format or a product too
 *         big for a size_t.
 */
int32_t
d_pdf_image_expected_size(
    const struct dj_pdf_image* _image,
    size_t*                    _out
);

/**
 * @brief Whether an image can be drawn.
 *
 * @param[in] _image  the image; NULL is not valid.
 * @return 1 when it has pixels, a known format and samples for every one of
 *         them, as the C++ DPdfImage::valid; else 0.
 */
int32_t
d_pdf_image_is_valid(
    const struct dj_pdf_image* _image
);


//==============================================================================
// 7.  LAYOUT ASSERTIONS
//==============================================================================

D_STATIC_ASSERT(D_PDF_FONT_COUNT == 14,
                "a standard-14 face was added - extend the name table, the "
                "advance factors, and pdf_metrics's width dispatch");

D_STATIC_ASSERT(D_PDF_PAGE_COUNT == 6,
                "a page preset was added - extend d_pdf_page_size");

D_STATIC_ASSERT(D_PDF_COLOR_SPACE_COUNT == 3,
                "a colour space was added - extend d_pdf_color_channel_count");

D_STATIC_ASSERT(D_PDF_IMAGE_FORMAT_COUNT == 3,
                "an image format was added - extend "
                "d_pdf_image_component_count and the writer's samples");

D_STATIC_ASSERT(offsetof(struct dj_pdf_color,
                         g) ==
                    offsetof(struct dj_pdf_color,
                             r) + sizeof(double),
                "dj_pdf_color layout drift - g must follow r");

D_STATIC_ASSERT(offsetof(struct dj_pdf_color,
                         b) ==
                    offsetof(struct dj_pdf_color,
                             g) + sizeof(double),
                "dj_pdf_color layout drift - b must follow g");

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_PDF_PRIMITIVES_H
