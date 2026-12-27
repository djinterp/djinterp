/*******************************************************************************
* djinterp [render]                                            stage3d_tests.cpp
*
* The tests of the stage's C++ suite, one after another.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/djinterp/modules/render/cpp/stage3d_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "./stage3d_tests.hpp"  // corresponding header

// djinterp
#include "../../../../../inc/djinterp/c/util/color/color_mix.h"  // d_color_rgba_u8_to_linear
#include "../../../../../inc/djinterp/modules/render/c/stage3d_fine.h"  // d_stage3d_painter_fine
#include "../../../../../inc/djinterp/modules/render/cpp/render2d.hpp"  // DScene2D
#include "../../../../../inc/djinterp/modules/render/cpp/stage3d.hpp"   // tested
#include "../../../../../inc/djinterp/modules/render/cpp/axes3d.hpp"    // the same
#include "../../../../../inc/djinterp/modules/render/cpp/dots3d.hpp"    // the same
#include "../../../../../inc/djinterp/modules/render/cpp/heights3d.hpp"  // the same
#include "../../../../../inc/djinterp/modules/render/cpp/lens3d.hpp"    // the same
#include "../../../../../inc/djinterp/modules/render/cpp/plot3d.hpp"    // the same
// re_std
#include "../../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t
// std
#include <cmath>        // HUGE_VAL, std::fabs
#include <cstddef>      // std::size_t
#include <type_traits>  // std::is_nothrow_move_constructible
#include <utility>      // std::move
#include <vector>       // std::vector


namespace r2 = ::djinterp::render2d;
namespace r3 = ::djinterp::render3d;

NS_DJINTERP
NS_TESTING

NS_INTERNAL

    /**
     * @brief An opaque color, by its number.
     *
     * @param[in] _rgb  the number.
     * @return it.
     */
    static inline
    ::dj_color_rgba_u8
    stage3d_hex(
        re_std::uint32_t _rgb
    )
    {
        return ::d_color_rgba_u8_from_rgb_hex(_rgb);
    }

    /**
     * @brief Puts a red ball before a blue box on a stage, and looks at them.
     *
     * @param[in,out] _stage   the stage.
     * @param[in]     _turn    from how far round, in degrees.
     * @param[in]     _picked  whether a line is about the ball.
     */
    static inline
    void
    stage3d_set(
        r3::DStage3D& _stage,
        double        _turn,
        bool          _picked
    )
    {
        r3::DMesh3D      ball = r3::DMesh3D::ball(0.5);
        r3::DMesh3D      box  = r3::DMesh3D::box(r3::DVec3D(2.0,
                                                            1.0,
                                                            1.0));
        r3::DStage3DEye  eye;
        const r3::DVec3D none;
        const r2::DPoint2D size(160.0,
                                120.0);

        ball.place(none,
                   r3::DVec3D(0.0,
                              0.0,
                              2.0));
        box.place(none,
                  r3::DVec3D(0.0,
                             0.0,
                             -2.0));
        eye.turn = _turn;
        eye.tilt = 5.0;
        _stage.add(std::move(ball),
                   stage3d_hex(0xE02020u),
                   _picked);
        _stage.add(std::move(box),
                   stage3d_hex(0x2040E0u));
        _stage.look(r3::DVec3D(-1.0,
                               -0.5,
                               -2.5),
                    r3::DVec3D(1.0,
                               0.5,
                               2.5),
                    eye,
                    size,
                    stage3d_hex(0xFFFFFFu),
                    stage3d_hex(0x000000u));

        return;
    }

    /**
     * @brief The color of a picture where a point of a stage is.
     *
     * @param[in] _stage   the stage.
     * @param[in] _pixels  its picture.
     * @param[in] _point   the point.
     * @return it.
     */
    static inline
    ::dj_color_rgba_u8
    stage3d_at(
        const r3::DStage3D&   _stage,
        const ::dj_surface2d& _pixels,
        const r3::DVec3D&     _point
    )
    {
        const r2::DPoint2D at = _stage.place(_point);

        return ::d_surface2d_pixel(&_pixels,
                                   static_cast<std::size_t>(at.x),
                                   static_cast<std::size_t>(at.y));
    }

    /**
     * @brief How much light a wall of chalk says is on it.
     *
     * @param[in] _painter  who draws it; null for C's own.
     * @param[in] _rgb      the wall's color, a grey.
     * @return the light that is thrown back over what its color would throw
     *         back of all there could be.
     */
    static inline
    double
    stage3d_lit(
        const ::dj_stage3d_painter* _painter,
        re_std::uint32_t            _rgb
    )
    {
        r3::DStage3D         stage(_painter);
        r3::DStage3DEye      eye;
        r2::DSurface2D       drawn(160u,
                                   120u);
        ::dj_stage3d_surface chalk = ::d_stage3d_surface_of(stage3d_hex(_rgb));

        chalk.roughness = 1.0;
        chalk.specular  = 0.0;
        eye.turn        = 0.0;
        eye.tilt        = 0.0;
        eye.floor       = false;
        stage.add(r3::DMesh3D::box(r3::DVec3D(2.0,
                                              1.5,
                                              0.2)),
                  chalk);
        stage.look(r3::DVec3D(-1.0,
                              -0.75,
                              -0.1),
                   r3::DVec3D(1.0,
                              0.75,
                              0.1),
                   eye,
                   r2::DPoint2D(160.0,
                                120.0),
                   stage3d_hex(0xFFFFFFu),
                   stage3d_hex(0x000000u));

        if (!stage.picture().draw(drawn))
        {
            return -1.0;
        }

        const ::dj_color_rgba all  =
            ::d_color_rgba_u8_to_linear(stage3d_hex(_rgb));
        const ::dj_color_rgba back =
            ::d_color_rgba_u8_to_linear(stage3d_at(stage,
                                                   drawn,
                                                   r3::DVec3D(0.0,
                                                              0.0,
                                                              0.1)));

        return static_cast<double>(back.r) / static_cast<double>(all.r);
    }

