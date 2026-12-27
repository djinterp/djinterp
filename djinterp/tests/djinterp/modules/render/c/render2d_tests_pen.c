/*******************************************************************************
* djinterp [render]                                         render2d_tests_pen.c
*
* The 2D renderer's suite, block "pen": the shape a pen leaves, and dashes.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/render/c/render2d_tests_pen.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/
#include "./render2d_tests.h"  // corresponding header

// std
#include <math.h>  // fabs, nan


/**
 * @brief A pen: a stroke's defaults, some width, and its ends and corners.
 *
 * @param[in] _width  the width.
 * @param[in] _cap    the ends.
 * @param[in] _join   the corners.
 * @return the stroke.
 */
static
struct dj_path2d_stroke
d_internal_render2d_pen(
    double              _width,
    enum dj_path2d_cap  _cap,
    enum dj_path2d_join _join
)
{
    struct dj_path2d_stroke pen;  // filled before it is read

    d_path2d_stroke_init(&pen);
    pen.width = _width;
    pen.cap   = _cap;
    pen.join  = _join;

    return pen;
}

/**
 * @brief Whether a pen's shape along a path covers a place.
 *
 * @param[in] _data  the path, as path data.
 * @param[in] _pen   the pen.
 * @param[in] _x     the place.
 * @param[in] _y     the place.
 * @return true if it does.
 */
static
bool
d_internal_render2d_inked(
    const char*                    _data,
    const struct dj_path2d_stroke* _pen,
    double                         _x,
    double                         _y
)
{
    struct dj_path2d path;   // filled before it is read
    struct dj_path2d shape;  // filled before it is read
    const bool       read = d_tests_render2d_path(&path,
                                                  _data);

    d_path2d_init(&shape);

    const bool made = d_path2d_outline(&path,
                                       _pen,
                                       0.001,
                                       &shape);
    const bool in   = d_path2d_contains(&shape,
                                        _x,
                                        _y,
                                        D_PATH2D_NONZERO,
                                        0.001);

    d_path2d_release(&path);
    d_path2d_release(&shape);

    return ( (read)  &&
             (made)  &&
             (in) );
}

/**
 * @brief How many parts a path has, and how long they are together.
 *
 * @param[in]  _data    the path, as path data.
 * @param[in]  _pen     the pen whose dashes it is cut into.
 * @param[out] _parts   receives how many parts; may be NULL.
 * @param[out] _first   receives where the first begins; may be NULL.
 * @return the length; below 0 where the data or the memory fails.
 */
static
double
d_internal_render2d_dashed(
    const char*                    _data,
    const struct dj_path2d_stroke* _pen,
    size_t*                        _parts,
    struct dj_point2d*             _first
)
{
    struct dj_path2d path;  // filled before it is read
    struct dj_path2d cut;   // filled before it is read
    const bool       read = d_tests_render2d_path(&path,
                                                  _data);

    d_path2d_init(&cut);

    const bool   made   = d_path2d_dash(&path,
                                        _pen,
                                        0.001,
                                        &cut);
    const double length = d_path2d_length(&cut,
                                          0.001);

    if (_parts)
    {
        *_parts = 0u;

        for (size_t at = 0u; at < cut.verb_count; ++at)
        {
            *_parts += (cut.verbs[at] == (uint8_t)D_PATH2D_MOVE) ? 1u : 0u;
        }
    }

    if ( (_first) &&
         (cut.point_count > 0u) )
    {
        *_first = cut.points[0];
    }

    d_path2d_release(&path);
    d_path2d_release(&cut);

    return ( (read) &&
             (made) ) ? length : -1.0;
}

