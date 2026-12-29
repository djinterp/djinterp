/*******************************************************************************
* djinterp [render]                                        render2d_tests_path.c
*
* The 2D renderer's suite, block "path": transforms, shapes, measures and path
* data.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/render/c/render2d_tests_path.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "./render2d_tests.h"  // corresponding header

// std
#include <math.h>    // acos, atan2, lround, nan, HUGE_VAL
#include <string.h>  // memcmp, memset, strcmp, strlen


/**
 * @brief The area a path of straight lines and curves encloses, counted
 *        clockwise as it is seen: the shoelace's sum over its lines.
 *
 * @param[in] _path  the path, each part closed or ending where it began.
 * @return the area; below 0 where it goes the other way.
 */
static
double
d_internal_render2d_area(
    const struct dj_path2d* _path
)
{
    struct dj_path2d  flat;  // filled before it is read
    struct dj_point2d start = { 0.0, 0.0 };
    struct dj_point2d pen   = { 0.0, 0.0 };
    double            sum   = 0.0;

    d_path2d_init(&flat);

    if (!d_path2d_flatten(_path,
                          0.0001,
                          &flat))
    {
        d_path2d_release(&flat);

        return 0.0;
    }

    for (size_t at = 0u, point = 0u; at < flat.verb_count; ++at)
    {
        const struct dj_point2d to =
            (flat.verbs[at] == (uint8_t)D_PATH2D_CLOSE)
            ? start
            : flat.points[point];

        point += (flat.verbs[at] == (uint8_t)D_PATH2D_CLOSE) ? 0u : 1u;

        if (flat.verbs[at] == (uint8_t)D_PATH2D_MOVE)
        {
            start = to;
        }
        else
        {
            sum += (pen.x * to.y) - (to.x * pen.y);
        }

        pen = to;
    }

    d_path2d_release(&flat);

    return sum / 2.0;
}

/**
 * @brief Whether a path writes as some text, a hundredth being its finest.
 *
 * @param[in] _path  the path.
 * @param[in] _text  the text, terminated.
 * @return true if so.
 */
static
bool
d_internal_render2d_writes(
    const struct dj_path2d* _path,
    const char*             _text
)
{
    char         out[512];  // filled before it is read
    const size_t length = d_path2d_write_svg(_path,
                                             2,
                                             out,
                                             sizeof(out));

    return ( (length == strlen(_text)) &&
             (strcmp(out,
                     _text) == 0) );
}

/**
 * @brief Whether path data draws what plainer data does.
 *
 * @param[in] _data   the data.
 * @param[in] _plain  what it is to be written as.
 * @return true if it was read whole and is.
 */
static
bool
d_internal_render2d_reads(
    const char* _data,
    const char* _plain
)
{
    struct dj_path2d path;  // filled before it is read
    const bool       read = d_tests_render2d_path(&path,
                                                  _data);
    const bool       same = d_internal_render2d_writes(&path,
                                                       _plain);

    d_path2d_release(&path);

    return ( (read) &&
             (same) );
}

