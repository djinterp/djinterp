/*******************************************************************************
* djinterp [utility]                                     color_tests_include.cpp
*
*   The color umbrella suite, block "include": color.hpp alone, included
* through the suite header and nothing else from the module, gives every
* model, the conversion facade, the C kernel's operations across models, and
* the foundation the models share.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/util/color/color_tests_include.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.17
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "./color_tests.hpp"  // corresponding header
// std
#include <type_traits>  // std::is_same, std::is_same, std::is_base_of


NS_DJINTERP
NS_TESTING

/*
tests_color_umbrella_gives_every_model
  Verifies the one include brings all seven models, each layered on its C
  kernel's struct and carrying its own tag, and the rgba transport type, which
  is not a model.
  Tests the following:
  - each of the seven models reports itself a model
  - each derives from its C kernel's struct, and so is the production type
  - each carries its own model tag
  - rgba is reachable, derives from dj_color_rgba, and is not a model

*/
bool
tests_color_umbrella_gives_every_model()
{
    D_CU_CHECK(is_color_model<DRgb>::value);
    D_CU_CHECK(is_color_model<DCmyk>::value);
    D_CU_CHECK(is_color_model<DHsv>::value);
    D_CU_CHECK(is_color_model<DHsl>::value);
    D_CU_CHECK(is_color_model<DYcbcr>::value);
    D_CU_CHECK(is_color_model<DCieXyz>::value);
    D_CU_CHECK(is_color_model<DCieLab>::value);

    D_CU_CHECK((std::is_base_of<dj_color_rgb, DRgb>::value));
    D_CU_CHECK((std::is_base_of<dj_color_cmyk, DCmyk>::value));
    D_CU_CHECK((std::is_base_of<dj_color_hsv, DHsv>::value));
    D_CU_CHECK((std::is_base_of<dj_color_hsl, DHsl>::value));
    D_CU_CHECK((std::is_base_of<dj_color_ycbcr, DYcbcr>::value));
    D_CU_CHECK((std::is_base_of<dj_color_xyz, DCieXyz>::value));
    D_CU_CHECK((std::is_base_of<dj_color_lab, DCieLab>::value));

    D_CU_CHECK((std::is_same<DRgb::model_tag, rgb_tag>::value));
    D_CU_CHECK((std::is_same<DCmyk::model_tag, cmyk_tag>::value));
    D_CU_CHECK((std::is_same<DHsv::model_tag, hsv_tag>::value));
    D_CU_CHECK((std::is_same<DHsl::model_tag, hsl_tag>::value));
    D_CU_CHECK((std::is_same<DYcbcr::model_tag, ycbcr_tag>::value));
    D_CU_CHECK((std::is_same<DCieXyz::model_tag, cie_xyz_tag>::value));
    D_CU_CHECK((std::is_same<DCieLab::model_tag, cie_lab_tag>::value));

    D_CU_CHECK((std::is_base_of<dj_color_rgba, DRgba>::value));
    D_CU_CHECK(!is_color_model<DRgba>::value);

    return true;
}

/*
tests_color_umbrella_gives_the_facade
  Verifies the conversion facade arrives with the umbrella and reaches every
  model, including the pairs outside RGB and CMYK.
  Tests the following:
  - color_cast converts RGB to HSL with the known values for pure red
  - color_convert spelled out agrees with color_cast, and with the C kernel
  - a CMYK ink reaches YCbCr and returns
  - is_convertible_color and its _v form answer for models and refuse rgba
  - from C++20, the two concepts agree

*/
bool
tests_color_umbrella_gives_the_facade()
{
    const DRgb red(channel_t(1),
                   channel_t(0),
                   channel_t(0));

    const DHsl h = color_cast<DHsl>(red);

    D_CU_CHECK(cu_near(h.h,
                       channel_t(0)));
    D_CU_CHECK(cu_near(h.s,
                       channel_t(1)));
    D_CU_CHECK(cu_near(h.l,
                       channel_t(0.5)));

    const DCieLab spelled = color_convert<DCieLab, DRgb>::apply(red);

    D_CU_CHECK(spelled == color_cast<DCieLab>(red));
    D_CU_CHECK(spelled == DCieLab(d_color_convert_rgb_to_lab(red)));

    const DCmyk ink(channel_t(0),
                    channel_t(1),
                    channel_t(1),
                    channel_t(0));
    const DCmyk back = color_cast<DCmyk>(color_cast<DYcbcr>(ink));

    D_CU_CHECK(cu_near(back.c,
                       ink.c));
    D_CU_CHECK(cu_near(back.m,
                       ink.m));
    D_CU_CHECK(cu_near(back.y,
                       ink.y));
    D_CU_CHECK(cu_near(back.k,
                       ink.k));

    D_CU_CHECK((is_convertible_color<DYcbcr, DCieXyz>::value));
    D_CU_CHECK((is_convertible_color_v<DCmyk, DHsv>));
    D_CU_CHECK(!(is_convertible_color<DRgba, DRgb>::value));
    D_CU_CHECK(!(is_convertible_color_v<DRgb, DRgba>));

#if D_ENV_LANG_IS_CPP20_OR_HIGHER
    D_CU_CHECK(color_model_type<DHsv>);
    D_CU_CHECK(!color_model_type<DRgba>);
    D_CU_CHECK((convertible_color_type<DHsv, DCieLab>));
#endif

    return true;
}

