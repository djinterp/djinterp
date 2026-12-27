/*******************************************************************************
* djinterp [render]                                           render2d_tests.cpp
*
* The C++ 2D suite's tests: what the faces of render2d.hpp add to the C ones,
* their life and their shorthand.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/djinterp/modules/render/cpp/render2d_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/
#include "./render2d_tests.hpp"  // corresponding header

// djinterp
#include "../../../../../inc/djinterp/modules/render/cpp/render2d.hpp"  // tested
// std
#include <cmath>        // std::fabs
#include <cstring>      // std::memcmp
#include <string>       // std::string
#include <type_traits>  // std::is_nothrow_move_constructible
#include <utility>      // std::move
#include <vector>       // std::vector


namespace r2 = ::djinterp::render2d;

NS_DJINTERP
NS_TESTING

NS_INTERNAL

    // DRender2DGone
    //   struct: whether a type is given up without its memory being copied.
    template<typename Type>
    struct DRender2DGone
    {
        static const bool value =
            ( (std::is_nothrow_move_constructible<Type>::value) &&
              (std::is_nothrow_move_assignable<Type>::value) );
    };

    /**
     * @brief Whether two surfaces have the same pixels.
     *
     * @param[in] _a  one surface.
     * @param[in] _b  the other.
     * @return `true` if so.
     */
    static inline
    bool
    render2d_same(
        const ::dj_surface2d& _a,
        const ::dj_surface2d& _b
    )
    {
        return ( (_a.width == _b.width)    &&
                 (_a.height == _b.height)  &&
                 (_a.stride == _b.stride)  &&
                 (std::memcmp(_a.pixels,
                              _b.pixels,
                              _a.stride * _a.height) == 0) );
    }

NS_END  // internal

/*
tests_render2d_types
  Tests the following:
  - each face is as large as its C struct, and is one
  - those that own memory are given up without copying it
*/
bool
tests_render2d_types()
{
    D_TEST_EXPECT(sizeof(r2::DAffine2D) == sizeof(::dj_affine2d));
    D_TEST_EXPECT(sizeof(r2::DStroke2D) == sizeof(::dj_path2d_stroke));
    D_TEST_EXPECT(sizeof(r2::DPath2D) == sizeof(::dj_path2d));
    D_TEST_EXPECT(sizeof(r2::DSurface2D) == sizeof(::dj_surface2d));
    D_TEST_EXPECT(sizeof(r2::DMask2D) == sizeof(::dj_mask2d));
    D_TEST_EXPECT(sizeof(r2::DPaint2D) == sizeof(::dj_paint2d));
    D_TEST_EXPECT(sizeof(r2::DFont2D) == sizeof(::dj_font2d));
    D_TEST_EXPECT(sizeof(r2::DRaster2D) == sizeof(::dj_raster2d));
    D_TEST_EXPECT(internal::DRender2DGone<r2::DPath2D>::value);
    D_TEST_EXPECT(internal::DRender2DGone<r2::DSurface2D>::value);
    D_TEST_EXPECT(internal::DRender2DGone<r2::DMask2D>::value);
    D_TEST_EXPECT(!std::is_copy_constructible<r2::DRaster2D>::value);

    return true;
}

/*
tests_render2d_affine
  Tests the following:
  - a product does its right side first
  - one times its inverse changes nothing, and one that flattens has none
  - a box goes where its corners do
*/
bool
tests_render2d_affine()
{
    const r2::DAffine2D by =
        r2::DAffine2D::translate(40.0,
                                 20.0) * r2::DAffine2D::scale(2.0,
                                                              3.0);
    const ::dj_point2d  at = by.apply(1.0,
                                      1.0);
    r2::DAffine2D       back;

    D_TEST_EXPECT((at.x == 42.0) && (at.y == 23.0));
    D_TEST_REQUIRE(by.invert(back));

    const ::dj_point2d home = (back * by).apply(7.0,
                                                9.0);

    D_TEST_EXPECT((std::fabs(home.x - 7.0) < 1e-12) &&
                  (std::fabs(home.y - 9.0) < 1e-12));
    D_TEST_EXPECT(!r2::DAffine2D::scale(1.0,
                                        0.0).invert(back));
    D_TEST_EXPECT(back.a == 1.0);

    const ::dj_rect2d box = by.apply(::d_rect2d_make(0.0,
                                                     0.0,
                                                     1.0,
                                                     1.0));

    D_TEST_EXPECT((box.x0 == 40.0) && (box.y1 == 23.0));
    D_TEST_EXPECT(std::fabs(r2::DAffine2D::rotate(1.0).scale_of() - 1.0) <
                  1e-12);

    return true;
}