/*
d_tests_render2d_path_affine
  Transforms.
  Tests the following:
  - a quarter turn takes what points right to down, clockwise as it is seen
  - over 200 random transforms, one after another is both in turn, and one
    after its inverse is where it began
  - one that flattens the plane, or has a NaN, is not undone
  - a box transformed holds its four corners, and touches one on every side
  - how much larger a turn and a scale of 3 make things is 3
*/
bool
d_tests_render2d_path_affine(void)
{
    uint64_t                 state   = 0x9E3779B97F4A7C15ull;
    struct dj_affine2d       undone;  // filled before it is read
    const struct dj_affine2d quarter = d_affine2d_make_rotate(acos(0.0));
    const struct dj_point2d  right   = d_affine2d_apply(&quarter,
                                                        1.0,
                                                        0.0);

    D_TEST_EXPECT(d_tests_render2d_near(right.x,
                                        0.0,
                                        1e-12));
    D_TEST_EXPECT(d_tests_render2d_near(right.y,
                                        1.0,
                                        1e-12));

    for (uint32_t round = 0u; round < 200u; ++round)
    {
        struct dj_affine2d by[2];

        for (size_t each = 0u; each < 2u; ++each)
        {
            by[each]   = d_affine2d_after(
                             d_affine2d_make_rotate((double)d_tests_render2d_next(
                                                                &state,
                                                                1000u) / 100.0),
                             d_affine2d_make_scale(
                0.1 + ((double)d_tests_render2d_next(&state,
                                                     100u) / 20.0),
                0.2 + ((double)d_tests_render2d_next(&state,
                                                     100u) / 30.0)));
            by[each].e = (double)d_tests_render2d_next(&state,
                                                       100u);
            by[each].f = -(double)d_tests_render2d_next(&state,
                                                        100u);
        }

        const double             x      = (double)d_tests_render2d_next(&state,
                                                                        100u);
        const double             y      = (double)d_tests_render2d_next(&state,
                                                                        100u);
        const struct dj_point2d  first  = d_affine2d_apply(&by[0],
                                                           x,
                                                           y);
        const struct dj_point2d  second = d_affine2d_apply(&by[1],
                                                           first.x,
                                                           first.y);
        const struct dj_affine2d one    = d_affine2d_after(by[1],
                                                           by[0]);
        const struct dj_point2d  both   = d_affine2d_apply(&one,
                                                           x,
                                                           y);

        D_TEST_EXPECT(d_tests_render2d_near(both.x,
                                            second.x,
                                            1e-8));
        D_TEST_EXPECT(d_tests_render2d_near(both.y,
                                            second.y,
                                            1e-8));
        D_TEST_REQUIRE(d_affine2d_invert(by[0],
                                         &undone));

        const struct dj_point2d back = d_affine2d_apply(&undone,
                                                        first.x,
                                                        first.y);

        D_TEST_EXPECT(d_tests_render2d_near(back.x,
                                            x,
                                            1e-8));
        D_TEST_EXPECT(d_tests_render2d_near(back.y,
                                            y,
                                            1e-8));
    }

    D_TEST_EXPECT(!d_affine2d_invert(d_affine2d_make_scale(0.0,
                                                           3.0),
                                     &undone));
    D_TEST_EXPECT(undone.a == 1.0);
    D_TEST_EXPECT(!d_affine2d_invert(d_affine2d_make_scale(nan(""),
                                                           3.0),
                                     &undone));

    const struct dj_affine2d turn    = d_affine2d_after(
                                           d_affine2d_make_rotate(0.7),
                                           d_affine2d_make_scale(3.0,
                                                                 3.0));
    const struct dj_rect2d   box     =
        d_affine2d_apply_rect(&turn,
                              d_rect2d_make(1.0,
                                            2.0,
                                            5.0,
                                            7.0));
    struct dj_rect2d         corners = d_rect2d_none();

    for (unsigned corner = 0u; corner < 4u; ++corner)
    {
        const struct dj_point2d at = d_affine2d_apply(
                                         &turn,
                                         ((corner & 1u) == 0u) ? 1.0 : 6.0,
                                         ((corner & 2u) == 0u) ? 2.0 : 9.0);

        corners = d_rect2d_add(corners,
                               at.x,
                               at.y);
    }

    D_TEST_EXPECT(d_tests_render2d_near(box.x0,
                                        corners.x0,
                                        1e-9));
    D_TEST_EXPECT(d_tests_render2d_near(box.y0,
                                        corners.y0,
                                        1e-9));
    D_TEST_EXPECT(d_tests_render2d_near(box.x1,
                                        corners.x1,
                                        1e-9));
    D_TEST_EXPECT(d_tests_render2d_near(box.y1,
                                        corners.y1,
                                        1e-9));
    D_TEST_EXPECT(d_tests_render2d_near(d_affine2d_scale_of(&turn),
                                        3.0,
                                        1e-9));

    return true;
}