NS_END  // internal

/*
tests_stage3d_types
  Tests the following:
  - each face is as large as its C struct
  - a mesh is copied and moved, and a stage is moved only
*/
bool
tests_stage3d_types()
{
    D_TEST_EXPECT(sizeof(r3::DVec3D) == sizeof(::dj_vec3d));
    D_TEST_EXPECT(sizeof(r3::DMesh3D) == sizeof(::dj_mesh3d));
    D_TEST_EXPECT(sizeof(r3::DLens3D) == sizeof(::dj_lens3d));
    D_TEST_EXPECT(sizeof(r3::DHeights3D) == sizeof(::dj_heights3d));
    D_TEST_EXPECT(sizeof(r3::DAxis3D) == sizeof(::dj_axis3d));
    D_TEST_EXPECT(std::is_nothrow_move_constructible<r3::DMesh3D>::value);
    D_TEST_EXPECT(std::is_nothrow_move_constructible<r3::DStage3D>::value);
    D_TEST_EXPECT(!std::is_copy_constructible<r3::DStage3D>::value);

    return true;
}

/*
tests_stage3d_meshes
  Tests the following:
  - points are added, and make the way that is square to two
  - a solid is made, copied, moved and put with another
  - a solid of a program's own points and faces is one that can be drawn
*/
bool
tests_stage3d_meshes()
{
    const r3::DVec3D x(1.0,
                       0.0,
                       0.0);
    const r3::DVec3D y(0.0,
                       1.0,
                       0.0);
    const r3::DVec3D z = x.cross(y);

    D_TEST_EXPECT( (z.z == 1.0)       &&
                   (z.dot(x) == 0.0)  &&
                   ((2.0 * (x + y) - x).length() == std::sqrt(5.0)) );

    r3::DMesh3D box = r3::DMesh3D::box(r3::DVec3D(1.0,
                                                  1.0,
                                                  1.0));
    r3::DMesh3D                    copy(box);
    const std::vector<r3::DVec3D> four      = { r3::DVec3D(), x, y, z };
    const re_std::uint32_t        sides[12] =
        { 0u, 2u, 1u, 0u, 1u, 3u, 0u, 3u, 2u, 1u, 2u, 3u };
    const std::vector<re_std::uint32_t> faces(sides,
                                              sides + 12);
    const r3::DMesh3D own = r3::DMesh3D::of(four,
                                            faces);

    D_TEST_EXPECT( (box.sound())                &&
                   (copy.points != box.points)  &&
                   (copy.point_count == box.point_count) );
    copy.add(own);
    D_TEST_EXPECT( (own.sound())           &&
                   (own.face_count == 4u)  &&
                   (copy.face_count == (box.face_count + 4u)) );

    const float* const points = copy.points;
    r3::DMesh3D        moved(std::move(copy));

    D_TEST_EXPECT( (moved.points == points)  &&
                   (copy.points == nullptr)  &&
                   (!r3::DMesh3D().sound()) );
    D_TEST_EXPECT(std::fabs(box.normal(0u).length() - 1.0) < 1e-6);

    return true;
}