/*
tests_render2d_paths
  Tests the following:
  - a path is drawn in one expression, and begins empty
  - a copy is another path, a move leaves an empty one that can be drawn in
  - assigning takes a copy or the path itself, to itself too; and an exchange
    exchanges
  - a copy of a lost path is lost, and one cleared is found
*/
bool
tests_render2d_paths()
{
    r2::DPath2D box =
        r2::DPath2D().move_to(0.0,
                              0.0).line_to(10.0,
                                           0.0).line_to(10.0,
                                                        10.0).close();
    r2::DPath2D copy(box);

    D_TEST_EXPECT(r2::DPath2D().empty());
    D_TEST_EXPECT(box.svg() == "M0 0L10 0L10 10Z");
    copy.line_to(5.0,
                 5.0);
    D_TEST_EXPECT(box.svg() == "M0 0L10 0L10 10Z");
    D_TEST_EXPECT(copy.svg() == "M0 0L10 0L10 10ZM0 0L5 5");

    const ::dj_point2d* points = box.points;
    r2::DPath2D moved(std::move(box));

    D_TEST_EXPECT(moved.points == points);
    D_TEST_EXPECT(box.empty());
    box.circle(0.0,
               0.0,
               1.0);
    D_TEST_EXPECT(!box.empty());
    box = moved;
    D_TEST_EXPECT(box.svg() == moved.svg());

    r2::DPath2D& itself = box;

    box = itself;
    D_TEST_EXPECT(box.svg() == moved.svg());
    box = std::move(copy);
    swap(box,
         moved);
    D_TEST_EXPECT(moved.svg() == "M0 0L10 0L10 10ZM0 0L5 5");
    D_TEST_EXPECT(box.points == points);

    // as if memory had run out while it was drawn
    box.lost = true;

    r2::DPath2D worse(box);

    D_TEST_EXPECT(!worse.whole());
    D_TEST_EXPECT(worse.clear().whole());

    const double                     radii[4] = { 1.0, 2.0, 3.0, 4.0 };
    const std::vector< ::dj_point2d> corners =
        { { 0.0, 0.0 }, { 4.0, 0.0 }, { 4.0, 3.0 } };
    const ::dj_rect2d                frame    = ::d_rect2d_make(0.0,
                                                                0.0,
                                                                20.0,
                                                                10.0);

    D_TEST_EXPECT(r2::DPath2D().polyline(corners,
                                         true).length() == 12.0);
    D_TEST_EXPECT(!r2::DPath2D().round_rect(frame,
                                            radii).contains(0.1,
                                                            9.9));
    D_TEST_EXPECT(r2::DPath2D().round_rect(frame,
                                           1.0).contains(0.5,
                                                         9.5));
    D_TEST_EXPECT(r2::DPath2D().path(moved,
                                     r2::DAffine2D::translate(1.0,
                                                              0.0)).bounds().x0 == 1.0);

    return true;
}