/*
d_tests_render2d_path_shapes
  Shapes.
  Tests the following:
  - a box, an ellipse and a box with round corners have the areas geometry
    gives them, and go clockwise
  - corners too round for their box are all made less so, together
  - an ellipse of a radius below 0, and a box that holds nothing, add nothing
  - half a circle, joined and closed, has half the area; more than a turn is a
    turn; the other way round, the area is below 0
  - an arc to a point is the one of four that was asked for, by its area
  - so it is where its ends are the last bit apart: a whole circle or nothing
  - one between ends that are very far apart is all numbers, and ends where it
    was to
*/
bool
d_tests_render2d_path_shapes(void)
{
    const double     PI       = acos(-1.0);
    const double     even[4]  = { 3.0, 3.0, 3.0, 3.0 };
    const double     large[4] = { 30.0, 30.0, 30.0, 30.0 };
    const double     odd[4]   = { 4.0, 0.0, -1.0, 2.0 };
    const double     FAR[3]   = { 1e160, 1e300, 1.7e308 };
    struct dj_path2d path;  // filled before it is read

    d_path2d_init(&path);
    d_path2d_add_rect(&path,
                      d_rect2d_make(2.0,
                                    3.0,
                                    20.0,
                                    10.0));
    D_TEST_EXPECT(d_tests_render2d_near(d_internal_render2d_area(&path),
                                        200.0,
                                        1e-9));
    d_path2d_clear(&path);
    d_path2d_add_ellipse(&path,
                         5.0,
                         6.0,
                         7.0,
                         2.0);
    D_TEST_EXPECT(d_tests_render2d_near(d_internal_render2d_area(&path),
                                        14.0 * PI,
                                        0.02));

    // what a round corner leaves out of its square is (1 - pi/4) of it
    d_path2d_clear(&path);
    d_path2d_add_round_rect(&path,
                            d_rect2d_make(2.0,
                                          3.0,
                                          20.0,
                                          10.0),
                            even);
    D_TEST_EXPECT(d_tests_render2d_near(d_internal_render2d_area(&path),
                                        200.0 - (9.0 * (4.0 - PI)),
                                        0.02));
    d_path2d_clear(&path);
    d_path2d_add_round_rect(&path,
                            d_rect2d_make(2.0,
                                          3.0,
                                          20.0,
                                          10.0),
                            large);
    D_TEST_EXPECT(d_tests_render2d_near(d_internal_render2d_area(&path),
                                        200.0 - (25.0 * (4.0 - PI)),
                                        0.05));
    d_path2d_clear(&path);
    d_path2d_add_round_rect(&path,
                            d_rect2d_make(2.0,
                                          3.0,
                                          20.0,
                                          10.0),
                            odd);
    D_TEST_EXPECT(d_tests_render2d_near(d_internal_render2d_area(&path),
                                        200.0 - (20.0 * (1.0 - (PI / 4.0))),
                                        0.02));

    d_path2d_clear(&path);
    d_path2d_add_ellipse(&path,
                         5.0,
                         6.0,
                         -7.0,
                         2.0);
    d_path2d_add_ellipse(&path,
                         5.0,
                         6.0,
                         7.0,
                         -2.0);
    d_path2d_add_rect(&path,
                      d_rect2d_none());
    d_path2d_add_polyline(&path,
                          NULL,
                          0u,
                          true);
    D_TEST_EXPECT(path.verb_count == 0u);

    d_path2d_add_arc(&path,
                     0.0,
                     0.0,
                     4.0,
                     0.3,
                     PI,
                     false);
    d_path2d_close(&path);
    D_TEST_EXPECT(d_tests_render2d_near(d_internal_render2d_area(&path),
                                        8.0 * PI,
                                        0.02));
    d_path2d_clear(&path);
    d_path2d_add_arc(&path,
                     0.0,
                     0.0,
                     4.0,
                     0.3,
                     9.0 * PI,
                     false);
    D_TEST_EXPECT(d_tests_render2d_near(d_internal_render2d_area(&path),
                                        16.0 * PI,
                                        0.02));
    d_path2d_clear(&path);
    d_path2d_add_arc(&path,
                     0.0,
                     0.0,
                     4.0,
                     0.3,
                     -9.0 * PI,
                     false);
    D_TEST_EXPECT(d_tests_render2d_near(d_internal_render2d_area(&path),
                                        -16.0 * PI,
                                        0.02));

    // a quarter of a circle of radius 5, cut off by its chord, or the rest
    for (unsigned way = 0u; way < 4u; ++way)
    {
        const bool   long_way  = ((way & 1u) != 0u);
        const bool   clockwise = ((way & 2u) != 0u);
        const double small     = (25.0 * PI / 4.0) - 12.5;
        const double area      = (long_way) ? ((25.0 * PI) - small) : small;

        d_path2d_clear(&path);
        d_path2d_move_to(&path,
                         5.0,
                         0.0);
        d_path2d_arc_to(&path,
                        5.0,
                        5.0,
                        0.0,
                        long_way,
                        clockwise,
                        0.0,
                        5.0);
        d_path2d_close(&path);
        D_TEST_EXPECT(d_tests_render2d_near(d_internal_render2d_area(&path),
                                            (clockwise) ? area : -area,
                                            0.05));
    }

    // the nearest number each way: three across, three down
    for (unsigned way = 0u; way < 36u; ++way)
    {
        const bool   long_way  = ((way & 1u) != 0u);
        const bool   clockwise = ((way & 2u) != 0u);
        const double across    = 6.0 + (double)((way / 4u) % 3u);
        const double down      = (double)(way / 12u);
        const double area      = ( (long_way) &&
                                   ( (across != 7.0) ||
                                     (down != 1.0) ) ) ? (25.0 * PI) : 0.0;

        d_path2d_clear(&path);
        d_path2d_move_to(&path,
                         7.0,
                         1.0);
        d_path2d_arc_to(&path,
                        5.0,
                        5.0,
                        0.0,
                        long_way,
                        clockwise,
                        nextafter(7.0,
                                  across),
                        nextafter(1.0,
                                  down));
        D_TEST_EXPECT(d_tests_render2d_near(d_internal_render2d_area(&path),
                                            (clockwise) ? area : -area,
                                            0.05));
    }

    for (size_t each = 0u; each < D_ARRAY_COUNT(FAR); ++each)
    {
        d_path2d_clear(&path);
        d_path2d_move_to(&path,
                         1.0,
                         FAR[each]);
        d_path2d_arc_to(&path,
                        3.0,
                        4.0,
                        0.2,
                        true,
                        true,
                        2.0,
                        -FAR[each]);

        for (size_t at = 0u; at < path.point_count; ++at)
        {
            D_TEST_EXPECT( (isfinite(path.points[at].x)) &&
                           (isfinite(path.points[at].y)) );
        }

        D_TEST_EXPECT( (path.points[path.point_count - 1u].x == 2.0) &&
                       (path.points[path.point_count - 1u].y == -FAR[each]) );
    }

    // too small to reach, it is the half circle that does
    d_path2d_clear(&path);
    d_path2d_move_to(&path,
                     0.0,
                     0.0);
    d_path2d_arc_to(&path,
                    1.0,
                    1.0,
                    0.4,
                    false,
                    true,
                    6.0,
                    0.0);
    d_path2d_close(&path);
    D_TEST_EXPECT(d_tests_render2d_near(d_internal_render2d_area(&path),
                                        4.5 * PI,
                                        0.02));
    d_path2d_release(&path);

    return true;
}

