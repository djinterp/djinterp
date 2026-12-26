/*******************************************************************************
* djinterp [utility]                                      color_tests_beside.cpp
*
*   The color umbrella suite, block "beside": color.hpp in one translation
* unit with the headers it gathers, some included before it and some after,
* and with the PDF and CSS layers, which include it themselves.  That every
* one of these compiles together is half the test; the bodies check that the
* types are then the model headers' own, and that they work across all of it.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/util/color/color_tests_beside.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.17
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "./color_tests.hpp"  // corresponding header


// djinterp: two of the headers the umbrella gathers, BEFORE it ...
// std
#include <type_traits>  // std::is_same, std::is_same, std::is_base_of
// djinterp
#include "../../../../../inc/djinterp/cpp/util/color/color_cmyk.hpp"  // DCmyk
#include "../../../../../inc/djinterp/cpp/util/color/color_convert.hpp"  // the facade
// ... the umbrella, through the suite header ...
// ... and three more, AFTER it
#include "../../../../../inc/djinterp/cpp/util/color/color_hsl.hpp"  // DHsl
#include "../../../../../inc/djinterp/cpp/util/color/color_ycbcr.hpp"  // DYcbcr
#include "../../../../../inc/djinterp/c/util/color/color.h"  // the C operations
// the two layers that include the umbrella (each empty below C++17)
#include "../../../../../inc/djinterp/cpp/util/pdf/pdf_primitives.hpp"  // DPdfColor
#include "../../../../../inc/djinterp/cpp/text/css/css.hpp"             // css::to_css_color

NS_DJINTERP
NS_TESTING

/*
tests_color_umbrella_sits_beside_the_model_headers
  Verifies that with color_cmyk.hpp and color_convert.hpp included before the
  umbrella, and color_hsl.hpp and color_ycbcr.hpp after it, there is one of
  each type, the model header's own, and conversions run between all of
  them.
  Tests the following:
  - cmyk is color_cmyk.hpp's, layered on dj_color_cmyk
  - red ink converts to HSL with red's known values
  - it goes on to YCbCr and comes back to the same ink
  - color_cast returns the type named, whichever side of the umbrella its
    header was included on

*/
bool
tests_color_umbrella_sits_beside_the_model_headers()
{
    D_CU_CHECK((std::is_base_of<dj_color_cmyk, DCmyk>::value));
    D_CU_CHECK((std::is_base_of<dj_color_ycbcr, DYcbcr>::value));

    const DCmyk ink(channel_t(0),
                    channel_t(1),
                    channel_t(1),
                    channel_t(0));
    const DHsl h = color_cast<DHsl>(ink);

    D_CU_CHECK(cu_near(h.h,
                       channel_t(0)));
    D_CU_CHECK(cu_near(h.s,
                       channel_t(1)));
    D_CU_CHECK(cu_near(h.l,
                       channel_t(0.5)));

    const DYcbcr y   = color_cast<DYcbcr>(h);
    const DCmyk back = color_cast<DCmyk>(y);

    D_CU_CHECK(cu_near(back.c,
                       ink.c));
    D_CU_CHECK(cu_near(back.m,
                       ink.m));
    D_CU_CHECK(cu_near(back.y,
                       ink.y));
    D_CU_CHECK(cu_near(back.k,
                       ink.k));

    D_CU_CHECK((std::is_same<decltype(color_cast<DCmyk>(y)), DCmyk>::value));
    D_CU_CHECK((std::is_same<decltype(color_cast<DYcbcr>(ink)),
                             DYcbcr>::value));

    return true;
}

/*
tests_color_umbrella_sits_beside_the_c_header
  Verifies that with c/util/color/color.h included after the umbrella, the
  C++ models pass straight to the C kernel's conversions, and each gives
  exactly what the facade gives.
  Tests the following:
  - RGB to HSL, HSV, CMYK, YCbCr, XYZ and L*a*b* through the C kernel
    equal color_cast's results, bit for bit

*/
bool
tests_color_umbrella_sits_beside_the_c_header()
{
    const DRgb col(channel_t(0.2),
                   channel_t(0.6),
                   channel_t(0.4));

    D_CU_CHECK(DHsl(d_color_convert_rgb_to_hsl(col)) == color_cast<DHsl>(col));
    D_CU_CHECK(DHsv(d_color_convert_rgb_to_hsv(col)) == color_cast<DHsv>(col));
    D_CU_CHECK(DCmyk(d_color_convert_rgb_to_cmyk(col))
               == color_cast<DCmyk>(col));
    D_CU_CHECK(DYcbcr(d_color_convert_rgb_to_ycbcr(col))
               == color_cast<DYcbcr>(col));
    D_CU_CHECK(DCieXyz(d_color_convert_rgb_to_xyz(col))
               == color_cast<DCieXyz>(col));
    D_CU_CHECK(DCieLab(d_color_convert_rgb_to_lab(col))
               == color_cast<DCieLab>(col));

    return true;
}

