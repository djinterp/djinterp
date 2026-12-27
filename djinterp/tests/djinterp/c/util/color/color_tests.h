/*******************************************************************************
* djinterp [utility]                                               color_tests.h
*
* The color module's C suite in DTest's C face (modules/test/c/test_suite.h):
* color.h's CIEDE2000 difference, d_color_delta_e and d_color_rgb_delta_e,
* checked against the published reference pairs; the bytes, hex, alpha and
* conversions of the models, against their definitions and their inverses; the
* API's C linkage, seen from a C++ unit (color_tests_linkage.cpp); color_mix.h's
* colors made from others; and color_text.h's colors as text.
*
*
* requires:  C17
* path:      /tests/djinterp/c/util/color/color_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.17
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FIXTURE
    -------
    1.  Tolerance
         1.  d_tests_color_de_near
2.  TESTS
    -----
    1.  Perceptual difference
    2.  Conversions
    3.  Linkage
    4.  Colors made from others
    5.  Colors as text
3.  SPEC
    ----
    1.  The provider
*/

#ifndef DJINTERP_TESTS_C_UTIL_COLOR_TESTS_H
#define DJINTERP_TESTS_C_UTIL_COLOR_TESTS_H 1

// std
#include <float.h>  // FLT_EPSILON
#include <math.h>   // fabs
// djinterp
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// tested
#include "../../../../../inc/djinterp/c/util/color/color.h"  // d_color_delta_e


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  FIXTURE
//==============================================================================

// 1.1    Tolerance
//------------------------------------------------------------------------------
// 1.1.1
// d_tests_color_de_near
/**
 * @brief Whether a colour difference is within 1e-4 of its reference, plus
 *        2e-5 of the reference.
 *
 * @param[in] _got   the difference computed, in single precision.
 * @param[in] _want  the reference value.
 * @return true when it is.
 *
 * The first term covers the reference values' rounding to four decimal places
 * (5e-5 at most); the second covers single precision, whose error against a
 * double-precision evaluation of the same formula is under 9e-6 of the value.
 * Both are well below any real fault: the one this suite was written to catch
 * moved a reference value by 5e-4 and another by 3.1.
 */
D_STATIC_INLINE
bool
d_tests_color_de_near(
    float  _got,
    double _want
)
{
    return fabs((double)_got - _want) <= 1e-4 + 2e-5 * fabs(_want);
}


//==============================================================================
// 2.  TESTS
//==============================================================================

// 2.1    Perceptual difference
//------------------------------------------------------------------------------
/**
 * @brief Tests the published values.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_color_delta_e_reference(void);

/**
 * @brief Tests the order of the arguments.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_color_delta_e_symmetric(void);

/**
 * @brief Tests a color against itself.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_color_delta_e_identity(void);

/**
 * @brief Tests grays, where only lightness differs.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_color_delta_e_lightness(void);

/**
 * @brief Tests the rotation term's chroma weighting, R_C.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_color_delta_e_rotation(void);

/**
 * @brief Tests the RGB convenience form.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_color_rgb_delta_e(void);

// 2.2    Conversions
//------------------------------------------------------------------------------
/**
 * @brief Tests eight bits a component, and hex.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_color_convert_bytes(void);

/**
 * @brief Tests HSL and HSV.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_color_convert_cylinders(void);

/**
 * @brief Tests CMYK, YCbCr, XYZ and L*a*b*.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_color_convert_others(void);

/**
 * @brief Tests one color in every model, against published values.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_color_convert_known(void);

/**
 * @brief Tests compositing, and contrast.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_color_convert_alpha(void);

// 2.3    Linkage
//------------------------------------------------------------------------------
/**
 * @brief The linkage block's C++ half, defined in color_tests_linkage.cpp:
 *        compares a C unit's d_color_rgb_make with the one a C++ unit names.
 *
 * @param[in] _c_make  the address a C unit takes.
 * @return true if the C++ unit's address is the same.
 */
bool
d_tests_color_cpp_same_rgb_make(
    struct dj_color_rgb (*_c_make)(float,
                                   float,
                                   float)
);

/**
 * @brief The linkage block's C++ half, defined in color_tests_linkage.cpp:
 *        makes an RGB color and converts it to HSL, from a C++ unit.
 *
 * @param[in] _r  red in [0, 1].
 * @param[in] _g  green in [0, 1].
 * @param[in] _b  blue in [0, 1].
 * @return the color in HSL.
 */
struct dj_color_hsl
d_tests_color_cpp_rgb_to_hsl(
    float _r,
    float _g,
    float _b
);