/*
d_tests_render2d_path_begin
  Where a path begins.
  Tests the following:
  - a line and a curve before any move begin at their own first points
  - a line after a close begins where the closed part did
  - a move after a move takes its place, and a close with nothing to close
    does nothing, before anything and after a close
  - a path cleared is empty, and one added to another goes where it is put
*/
bool
d_tests_render2d_path_begin(void)
{
    const struct dj_affine2d by = d_affine2d_make_translate(100.0,
                                                            0.0);
    struct dj_path2d         path;   // filled before it is read
    struct dj_path2d         other;  // filled before it is read

    d_path2d_init(&path);
    d_path2d_init(&other);
    d_path2d_close(&path);
    D_TEST_EXPECT(path.verb_count == 0u);
    d_path2d_line_to(&path,
                     3.0,
                     4.0);
    d_path2d_line_to(&path,
                     5.0,
                     4.0);
    d_path2d_close(&path);
    d_path2d_close(&path);
    d_path2d_line_to(&path,
                     9.0,
                     9.0);
    D_TEST_EXPECT(d_internal_render2d_writes(&path,
                                             "M3 4L5 4ZM3 4L9 9"));
    d_path2d_clear(&path);
    D_TEST_EXPECT(path.verb_count == 0u);
    D_TEST_EXPECT(path.point_count == 0u);
    d_path2d_cubic_to(&path,
                      1.0,
                      2.0,
                      3.0,
                      4.0,
                      5.0,
                      6.0);
    D_TEST_EXPECT(d_internal_render2d_writes(&path,
                                             "M1 2C1 2 3 4 5 6"));
    d_path2d_clear(&path);
    d_path2d_move_to(&path,
                     1.0,
                     1.0);
    d_path2d_move_to(&path,
                     2.0,
                     2.0);
    d_path2d_quad_to(&path,
                     5.0,
                     2.0,
                     5.0,
                     5.0);
    D_TEST_EXPECT(d_internal_render2d_writes(&path,
                                             "M2 2C4 2 5 3 5 5"));
    d_path2d_line_to(&other,
                     1.0,
                     0.0);
    d_path2d_line_to(&other,
                     1.0,
                     9.0);
    d_path2d_add_path(&other,
                      &path,
                      &by);
    D_TEST_EXPECT(d_internal_render2d_writes(&other,
                                             "M1 0L1 9M102 2C104 2 105 3 105 5"));
    D_TEST_EXPECT(d_path2d_is_whole(&other));
    d_path2d_release(&path);
    d_path2d_release(&other);
    d_path2d_release(NULL);

    return true;
}