/*
d_tests_render2d_pen_distance
  A round pen's shape.
  Tests the following:
  - over 80 random paths and widths, and 200 places each, a place is in the
    shape a round pen leaves exactly where it is within half the pen's width
    of the path, but for a hundredth on each side
*/
bool
d_tests_render2d_pen_distance(void)
{
    uint64_t         state = 0xBF58476D1CE4E5B9ull;
    struct dj_path2d path;   // filled before it is read
    struct dj_path2d shape;  // filled before it is read

    for (uint32_t round = 0u; round < 80u; ++round)
    {
        const struct dj_path2d_stroke pen = d_internal_render2d_pen(
            0.5 + ((double)d_tests_render2d_next(&state,
                                                 100u) / 10.0),
            D_PATH2D_CAP_ROUND,
            D_PATH2D_JOIN_ROUND);

        d_tests_render2d_random(&state,
                                60.0,
                                &path);
        d_path2d_init(&shape);
        D_TEST_REQUIRE(d_path2d_outline(&path,
                                        &pen,
                                        0.001,
                                        &shape));

        for (uint32_t each = 0u; each < 200u; ++each)
        {
            const double x    =
                ((double)d_tests_render2d_next(&state,
                                               8000u) / 100.0) - 10.0;
            const double y    =
                ((double)d_tests_render2d_next(&state,
                                               8000u) / 100.0) - 10.0;
            const double past = d_path2d_distance(&path,
                                                  x,
                                                  y,
                                                  0.001) - (pen.width / 2.0);

            if (fabs(past) > 0.01)
            {
                D_TEST_EXPECT(d_path2d_contains(&shape,
                                                x,
                                                y,
                                                D_PATH2D_NONZERO,
                                                0.001) == (past < 0.0));
            }
        }

        d_path2d_release(&path);
        d_path2d_release(&shape);
    }

    return true;
}

