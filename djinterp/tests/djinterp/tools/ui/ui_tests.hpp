/*******************************************************************************
* djinterp [cpp][tools]                                             ui_tests.hpp
*
* Shared declarations and fixtures for the djinterp::ui unit tests.
*   Covers the parts that need no window: colormaps, the visit-counting state
* source and the heatmap lens over it, field picking and layout, SVG export, and
* scene projection and picking through the render3d camera.
*   The suite is a module of DTest's C face: each test below is a
* dj_test_case_spec's function, every check recorded with its file and line
* and named by what it checks (D_UI_CHECK), and a text compared whole with
* check_text, which notes where two texts part.
*
* HOW TO USE
* ----------
*   The leaf's runner hands d_tests_ui_module to d_test_run_modules; each
* test can be run alone, as a dj_test_case_spec's function.
*
* OPTIONS
* -------
*   None: a test takes no arguments.
*
* CONFIGURATION
* -------------
*   C++17, djinterp::ui's floor.
*
*
* path:      /tests/djinterp/tools/ui/ui_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.23
*                                                            revised: 2026.12.07
*******************************************************************************/

#ifndef DJINTERP_TESTS_UI_UI_TESTS_HPP
#define DJINTERP_TESTS_UI_UI_TESTS_HPP 1

// std
#include <cmath>   // std::fabs
#include <string>  // std::string
#include <vector>  // std::vector
// djinterp
#include <djinterp/modules/test/c/test_suite.h>     // DTest's C face
#include <djinterp/modules/test/cpp/test_text.hpp>  // check_text
#include <djinterp/tools/ui/ui.hpp>                 // the module under test


// D_UI_CHECK
//   macro: records whether _held holds, as a check named _what of the
// running test, with its file and line, and goes on either way. Evaluates
// _held once; its value is the verdict.
#define D_UI_CHECK(_held, _what)                                              \
    d_test_suite_require(((_held) ? true : false),                            \
                         (_what),                                             \
                         __FILE__,                                            \
                         __LINE__)

namespace djinterp
{
namespace testing
{

namespace ui = ::djinterp::ui;

/**
 * @brief Says whether two numbers agree to within a tolerance.
 *
 * @param[in] _a    one.
 * @param[in] _b    the other.
 * @param[in] _eps  the tolerance.
 * @return whether they do.
 */
inline
bool
near(
    double _a,
    double _b,
    double _eps = 1e-6
)
{
    return (std::fabs(_a - _b) <= _eps);
}

/**
 * @brief Says whether two colours agree, channel by channel.
 *
 * @param[in] _a  one.
 * @param[in] _b  the other.
 * @return whether they do.
 */
inline
bool
same_rgb(
    const ui::DRgb& _a,
    const ui::DRgb& _b
)
{
    return ( (near(_a.r,
                   _b.r)) &&
             (near(_a.g,
                   _b.g)) &&
             (near(_a.b,
                   _b.b)) );
}

/**
 * @brief Makes a discrete axis with its labels.
 *
 * @param[in] _name    the axis's name.
 * @param[in] _labels  its labels.
 * @return the axis.
 */
inline
ui::DAxis
discrete_axis(
    const std::string&              _name,
    const std::vector<std::string>& _labels
)
{
    ui::DAxis a;
    a.name   = _name;
    a.kind   = ui::DAxisKind::discrete;
    a.labels = _labels;

    return a;
}

/**
 * @brief Makes the labels "0" to "_n - 1".
 *
 * @param[in] _n  how many.
 * @return the labels.
 */
inline
std::vector<std::string>
numbered(
    std::size_t _n
)
{
    std::vector<std::string> out;

    // a label for each number
    for (std::size_t i = 0; i < _n; ++i)
    {
        out.push_back(std::to_string(i));
    }

    return out;
}

/**
 * @brief Makes a configuration for the heatmap lens over axes 0 and 1.
 *
 * @return the configuration.
 */
inline
ui::DConfig
heatmap_config()
{
    ui::DConfig cfg;
    cfg.lens.mode = ui::DLensMode::heatmap;
    cfg.lens.axes = { 0, 1 };

    return cfg;
}

/**
 * @brief Tests sampling a colour ramp between, at and beyond its stops.
 *
 * @note Sampling a ramp between, at, and beyond its stops.
 *
 * @return whether every check held.
 */
bool
tests_colormap_stops();

/**
 * @brief Tests the colormap presets, and the default the rest of the module
 *        relies on.
 *
 * @note The presets, and the default the rest of the module relies on.
 *
 * @return whether every check held.
 */
bool
tests_colormap_presets();

/**
 * @brief Tests counting visits by cell and frame.
 *
 * @note Counting visits by cell and frame.
 *
 * @return whether every check held.
 */
bool
tests_visit_source_counts();

/**
 * @brief Tests the path at a frame: the caller's, kept between asks.
 *
 * @note The path at a frame comes from the caller, and is kept between asks.
 *
 * @return whether every check held.
 */
bool
tests_visit_source_paths();

/**
 * @brief Tests the heatmap lens over a DVisitSource.
 *
 * @note The heatmap lens over a DVisitSource draws the counts as of a frame.
 *
 * @return whether every check held.
 */
bool
tests_heatmap_on_visits();

/**
 * @brief Tests picking a field's points and cells, both ways.
 *
 * @note Points and cells map both ways, with row 0 at the bottom.
 *
 * @return whether every check held.
 */
bool
tests_field_picking();

/**
 * @brief Tests a labelled field panel's layout.
 *
 * @note A labelled field panel: captions, thinned labels, overlay, hairlines.
 *
 * @return whether every check held.
 */
bool
tests_field_layout();

/**
 * @brief Tests exporting draw lists and field panels as SVG.
 *
 * @note Draw lists and field panels as SVG documents.
 *
 * @return whether every check held.
 */
bool
tests_svg_export();

/**
 * @brief Tests a heatmap scene projected through the render3d camera, and
 *        picked back.
 *
 * @note A heatmap scene projected through the render3d camera and picked back.
 *
 * @return whether every check held.
 */
bool
tests_scene_projection();

}  // namespace testing
}  // namespace djinterp

// d_tests_ui_module
//   constant: the suite, as a module of DTest's C face.
extern const struct dj_test_module_spec d_tests_ui_module;

#endif  // DJINTERP_TESTS_UI_UI_TESTS_HPP