/*
d_tests_render2d_path_bounds
  Bounds.
  Tests the following:
  - over 300 random paths, the box holds every place of the path walked to a
    ten thousandth, and is no larger than those places need by more than that
  - a path of nothing has no bounds, nor has a move alone
*/
bool
d_tests_render2d_path_bounds(void)
{
    uint64_t         state = 0xD1B54A32D192ED03ull;
    struct dj_path2d path;  // filled before it is read
    struct dj_path2d flat;  // filled before it is read

    for (uint32_t round = 0u; round < 300u; ++round)
    {
        struct dj_rect2d plain = d_rect2d_none();

        d_tests_render2d_random(&state,
                                50.0,
                                &path);
        d_path2d_init(&flat);
        D_TEST_REQUIRE(d_path2d_flatten(&path,
                                        0.0001,
                                        &flat));

        for (size_t at = 0u; at < flat.point_count; ++at)
        {
            plain = d_rect2d_add(plain,
                                 flat.points[at].x,
                                 flat.points[at].y);
        }

        const struct dj_rect2d box = d_path2d_bounds(&path);

        D_TEST_EXPECT((box.x0 <= (plain.x0 + 1e-9))  &&
                      (box.y0 <= (plain.y0 + 1e-9))  &&
                      (box.x1 >= (plain.x1 - 1e-9))  &&
                      (box.y1 >= (plain.y1 - 1e-9)));
        D_TEST_EXPECT((box.x0 >= (plain.x0 - 0.0002))  &&
                      (box.y0 >= (plain.y0 - 0.0002))  &&
                      (box.x1 <= (plain.x1 + 0.0002))  &&
                      (box.y1 <= (plain.y1 + 0.0002)));
        d_path2d_release(&path);
        d_path2d_release(&flat);
    }

    d_path2d_init(&path);
    D_TEST_EXPECT(d_rect2d_is_none(d_path2d_bounds(&path)));
    d_path2d_move_to(&path,
                     4.0,
                     4.0);
    D_TEST_EXPECT(d_rect2d_is_none(d_path2d_bounds(&path)));
    d_path2d_release(&path);

    return true;
}