/*
tests_stage3d_painters
  Tests the following:
  - what is nearer is before what is farther by both, from either side
  - both leave what nothing is on clear, and draw a line about what is picked
  - the two put things in the same places: most pixels one paints the other
    paints
*/
bool
tests_stage3d_painters()
{
    const ::dj_stage3d_painter* const PAINTERS[2] =
        { nullptr, ::d_stage3d_painter_fine() };
    const r3::DVec3D                  ball(0.0,
                                           0.0,
                                           2.0);
    const r3::DVec3D                  box(0.0,
                                          0.0,
                                          -2.0);
    r2::DSurface2D drawn[2];

    for (std::size_t each = 0u; each < 2u; ++each)
    {
        r3::DStage3D front(PAINTERS[each]);
        r3::DStage3D back(PAINTERS[each]);

        internal::stage3d_set(front,
                              0.0,
                              true);
        internal::stage3d_set(back,
                              180.0,
                              false);

        r2::DSurface2D before(160u,
                              120u);
        r2::DSurface2D behind(160u,
                              120u);

        D_TEST_REQUIRE( (front.picture().draw(before)) &&
                        (back.picture().draw(behind)) );
        D_TEST_EXPECT(front.depth(ball) < front.depth(box));

        const ::dj_color_rgba_u8 red  = internal::stage3d_at(front,
                                                             before,
                                                             box);
        const ::dj_color_rgba_u8 blue = internal::stage3d_at(back,
                                                             behind,
                                                             ball);

        D_TEST_EXPECT( (red.r > (red.b + 60)) &&
                       (red.a == 255u) );
        D_TEST_EXPECT( (blue.b > (blue.r + 60)) &&
                       (blue.a == 255u) );
        D_TEST_EXPECT(::d_surface2d_pixel(&before,
                                          0u,
                                          0u).a == 0u);

        std::size_t black = 0u;

        for (std::size_t at = 0u; at < (160u * 120u); ++at)
        {
            const ::dj_color_rgba_u8 pixel = ::d_surface2d_pixel(&before,
                                                                 at % 160u,
                                                                 at / 160u);

            black += ( (pixel.a == 255u)  &&
                       (pixel.r < 12u)    &&
                       (pixel.g < 12u)    &&
                       (pixel.b < 12u) ) ? 1u : 0u;
        }

        D_TEST_EXPECT(black > 20u);
        drawn[each] = std::move(behind);
    }

    std::size_t one  = 0u;
    std::size_t both = 0u;

    for (std::size_t at = 0u; at < (160u * 120u); ++at)
    {
        const bool a = (::d_surface2d_pixel(&drawn[0],
                                            at % 160u,
                                            at / 160u).a > 200u);
        const bool b = (::d_surface2d_pixel(&drawn[1],
                                            at % 160u,
                                            at / 160u).a > 200u);

        one  += ( (a) ||
                  (b) ) ? 1u : 0u;
        both += ( (a) &&
                  (b) ) ? 1u : 0u;
    }

    D_TEST_EXPECT( (one > 1000u) &&
                   ((both * 100u) > (one * 95u)) );

    return true;
}

/*
tests_stage3d_light
  Tests the following:
  - a color is lit as light by both painters: a white wall and one that is
    nearly black, whose numbers are on the straight end of sRGB's curve, say
    that there is as much light on them
*/
bool
tests_stage3d_light()
{
    const ::dj_stage3d_painter* const PAINTERS[2] =
        { nullptr, ::d_stage3d_painter_fine() };

    for (const ::dj_stage3d_painter* each : PAINTERS)
    {
        const double white = internal::stage3d_lit(each,
                                                   0xFFFFFFu);
        const double black = internal::stage3d_lit(each,
                                                   0x0A0A0Au);

        // some of it, and not so much that it is cut
        D_TEST_EXPECT( (white > 0.3) &&
                       (white < 0.95) );

        // a tenth of what is nearly black is one of its ten steps
        D_TEST_EXPECT(std::fabs(white - black) < 0.08);
    }

    return true;
}