/*
d_tests_render2d_pen_corners
  Ends and corners.
  Tests the following:
  - past a line's end there is nothing, a half circle or a half square
  - a square corner's miter reaches the far corner, a round one's arc most of
    the way, a bevel half of it; a miter past its limit is a bevel
  - a line that turns straight back is bevelled, and rounded if it is to be
  - a closed part has a corner where it closes, and no ends
  - a pen with no width, one below 0 and one of NaN leave nothing
*/
bool
d_tests_render2d_pen_corners(void)
{
    static const char* const      LINE   = "M0 0L10 0";
    static const char* const      CORNER = "M0 0L10 0L10 10";
    static const char* const      BACK   = "M0 0L10 0L0 0";
    static const char* const      BOX    = "M0 0L10 0L10 10L0 10Z";
    const struct dj_path2d_stroke butt   = d_internal_render2d_pen(
                                               4.0,
                                               D_PATH2D_CAP_BUTT,
                                               D_PATH2D_JOIN_MITER);
    const struct dj_path2d_stroke round  = d_internal_render2d_pen(
                                               4.0,
                                               D_PATH2D_CAP_ROUND,
                                               D_PATH2D_JOIN_ROUND);
    const struct dj_path2d_stroke square = d_internal_render2d_pen(
                                               4.0,
                                               D_PATH2D_CAP_SQUARE,
                                               D_PATH2D_JOIN_BEVEL);
    struct dj_path2d_stroke       held   = butt;

    D_TEST_EXPECT(d_internal_render2d_inked(LINE,
                                            &butt,
                                            9.9,
                                            1.9));
    D_TEST_EXPECT(!d_internal_render2d_inked(LINE,
                                             &butt,
                                             10.1,
                                             0.0));
    D_TEST_EXPECT(!d_internal_render2d_inked(LINE,
                                             &butt,
                                             -0.1,
                                             0.0));
    D_TEST_EXPECT(d_internal_render2d_inked(LINE,
                                            &round,
                                            11.9,
                                            0.0));
    D_TEST_EXPECT(d_internal_render2d_inked(LINE,
                                            &round,
                                            -1.9,
                                            0.0));
    D_TEST_EXPECT(!d_internal_render2d_inked(LINE,
                                             &round,
                                             11.9,
                                             1.9));
    D_TEST_EXPECT(d_internal_render2d_inked(LINE,
                                            &square,
                                            11.9,
                                            1.9));
    D_TEST_EXPECT(d_internal_render2d_inked(LINE,
                                            &square,
                                            -1.9,
                                            -1.9));
    D_TEST_EXPECT(!d_internal_render2d_inked(LINE,
                                             &square,
                                             12.1,
                                             0.0));

    // the far corner is at (12, -2); an arc passes sqrt 2 short of it each way
    held.miter_limit = 1.4;
    D_TEST_EXPECT(d_internal_render2d_inked(CORNER,
                                            &butt,
                                            11.9,
                                            -1.9));
    D_TEST_EXPECT(!d_internal_render2d_inked(CORNER,
                                             &held,
                                             11.9,
                                             -1.9));
    D_TEST_EXPECT(!d_internal_render2d_inked(CORNER,
                                             &held,
                                             11.1,
                                             -1.1));
    D_TEST_EXPECT(d_internal_render2d_inked(CORNER,
                                            &held,
                                            10.9,
                                            -0.9));
    D_TEST_EXPECT(!d_internal_render2d_inked(CORNER,
                                             &round,
                                             11.9,
                                             -1.9));
    D_TEST_EXPECT(d_internal_render2d_inked(CORNER,
                                            &round,
                                            11.4,
                                            -1.4));
    D_TEST_EXPECT(!d_internal_render2d_inked(CORNER,
                                             &square,
                                             11.4,
                                             -1.4));
    D_TEST_EXPECT(d_internal_render2d_inked(CORNER,
                                            &square,
                                            10.9,
                                            -0.9));

    D_TEST_EXPECT(!d_internal_render2d_inked(BACK,
                                             &butt,
                                             10.1,
                                             0.0));
    D_TEST_EXPECT(d_internal_render2d_inked(BACK,
                                            &butt,
                                            9.9,
                                            1.9));
    D_TEST_EXPECT(d_internal_render2d_inked(BACK,
                                            &round,
                                            11.9,
                                            0.0));

    D_TEST_EXPECT(d_internal_render2d_inked(BOX,
                                            &butt,
                                            -1.9,
                                            -1.9));
    D_TEST_EXPECT(d_internal_render2d_inked(BOX,
                                            &butt,
                                            11.9,
                                            11.9));
    D_TEST_EXPECT(!d_internal_render2d_inked(BOX,
                                             &butt,
                                             5.0,
                                             5.0));
    D_TEST_EXPECT(d_internal_render2d_inked(BOX,
                                            &butt,
                                            1.9,
                                            5.0));
    D_TEST_EXPECT(!d_internal_render2d_inked(BOX,
                                             &square,
                                             -1.9,
                                             -1.9));

    held.width = 0.0;
    D_TEST_EXPECT(!d_internal_render2d_inked(LINE,
                                             &held,
                                             5.0,
                                             0.0));
    held.width = -3.0;
    D_TEST_EXPECT(!d_internal_render2d_inked(LINE,
                                             &held,
                                             5.0,
                                             0.0));
    held.width = nan("");
    D_TEST_EXPECT(!d_internal_render2d_inked(LINE,
                                             &held,
                                             5.0,
                                             0.0));

    return true;
}