/*
tests_render2d_data
  Tests the following:
  - data is read and written, to no decimals and to many
  - data with an error is refused
  - lengths, places, dashes and outlines are the C face's
*/
bool
tests_render2d_data()
{
    r2::DPath2D  wave;
    ::dj_point2d at    = { 0.0, 0.0 };
    double       angle = 0.0;

    D_TEST_REQUIRE(wave.read_svg("M0 0Q15 0 15 15T30 30"));
    D_TEST_EXPECT(wave.svg(0) == "M0 0C10 0 15 5 15 15C15 25 20 30 30 30");
    D_TEST_EXPECT(r2::DPath2D().svg() == "");
    D_TEST_EXPECT(r2::DPath2D().move_to(1.0 / 3.0,
                                        0.0).svg(5) == "M0.33333 0");
    D_TEST_EXPECT(wave.length(0.01) == ::d_path2d_length(&wave,
                                                         0.01));
    D_TEST_EXPECT(wave.point_at(wave.length() / 2.0,
                                at,
                                &angle));
    D_TEST_EXPECT((std::fabs(at.x - 15.0) < 0.1) &&
                  (std::fabs(at.y - 15.0) < 0.1));
    D_TEST_EXPECT(!r2::DPath2D().point_at(1.0,
                                          at));

    const double      dashes[2] = { 3.0, 2.0 };
    const r2::DPath2D line      = r2::DPath2D().move_to(0.0,
                                                        0.0).line_to(10.0,
                                                                     0.0);

    D_TEST_EXPECT(line.dash(r2::DStroke2D().dash(dashes,
                                                 2u)).svg() ==
                  "M0 0L3 0M5 0L8 0");
    D_TEST_EXPECT(line.outline(r2::DStroke2D(4.0,
                                             D_PATH2D_CAP_SQUARE)).contains(
                                                                       -1.9,
                                                                       1.9));
    D_TEST_EXPECT(line.flatten().svg() == line.svg());
    D_TEST_EXPECT(line.distance(5.0,
                                3.0) == 3.0);
    D_TEST_EXPECT(!r2::DPath2D().read_svg("M0 0L"));

    return true;
}

/*
tests_render2d_surfaces
  Tests the following:
  - a surface begins clear, and one of no pixels is empty
  - a copy has pixels of its own; a move takes them
  - an image made of one has its colours whole, and a surface made of that is
    the surface again
*/
bool
tests_render2d_surfaces()
{
    r2::DSurface2D page(9u,
                        7u);

    D_TEST_EXPECT(r2::DSurface2D().empty());
    D_TEST_REQUIRE(!page.empty());
    D_TEST_EXPECT(page.pixel(3u,
                             3u).a == 0u);
    page.clear(::d_paint2d_color(200u,
                                 100u,
                                 50u,
                                 128u));

    r2::DSurface2D copy(page);

    D_TEST_EXPECT(internal::render2d_same(copy,
                                          page));
    D_TEST_EXPECT(copy.pixels != page.pixels);
    copy.clear(::d_paint2d_white());
    D_TEST_EXPECT(page.pixel(0u,
                             0u).a == 128u);
    copy = page;
    D_TEST_EXPECT(internal::render2d_same(copy,
                                          page));

    const re_std::uint8_t* pixels = copy.pixels;
    const r2::DSurface2D moved(std::move(copy));

    D_TEST_EXPECT(moved.pixels == pixels);
    D_TEST_EXPECT(copy.empty());

    const render3d::DImage image = page.image();

    D_TEST_EXPECT(image.m_pixels.size() == 252u);
    D_TEST_EXPECT(image.m_pixels[3] == 128u);
    D_TEST_EXPECT(internal::render2d_same(r2::DSurface2D(image),
                                          page));
    D_TEST_EXPECT(r2::DSurface2D(render3d::DImage()).empty());

    return true;
}