/*
tests_stage3d_alike
  Tests the following:
  - a ball, a ring about it and a box behind are in the same places by both,
    from eight sides: of what either paints, all but one part in fifty is
    painted by both
*/
bool
tests_stage3d_alike()
{
    for (int turn = -180; turn < 180; turn += 45)
    {
        r3::DMesh3D ring = r3::DMesh3D::ring(1.0,
                                             0.15);
        r3::DMesh3D box  = r3::DMesh3D::box(r3::DVec3D(1.0,
                                                       1.2,
                                                       0.4));
        const r2::DPoint2D size(320.0,
                                240.0);
        r3::DStage3DEye eye;
        r3::DStage3D    plain;
        r3::DStage3D      fine(::d_stage3d_painter_fine());
        r2::DSurface2D drawn[2];
        r3::DStage3D*  stages[2] = { &plain, &fine };
        std::size_t    either    = 0u;
        std::size_t    both      = 0u;

        ring.place(r3::DVec3D(25.0,
                              0.0,
                              0.0),
                   r3::DVec3D(0.0,
                              0.0,
                              0.0));
        box.place(r3::DVec3D(0.0,
                             0.0,
                             0.0),
                  r3::DVec3D(0.3,
                             0.0,
                             -1.6));
        eye.turn  = turn;
        eye.floor = false;

        for (std::size_t each = 0u; each < 2u; ++each)
        {
            stages[each]->add(r3::DMesh3D::ball(0.6),
                              internal::stage3d_hex(0x3388EEu));
            stages[each]->add(ring,
                              internal::stage3d_hex(0xEEAA33u));
            stages[each]->add(box,
                              internal::stage3d_hex(0x44AA66u));
            stages[each]->look(r3::DVec3D(-1.1,
                                          -0.6,
                                          -1.8),
                               r3::DVec3D(1.1,
                                          0.6,
                                          1.1),
                               eye,
                               size,
                               internal::stage3d_hex(0xFFFFFFu),
                               internal::stage3d_hex(0x000000u));
            drawn[each] = r2::DSurface2D(320u,
                                         240u);
            D_TEST_REQUIRE(stages[each]->picture().draw(drawn[each]));
        }

        for (std::size_t at = 0u; at < (320u * 240u); ++at)
        {
            const bool one   = (::d_surface2d_pixel(&drawn[0],
                                                    at % 320u,
                                                    at / 320u).a == 255u);
            const bool other = (::d_surface2d_pixel(&drawn[1],
                                                    at % 320u,
                                                    at / 320u).a == 255u);

            either += ( (one) ||
                        (other) ) ? 1u : 0u;
            both   += ( (one) &&
                        (other) ) ? 1u : 0u;
        }

        D_TEST_EXPECT( (either > 4000u) &&
                       ((both * 50u) > (either * 49u)) );
    }

    return true;
}

/*
tests_stage3d_kept
  Tests the following:
  - a stage is moved, and a picture of it draws after the stage is let go of
  - where a pointer finds a thing is about where it is drawn
*/
bool
tests_stage3d_kept()
{
    r2::DPicture2D picture;
    r2::DSurface2D out(160u,
                       120u);

    {
        r3::DStage3D first;

        internal::stage3d_set(first,
                              0.0,
                              false);

        r3::DStage3D  moved(std::move(first));
        r2::DPath2D path;
        ::dj_rect2d box = ::d_rect2d_none();

        D_TEST_EXPECT( (first.raw() == nullptr) &&
                       (moved.raw() != nullptr) );
        D_TEST_EXPECT(moved.outline(moved.raw()->parts[0].mesh,
                                    path,
                                    box));

        const r2::DPoint2D middle = moved.place(r3::DVec3D(0.0,
                                                           0.0,
                                                           2.0));

        D_TEST_EXPECT( (::d_rect2d_contains(box,
                                            middle.x,
                                            middle.y)) &&
                       (path.contains(middle.x,
                                      middle.y)) );
        picture = moved.picture();
    }

    D_TEST_EXPECT( (!picture.empty()) &&
                   (picture.draw(out)) );
    D_TEST_EXPECT(!r3::DStage3D().picture().empty());

    return true;
}