/*
d_tests_render2d_pen_dots
  A path that goes nowhere.
  Tests the following:
  - a line to where it is, and a part closed as it begins, leave a dot by a
    round cap, a square by a square one and nothing by a butt one
  - a move alone leaves nothing by any
*/
bool
d_tests_render2d_pen_dots(void)
{
    static const char* const      DOTS[2] = { "M5 5L5 5", "M5 5Z" };
    const struct dj_path2d_stroke butt    = d_internal_render2d_pen(
                                                4.0,
                                                D_PATH2D_CAP_BUTT,
                                                D_PATH2D_JOIN_MITER);
    const struct dj_path2d_stroke round   = d_internal_render2d_pen(
                                                4.0,
                                                D_PATH2D_CAP_ROUND,
                                                D_PATH2D_JOIN_ROUND);
    const struct dj_path2d_stroke square  = d_internal_render2d_pen(
                                                4.0,
                                                D_PATH2D_CAP_SQUARE,
                                                D_PATH2D_JOIN_BEVEL);

    for (size_t each = 0u; each < D_ARRAY_COUNT(DOTS); ++each)
    {
        D_TEST_EXPECT(!d_internal_render2d_inked(DOTS[each],
                                                 &butt,
                                                 5.0,
                                                 5.0));
        D_TEST_EXPECT(d_internal_render2d_inked(DOTS[each],
                                                &round,
                                                5.0,
                                                5.0));
        D_TEST_EXPECT(d_internal_render2d_inked(DOTS[each],
                                                &round,
                                                5.0,
                                                6.9));
        D_TEST_EXPECT(!d_internal_render2d_inked(DOTS[each],
                                                 &round,
                                                 6.9,
                                                 6.9));
        D_TEST_EXPECT(d_internal_render2d_inked(DOTS[each],
                                                &square,
                                                6.9,
                                                6.9));
        D_TEST_EXPECT(d_internal_render2d_inked(DOTS[each],
                                                &square,
                                                3.1,
                                                3.1));
        D_TEST_EXPECT(!d_internal_render2d_inked(DOTS[each],
                                                 &square,
                                                 7.1,
                                                 5.0));
    }

    D_TEST_EXPECT(!d_internal_render2d_inked("M5 5",
                                             &round,
                                             5.0,
                                             5.0));
    D_TEST_EXPECT(!d_internal_render2d_inked("M5 5",
                                             &square,
                                             5.0,
                                             5.0));

    return true;
}