/*
d_tests_render2d_path_length
  Lengths, and places along.
  Tests the following:
  - a circle's length is its closed form's, and half way round it the path is
    at the far side, going up
  - the jump between two parts has no length, and a place past it is on the
    second
  - before the start is the first place, past the end the last
  - a path of nothing has a length of 0, no place, and no distance
  - how far a place is from a circle is how far it is from its middle, less
    the radius
*/
bool
d_tests_render2d_path_length(void)
{
    const double      PI    = acos(-1.0);
    struct dj_path2d  path;  // filled before it is read
    struct dj_point2d at    = { 7.0, 7.0 };
    double            angle = 0.0;

    d_path2d_init(&path);
    D_TEST_EXPECT(d_path2d_length(&path,
                                  0.01) == 0.0);
    D_TEST_EXPECT(!d_path2d_point_at(&path,
                                     0.0,
                                     0.01,
                                     &at,
                                     &angle));
    D_TEST_EXPECT(at.x == 7.0);
    D_TEST_EXPECT(d_path2d_distance(&path,
                                    0.0,
                                    0.0,
                                    0.01) == HUGE_VAL);
    d_path2d_add_ellipse(&path,
                         0.0,
                         0.0,
                         10.0,
                         10.0);
    D_TEST_EXPECT(d_tests_render2d_near(d_path2d_length(&path,
                                                        0.0001),
                                        20.0 * PI,
                                        0.01));
    D_TEST_REQUIRE(d_path2d_point_at(&path,
                                     10.0 * PI,
                                     0.0001,
                                     &at,
                                     &angle));
    D_TEST_EXPECT(d_tests_render2d_near(at.x,
                                        -10.0,
                                        0.01));
    D_TEST_EXPECT(d_tests_render2d_near(at.y,
                                        0.0,
                                        0.01));
    D_TEST_EXPECT(d_tests_render2d_near(angle,
                                        -PI / 2.0,
                                        0.02));
    D_TEST_EXPECT(d_tests_render2d_near(d_path2d_distance(&path,
                                                          3.0,
                                                          4.0,
                                                          0.0001),
                                        5.0,
                                        0.004));
    D_TEST_EXPECT(d_tests_render2d_near(d_path2d_distance(&path,
                                                          30.0,
                                                          40.0,
                                                          0.0001),
                                        40.0,
                                        0.004));
    d_path2d_release(&path);
    D_TEST_REQUIRE(d_tests_render2d_path(&path,
                                         "M0 0L10 0M100 5L100 9"));
    D_TEST_EXPECT(d_path2d_length(&path,
                                  0.01) == 14.0);
    D_TEST_EXPECT(d_path2d_point_at(&path,
                                    12.0,
                                    0.01,
                                    &at,
                                    &angle));
    D_TEST_EXPECT(at.x == 100.0);
    D_TEST_EXPECT(at.y == 7.0);
    D_TEST_EXPECT(d_tests_render2d_near(angle,
                                        PI / 2.0,
                                        1e-9));
    D_TEST_EXPECT(d_path2d_point_at(&path,
                                    -3.0,
                                    0.01,
                                    &at,
                                    NULL));
    D_TEST_EXPECT(at.x == 0.0);
    D_TEST_EXPECT(d_path2d_point_at(&path,
                                    99.0,
                                    0.01,
                                    &at,
                                    NULL));
    D_TEST_EXPECT(at.y == 9.0);
    d_path2d_release(&path);

    return true;
}

