/*******************************************************************************
* djinterp [tools]                                     ui_tests_visit_source.cpp
*
* Unit tests for ui::DVisitSource, alone and under the heatmap lens.
*
*
* requires:  C++17 <--> C++23
* path:      /tests/djinterp/tools/ui/ui_tests_visit_source.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.23
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "ui_tests.hpp"  // corresponding header
// std
#include <cstddef>  // std::size_t
#include <vector>   // std::vector


namespace djinterp
{
namespace testing
{

/*
tests_visit_source_counts
  counting visits by cell and frame
  Tests the following:
  - counts grow with the frame, including a visit recorded out of order
  - cells outside the space, or of the wrong arity, are refused
  - total, first_visit and cell_count
  - value_at is the count, and nothing for unvisited cells or level > 0
*/
bool
tests_visit_source_counts()
{
    ui::DVisitSource src({ discrete_axis("x",
                                         { "a", "b", "c" }),
                           discrete_axis("y",
                                         { "p", "q" }) },
                         10);

    const std::vector<std::size_t> origin = { 0, 0 };
    bool                           held   = true;

    held = ( (D_UI_CHECK(( (src.visit(origin,
                                      1))  &&
                           (src.visit(origin,
                                      3))  &&
                           (src.visit({ 2, 1 },
                                      2))  &&
                           (src.visit(origin,
                                      2))  &&
                           (src.visit({ 1, 1 },
                                      9)) ),
                         "visits inside the space are recorded, one out of "
                         "frame order too")) &&
             (held) );
    held = ( (D_UI_CHECK(!src.visit({ 3, 0 },
                                    4),
                         "an index past an axis's labels is refused")) &&
             (held) );
    held = ( (D_UI_CHECK(!src.visit({ 0 },
                                    4),
                         "a cell of the wrong arity is refused")) &&
             (held) );
    held = ( (D_UI_CHECK(( (src.count(origin,
                                      0) == 0)  &&
                           (src.count(origin,
                                      1) == 1)  &&
                           (src.count(origin,
                                      2) == 2)  &&
                           (src.count(origin,
                                      3) == 3)  &&
                           (src.count(origin,
                                      9) == 3) ),
                         "a cell's count grows with the frame")) &&
             (held) );
    held = ( (D_UI_CHECK(( (src.total(origin) == 3) &&
                           (src.total({ 1, 0 }) == 0) ),
                         "the totals, visited and not")) &&
             (held) );
    held = ( (D_UI_CHECK(( (src.first_visit(origin).has_value()) &&
                           (src.first_visit(origin).value() == 1) ),
                         "the first visit's frame")) &&
             (held) );
    held = ( (D_UI_CHECK(!src.first_visit({ 1, 0 }).has_value(),
                         "no first visit for a cell never visited")) &&
             (held) );

    ui::DCellAddress at;
    at.indices = origin;

    ui::DCellAddress unvisited;
    unvisited.indices = { 1, 0 };

    ui::DCellAddress coarse;
    coarse.level   = 1;
    coarse.indices = origin;

    held = ( (D_UI_CHECK(( (src.cell_count() == 6)  &&
                           (src.axis_count() == 2)  &&
                           (src.frame_count() == 10) ),
                         "cell_count, axis_count and frame_count")) &&
             (held) );
    held = ( (D_UI_CHECK(( (src.value_at(at,
                                         2).has_value()) &&
                           (near(src.value_at(at,
                                              2).value(),
                                 2.0)) ),
                         "value_at is the count")) &&
             (held) );
    held = ( (D_UI_CHECK(!src.value_at(unvisited,
                                       9).has_value(),
                         "nothing for a cell never visited")) &&
             (held) );
    held = ( (D_UI_CHECK(!src.value_at(coarse,
                                       9).has_value(),
                         "nothing at a level past 0")) &&
             (held) );

    return held;
}