/*
tests_stage3d_land
  Tests the following:
  - numbers over a floor, their faces and their lines on a stage, and the axes
    about them in a scene
  - words along the axes are a program's own, and numbers by a scale
*/
bool
tests_stage3d_land()
{
    std::vector<double>      numbers;
    const ::dj_color_rgba_u8 white = internal::stage3d_hex(0xFFFFFFu);
    const r2::DLook2D              look(white);
    const std::vector<const char*> months = { "Jan", "Feb", "Mar" };
    const r2::DPoint2D             size(300.0,
                                        220.0);
    r3::DStage3DEye eye;
    r3::DStage3D    stage;
    r2::DScene2D    scene;
    r2::DLabels2D   labels;

    for (int at = 0; at < 60; ++at)
    {
        numbers.push_back(static_cast<double>((at * 7) % 50));
    }

    const r3::DHeights3D land(numbers,
                              10u);

    D_TEST_EXPECT( (land.rows == 6u)    &&
                   (land.most == 49.0)  &&
                   (land.place(0u,
                               0u,
                               0.0).y == land.low.y) );
    stage.add(land.faces(),
              white);
    stage.add(land.lines(),
              r3::DStage3DSurface::flat(look.palette.ink));
    eye.edge = 40.0;
    stage.look(land.low,
               land.high,
               eye,
               size,
               white,
               look.palette.ink);

    const r3::DAxis3D along  = r3::DAxis3D::names(months);
    const r3::DAxis3D up     = r3::DAxis3D::numbers(land.scale,
                                                    "Height");
    const r3::DAxis3D nearer = r3::DAxis3D::names(months,
                                                  "Month");
    const r3::DAxes3D axes   = { { along, up, nearer } };

    scene.shows(r2::DPoint2D(),
                size);
    r3::axes3d_draw(scene,
                    axes,
                    look,
                    stage,
                    r2::DPoint2D(),
                    land.low,
                    land.high,
                    labels);
    scene.picture(r2::DPoint2D(),
                  size,
                  stage.picture());
    D_TEST_EXPECT( (axes[0].written(1u) == "Feb") &&
                   (axes[1].written(1u) == "10") );
    D_TEST_EXPECT( (scene.finish()) &&
                   (labels.count > 6u) );
    D_TEST_EXPECT(r2::to_surface(scene).width == 300u);

    return true;
}