/*
d_tests_render2d_path_contains
  What is inside.
  Tests the following:
  - a star drawn in one stroke holds its middle by the one rule and not by the
    other
  - over 60 random paths and 100 places each, a place is inside where the
    angles to the path's lines add up to a turn or more: to any turns, by the
    first rule, and to an odd number, by the second
*/
bool
d_tests_render2d_path_contains(void)
{
    const double     PI    = acos(-1.0);
    uint64_t         state = 0x2545F4914F6CDD1Dull;
    struct dj_path2d path;  // filled before it is read
    struct dj_path2d flat;  // filled before it is read

    D_TEST_REQUIRE(d_tests_render2d_path(&path,
                                         "M50 0L79 90L2 35L98 35L21 90Z"));
    D_TEST_EXPECT(d_path2d_contains(&path,
                                    50.0,
                                    50.0,
                                    D_PATH2D_NONZERO,
                                    0.1));
    D_TEST_EXPECT(!d_path2d_contains(&path,
                                     50.0,
                                     50.0,
                                     D_PATH2D_EVENODD,
                                     0.1));
    D_TEST_EXPECT(d_path2d_contains(&path,
                                    50.0,
                                    10.0,
                                    D_PATH2D_EVENODD,
                                    0.1));
    D_TEST_EXPECT(!d_path2d_contains(&path,
                                     5.0,
                                     5.0,
                                     D_PATH2D_NONZERO,
                                     0.1));
    d_path2d_release(&path);

    for (uint32_t round = 0u; round < 60u; ++round)
    {
        d_tests_render2d_random(&state,
                                40.0,
                                &path);
        d_path2d_init(&flat);
        D_TEST_REQUIRE(d_path2d_flatten(&path,
                                        0.001,
                                        &flat));

        for (uint32_t each = 0u; each < 100u; ++each)
        {
            const double      x      =
                (double)d_tests_render2d_next(&state,
                                              4000u) / 100.0;
            const double      y      =
                (double)d_tests_render2d_next(&state,
                                              4000u) / 100.0;
            struct dj_point2d start  = { 0.0, 0.0 };
            struct dj_point2d pen    = { 0.0, 0.0 };
            double            turned = 0.0;

            // closed by hand: at each move, and at the end
            for (size_t at = 0u, point = 0u; at <= flat.verb_count; ++at)
            {
                const bool              ends =
                    ( (at == flat.verb_count) ||
                      (flat.verbs[at] != (uint8_t)D_PATH2D_LINE) );
                const struct dj_point2d to   =
                    (ends) ? start : flat.points[point];
                const double            turn = atan2(to.y - y,
                                                     to.x - x) - atan2(
                                                                     pen.y - y,
                                                                     pen.x - x);

                turned +=
                    (turn > PI)
                    ? (turn - (2.0 * PI))
                    : (turn < -PI)
                    ? (turn + (2.0 * PI))
                    : turn;
                pen     = to;

                if ( (at < flat.verb_count) &&
                     (flat.verbs[at] == (uint8_t)D_PATH2D_MOVE) )
                {
                    start = flat.points[point];
                    pen   = start;
                }

                point +=
                    ( (at < flat.verb_count) &&
                      (flat.verbs[at] != (uint8_t)D_PATH2D_CLOSE) ) ? 1u : 0u;
            }

            const long turns = lround(turned / (2.0 * PI));

            // too near a line to tell
            if (d_path2d_distance(&path,
                                  x,
                                  y,
                                  0.001) > 0.01)
            {
                D_TEST_EXPECT(d_path2d_contains(&path,
                                                x,
                                                y,
                                                D_PATH2D_NONZERO,
                                                0.001) == (turns != 0));
                D_TEST_EXPECT(d_path2d_contains(&path,
                                                x,
                                                y,
                                                D_PATH2D_EVENODD,
                                                0.001) == ((turns % 2) != 0));
            }
        }

        d_path2d_release(&path);
        d_path2d_release(&flat);
    }

    return true;
}

/*
d_tests_render2d_path_read
  Path data read.
  Tests the following:
  - every command, from the page's corner and from the last point; more points
    than a command takes repeat it, a move's as lines
  - numbers run together, by a sign, a second decimal point or a flag
  - a smooth curve takes its handle from the curve before it, and from nowhere
    after anything else
  - an arc's flags, and an arc of no radius
  - data with an error draws what comes before it; data of nothing is no error
*/
bool
d_tests_render2d_path_read(void)
{
    static const char* const BAD[] =
        { "L1 1", "M1", "M1 1L2", "M1 1 2", "M1 1X", "M1 1,", "M1 1L,2 2",
          "M1 1C1 1 2 2 3", "M1 1A5 5 0 2 0 9 9", "M1e 1", "M1 1Z2 2", "M--1 1",
          "M. 1", "10 10" };
    static const char* const DRAWN[] =
        { "", "", "M1 1", "M1 1", "M1 1", "M1 1", "M1 1", "M1 1", "M1 1", "",
          "M1 1Z", "", "", "" };

    D_TEST_EXPECT(d_internal_render2d_reads("M10 10 20 10L20 20H5V7Z",
                                            "M10 10L20 10L20 20L5 20L5 7Z"));
    D_TEST_EXPECT(d_internal_render2d_reads("m10 10 10 0l0 10h-15v-13z",
                                            "M10 10L20 10L20 20L5 20L5 7Z"));
    D_TEST_EXPECT(d_internal_render2d_reads(" m 10,10 z m 5 5 l 1 1 ",
                                            "M10 10ZM15 15L16 16"));
    D_TEST_EXPECT(d_internal_render2d_reads("M.5.5-1e1.25+2+3",
                                            "M0.5 0.5L-10 0.25L2 3"));
    D_TEST_EXPECT(d_internal_render2d_reads(
                      "M0 0C0 5 5 10 10 10S20 15 20 20",
                      "M0 0C0 5 5 10 10 10C15 10 20 15 20 20"));
    D_TEST_EXPECT(d_internal_render2d_reads(
                      "m1 1c0 5 5 10 10 10s10 5 10 10",
                      "M1 1C1 6 6 11 11 11C16 11 21 16 21 21"));
    D_TEST_EXPECT(d_internal_render2d_reads("M0 0L4 4S6 6 9 9",
                                            "M0 0L4 4C4 4 6 6 9 9"));
    D_TEST_EXPECT(d_internal_render2d_reads("M0 0Q3 0 3 3T6 6",
                                            "M0 0C2 0 3 1 3 3C3 5 4 6 6 6"));
    D_TEST_EXPECT(d_internal_render2d_reads("M0 0q3 0 3 3t3 3",
                                            "M0 0C2 0 3 1 3 3C3 5 4 6 6 6"));
    D_TEST_EXPECT(d_internal_render2d_reads("M0 0L3 3T6 6",
                                            "M0 0L3 3C3 3 4 4 6 6"));
    D_TEST_EXPECT(d_internal_render2d_reads("M0 0A0 5 0 0 1 9 9",
                                            "M0 0L9 9"));
    D_TEST_EXPECT(d_internal_render2d_reads("M10 0a10 10 0 01-10 10",
                                            "M10 0C10 5.52 5.52 10 0 10"));
    D_TEST_EXPECT(d_internal_render2d_reads("M10 0A10,10,0,0,1,0,10",
                                            "M10 0C10 5.52 5.52 10 0 10"));
    D_TEST_EXPECT(d_internal_render2d_reads("",
                                            ""));
    D_TEST_EXPECT(d_internal_render2d_reads("  \n",
                                            ""));

    for (size_t each = 0u; each < D_ARRAY_COUNT(BAD); ++each)
    {
        struct dj_path2d path;  // filled before it is read

        D_TEST_EXPECT(!d_tests_render2d_path(&path,
                                             BAD[each]));
        D_TEST_EXPECT(d_internal_render2d_writes(&path,
                                                 DRAWN[each]));
        D_TEST_EXPECT(d_path2d_is_whole(&path));
        d_path2d_release(&path);
    }

    return true;
}