/*
tests_color_umbrella_sits_beside_the_pdf_and_css
  Verifies the PDF and CSS layers, which include the umbrella, sit beside the
  model headers and take any model.  Both layers start at C++17; below it
  their headers are empty and this test checks nothing.
  Tests the following:
  - a cmyk stays DeviceCMYK in pdf_color, with its channels kept
  - an hsl goes to pdf_color through the RGB hub, as DeviceRGB
  - CSS writes an hsl as the RGB color it converts to

*/
bool
tests_color_umbrella_sits_beside_the_pdf_and_css()
{
#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    const DCmyk     ink(channel_t(0),
                        channel_t(1),
                        channel_t(1),
                        channel_t(0));
    const DPdfColor inked(ink);

    D_CU_CHECK(inked.space == DPdfColorSpace::cmyk);
    D_CU_CHECK(inked.m == 1.0);
    D_CU_CHECK(inked.k == 0.0);

    const DHsl      red(channel_t(0),
                        channel_t(1),
                        channel_t(0.5));
    const DPdfColor routed(red);

    D_CU_CHECK(routed.space == DPdfColorSpace::rgb);
    D_CU_CHECK(cu_near(channel_t(routed.r),
                       channel_t(1)));
    D_CU_CHECK(cu_near(channel_t(routed.g),
                       channel_t(0)));
    D_CU_CHECK(cu_near(channel_t(routed.b),
                       channel_t(0)));

    D_CU_CHECK(css::to_css_color(red)
               == css::to_css_color(color_cast<DRgb>(red)));
#endif

    return true;
}

/*
tests_color_umbrella_reads_what_the_pdf_and_css_write
  Verifies that a color read from hex is the same color to every layer: the
  numbers in an rgb are the ones CSS and PDF write.
  Tests the following:
  - #865081 read by the C kernel is written by CSS as #865081, straight, by way
    of each other model, and with an alpha
  - PDF gets its bytes over 255
  - hex is read and written in a constant expression

*/
bool
tests_color_umbrella_reads_what_the_pdf_and_css_write()
{
#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    const DRgb plum(d_color_rgb_from_hex(0x865081u));

    D_CU_CHECK(css::to_css_color(plum) == "#865081");
    D_CU_CHECK(css::to_css_color(color_cast<DHsl>(plum)) == "#865081");
    D_CU_CHECK(css::to_css_color(color_cast<DHsv>(plum)) == "#865081");
    D_CU_CHECK(css::to_css_color(color_cast<DCmyk>(plum)) == "#865081");
    D_CU_CHECK(css::to_css_color(color_cast<DYcbcr>(plum)) == "#865081");
    D_CU_CHECK(css::to_css_color(color_cast<DCieXyz>(plum)) == "#865081");
    D_CU_CHECK(css::to_css_color(color_cast<DCieLab>(plum)) == "#865081");
    D_CU_CHECK(css::to_css_color(DRgba(d_color_rgba_from_hex(0x865081FFu))) ==
               "rgba(134, 80, 129, 1)");

    const DPdfColor printed(plum);

    D_CU_CHECK(cu_near(channel_t(printed.r),
                       channel_t(134.0 / 255.0)));
    D_CU_CHECK(cu_near(channel_t(printed.g),
                       channel_t(80.0 / 255.0)));
    D_CU_CHECK(cu_near(channel_t(printed.b),
                       channel_t(129.0 / 255.0)));

    static_assert(d_color_rgb_to_hex(d_color_rgb_from_hex(0x336699u)) ==
                      0x336699u,
                  "hex must be read and written in a constant expression");
#endif

    return true;
}

NS_END   // testing
NS_END   // djinterp
