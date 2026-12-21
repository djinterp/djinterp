/*******************************************************************************
* djinterp [tools]                                            ui_tests_scene.cpp
*
* Unit tests for scene projection and picking through the render3d camera.
*
*
* requires:  C++17 <--> C++23
* path:      /tests/djinterp/tools/ui/ui_tests_scene.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.23
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "ui_tests.hpp"  // corresponding header
// std
#include <cstddef>  // std::size_t


namespace djinterp
{
namespace testing
{

/*
tests_scene_projection
  a heatmap scene projected through the render3d camera and picked back
  Tests the following:
  - a framed camera looking straight at the scene sees every cell
  - each cell becomes twelve wireframe edges
  - picking at a cell's projected centre returns that cell
  - picking empty space returns no_cell
*/
bool
tests_scene_projection()
{
    ui::DVisitSource src({ discrete_axis("x",
                                         numbered(3)),
                           discrete_axis("y",
                                         numbered(2)) },
                         1);

    // a visit to every cell of a 3 by 2 space
    for (std::size_t x = 0; x < 3; ++x)
    {
        // each cell of the column
        for (std::size_t y = 0; y < 2; ++y)
        {
            src.visit({ x, y },
                      0);
        }
    }

    ui::DConfig cfg = heatmap_config();
    cfg.layout.spacing   = 0.5;
    cfg.axes.show_lines  = false;
    cfg.axes.show_scales = false;
    cfg.axes.show_labels = false;

    const ui::DScene s = ui::DHeatmapLens().build(src,
                                                  cfg,
                                                  0).value();

    // straight down the z axis at the plane the heatmap lies in
    ui::DCamera<double> cam;
    const ui::DViewport<double> vp(400.0,
                                   300.0);

    cam.m_yaw   = 0.0;
    cam.m_pitch = 0.0;
    cam.set_viewport(vp);
    cam.frame(s.bounds);

    const ui::DDrawList list = ui::project_scene(s,
                                                 cam,
                                                 vp,
                                                 cfg);
    bool                held = true;

    // a cell for each visited cell, twelve edges each; then each cell by
    // index, which needs all six
    if (!D_UI_CHECK(s.cells.size() == 6,
                    "a cell for each of the six cells visited"))
    {
        return false;
    }

    held = ( (D_UI_CHECK(list.segments.size() == 12 * s.cells.size(),
                         "twelve wireframe edges a cell")) &&
             (held) );

    // each cell, projected
    for (std::size_t c = 0; c < s.cells.size(); ++c)
    {
        const ui::DVec<3, double> at = cam.project(s.cells[c].position,
                                                   vp);

        held = ( (D_UI_CHECK(( (at[0] >= 0.0)    &&
                               (at[0] <= 400.0)  &&
                               (at[1] >= 0.0)    &&
                               (at[1] <= 300.0) ),
                             "a framed camera sees the cell")) &&
                 (held) );
        held = ( (D_UI_CHECK(ui::pick_cell(s,
                                           cam,
                                           vp,
                                           ui::DVec<2, double>(at[0],
                                                               at[1])) == c,
                             "the cell's projected centre picks it")) &&
                 (held) );
    }

    held = ( (D_UI_CHECK(ui::pick_cell(s,
                                       cam,
                                       vp,
                                       ui::DVec<2, double>(1.0,
                                                           1.0)) ==
                         ui::no_cell,
                         "empty space picks no cell")) &&
             (held) );

    return held;
}

}  // namespace testing
}  // namespace djinterp