/*
tests_visit_source_paths
  the path at a frame comes from the caller, and is kept between asks
  Tests the following:
  - the path function's result is returned for the frame asked for
  - asking again for the same frame does not call the function again
  - a new frame calls it again; no function gives an empty path
*/
bool
tests_visit_source_paths()
{
    int calls = 0;

    ui::DVisitSource src({ discrete_axis("x",
                                         numbered(4)) },
                         8,
                         [&calls](std::size_t _frame)
                         {
                             ++calls;

                             ui::DPath     p;
                             ui::DPathNode n;
                             n.coords = { static_cast<double>(_frame % 4) };
                             p.nodes.push_back(n);

                             return p;
                         });

    const ui::DPath& a    = src.current_path(3);
    bool             held = true;

    // the path at a frame, from the path function, by index
    if (!D_UI_CHECK(a.nodes.size() == 1,
                    "the path function's one node"))
    {
        return false;
    }

    held = ( (D_UI_CHECK(near(a.nodes[0].coords[0],
                              3.0),
                         "the path for the frame asked for")) &&
             (held) );

    (void)src.current_path(3);

    held = ( (D_UI_CHECK(calls == 1,
                         "a frame asked for twice is asked of the function "
                         "once")) &&
             (held) );

    (void)src.current_path(6);

    const ui::DVisitSource bare({ discrete_axis("x",
                                                numbered(2)) },
                                2);

    held = ( (D_UI_CHECK(calls == 2,
                         "a new frame is asked of it again")) &&
             (held) );
    held = ( (D_UI_CHECK(bare.current_path(1).nodes.empty(),
                         "no path function, an empty path")) &&
             (held) );

    return held;
}

/*
tests_heatmap_on_visits
  the heatmap lens over a DVisitSource draws the counts as of a frame
  Tests the following:
  - the field is one cell per label on each axis
  - unvisited cells are absent (NaN); visited cells hold their counts
  - the range is the counts' minimum and maximum at that frame
  - the axis decorations carry the labels; the path comes through
  - a frame past the end is refused
*/
bool
tests_heatmap_on_visits()
{
    ui::DVisitSource src({ discrete_axis("position",
                                         numbered(4)),
                           discrete_axis("rule",
                                         { "S", "A", "B" }) },
                         6,
                         [](std::size_t)
                         {
                             ui::DPath     p;
                             ui::DPathNode n;
                             n.coords = { 1.0, 2.0 };
                             p.nodes.push_back(n);
                             p.nodes.push_back(n);

                             return p;
                         });

    // S at 0 three times by frame 2; A at 1 once; B at 3 at frame 5 only
    src.visit({ 0, 0 },
              0);
    src.visit({ 0, 0 },
              1);
    src.visit({ 0, 0 },
              2);
    src.visit({ 1, 1 },
              1);
    src.visit({ 3, 2 },
              5);

    const ui::DHeatmapLens lens;
    const auto             built = lens.build(src,
                                              heatmap_config(),
                                              2);

    // the heatmap lens builds over the visits; the field after it needs it
    if (!D_UI_CHECK(built.is_ok(),
                    "the heatmap lens builds over the visits"))
    {
        return false;
    }

    const ui::DScene       s    = built.value();
    const ui::DScalarField f    = s.field.value();
    bool                   held = true;

    // the field's size, then its values by index
    if (!D_UI_CHECK(( (f.width == 4) &&
                      (f.height == 3) ),
                    "a cell for each label on each axis"))
    {
        return false;
    }

    const double v_s = f.values[(0 * f.width) + 0];
    const double v_a = f.values[(1 * f.width) + 1];
    const double v_b = f.values[(2 * f.width) + 3];

    held = ( (D_UI_CHECK(( (near(v_s,
                                 3.0)) &&
                           (near(v_a,
                                 1.0)) ),
                         "a visited cell holds its count at the frame")) &&
             (held) );
    held = ( (D_UI_CHECK(v_b != v_b,
                         "a cell first visited later is absent (NaN)")) &&
             (held) );
    held = ( (D_UI_CHECK(( (near(f.min_value,
                                 1.0)) &&
                           (near(f.max_value,
                                 3.0)) ),
                         "the range is the counts' minimum and maximum")) &&
             (held) );
    held = ( (D_UI_CHECK(s.cells.size() == 2,
                         "a cell for each cell visited by the frame")) &&
             (held) );

    // the decorations and the path, the third rule's label by index
    if (!D_UI_CHECK(( (s.axes.size() == 2) &&
                      (s.axes[1].tick_labels.size() == 3) ),
                    "two axes, the rules' with its three labels"))
    {
        return false;
    }

    held = ( (D_UI_CHECK(s.axes[1].tick_labels[2] == "B",
                         "the axis decorations carry the labels")) &&
             (held) );
    held = ( (D_UI_CHECK(s.path.nodes.size() == 2,
                         "the path comes through")) &&
             (held) );
    held = ( (D_UI_CHECK(!lens.build(src,
                                     heatmap_config(),
                                     6).is_ok(),
                         "a frame past the end is refused")) &&
             (held) );

    return held;
}

}  // namespace testing
}  // namespace djinterp