/*
tests_color_umbrella_gives_the_c_operations
  Verifies the C kernel's operations across models (c/util/color/color.h)
  arrive with the umbrella and take the C++ models directly.
  Tests the following:
  - CIEDE2000 on two cie_lab values gives the first reference pair's 2.0425
    (Sharma, Wu and Dalal, 2005), and zero for a color against itself
  - the RGB convenience agrees with converting to L*a*b* first
  - rotating red's hue by 120 degrees gives green
  - saturation scaled to zero gives grey; lightness scaled to zero, black

*/
bool
tests_color_umbrella_gives_the_c_operations()
{
    const DCieLab one(channel_t(50),
                      channel_t(2.6772),
                      channel_t(-79.7751));
    const DCieLab two(channel_t(50),
                      channel_t(0),
                      channel_t(-82.7485));

    D_CU_CHECK(cu_near(d_color_delta_e(one,
                                       two),
                       channel_t(2.0425),
                       channel_t(2e-4)));
    D_CU_CHECK(d_color_delta_e(one,
                               one) == 0.0f);

    const DRgb red(channel_t(1),
                   channel_t(0),
                   channel_t(0));
    const DRgb teal(channel_t(0.2),
                    channel_t(0.6),
                    channel_t(0.6));

    D_CU_CHECK(cu_near(d_color_rgb_delta_e(red,
                                           teal),
                       d_color_delta_e(color_cast<DCieLab>(red),
                                       color_cast<DCieLab>(teal))));

    const DRgb green = d_color_rgb_rotate_hue(red,
                                              120.0f);

    D_CU_CHECK(cu_near(green.r,
                       channel_t(0)));
    D_CU_CHECK(cu_near(green.g,
                       channel_t(1)));
    D_CU_CHECK(cu_near(green.b,
                       channel_t(0)));

    const DRgb grey = d_color_rgb_adjust_saturation(red,
                                                    0.0f);
    const DRgb black = d_color_rgb_adjust_brightness(red,
                                                     0.0f);

    D_CU_CHECK(cu_near(grey.r,
                       channel_t(0.5)));
    D_CU_CHECK(cu_near(grey.g,
                       channel_t(0.5)));
    D_CU_CHECK(cu_near(grey.b,
                       channel_t(0.5)));
    D_CU_CHECK(black == DRgb(channel_t(0),
                             channel_t(0),
                             channel_t(0)));

    return true;
}

/*
tests_color_umbrella_exposes_the_foundation
  Verifies the foundation every model shares is in reach through the
  umbrella.
  Tests the following:
  - channel_t is the C kernel's float
  - each of the seven tags derives from DColorModelTag
  - is_color_model strips cv and reference, and has its _v form
  - clamp_channel and approx_equal work on channels
  - the flat layouts, and rgba's bridge to rgb

*/
bool
tests_color_umbrella_exposes_the_foundation()
{
    D_CU_CHECK((std::is_same<channel_t, float>::value));

    D_CU_CHECK((std::is_base_of<DColorModelTag, rgb_tag>::value));
    D_CU_CHECK((std::is_base_of<DColorModelTag, cmyk_tag>::value));
    D_CU_CHECK((std::is_base_of<DColorModelTag, hsv_tag>::value));
    D_CU_CHECK((std::is_base_of<DColorModelTag, hsl_tag>::value));
    D_CU_CHECK((std::is_base_of<DColorModelTag, ycbcr_tag>::value));
    D_CU_CHECK((std::is_base_of<DColorModelTag, cie_xyz_tag>::value));
    D_CU_CHECK((std::is_base_of<DColorModelTag, cie_lab_tag>::value));

    D_CU_CHECK(is_color_model<const DHsl&>::value);
    D_CU_CHECK(is_color_model_v<DCieLab>);
    D_CU_CHECK(!is_color_model_v<DRgba>);

    D_CU_CHECK(clamp_channel(channel_t(1.5),
                             channel_t(0),
                             channel_t(1))
               == channel_t(1));
    D_CU_CHECK(approx_equal(channel_t(0.5),
                            channel_t(0.50001),
                            channel_t(1e-4)));

    D_CU_CHECK(sizeof(DRgb) == 3u * sizeof(channel_t));
    D_CU_CHECK(sizeof(DRgba) == 4u * sizeof(channel_t));
    D_CU_CHECK(sizeof(DCmyk) == 4u * sizeof(channel_t));

    const DRgba transport(channel_t(1),
                          channel_t(0),
                          channel_t(0),
                          channel_t(0.5));

    D_CU_CHECK(transport.to_rgb() == DRgb(channel_t(1),
                                          channel_t(0),
                                          channel_t(0)));

    return true;
}

NS_END   // testing
NS_END   // djinterp
