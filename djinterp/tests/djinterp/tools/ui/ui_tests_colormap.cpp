/*******************************************************************************
* djinterp [tools]                                         ui_tests_colormap.cpp
*
* Unit tests for ui::colormap.
*
*
* requires:  C++17 <--> C++23
* path:      /tests/djinterp/tools/ui/ui_tests_colormap.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.23
*                                                            revised: 2026.12.31
*******************************************************************************/
#include "ui_tests.hpp"  // corresponding header


namespace djinterp
{
namespace testing
{

/*
tests_colormap_stops
  sampling a ramp between, at, and beyond its stops
  Tests the following:
  - a stop's own position gives its colour
  - between stops the colour interpolates linearly
  - positions outside [first, last] take the end colours
  - coincident stops do not divide by zero; no stops gives black
  - the alpha overload carries the opacity
*/
bool
tests_colormap_stops()
{
    const ui::DColormap cm{ { { 0.0, ui::DRgb(0.0f,
                                              0.0f,
                                              0.0f) },
                              { 0.5, ui::DRgb(1.0f,
                                              0.0f,
                                              0.0f) },
                              { 1.0, ui::DRgb(1.0f,
                                              1.0f,
                                              1.0f) } } };
    bool                held = true;

    held = ( (D_UI_CHECK(same_rgb(cm.sample(0.0),
                                  ui::DRgb(0.0f,
                                           0.0f,
                                           0.0f)),
                         "a stop's own position gives its colour")) &&
             (held) );
    held = ( (D_UI_CHECK(same_rgb(cm.sample(0.5),
                                  ui::DRgb(1.0f,
                                           0.0f,
                                           0.0f)),
                         "the middle stop's own colour")) &&
             (held) );
    held = ( (D_UI_CHECK(same_rgb(cm.sample(0.25),
                                  ui::DRgb(0.5f,
                                           0.0f,
                                           0.0f)),
                         "between two stops, the colour interpolates")) &&
             (held) );
    held = ( (D_UI_CHECK(same_rgb(cm.sample(0.75),
                                  ui::DRgb(1.0f,
                                           0.5f,
                                           0.5f)),
                         "between the next two, the same")) &&
             (held) );
    held = ( (D_UI_CHECK(same_rgb(cm.sample(-3.0),
                                  ui::DRgb(0.0f,
                                           0.0f,
                                           0.0f)),
                         "before the first stop, the first colour")) &&
             (held) );
    held = ( (D_UI_CHECK(same_rgb(cm.sample(9.0),
                                  ui::DRgb(1.0f,
                                           1.0f,
                                           1.0f)),
                         "past the last stop, the last colour")) &&
             (held) );

    const ui::DColormap step{ { { 0.5, ui::DRgb(0.0f,
                                                0.0f,
                                                1.0f) },
                                { 0.5, ui::DRgb(0.0f,
                                                1.0f,
                                                0.0f) } } };
    const ui::DRgba     half = cm.sample(0.5,
                                         0.25);

    held = ( (D_UI_CHECK(same_rgb(step.sample(0.5),
                                  ui::DRgb(0.0f,
                                           0.0f,
                                           1.0f)),
                         "two stops at one place: the first, at it")) &&
             (held) );
    held = ( (D_UI_CHECK(same_rgb(step.sample(0.6),
                                  ui::DRgb(0.0f,
                                           1.0f,
                                           0.0f)),
                         "and the second past it, with no division")) &&
             (held) );
    held = ( (D_UI_CHECK(same_rgb(ui::DColormap{}.sample(0.5),
                                  ui::DRgb(0.0f,
                                           0.0f,
                                           0.0f)),
                         "no stops: black")) &&
             (held) );
    held = ( (D_UI_CHECK(( (near(half.a,
                                 0.25)) &&
                           (near(half.r,
                                 1.0)) ),
                         "the alpha overload carries the opacity")) &&
             (held) );

    return held;
}

/*
tests_colormap_presets
  the presets, and the default the rest of the module relies on
  Tests the following:
  - cool_warm has the module's original endpoints, and heat_color matches it
  - a default config colours with cool_warm
  - yellow_orange_red has its own two ends, and darkens monotonically, as a
    light-background ramp must
*/
bool
tests_colormap_presets()
{
    const ui::DColormap cw     = ui::DColormap::cool_warm();
    const ui::DRgba     legacy = ui::internal::heat_color(0.3,
                                                          0.7);
    const ui::DRgba     now    = cw.sample(0.3,
                                           0.7);
    bool                held   = true;

    held = ( (D_UI_CHECK(same_rgb(cw.sample(0.0),
                                  ui::DRgb(0.20f,
                                           0.30f,
                                           0.90f)),
                         "cool_warm's cool end")) &&
             (held) );
    held = ( (D_UI_CHECK(same_rgb(cw.sample(1.0),
                                  ui::DRgb(0.90f,
                                           0.25f,
                                           0.20f)),
                         "cool_warm's warm end")) &&
             (held) );
    held = ( (D_UI_CHECK(( (same_rgb(legacy.to_rgb(),
                                     now.to_rgb())) &&
                           (near(legacy.a,
                                 now.a)) ),
                         "heat_color is cool_warm, opacity and all")) &&
             (held) );
    held = ( (D_UI_CHECK(same_rgb(ui::DConfig{}.colors.sample(0.4),
                                  cw.sample(0.4)),
                         "the configuration's default ramp is cool_warm")) &&
             (held) );

    const ui::DColormap light  = ui::DColormap::yellow_orange_red();
    double              last   = 2.0;
    bool                darker = true;

    held = ( (D_UI_CHECK(same_rgb(light.sample(0.0),
                                  ui::DRgb(0.98f,
                                           0.96f,
                                           0.74f)),
                         "yellow_orange_red's pale end")) &&
             (held) );
    held = ( (D_UI_CHECK(same_rgb(light.sample(1.0),
                                  ui::DRgb(0.61f,
                                           0.06f,
                                           0.09f)),
                         "yellow_orange_red's dark end")) &&
             (held) );

    // yellow_orange_red, sampled from 0 to 1
    for (int i = 0; i <= 20; ++i)
    {
        const ui::DRgb c = light.sample(static_cast<double>(i) / 20.0);
        const double   y = (0.2126 * c.r) + (0.7152 * c.g) + (0.0722 * c.b);

        darker = ( (darker) &&
                   (y <= last + 1e-9) );
        last   = y;
    }

    held = ( (D_UI_CHECK(darker,
                         "yellow_orange_red's luminance never rises")) &&
             (held) );

    return held;
}

}  // namespace testing
}  // namespace djinterp