/*
tests_render2d_masks
  Tests the following:
  - what a path covers, with a margin, blurred and painted, is a shadow
  - a copy has cover of its own; what two cover is what both do
*/
bool
tests_render2d_masks()
{
    r2::DSurface2D page(40u,
                        40u);
    r2::DRaster2D raster(page);
    r2::DMask2D shape = raster.cover(r2::DPath2D().rect(::d_rect2d_make(10.0,
                                                                        10.0,
                                                                        20.0,
                                                                        20.0)),
                                     6u);

    D_TEST_REQUIRE(!shape.empty());
    D_TEST_EXPECT(shape.width == 32u);

    r2::DMask2D copy(shape);

    D_TEST_REQUIRE(shape.blur(2.0));
    D_TEST_EXPECT(copy.cover[(16u * 32u) + 5u] == 0u);
    D_TEST_EXPECT(shape.cover[(16u * 32u) + 5u] > 60u);
    copy.meet(r2::DMask2D(0,
                          0,
                          40u,
                          40u));
    D_TEST_EXPECT(copy.cover[(16u * 32u) + 16u] == 0u);
    raster.paint(shape,
                 ::d_paint2d_color(0u,
                                   0u,
                                   0u,
                                   128u),
                 2,
                 3);
    D_TEST_EXPECT(page.pixel(22u,
                             23u).a == 128u);
    D_TEST_EXPECT((page.pixel(11u,
                              23u).a > 20u) && (page.pixel(11u,
                                                           23u).a < 70u));
    D_TEST_EXPECT(r2::DMask2D().empty());

    return true;
}

/*
tests_render2d_drawing
  Tests the following:
  - a page with a gradient, a clip, a stroke and letters is the page the C
    face draws, byte for byte
  - a paint placed goes with the shape it is in
*/
bool
tests_render2d_drawing()
{
    const ::dj_paint2d_stop stops[2] =
        { { 0.0, { 30u, 60u, 200u, 255u } },
          { 1.0, { 250u, 240u, 90u, 255u } } };
    const ::dj_point2d      top      = { 0.0, 0.0 };
    const ::dj_point2d      end      = { 0.0, 80.0 };
    const r2::DAffine2D     by       =
        r2::DAffine2D::translate(10.0,
                                 5.0) * r2::DAffine2D::rotate(0.2);
    const r2::DPath2D       blob     =
        r2::DPath2D().circle(40.0,
                             30.0,
                             25.0).rect(::d_rect2d_make(20.0,
                                                        10.0,
                                                        60.0,
                                                        30.0));
    const r2::DPaint2D      sky      = r2::DPaint2D::linear(top,
                                                            end,
                                                            stops);
    const r2::DStroke2D pen(3.0,
                            D_PATH2D_CAP_ROUND,
                            D_PATH2D_JOIN_ROUND);
    const ::dj_rect2d box = ::d_rect2d_make(5.0,
                                            5.0,
                                            70.0,
                                            60.0);
    const r2::DFont2D font;
    r2::DSurface2D page(100u,
                        80u);
    r2::DSurface2D plain(100u,
                         80u);
    r2::DRaster2D raster(page);
    ::dj_raster2d c;  // filled before it is read

    page.clear(::d_paint2d_white());
    raster.clip(box).fill(blob,
                          sky,
                          by,
                          D_PATH2D_EVENODD,
                          0.7).unclip();
    raster.stroke(blob,
                  pen,
                  ::d_paint2d_color(10u,
                                    20u,
                                    30u,
                                    200u),
                  by);
    raster.text(font,
                "Faces",
                14.0,
                8.0,
                70.0,
                ::d_paint2d_color(0u,
                                  0u,
                                  0u,
                                  255u));
    D_TEST_EXPECT(raster.whole());

    const ::dj_paint2d ink     = ::d_paint2d_solid(::d_paint2d_color(10u,
                                                                     20u,
                                                                     30u,
                                                                     200u));
    const ::dj_paint2d black   = ::d_paint2d_solid(::d_paint2d_color(0u,
                                                                     0u,
                                                                     0u,
                                                                     255u));
    const r2::DPath2D  letters = font.text("Faces",
                                           14.0,
                                           8.0,
                                           70.0);

    ::d_surface2d_clear(&plain,
                        ::d_paint2d_white());
    ::d_raster2d_init(&c,
                      &plain);
    ::d_raster2d_clip(&c,
                      &box,
                      nullptr);
    ::d_raster2d_fill(&c,
                      &blob,
                      &by,
                      D_PATH2D_EVENODD,
                      &sky,
                      0.7);
    ::d_raster2d_clip(&c,
                      nullptr,
                      nullptr);
    ::d_raster2d_stroke(&c,
                        &blob,
                        &by,
                        &pen,
                        &ink,
                        1.0);
    ::d_raster2d_fill(&c,
                      &letters,
                      nullptr,
                      D_PATH2D_NONZERO,
                      &black,
                      1.0);
    ::d_raster2d_release(&c);
    D_TEST_EXPECT(internal::render2d_same(page,
                                          plain));

    // one surface on another, whole and as a paint moved 30 to the right
    r2::DSurface2D wall(100u,
                        80u);
    r2::DRaster2D on_wall(wall);

    on_wall.draw(page);
    D_TEST_EXPECT(internal::render2d_same(wall,
                                          page));
    on_wall.fill(
        r2::DPath2D().rect(::d_rect2d_make(0.0,
                                           0.0,
                                           100.0,
                                           80.0)),
        r2::DPaint2D::picture(page,
                              r2::DAffine2D()).placed(r2::DAffine2D::translate(
                                                                         30.0,
                                                                         0.0)));
    D_TEST_EXPECT(wall.pixel(75u,
                             35u).r == page.pixel(45u,
                                                  35u).r);

    return true;
}