/**
 * @brief Tests that a C++ unit names the C units' d_color_rgb_make.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_color_linkage_same_function(void);

/**
 * @brief Tests that the colors a C++ unit makes are the C library's.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_color_linkage_same_value(void);

// 2.4    Colors made from others
//------------------------------------------------------------------------------
/**
 * @brief Tests a color by its number and by how it looks.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_color_mix_made(void);

/**
 * @brief Tests a color on the way from one to another.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_color_mix_way(void);

/**
 * @brief Tests colors beside each other.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_color_mix_beside(void);

/**
 * @brief Tests a color as light, and light as a color.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_color_mix_light(void);

// 2.5    Colors as text
//------------------------------------------------------------------------------
/**
 * @brief Tests a color written.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_color_text_written(void);

/**
 * @brief Tests a color read.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_color_text_read(void);


//==============================================================================
// 3.  SPEC
//==============================================================================

// 3.1    The provider
//------------------------------------------------------------------------------
#ifdef DTEST_SPEC_MODE

// dj_internal_tests_color_delta_e_rows
//   constant: the perceptual-difference block's rows.
static const struct dj_test_case_spec dj_internal_tests_color_delta_e_rows[] =
{
    { "d_tests_color_delta_e_reference",
      "Sharma, Wu and Dalal's 34 pairs, each within the data's precision",
      d_tests_color_delta_e_reference },
    { "d_tests_color_delta_e_symmetric",
      "swapping the two colors leaves the difference unchanged",
      d_tests_color_delta_e_symmetric },
    { "d_tests_color_delta_e_identity",
      "a color differs from itself by exactly 0, achromatic ones included",
      d_tests_color_delta_e_identity },
    { "d_tests_color_delta_e_lightness",
      "grays centred on L* = 50 differ by exactly their lightness gap",
      d_tests_color_delta_e_lightness },
    { "d_tests_color_delta_e_rotation",
      "the rotation term is weighted by the adjusted chromas' mean",
      d_tests_color_delta_e_rotation },
    { "d_tests_color_rgb_delta_e",
      "the RGB form is the L*a*b* form after conversion",
      d_tests_color_rgb_delta_e }
};

// dj_internal_tests_color_convert_rows
//   constant: the conversions block's rows.
static const struct dj_test_case_spec dj_internal_tests_color_convert_rows[] =
{
    { "d_tests_color_convert_bytes",
      "bytes and hex come back as they were, and are held to their range",
      d_tests_color_convert_bytes },
    { "d_tests_color_convert_cylinders",
      "HSL and HSV are what they are defined to be, and convert back",
      d_tests_color_convert_cylinders },
    { "d_tests_color_convert_others",
      "CMYK, YCbCr, XYZ and L*a*b* convert back, and white and red are right",
      d_tests_color_convert_others },
    { "d_tests_color_convert_known",
      "#865081 has the values in every model that other programs give it",
      d_tests_color_convert_known },
    { "d_tests_color_convert_alpha",
      "a color over another shows what each lets through",
      d_tests_color_convert_alpha }
};

// dj_internal_tests_color_linkage_rows
//   constant: the linkage block's rows.
static const struct dj_test_case_spec dj_internal_tests_color_linkage_rows[] =
{
    { "d_tests_color_linkage_same_function",
      "a C++ unit's d_color_rgb_make is the C units' one, at the same address",
      d_tests_color_linkage_same_function },
    { "d_tests_color_linkage_same_value",
      "a make and a conversion called from C++ give what they give from C",
      d_tests_color_linkage_same_value }
};

// dj_internal_tests_color_mix_rows
//   constant: the colors made from others block's rows.
static const struct dj_test_case_spec dj_internal_tests_color_mix_rows[] =
{
    { "d_tests_color_mix_made",
      "by its number, and by lightness, strength and hue",
      d_tests_color_mix_made },
    { "d_tests_color_mix_way",
      "lighter, darker, thinner, and on the way from one to another",
      d_tests_color_mix_way },
    { "d_tests_color_mix_beside",
      "how far apart two colors are, and which reads on a third",
      d_tests_color_mix_beside },
    { "d_tests_color_mix_light",
      "a color as light, by sRGB's curve, and light as a color",
      d_tests_color_mix_light }
};

// dj_internal_tests_color_text_rows
//   constant: the colors as text block's rows.
static const struct dj_test_case_spec dj_internal_tests_color_text_rows[] =
{
    { "d_tests_color_text_written",
      "a color written, with its alpha where it is not opaque",
      d_tests_color_text_written },
    { "d_tests_color_text_read",
      "a color read back, and what is none",
      d_tests_color_text_read }
};

// dj_internal_tests_color_blocks
//   constant: the suite's blocks.
static const struct dj_test_block_spec dj_internal_tests_color_blocks[] =
{
    { "delta_e",
      "color.h's CIEDE2000 difference",
      dj_internal_tests_color_delta_e_rows,
      sizeof(dj_internal_tests_color_delta_e_rows) /
          sizeof(dj_internal_tests_color_delta_e_rows[0]) },
    { "convert",
      "the RGB family's bytes and alpha, and the models' conversions",
      dj_internal_tests_color_convert_rows,
      sizeof(dj_internal_tests_color_convert_rows) /
          sizeof(dj_internal_tests_color_convert_rows[0]) },
    { "linkage",
      "the API's C linkage, from a C++ unit",
      dj_internal_tests_color_linkage_rows,
      sizeof(dj_internal_tests_color_linkage_rows) /
          sizeof(dj_internal_tests_color_linkage_rows[0]) },
    { "mix",
      "color_mix.h's colors, made from others and held against them",
      dj_internal_tests_color_mix_rows,
      sizeof(dj_internal_tests_color_mix_rows) /
          sizeof(dj_internal_tests_color_mix_rows[0]) },
    { "text",
      "color_text.h's colors, written and read",
      dj_internal_tests_color_text_rows,
      sizeof(dj_internal_tests_color_text_rows) /
          sizeof(dj_internal_tests_color_text_rows[0]) }
};

// dj_internal_tests_color_module
//   constant: the module spec.
static const struct dj_test_module_spec dj_internal_tests_color_module =
{
    "color",
    "c/util/color: the CIEDE2000 color difference; the models' conversions; "
    "the API's C linkage; colors made from others, and as text",
    dj_internal_tests_color_blocks,
    sizeof(dj_internal_tests_color_blocks) /
    sizeof(dj_internal_tests_color_blocks[0])
};

/**
 * @brief The suite's provider: the module spec DTest's runner reads.
 *
 * @return the module spec.
 */
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_color_spec(void)
{
    return &dj_internal_tests_color_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_UTIL_COLOR_TESTS_H