/*
d_tests_render2d_pen_dashes
  Dashes.
  Tests the following:
  - a line of 100 in dashes of 10 and gaps of 5 is seven of them, 70 long, the
    last cut where the line ends
  - begun 12 into them it starts in a gap, and 12 before them, as it does 18
    into them
  - an odd count goes round twice before it repeats
  - every part begins the dashes again, and a closed one's go round its corner
  - a dash of 0 is a dot by a round cap
  - dashes that are none, all 0, below 0, not numbers or too many to draw
    leave the path whole
*/
bool
d_tests_render2d_pen_dashes(void)
{
    static const char* const LINE      = "M0 0L100 0";
    static const double      EVEN[2]   = { 10.0, 5.0 };
    static const double      ODD[1]    = { 10.0 };
    static const double      DOTS[2]   = { 0.0, 10.0 };
    static const double      NONE[2]   = { 0.0, 0.0 };
    static const double      BELOW[2]  = { 10.0, -5.0 };
    static const double      TINY[2]   = { 1e-9, 1e-9 };
    const double             broken[2] = { nan(""), 5.0 };
    struct dj_path2d_stroke  pen       = d_internal_render2d_pen(
                                             4.0,
                                             D_PATH2D_CAP_BUTT,
                                             D_PATH2D_JOIN_MITER);
    struct dj_point2d        first     = { 0.0, 0.0 };
    size_t                   parts     = 0u;

    pen.dashes     = EVEN;
    pen.dash_count = 2u;
    D_TEST_EXPECT(d_tests_render2d_near(d_internal_render2d_dashed(LINE,
                                                                   &pen,
                                                                   &parts,
                                                                   &first),
                                        70.0,
                                        1e-9));
    D_TEST_EXPECT(parts == 7u);
    D_TEST_EXPECT(first.x == 0.0);
    pen.dash_offset = 12.0;
    D_TEST_EXPECT(d_tests_render2d_near(d_internal_render2d_dashed(LINE,
                                                                   &pen,
                                                                   &parts,
                                                                   &first),
                                        67.0,
                                        1e-9));
    D_TEST_EXPECT(parts == 7u);
    D_TEST_EXPECT(d_tests_render2d_near(first.x,
                                        3.0,
                                        1e-9));
    pen.dash_offset = -12.0;
    D_TEST_EXPECT(d_tests_render2d_near(d_internal_render2d_dashed(LINE,
                                                                   &pen,
                                                                   &parts,
                                                                   &first),
                                        67.0,
                                        1e-9));
    D_TEST_EXPECT(parts == 7u);
    D_TEST_EXPECT(first.x == 0.0);
    pen.dash_offset = 18.0;
    D_TEST_EXPECT(d_tests_render2d_near(d_internal_render2d_dashed(LINE,
                                                                   &pen,
                                                                   &parts,
                                                                   NULL),
                                        67.0,
                                        1e-9));
    D_TEST_EXPECT(d_internal_render2d_inked(LINE,
                                            &pen,
                                            6.9,
                                            0.0));
    D_TEST_EXPECT(!d_internal_render2d_inked(LINE,
                                             &pen,
                                             7.1,
                                             0.0));

    pen.dash_offset = 0.0;
    pen.dashes      = ODD;
    pen.dash_count  = 1u;
    D_TEST_EXPECT(d_tests_render2d_near(d_internal_render2d_dashed(LINE,
                                                                   &pen,
                                                                   &parts,
                                                                   NULL),
                                        50.0,
                                        1e-9));
    D_TEST_EXPECT(parts == 5u);
    D_TEST_EXPECT(d_tests_render2d_near(d_internal_render2d_dashed(
                                            "M0 0L15 0M0 9L15 9",
                                            &pen,
                                            &parts,
                                            NULL),
                                        20.0,
                                        1e-9));
    D_TEST_EXPECT(parts == 2u);
    D_TEST_EXPECT(d_tests_render2d_near(d_internal_render2d_dashed(
                                            "M0 0L15 0L15 15L0 15Z",
                                            &pen,
                                            &parts,
                                            NULL),
                                        30.0,
                                        1e-9));
    D_TEST_EXPECT(parts == 3u);
    D_TEST_EXPECT(d_internal_render2d_inked("M0 0L25 0L25 15L0 15Z",
                                            &pen,
                                            26.9,
                                            -1.9));

    pen.dashes     = DOTS;
    pen.dash_count = 2u;
    pen.cap        = D_PATH2D_CAP_ROUND;
    D_TEST_EXPECT(d_internal_render2d_inked(LINE,
                                            &pen,
                                            21.9,
                                            0.0));
    D_TEST_EXPECT(d_internal_render2d_inked(LINE,
                                            &pen,
                                            -1.9,
                                            0.0));
    D_TEST_EXPECT(!d_internal_render2d_inked(LINE,
                                             &pen,
                                             25.0,
                                             0.0));

    // left whole
    pen.dashes = NONE;
    D_TEST_EXPECT(d_internal_render2d_dashed(LINE,
                                             &pen,
                                             &parts,
                                             NULL) == 100.0);
    pen.dashes = BELOW;
    D_TEST_EXPECT(d_internal_render2d_dashed(LINE,
                                             &pen,
                                             &parts,
                                             NULL) == 100.0);
    pen.dashes = broken;
    D_TEST_EXPECT(d_internal_render2d_dashed(LINE,
                                             &pen,
                                             &parts,
                                             NULL) == 100.0);
    pen.dashes = TINY;
    D_TEST_EXPECT(d_internal_render2d_dashed(LINE,
                                             &pen,
                                             &parts,
                                             NULL) == 100.0);
    D_TEST_EXPECT(parts == 1u);
    pen.dashes      = EVEN;
    pen.dash_offset = nan("");
    D_TEST_EXPECT(d_internal_render2d_dashed(LINE,
                                             &pen,
                                             &parts,
                                             NULL) > 0.0);

    return true;
}