/*
d_tests_render2d_path_write
  Path data written.
  Tests the following:
  - over 100 random paths, written with 17 decimals and read back, every point
    is within a trillionth of where it was
  - cut to any room, the text is the whole one's beginning, terminated, and
    its length is the whole one's
*/
bool
d_tests_render2d_path_write(void)
{
    uint64_t         state = 0x94D049BB133111EBull;
    char             whole[4096];  // filled before it is read
    char             cut[64];      // filled before it is read
    struct dj_path2d path;         // filled before it is read
    struct dj_path2d back;         // filled before it is read

    for (uint32_t round = 0u; round < 100u; ++round)
    {
        d_tests_render2d_random(&state,
                                90.0,
                                &path);

        const size_t length = d_path2d_write_svg(&path,
                                                 17,
                                                 whole,
                                                 sizeof(whole));

        D_TEST_REQUIRE(length < sizeof(whole));
        D_TEST_EXPECT(d_tests_render2d_path(&back,
                                            whole));
        D_TEST_REQUIRE(back.verb_count == path.verb_count);
        D_TEST_REQUIRE(back.point_count == path.point_count);
        D_TEST_EXPECT(memcmp(back.verbs,
                             path.verbs,
                             path.verb_count) == 0);

        for (size_t at = 0u; at < path.point_count; ++at)
        {
            D_TEST_EXPECT(d_tests_render2d_near(back.points[at].x,
                                                path.points[at].x,
                                                1e-12));
            D_TEST_EXPECT(d_tests_render2d_near(back.points[at].y,
                                                path.points[at].y,
                                                1e-12));
        }

        for (size_t room = 1u; room < sizeof(cut); ++room)
        {
            memset(cut,
                   '#',
                   sizeof(cut));
            D_TEST_EXPECT(d_path2d_write_svg(&path,
                                             17,
                                             cut,
                                             room) == length);
            D_TEST_EXPECT(memcmp(cut,
                                 whole,
                                 room - 1u) == 0);
            D_TEST_EXPECT(cut[room - 1u] == '\0');
            D_TEST_EXPECT(cut[room] == '#');
        }

        D_TEST_EXPECT(d_path2d_write_svg(&path,
                                         17,
                                         NULL,
                                         0u) == length);
        d_path2d_release(&path);
        d_path2d_release(&back);
    }

    return true;
}