/*
tests_stage3d_plot
  Tests the following:
  - a landscape and dots stand on a stage as C puts them there, with their
    title, keys and axes
  - what is farther comes first
  - a plot can be given away with the words it has
*/
bool
tests_stage3d_plot()
{
    std::vector<double>      numbers;
    const ::dj_color_rgba_u8 white = internal::stage3d_hex(0xFFFFFFu);
    const r2::DLook2D                look(white);
    const std::vector<const char*> months = { "Jan", "Feb", "Mar" };
    std::vector< ::dj_key2d>         keys(1u);
    std::vector< ::dj_dots3d_dot> dots;
    r3::DStage3D                  stage;
    r3::DStage3D                  cloud;
    r2::DScene2D                  scene;

    for (int at = 0; at < 12; ++at)
    {
        numbers.push_back(static_cast<double>((at * 7) % 10));
    }

    keys[0].label = "Rain";
    keys[0].paint = look.hue(0u);
    keys[0].mark  = ::D_KEY2D_BOX;

    const r3::DHeights3D land(numbers,
                              3u);
    r3::DPlot3D          first(look,
                               ::d_rect2d_make(20.0,
                                               20.0,
                                               600.0,
                                               400.0));

    first.called("Rainfall",
                 "by month");
    first.axis(0u,
               r3::DAxis3D::names(months));
    first.axis(1u,
               r3::DAxis3D::numbers(land.scale));
    first.between(land.low,
                  land.high).head(scene,
                                  keys);
    D_TEST_EXPECT( (first.room.y0 > 60.0)      &&
                   (land.stand(stage,
                               look.palette))  &&
                   (stage.raw()->count == 2u) );
    first.look_at(stage).frame(scene,
                               stage);

    r3::DPlot3D plot(std::move(first));

    D_TEST_EXPECT( (first.words.count == 0u) &&
                   (plot.words.count > 5u) );
    D_TEST_EXPECT(plot.show(scene,
                            stage));
    D_TEST_EXPECT( (plot.place(stage,
                               land.low).x > plot.room.x0) &&
                   (scene.finish()) );
    D_TEST_EXPECT(!plot.word(scene,
                             r2::DPoint2D(300.0,
                                          5000.0),
                             "far away"));

    const std::vector<re_std::uint32_t> places = land.order(stage);

    D_TEST_REQUIRE(places.size() == 12u);

    double before = HUGE_VAL;

    for (std::size_t at = 0u; at < places.size(); ++at)
    {
        const double depth = ::d_stage3d_depth(stage.raw(),
                                               land.place(places[at] % 3u,
                                                          places[at] / 3u,
                                                          numbers[places[at]]));

        D_TEST_EXPECT(depth <= before);
        before = depth;
    }

    // dots
    r3::DPlot3D space(look,
                      ::d_rect2d_make(0.0,
                                      0.0,
                                      400.0,
                                      300.0));

    space.axis(0u,
               r3::DAxis3D::over(0.0,
                                 4.0,
                                 5u,
                                 true));
    space.axis(1u,
               r3::DAxis3D::over(0.0,
                                 9.0,
                                 5u,
                                 false,
                                 true));
    dots.push_back(r3::DDots3DDot(r3::DVec3D(0.0,
                                             0.0,
                                             0.0)).weigh(1.0));
    dots.push_back(r3::DDots3DDot(r3::DVec3D(4.0,
                                             9.0,
                                             1.0),
                                  1u).weigh(8.0).pick());
    r3::dots3d_lay(space,
                   dots,
                   true);
    D_TEST_EXPECT( (dots[1].at.x == space.high.x)  &&
                   (dots[1].at.y == space.high.y)  &&
                   (std::fabs(dots[1].radius - (2.0 * dots[0].radius)) <
                    1e-12) );
    D_TEST_EXPECT( (r3::dots3d_stand(cloud,
                                     space,
                                     dots))    &&
                   (cloud.raw()->count == 4u)  &&
                   (cloud.raw()->parts[2].picked) );
    space.look_at(cloud);

    const std::vector<re_std::uint32_t> order  = r3::dots3d_order(cloud,
                                                                  dots);
    const std::vector<re_std::uint32_t> points =
        cloud.order(std::vector< ::dj_vec3d>(1u,
                                             space.low));

    D_TEST_EXPECT( (order.size() == 2u)  &&
                   (order[0] == 0u)      &&
                   (points.size() == 1u) );
    D_TEST_EXPECT(r3::dots3d_reach(space,
                                   cloud,
                                   dots[1]) > r3::dots3d_reach(space,
                                                               cloud,
                                                               dots[0]));

    return true;
}

/*
tests_stage3d_lens
  Tests the following:
  - every corner is in the picture, and what is looked at in its middle
*/
bool
tests_stage3d_lens()
{
    const r3::DVec3D   low(-1.0,
                           0.0,
                           -2.0);
    const r3::DVec3D   high(3.0,
                            1.0,
                            1.0);
    const r2::DPoint2D size(640.0,
                            440.0);
    const r3::DLens3D lens   = r3::DLens3D::framing(low,
                                                    high,
                                                    0.6,
                                                    0.4,
                                                    0.6,
                                                    size,
                                                    20.0);
    const r3::DVec3D  corner = lens.project(high,
                                            size);
    const r3::DVec3D  middle = lens.project(lens.target,
                                            size);

    D_TEST_EXPECT( (corner.x > 19.9)   &&
                   (corner.x < 620.1)  &&
                   (corner.y > 19.9)   &&
                   (corner.y < 420.1) );
    D_TEST_EXPECT( (std::fabs(middle.x - 320.0) < 1e-6) &&
                   (std::fabs(middle.y - 220.0) < 1e-6) );

    return true;
}

NS_END  // testing
NS_END  // djinterp