/*
tests_render2d_letters
  Tests the following:
  - a line is as wide as the C face says, and its path is the C face's
  - bytes that are no font give their reason
*/
bool
tests_render2d_letters()
{
    const r2::DFont2D font;
    const std::string line = "Wavy";
    r2::DPath2D       letters;

    D_TEST_EXPECT(font.weight == D_FONT2D_REGULAR);
    D_TEST_EXPECT(font.width(line,
                             12.0) == ::d_font2d_text_width(&font,
                                                            line.data(),
                                                            line.size(),
                                                            12.0));
    (void)::d_font2d_add_text(&font,
                              line.data(),
                              line.size(),
                              12.0,
                              3.0,
                              4.0,
                              &letters);
    D_TEST_EXPECT(font.text(line,
                            12.0,
                            3.0,
                            4.0).svg(6) == letters.svg(6));
    D_TEST_EXPECT((font.has(U'e')) &&
                  (!font.has(static_cast<char32_t>(0x4E00))));
    D_TEST_EXPECT(font.advance(U'W') > font.advance(U'i'));
    D_TEST_EXPECT(font.kern(U'x',
                            U'x') == 0.0);

    const re_std::uint8_t     bytes[4] = { 1u, 2u, 3u, 4u };
    const r2::DFont2D::result none     = r2::DFont2D::truetype(bytes,
                                                               sizeof(bytes));

    D_TEST_REQUIRE(!none.has_value());
    D_TEST_EXPECT(none.error() == D_FONT2D_NOT_A_FONT);

    return true;
}

/*
tests_render2d_files
  Tests the following:
  - a picture's bytes are what the C face gives a sink
  - a surface of no pixels has none
*/
bool
tests_render2d_files()
{
    r2::DSurface2D page(31u,
                        17u);
    std::vector<re_std::uint8_t> bytes(4096u);
    ::dj_pack_buffer_sink buffer;  // filled before it is read

    page.clear(::d_paint2d_color(9u,
                                 8u,
                                 7u,
                                 255u));
    r2::DRaster2D(page).fill(r2::DPath2D().circle(15.0,
                                                  8.0,
                                                  7.0),
                             ::d_paint2d_white());

    const std::vector<re_std::uint8_t> file = r2::png(page,
                                                      2.0);

    ::d_pack_buffer_sink_init(&buffer,
                              bytes.data(),
                              bytes.size());
    D_TEST_REQUIRE(::d_png_write(&page,
                                 2.0,
                                 ::d_pack_sink_from_buffer(&buffer)));
    bytes.resize(buffer.written);
    D_TEST_EXPECT(bytes == file);
    D_TEST_EXPECT(r2::png(r2::DSurface2D()).empty());

    return true;
}

NS_END  // testing
NS_END  // djinterp
