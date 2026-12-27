/*******************************************************************************
* djinterp [render]                                            scene2d_tests.cpp
*
* The tests of the scenes' C++ suite, one after another.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/djinterp/modules/render/cpp/scene2d_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "./scene2d_tests.hpp"  // corresponding header

// djinterp
#include "../../../../../inc/djinterp/modules/render/cpp/render2d.hpp"  // tested
// re_std
#include "../../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t
// std
#include <cmath>        // std::fabs
#include <cstddef>      // std::size_t
#include <cstring>      // std::memcmp
#include <string>       // std::string
#include <type_traits>  // std::is_nothrow_move_constructible
#include <utility>      // std::move
#include <vector>       // std::vector


namespace r2 = ::djinterp::render2d;

NS_DJINTERP
NS_TESTING
NS_INTERNAL

    // DScene2DWord struct: a name of a program's own: a word, whose number is
    // how many letters it has.
    struct DScene2DWord
    {
        std::string text;
    };

NS_END  // internal
NS_END  // testing
NS_END  // djinterp

NS_DJINTERP
namespace render2d
{

    // DScene2DNames
    //   trait: a word as a number, and back as so many question marks.
    template<>
    struct DScene2DNames<testing::internal::DScene2DWord>
    {
        static
        re_std::uint32_t
        number(
            const testing::internal::DScene2DWord& _name
        ) noexcept
        {
            return static_cast<re_std::uint32_t>(_name.text.size());
        }

        static
        testing::internal::DScene2DWord
        name(
            re_std::uint32_t _number
        ) noexcept
        {
            return testing::internal::DScene2DWord{ std::string(_number,
                                                                '?') };
        }
    };

}   // namespace render2d
NS_END  // djinterp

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
    scene2d_hex(
        re_std::uint32_t _rgb
    )
    {
        return ::d_color_rgba_u8_from_rgb_hex(_rgb);
    }

    /**
     * @brief A scene with a group in a group, a word and a picture.
     *
     * @param[out] _scene  the scene, finished.
     * @return `true` if it is whole.
     */
    static inline
    bool
    scene2d_small(
        r2::DScene2D& _scene
    )
    {
        _scene.title("small")
              .shows({ 0.0, 0.0 }, { 120.0, 80.0 })
              .background(scene2d_hex(0xFFFFFFu));
        _scene.rect({ 10.0, 10.0 }, { 40.0, 20.0 }, 4.0)
              .fill(scene2d_hex(0x204080u))
              .ref(1u)
              .role(9u)
              .hit();
        {
            const auto outer = _scene.group(2u, { 60.0, 10.0 })
                                     .opacity(0.5)
                                     .clip({ 50.0, 50.0 });

            _scene.circle({ 10.0, 10.0 }, 8.0)
                  .fill(scene2d_hex(0xC03020u))
                  .line(scene2d_hex(0x000000u),
                        1.5)
                  .ref(3u)
                  .role(9u);
            {
                const ::dj_affine2d twice = ::d_affine2d_make_scale(2.0,
                                                                    2.0);
                const auto          inner =
                    _scene.group(4u, { 10.0, 20.0 }).turned(twice);

                _scene.text({ 0.0, 8.0 }, "word", 8.0, 700)
                      .fill(scene2d_hex(0x000000u))
                      .ref(5u);
            }
        }

        const r2::DScene2DStroke wide = r2::DScene2DStroke::round(
            scene2d_hex(0x208040u),
            3.0);

        _scene.segment({ 0.0, 70.0 }, { 120.0, 70.0 })
              .line(wide)
              .dash({ 6.0, 4.0 })
              .ref(6u);

        return _scene.finish();
    }

NS_END  // internal

/*
tests_scene2d_types
  Tests the following:
  - each face is as large as its C struct, and is one
  - those that own memory are moved without copying it
*/
bool
tests_scene2d_types()
{
    D_TEST_EXPECT(sizeof(r2::DPoint2D) == sizeof(::dj_point2d));
    D_TEST_EXPECT(sizeof(r2::DScene2D) == sizeof(::dj_scene2d));
    D_TEST_EXPECT(sizeof(r2::DCells2D) == sizeof(::dj_cells2d));
    D_TEST_EXPECT(sizeof(r2::DPicture2D) == sizeof(::dj_picture2d));
    D_TEST_EXPECT(sizeof(r2::DLabels2D) == sizeof(::dj_labels2d));
    D_TEST_EXPECT(sizeof(r2::DAxes2D) == sizeof(::dj_axes2d));
    D_TEST_EXPECT(std::is_nothrow_move_constructible<r2::DScene2D>::value);
    D_TEST_EXPECT(std::is_nothrow_move_constructible<r2::DCells2D>::value);
    D_TEST_EXPECT(std::is_nothrow_move_constructible<r2::DPicture2D>::value);
    D_TEST_EXPECT(!std::is_copy_constructible<r2::DLabels2D>::value);

    return true;
}

/*
tests_scene2d_points
  Tests the following:
  - they are added, taken from each other and made longer
  - a point is made of any pair of numbers, where that is said
*/
bool
tests_scene2d_points()
{
    const double pair[2] = { 3.0, 4.0 };
    const r2::DPoint2D a(pair);
    r2::DPoint2D b = a + r2::DPoint2D(1.0,
                                      -1.0);

    D_TEST_EXPECT( (a.length() == 5.0)       &&
                   (b == r2::DPoint2D(4.0,
                                      3.0))  &&
                   (a != b) );
    b -= a;
    D_TEST_EXPECT( (b[0] == 1.0) &&
                   (b[1] == -1.0) );
    b *= 4.0;
    b /= 2.0;
    D_TEST_EXPECT( (b == r2::DPoint2D(2.0,
                                      -2.0)) &&
                   (-b == r2::DPoint2D(-2.0,
                                       2.0)) );
    D_TEST_EXPECT( ((2.0 * a) == (a * 2.0))          &&
                   ((a / 2.0) == r2::DPoint2D(1.5,
                                              2.0))  &&
                   (a.dot(b) == -2.0) );
    D_TEST_EXPECT(std::fabs(a.unit().length() - 1.0) < 1e-12);

    return true;
}

/*
tests_scene2d_made
  Tests the following:
  - groups end where what holds them does, and what is said of an item stays on
    it
  - a scene is read from its first item to its last, each with where it is and
    how clear
  - one item is read alone, and what is outside it is not come to
*/
bool
tests_scene2d_made()
{
    r2::DScene2D scene;
    std::string  order;

    D_TEST_REQUIRE(internal::scene2d_small(scene));
    D_TEST_EXPECT( (scene.title() == "small")  &&
                   (scene.whole())             &&
                   (scene.count(9u) == 2u) );
    D_TEST_EXPECT( (scene.size() == r2::DPoint2D(120.0,
                                                 80.0)) &&
                   (scene.origin() == r2::DPoint2D()) );

    for (const r2::DScene2DStep& step : scene)
    {
        order += (step.leaves) ? "/" : "";
        order += static_cast<char>('0' + step.item().ref());

        if (step.item().shape() == r2::DScene2DShape::text)
        {
            D_TEST_EXPECT(scene.text_of(step.item()) == "word");
            const r2::DPoint2D here = step.transform().apply(r2::DPoint2D(1.0,
                                                                          1.0));

            D_TEST_EXPECT( (step.opacity == 0.5) &&
                           (here == r2::DPoint2D(72.0,
                                                 32.0)) );
        }
    }

    D_TEST_EXPECT(order == "12345/4/26");
    order.clear();

    for (const r2::DScene2DStep& step : r2::DScene2DWalk(scene,
                                                         *scene.find(4u)))
    {
        order += static_cast<char>('0' + step.item().ref());
    }

    D_TEST_EXPECT(order == "454");
    D_TEST_EXPECT(scene.hit({ 20.0, 20.0 }) == scene.find(1u));
    D_TEST_EXPECT( (scene.hit({ 70.0, 20.0 }) == nullptr) &&
                   (scene.find(8u) == nullptr) );

    const r2::DAffine2D around = scene.space_of(*scene.find(5u));

    D_TEST_EXPECT(around.apply(r2::DPoint2D(1.0,
                                            1.0)) == r2::DPoint2D(72.0,
                                                                  32.0));

    return true;
}

/*
tests_scene2d_owned
  Tests the following:
  - a copy has everything of its own
  - what is moved from is empty, and what is emptied may be made again
*/
bool
tests_scene2d_owned()
{
    r2::DScene2D scene;

    D_TEST_REQUIRE(internal::scene2d_small(scene));

    const std::size_t count = scene.item_count();
    r2::DScene2D                 copy(scene);
    const ::dj_scene2d_item* const items = copy.items;

    D_TEST_EXPECT( (copy.items != scene.items) &&
                   (copy.item_count() == count) );
    scene.clear();
    D_TEST_EXPECT( (scene.item_count() == 0u) &&
                   (copy.find(5u) != nullptr) );

    r2::DScene2D moved(std::move(copy));

    D_TEST_EXPECT( (moved.items == items) &&
                   (moved.item_count() == count) );
    scene = moved;
    D_TEST_EXPECT( (scene.item_count() == count) &&
                   (scene.items != moved.items) );
    scene.swap(moved);
    D_TEST_EXPECT(scene.items == items);

    return true;
}

/*
tests_scene2d_named
  Tests the following:
  - items are called by what a program calls things, once it says how that is a
    number
  - what is written asks the program for them again
*/
bool
tests_scene2d_named()
{
    typedef internal::DScene2DWord                          word_type;
    typedef r2::DBasicScene2D<r2::DScene2DHolder, word_type> words_type;

    words_type                     scene;
    r2::DScene2DSvgOptions         options;
    const std::vector<std::string> names = { "", "a", "ab", "abc" };
    const auto                     called = [&names](re_std::uint32_t _number)
    {
        return (_number < names.size()) ? names[_number].c_str() : nullptr;
    };

    scene.shows({ 0.0, 0.0 }, { 10.0, 10.0 });
    scene.rect({ 0.0, 0.0 }, { 5.0, 5.0 })
         .fill(internal::scene2d_hex(0x102030u), word_type{ "xx" })
         .ref(word_type{ "xyz" });
    D_TEST_EXPECT(scene.finish());
    D_TEST_EXPECT( (scene.find(word_type{ "123" }) == &scene.at(1u)) &&
                   (scene.at(1u).ref().text == "???") );
    options.themable = true;
    options.named_by(called);

    const std::string text = r2::svg(scene,
                                     options);

    D_TEST_EXPECT(text.find("data-ref=\"abc\"") != std::string::npos);
    D_TEST_EXPECT(text.find("var(--ab, #102030)") != std::string::npos);

    return true;
}

/*
tests_scene2d_drawn
  Tests the following:
  - pixels, a file and a document are those C makes, and none where C makes none
  - an item drawn alone after another is the scene, and what it may be painted
    on holds it
*/
bool
tests_scene2d_drawn()
{
    r2::DScene2D            scene;
    r2::DScene2DDrawOptions options;
    ::dj_surface2d          by_c;  // filled before it is read

    D_TEST_REQUIRE(internal::scene2d_small(scene));
    options.scale = 2.0;

    const r2::DSurface2D pixels = r2::to_surface(scene,
                                                 options);

    D_TEST_REQUIRE(::d_scene2d_to_surface(&scene,
                                          &options,
                                          &by_c));
    D_TEST_EXPECT( (pixels.width == 240u)  &&
                   (by_c.width == 240u)    &&
                   (std::memcmp(pixels.pixels,
                                by_c.pixels,
                                by_c.stride * by_c.height) == 0) );
    ::d_surface2d_release(&by_c);
    D_TEST_EXPECT( (r2::png(scene).size() > 100u) &&
                   (r2::png(r2::DScene2D()).empty()) );
    D_TEST_EXPECT(r2::svg(scene).find("<title>small</title>") !=
                  std::string::npos);
    options.scale      = 1.0;
    options.background = false;

    const r2::DSurface2D whole = r2::to_surface(scene,
                                                options);
    r2::DSurface2D       each(120u,
                              80u);
    ::dj_rect2d all = ::d_rect2d_none();

    for (std::size_t at = 1u; at < scene.item_count(); at = scene.at(at).end)
    {
        D_TEST_EXPECT(r2::draw_item(scene,
                                    scene.at(at),
                                    each,
                                    ::d_affine2d_identity(),
                                    options));
        all = ::d_rect2d_join(all,
                              r2::extent(scene,
                                         scene.at(at)));
    }

    D_TEST_EXPECT(std::memcmp(each.pixels,
                              whole.pixels,
                              whole.stride * whole.height) == 0);
    D_TEST_EXPECT( (all.x0 <= 0.0)    &&
                   (all.x1 >= 110.0)  &&
                   (all.y0 <= 10.0) );

    return true;
}

/*
tests_scene2d_pictures
  Tests the following:
  - a picture is copied by what draws it, and draws after the first is gone
  - a scene takes one, whichever it is
*/
bool
tests_scene2d_pictures()
{
    // SHADE
    //   constant: what the pictures here are drawn in.
    static const unsigned char SHADE  = 77u;
    ::dj_surface2d             pixels = ::dj_surface2d();
    r2::DSurface2D             two(2u,
                                   2u);
    r2::DSurface2D out(4u,
                       4u);
    r2::DScene2D scene;

    ::d_surface2d_clear(&two,
                        internal::scene2d_hex(0x336699u));

    r2::DPicture2D none;
    r2::DPicture2D first(two);
    r2::DPicture2D copy(first);

    D_TEST_EXPECT( (none.empty())    &&
                   (!first.empty())  &&
                   (!none.draw(pixels)) );
    first = r2::DPicture2D();
    D_TEST_EXPECT( (first.empty())   &&
                   (copy.draw(out))  &&
                   (::d_surface2d_pixel(&out,
                                        3u,
                                        3u).b == 0x99u) );

    r2::DPicture2D drawn = r2::picture2d_of([](::dj_surface2d& _out)
    {
        ::d_surface2d_clear(&_out,
                            ::d_color_rgba_u8_make(SHADE,
                                                   SHADE,
                                                   SHADE,
                                                   255u));

        return true;
    });

    D_TEST_EXPECT( (drawn.draw(out)) &&
                   (::d_surface2d_pixel(&out,
                                        0u,
                                        0u).r == SHADE) );
    scene.shows({ 0.0, 0.0 }, { 20.0, 10.0 });
    scene.picture({ 0.0, 0.0 }, { 10.0, 10.0 }, std::move(copy)).ref(1u);
    scene.picture({ 10.0, 0.0 }, { 10.0, 10.0 }, [](::dj_surface2d& _out)
    {
        ::d_surface2d_clear(&_out,
                            ::d_color_rgba_u8_make(SHADE,
                                                   0u,
                                                   0u,
                                                   255u));

        return true;
    });
    D_TEST_EXPECT( (scene.finish()) &&
                   (copy.empty()) );
    out = r2::to_surface(r2::DScene2D(scene));
    D_TEST_EXPECT( (::d_surface2d_pixel(&out,
                                        5u,
                                        5u).b == 0x99u)  &&
                   (::d_surface2d_pixel(&out,
                                        15u,
                                        5u).r == SHADE)  &&
                   (::d_surface2d_pixel(&out,
                                        15u,
                                        5u).b == 0u) );

    return true;
}

/*
tests_scene2d_cells
  Tests the following:
  - a scene in cells, and what is written of them, as C has them
  - a grid a program fills itself, moved without a copy
*/
bool
tests_scene2d_cells()
{
    r2::DScene2D        scene;
    r2::DCells2DOptions options;

    D_TEST_REQUIRE(internal::scene2d_small(scene));
    options.columns = 40u;
    options.colors  = D_CELLS2D_MONO;
    options.ascii   = true;

    const r2::DCells2D cells(scene,
                             options);

    D_TEST_EXPECT( (cells.columns == 40u) &&
                   (cells.text() == cells.text(options)) );
    D_TEST_EXPECT(cells.text().find("word") != std::string::npos);
    D_TEST_EXPECT(scene.hit(cells.place(5u,
                                        4u)) == scene.find(1u));

    r2::DCells2D                       mine(10u,
                                            1u,
                                            internal::scene2d_hex(0x000000u));
    const ::dj_cells2d_cell* const items = mine.items;

    D_TEST_EXPECT(mine.put_text(1,
                                0,
                                "abc",
                                internal::scene2d_hex(0xFFFFFFu)) == 4);

    r2::DCells2D moved(std::move(mine));

    D_TEST_EXPECT( (moved.items == items)   &&
                   (mine.items == nullptr)  &&
                   (moved.at(2u,
                             0u).code == 'b') );
    D_TEST_EXPECT(moved.text(options) == " abc      \n");
    D_TEST_EXPECT( (moved.plain(1u,
                                0u) == 'a')  &&
                   (moved.plain(0u,
                                0u) == ' ') );

    return true;
}

/*
tests_scene2d_parts
  Tests the following:
  - each answers what its C functions do
*/
bool
tests_scene2d_parts()
{
    r2::DScale2D  scale  = r2::DScale2D::linear(0.0,
                                                21000.0,
                                                6u,
                                                true).range(100.0,
                                                            0.0);
    r2::DCamera2D camera =
        r2::DCamera2D::fit(::d_rect2d_make(0.0,
                                           0.0,
                                           10.0,
                                           10.0), { 200.0, 100.0 });
    const r2::DPalette2D palette(internal::scene2d_hex(0xFFFFFFu));
    r2::DLabels2D      labels(::d_rect2d_make(0.0,
                                              0.0,
                                              100.0,
                                              100.0));

    D_TEST_EXPECT( (scale.tick_count() == 6u)  &&
                   (scale.tick(1u) == 5000.0)  &&
                   (scale(0.0) == 100.0) );
    D_TEST_EXPECT(std::fabs(scale.value(scale(12345.0)) - 12345.0) < 1e-6);
    D_TEST_EXPECT( (r2::DScale2D::band(4u).range(0.0,
                                                 40.0).room() == 10.0) &&
                   (r2::DScale2D::log(3.0,
                                      4000.0).from == 1.0) );
    D_TEST_EXPECT( (r2::DScale2D::linear(0.0,
                                         3.0,
                                         10u,
                                         true).whole().step == 1.0) &&
                   (r2::DScale2D::linear(0.0,
                                         10.0).hold(3.0,
                                                    9.0).from == 3.0) );

    const r2::DPoint2D under = camera.from_window({ 30.0, 40.0 });

    camera.zoom(2.0, { 30.0, 40.0 }).pan({ 5.0, 0.0 });

    const r2::DPoint2D now = camera.to_window(under);

    D_TEST_EXPECT( (std::fabs(now.x - 35.0) < 1e-9) &&
                   (std::fabs(now.y - 40.0) < 1e-9) );
    D_TEST_EXPECT( (camera.transform().apply(under) - now).length() < 1e-9 );
    D_TEST_EXPECT( (::d_color_rgba_u8_equal(palette.hue(1u),
                                            palette.series[1])) &&
                   (::d_color_rgba_u8_equal(palette.hue(99u),
                                            palette.other)) );
    D_TEST_EXPECT( (labels.try_take(::d_rect2d_make(0.0,
                                                    0.0,
                                                    50.0,
                                                    10.0))) &&
                   (!labels.is_free(::d_rect2d_make(40.0,
                                                    5.0,
                                                    50.0,
                                                    10.0))) );
    D_TEST_EXPECT( (labels.take(::d_rect2d_make(40.0,
                                                5.0,
                                                50.0,
                                                10.0))) &&
                   (labels.count == 2u) );
    D_TEST_EXPECT(r2::text2d_width("word",
                                   10.0) == ::d_text2d_width("word",
                                                             4u,
                                                             10.0,
                                                             400));
    D_TEST_EXPECT( (r2::text2d_fit("word",
                                   10.0,
                                   1000.0) == "word") &&
                   (r2::text2d_fit("a longer word",
                                   10.0,
                                   40.0).find("\xE2\x80\xA6") !=
                    std::string::npos) );
    D_TEST_EXPECT( (r2::text2d_break("one two three",
                                     10.0).first == "one two") &&
                   (r2::text2d_break("one two three",
                                     10.0).second == "three") );

    return true;
}

/*
tests_scene2d_axes
  Tests the following:
  - a look, its captions and two axes, laid out and drawn
  - words written through C++ are the scene's own, and outlive what they were
    written from
*/
bool
tests_scene2d_axes()
{
    const r2::DLook2D              look(internal::scene2d_hex(0xFFFFFFu));
    const r2::DPoint2D corner;
    const r2::DPoint2D             middle(200.0,
                                          200.0);
    const std::vector<const char*> months = { "Jan", "Feb", "Mar", "Apr" };
    r2::DScene2D                   scene;
    r2::DLabels2D                  labels;
    r2::DKey2DColors               colors;

    look.open(scene,
              "Sales");
    scene.shows({ 0.0, 0.0 }, { 400.0, 300.0 });

    const r2::DKey2D north("North",
                           look.series(0u));
    const r2::DKey2D south("South",
                           look.series(1u),
                           D_KEY2D_LINE);
    double top = r2::captions2d_title(scene,
                                      look,
                                      corner,
                                      400.0,
                                      std::string("Sales"),
                                      std::string("by month"));

    top +=
        r2::captions2d_keys(scene, look, { 0.0, top }, 400.0, { north, south });

    for (std::size_t at = 0u; at < colors.size(); ++at)
    {
        colors[at] = ::d_palette2d_ramp(&look.palette,
                                        static_cast<double>(at) / 8.0);
    }

    top += r2::captions2d_range(scene, look, { 0.0, top }, colors, "0", "21K");

    r2::DAxes2D axes(look,
                     ::d_rect2d_make(0.0,
                                     0.0,
                                     400.0,
                                     300.0));

    const r2::DScale2D up = r2::DScale2D::linear(0.0,
                                                 21000.0,
                                                 6u,
                                                 true);

    axes.names(axes.x,
               months);
    axes.numbers(axes.y,
                 up);
    axes.lay(top,
             8.0);
    axes.draw_behind(scene);
    axes.draw_before(scene);
    axes.draw_rule(scene,
                   true,
                   16000.0,
                   std::string("Target"),
                   7u);
    D_TEST_EXPECT(r2::captions2d_name(scene,
                                      look,
                                      labels,
                                      middle,
                                      std::string("here")));
    D_TEST_EXPECT( (scene.finish()) &&
                   (scene.title() == "Sales") );
    D_TEST_EXPECT( (axes.y_of(0.0) == axes.plot.y1)  &&
                   (axes.x_of(0.0) > axes.plot.x0)   &&
                   (axes.written(axes.y,
                                 1u) == "5K") );

    const std::string text = r2::svg(scene);

    D_TEST_EXPECT( (text.find(">by month<") != std::string::npos) &&
                   (text.find(">South<") != std::string::npos) );
    D_TEST_EXPECT( (text.find(">Target<") != std::string::npos)  &&
                   (text.find(">here<") != std::string::npos)    &&
                   (text.find(">Apr<") != std::string::npos) );

    return true;
}

/*
tests_scene2d_diagram
  Tests the following:
  - rows made with their faces lay out and draw to the same document as the C
    ones
  - a line and a diagram can be given away, and what they held goes with them
*/
bool
tests_scene2d_diagram()
{
    const r2::DScene2DPaint  blue(internal::scene2d_hex(0x2060C0u));
    const r2::DScene2DPaint  grey(internal::scene2d_hex(0x707070u));
    const r2::DScene2DStroke line(grey,
                                  1.5);
    const r2::DLook2D        look(internal::scene2d_hex(0xFFFFFFu));
    std::vector< ::dj_diagram2d_node> nodes;
    std::vector< ::dj_diagram2d_link> links;
    ::dj_diagram2d_node               plain[3];
    ::dj_diagram2d_link               bare[2];
    ::dj_diagram2d                    by_hand;

    nodes.push_back(r2::DDiagram2DNode("read",
                                       blue).name(1u));
    nodes.push_back(r2::DDiagram2DNode("sort").weigh(2.0).size(80.0,
                                                               40.0));
    nodes.push_back(r2::DDiagram2DNode("write").put({ 400.0, 60.0 }).name(3u));
    links.push_back(r2::DDiagram2DLink(0u,
                                       1u,
                                       line).say("lines").name(4u));
    links.push_back(r2::DDiagram2DLink(1u,
                                       2u,
                                       line));

    plain[0]        = ::d_diagram2d_node_of("read",
                                            blue);
    plain[0].ref    = 1u;
    plain[1]        = ::d_diagram2d_node_of("sort",
                                            ::d_scene2d_paint_none());
    plain[1].weight = 2.0;
    plain[1].half.x = 40.0;
    plain[1].half.y = 20.0;
    plain[2]        = ::d_diagram2d_node_of("write",
                                            ::d_scene2d_paint_none());
    plain[2].placed = true;
    plain[2].at.x   = 400.0;
    plain[2].at.y   = 60.0;
    plain[2].ref    = 3u;
    bare[0]         = ::d_diagram2d_link_of(0u,
                                            1u,
                                            line);
    bare[0].label   = "lines";
    bare[0].ref     = 4u;
    bare[1]         = ::d_diagram2d_link_of(1u,
                                            2u,
                                            line);

    const r2::DDiagram2DOptions options(::D_GRAPH_LAYOUT_TREE,
                                        ::D_GRAPH_LAYOUT_DOWN);
    r2::DDiagram2D first(nodes,
                         links,
                         options);
    r2::DScene2D one;
    r2::DScene2D other;

    D_TEST_REQUIRE(first.lay());
    ::d_diagram2d_init(&by_hand,
                       plain,
                       3u,
                       bare,
                       2u,
                       &options);
    D_TEST_REQUIRE(::d_diagram2d_lay(&by_hand));
    first.draw(one,
               look);
    ::d_diagram2d_draw(&by_hand,
                       &look,
                       &other);
    D_TEST_EXPECT(r2::svg(one) == r2::svg(other));
    D_TEST_EXPECT( (one.find(3u) != NULL) &&
                   (one.find(4u) != NULL) );
    D_TEST_EXPECT( (nodes[2].at.x == 400.0) &&
                   (nodes[2].at.y == 60.0) );
    ::d_diagram2d_release(&by_hand);

    // given away
    r2::DDiagram2D second(std::move(first));

    D_TEST_EXPECT( (first.layout == NULL) &&
                   (second.layout != NULL) );

    r2::DDiagram2DWire wire = second.wire(0u);
    r2::DDiagram2DWire next(std::move(wire));

    D_TEST_EXPECT( (wire.path.point_count == 0u)  &&
                   (next.path.point_count > 0u)   &&
                   (next.barbs > 0.0) );
    wire = std::move(next);
    D_TEST_EXPECT( (wire.path.point_count > 0u) &&
                   (next.path.point_count == 0u) );

    // one part at a time, in a group of its own
    r2::DScene2D alone;
    {
        r2::DScene2DGroup group = alone.group(9u, { 0.0, 0.0 });

        second.draw_body(alone,
                         0u,
                         look,
                         second.outline(0u,
                                        look)).ref(7u);
        D_TEST_EXPECT(second.draw_label(alone,
                                        0u,
                                        look));
    }
    D_TEST_EXPECT(second.draw_words(alone,
                                    0u,
                                    look,
                                    8u) == second.links[0].words.shown);
    D_TEST_EXPECT(!second.draw_words(alone,
                                     1u,
                                     look));
    D_TEST_EXPECT( (alone.find(7u) != NULL) &&
                   (alone.find(9u) != NULL) );

    return true;
}

/*
tests_scene2d_charts
  Tests the following:
  - bars, lines, dots, parts and cells of the same numbers draw to the same
    document as by hand in C
  - a chart, its lines and its cells can be given away, and what they held goes
    with them
  - bins hold every number they are of
*/
bool
tests_scene2d_charts()
{
    const r2::DLook2D                    look(internal::scene2d_hex(0xFFFFFFu));
    const std::vector<double>      north = { 30.0, 10.0, 40.0, 20.0 };
    const std::vector<double>      south = { 5.0, 12.5, 20.0, 10.0 };
    const std::vector<const char*> names = { "Jan", "Feb", "Mar", "Apr" };
    const ::dj_rect2d              room  = ::d_rect2d_make(20.0,
                                                           20.0,
                                                           600.0,
                                                           320.0);
    std::vector< ::dj_chart2d_rule>      rules(1u);
    std::vector< ::dj_chart2d_run>  runs;
    std::vector< ::dj_dots2d_dot>   dots;
    std::vector< ::dj_parts2d_part> parts;
    r2::DScene2D                    made[5];
    r2::DScene2D                    plain[5];
    ::dj_chart2d_run                bare[2];
    ::dj_chart2d                    chart;

    rules[0].label = "Goal";
    rules[0].value = 35.0;
    rules[0].ref   = 9u;
    runs.push_back(r2::DChart2DRun("North",
                                   look.hue(0u),
                                   north.data()).name(1u));
    runs.push_back(r2::DChart2DRun("South",
                                   look.hue(1u),
                                   south.data()).name(2u));

    for (std::size_t at = 0u; at < north.size(); ++at)
    {
        const re_std::uint32_t which = static_cast<re_std::uint32_t>(at);
        r2::DDots2DDot         dot(north[at],
                                   south[at],
                                   names[at]);
        r2::DParts2DPart       part(names[at],
                                    north[at]);

        dot.weigh(south[at]).in(which % 2u).name(20u + which);
        part.name(30u + which);
        dots.push_back(dot);
        parts.push_back(part);
    }

    // in C++
    for (int kind = 0; kind < 5; ++kind)
    {
        r2::DChart2D  one(look,
                          room);
        r2::DBars2D  bars;
        r2::DLines2D lines;
        r2::DDots2D  cloud;
        r2::DParts2D whole;
        r2::DHeat2D  heat;

        one.called("Sales",
                   "by month").of(runs).over(names).ruled(rules);

        if (kind == 0)
        {
            D_TEST_REQUIRE(bars.lay(one));
            bars.draw(made[0]);
            D_TEST_EXPECT( (bars.box(0u,
                                     2u).y0 < bars.box(0u,
                                                       0u).y0)  &&
                           (one.rank()[0] == 2u)                &&
                           (one.rank(true)[0] == 3u) );
            D_TEST_EXPECT(one.write(12.5) == "12.5");
        }
        else if (kind == 1)
        {
            D_TEST_REQUIRE(lines.lay(one));

            // given away
            r2::DLines2D other(std::move(lines));

            D_TEST_EXPECT( (lines.tops == NULL) &&
                           (other.tops != NULL) );
            other.draw(made[1]);
            lines = std::move(other);
            D_TEST_EXPECT( (lines.tops != NULL) &&
                           (other.tops == NULL) );
        }
        else if (kind == 2)
        {
            cloud.lay(one,
                      dots).draw(made[2]);
            D_TEST_EXPECT( (cloud.count == 4u)  &&
                           (cloud.shows(3u))    &&
                           (cloud.box(0u).x0 < cloud.box(2u).x0) );
        }
        else if (kind == 3)
        {
            std::vector< ::dj_parts2d_part> rows(parts);

            whole.lay(one,
                      rows).draw(made[3]);
            D_TEST_EXPECT( (whole.all == 100.0) &&
                           (whole.share(40.0) == "40%") );
        }
        else
        {
            D_TEST_REQUIRE(heat.lay(one));

            r2::DHeat2D other(std::move(heat));

            D_TEST_EXPECT( (heat.names == NULL) &&
                           (other.names != NULL) );
            other.draw(made[4]);
            D_TEST_EXPECT( (other.color(40.0).b != other.color(5.0).b) &&
                           (other.box(1u,
                                      0u).y0 > other.box(0u,
                                                         0u).y0) );
        }
    }

    // and by hand
    for (int kind = 0; kind < 5; ++kind)
    {
        ::dj_bars2d  bars;
        ::dj_lines2d lines;
        ::dj_dots2d  cloud;
        ::dj_parts2d whole;
        ::dj_heat2d  heat;

        bare[0]     = ::d_chart2d_run_of("North",
                                         ::d_look2d_series(&look,
                                                           0u),
                                         north.data());
        bare[0].ref = 1u;
        bare[1]     = ::d_chart2d_run_of("South",
                                         ::d_look2d_series(&look,
                                                           1u),
                                         south.data());
        bare[1].ref = 2u;
        ::d_chart2d_init(&chart,
                         &look,
                         room,
                         NULL);
        chart.title       = "Sales";
        chart.about       = "by month";
        chart.runs        = bare;
        chart.run_count   = 2u;
        chart.names       = names.data();
        chart.place_count = 4u;
        chart.rules       = rules.data();
        chart.rule_count  = 1u;

        if (kind == 0)
        {
            D_TEST_REQUIRE(::d_bars2d_lay(&bars,
                                          &chart,
                                          NULL));
            ::d_bars2d_draw(&bars,
                            &plain[0]);
        }
        else if (kind == 1)
        {
            D_TEST_REQUIRE(::d_lines2d_lay(&lines,
                                           &chart,
                                           NULL));
            ::d_lines2d_draw(&lines,
                             &plain[1]);
            ::d_lines2d_release(&lines);
        }
        else if (kind == 2)
        {
            ::d_dots2d_lay(&cloud,
                           &chart,
                           dots.data(),
                           4u,
                           NULL);
            ::d_dots2d_draw(&cloud,
                            &plain[2]);
        }
        else if (kind == 3)
        {
            ::d_parts2d_lay(&whole,
                            &chart,
                            parts.data(),
                            4u,
                            NULL);
            ::d_parts2d_draw(&whole,
                             &plain[3]);
        }
        else
        {
            D_TEST_REQUIRE(::d_heat2d_lay(&heat,
                                          &chart,
                                          NULL));
            ::d_heat2d_draw(&heat,
                            &plain[4]);
            ::d_heat2d_release(&heat);
        }

        ::d_chart2d_release(&chart);
        D_TEST_EXPECT( (made[kind].item_count() > 5u) &&
                       (r2::svg(made[kind]) == r2::svg(plain[kind])) );
    }

    // a chart given away, and bins
    r2::DChart2D first(look,
                       room);
    r2::DBars2D bars;

    first.of(runs).over(names);
    D_TEST_REQUIRE(bars.lay(first));

    r2::DChart2D second(std::move(first));

    D_TEST_EXPECT( (first.room == NULL)   &&
                   (second.room != NULL)  &&
                   (second.run_count == 2u) );

    const r2::DBins2D         bins(north,
                                   4.0);
    const std::vector<double> counts = bins.fill(north);
    double                    all    = 0.0;

    for (std::size_t at = 0u; at < counts.size(); ++at)
    {
        all += counts[at];
    }

    D_TEST_EXPECT( (all == 4.0)                      &&
                   (bins.find(40.0) < bins.count())  &&
                   (counts.size() == bins.count()) );
    D_TEST_EXPECT( (bins.middle(0u) > bins.from) &&
                   (bins.write(::d_number_text_plain(),
                               0u).size() > 3u) );

    return true;
}

/*
tests_scene2d_ties
  Tests the following:
  - each draws to the same document as by hand in C
  - what is laid out can be given away, and laid out again
*/
bool
tests_scene2d_ties()
{
    const ::dj_color_rgba_u8 white = internal::scene2d_hex(0xFFFFFFu);
    const r2::DLook2D                        look(white);
    const r2::DScene2DStroke                 line(look.quiet,
                                                  1.5);
    const std::vector<re_std::uint32_t> order = { 2u, 0u, 1u };
    std::vector< ::dj_diagram2d_node>   nodes;
    std::vector< ::dj_diagram2d_link>   links;
    std::vector< ::dj_matrix2d_thing>   things;
    std::vector< ::dj_matrix2d_tie>          ties(2u);
    r2::DScene2D       made[2];
    r2::DScene2D       plain[2];
    r2::DArcs2DOptions aside;
    r2::DArcs2D        row;
    r2::DMatrix2D      table;
    ::dj_arcs2d        bare_row;
    ::dj_matrix2d      bare_table;

    nodes.push_back(r2::DDiagram2DNode("read").name(1u));
    nodes.push_back(r2::DDiagram2DNode("sort").weigh(2.0).name(2u));
    nodes.push_back(r2::DDiagram2DNode("write").name(3u));
    links.push_back(r2::DDiagram2DLink(0u,
                                       1u,
                                       line).name(4u));
    links.push_back(r2::DDiagram2DLink(0u,
                                       2u,
                                       line).name(5u));
    things.push_back(r2::DMatrix2DThing("read"));
    things.push_back(r2::DMatrix2DThing("sort"));
    things.push_back(r2::DMatrix2DThing("write"));
    ties[0].from   = 0u;
    ties[0].to     = 1u;
    ties[0].weight = 2.5;
    ties[1].from   = 1u;
    ties[1].to     = 2u;
    ties[1].weight = 1.0;
    aside.across   = true;
    D_TEST_REQUIRE( (row.lay(nodes,
                             links,
                             look,
                             aside,
                             &order)) &&
                    (table.lay(things,
                               ties,
                               look)) );

    r2::DArcs2D   other_row(std::move(row));
    r2::DMatrix2D other_table(std::move(table));

    D_TEST_EXPECT( (row.places == NULL)   &&
                   (table.cells == NULL)  &&
                   (other_row.places[2] == 0u) );
    D_TEST_EXPECT( (other_table.weight(0u,
                                       1u) == 2.5)  &&
                   (other_table.weight(1u,
                                       0u) < 0.0)   &&
                   (other_table.middle(1u) > other_table.middle(0u)) );
    other_row.draw(made[0],
                   look);
    other_table.draw(made[1],
                     look);
    D_TEST_REQUIRE(::d_arcs2d_lay(&bare_row,
                                  nodes.data(),
                                  3u,
                                  links.data(),
                                  2u,
                                  order.data(),
                                  &look,
                                  &aside));
    ::d_arcs2d_draw(&bare_row,
                    &look,
                    &plain[0]);
    ::d_arcs2d_release(&bare_row);
    D_TEST_REQUIRE(::d_matrix2d_lay(&bare_table,
                                    things.data(),
                                    3u,
                                    ties.data(),
                                    2u,
                                    &look,
                                    NULL));
    ::d_matrix2d_draw(&bare_table,
                      &look,
                      &plain[1]);
    ::d_matrix2d_release(&bare_table);
    D_TEST_EXPECT( (made[0].find(5u) != NULL) &&
                   (r2::svg(made[0]) == r2::svg(plain[0])) );
    D_TEST_EXPECT( (made[1].item_count() > 6u) &&
                   (r2::svg(made[1]) == r2::svg(plain[1])) );

    // again, with nothing in it, and back
    D_TEST_EXPECT( (other_row.lay(nodes,
                                  std::vector< ::dj_diagram2d_link>(),
                                  look)) &&
                   (other_table.lay(things,
                                    std::vector< ::dj_matrix2d_tie>(),
                                    look)) );
    row   = std::move(other_row);
    table = std::move(other_table);
    D_TEST_EXPECT( (row.places != NULL) &&
                   (table.weight(0u,
                                 1u) < 0.0) );

    return true;
}

/*
tests_scene2d_nodes
  Tests the following:
  - rows made with their faces lay out and draw to the same document as the C
    ones
  - a node a program placed stays, in columns and in layers
  - the parts of a drawing are the same as all of it
*/
bool
tests_scene2d_nodes()
{
    const ::dj_color_rgba_u8 white  = internal::scene2d_hex(0xFFFFFFu);
    const ::dj_color_rgba_u8 copper = internal::scene2d_hex(0xC08040u);
    const r2::DScene2DPaint           green(internal::scene2d_hex(0x1FA67Au));
    const r2::DScene2DPaint           yellow(internal::scene2d_hex(0xC9A227u));
    const r2::DLook2D                 look(white);
    r2::DNodes2DLook                  ink(look);
    r2::DNodes2DOptions               how;
    std::vector< ::dj_nodes2d_row>    rows[2][2];
    std::vector< ::dj_nodes2d_socket> sockets[2][2];
    std::vector< ::dj_nodes2d_node>   nodes[2];
    std::vector< ::dj_nodes2d_link>   links[2];
    std::vector< ::dj_nodes2d_frame>  frames(1u);
    r2::DScene2D made;
    r2::DScene2D plain;

    ink.roles.node  = 7u;
    how.straight    = false;
    how.shadows     = false;
    frames[0].label = "Made";
    frames[0].color = internal::scene2d_hex(0x4060A0u);
    frames[0].ref   = 9u;
    frames[0].key   = 0u;

    // by their faces
    r2::DNodes2DRow    size(D_NODES2D_FORM_SLIDER,
                            "Size");
    r2::DNodes2DRow    smooth(D_NODES2D_FORM_CHECK,
                              "Smooth");
    r2::DNodes2DRow    tint(D_NODES2D_FORM_COLOR,
                            "Tint");
    r2::DNodes2DSocket gives(0u,
                             true,
                             green);
    r2::DNodes2DSocket reads(0u,
                             false,
                             green);
    r2::DNodes2DNode   cube("Cube",
                            green);
    r2::DNodes2DNode   set("Set",
                           yellow);
    r2::DNodes2DLink   turns(0u,
                             0u,
                             1u,
                             0u,
                             green);
    r2::DNodes2DLink   breaks(0u,
                              0u,
                              1u,
                              0u,
                              green);

    rows[0][0].push_back(r2::DNodes2DRow(D_NODES2D_FORM_OUTPUT,
                                         "Mesh"));
    rows[0][0].push_back(size.is("1.00 m",
                                 0.25).name(5u,
                                            6u));
    rows[0][1].push_back(r2::DNodes2DRow(D_NODES2D_FORM_LABEL,
                                         "Mesh"));
    rows[0][1].push_back(smooth.is(true));
    rows[0][1].push_back(tint.is(copper));
    sockets[0][0].push_back(gives.name(3u));
    sockets[0][1].push_back(reads.takes(D_NODES2D_SHAPE_PILL));
    cube.of(rows[0][0],
            sockets[0][0]).in(0u).name(1u,
                                       0u,
                                       4u);
    set.of(rows[0][1],
           sockets[0][1]).pick(true).name(2u);
    nodes[0].push_back(cube);
    nodes[0].push_back(set);
    links[0].push_back(turns.into(yellow).name(8u));
    links[0].push_back(breaks.dash());

    // and by hand
    rows[1][0].push_back(::d_nodes2d_row_of(D_NODES2D_FORM_OUTPUT,
                                            "Mesh"));
    rows[1][0].push_back(::d_nodes2d_row_of(D_NODES2D_FORM_SLIDER,
                                            "Size"));
    rows[1][0][1].value = "1.00 m";
    rows[1][0][1].share = 0.25;
    rows[1][0][1].ref   = 5u;
    rows[1][0][1].bar   = 6u;
    rows[1][1].push_back(::d_nodes2d_row_of(D_NODES2D_FORM_LABEL,
                                            "Mesh"));
    rows[1][1].push_back(::d_nodes2d_row_of(D_NODES2D_FORM_CHECK,
                                            "Smooth"));
    rows[1][1].push_back(::d_nodes2d_row_of(D_NODES2D_FORM_COLOR,
                                            "Tint"));
    rows[1][1][1].on    = true;
    rows[1][1][2].color = copper;
    sockets[1][0].push_back(::d_nodes2d_socket_of(0u,
                                                  true,
                                                  green));
    sockets[1][1].push_back(::d_nodes2d_socket_of(0u,
                                                  false,
                                                  green));
    sockets[1][0][0].ref   = 3u;
    sockets[1][1][0].shape = D_NODES2D_SHAPE_PILL;

    for (std::size_t at = 0u; at < 2u; ++at)
    {
        nodes[1].push_back(::d_nodes2d_node_of((at == 0u) ? "Cube" : "Set",
                                               (at == 0u) ? green : yellow));
        nodes[1][at].rows         = rows[1][at].data();
        nodes[1][at].row_count    =
            static_cast<re_std::uint32_t>(rows[1][at].size());
        nodes[1][at].sockets      = sockets[1][at].data();
        nodes[1][at].socket_count = 1u;
        nodes[1][at].ref          = static_cast<re_std::uint32_t>(at + 1u);
        links[1].push_back(::d_nodes2d_link_of(0u,
                                               0u,
                                               1u,
                                               0u,
                                               green));
    }

    nodes[1][0].frame  = 0u;
    nodes[1][0].title  = 4u;
    nodes[1][1].picked = true;
    nodes[1][1].active = true;
    links[1][0].end    = yellow;
    links[1][0].ref    = 8u;
    links[1][1].dashed = true;

    r2::DNodes2D graph(nodes[0],
                       links[0],
                       how);
    ::dj_nodes2d bare;

    graph.framed(frames);
    ::d_nodes2d_init(&bare,
                     nodes[1].data(),
                     2u,
                     links[1].data(),
                     2u,
                     frames.data(),
                     1u,
                     &how);
    D_TEST_REQUIRE( (graph.lay()) &&
                    (::d_nodes2d_lay(&bare)) );
    r2::nodes2d_canvas(made,
                       ink,
                       graph.box,
                       D_NODES2D_GRID_LINES,
                       20.0,
                       10u);
    ::d_nodes2d_draw_canvas(&ink,
                            D_NODES2D_GRID_LINES,
                            20.0,
                            bare.box,
                            10u,
                            &plain);
    graph.draw(made,
               ink);
    ::d_nodes2d_draw(&bare,
                     &ink,
                     &plain);
    D_TEST_EXPECT( (made.find(1u) != NULL)  &&
                   (made.find(9u) != NULL)  &&
                   (made.find(6u) != NULL) );
    D_TEST_EXPECT(r2::svg(made) == r2::svg(plain));

    // where things are, and the line of a link
    const r2::DPoint2D leaves = graph.point(0u,
                                            0u);
    const r2::DPath2D  line   = graph.line(0u);

    D_TEST_EXPECT( (leaves.x == (nodes[0][0].at.x + 150.0)) &&
                   (graph.frame_box(0u).x0 == (nodes[0][0].at.x - 18.0)) );
    D_TEST_REQUIRE(line.point_count == 4u);
    D_TEST_EXPECT( (line.points[0].x == leaves.x) &&
                   (line.points[0].y == leaves.y) );

    // one that is placed stays, whatever places the other
    const r2::DDiagram2DOptions layers;

    nodes[0][1] = set.put({ -33.5, 77.25 });
    D_TEST_REQUIRE( (graph.measure().tidy()) &&
                    (graph.arrange(layers.layout)) );
    D_TEST_EXPECT( (nodes[0][1].at.x == -33.5) &&
                   (nodes[0][1].at.y == 77.25) );
    made.clear();
    plain.clear();
    graph.draw_node(made,
                    1u,
                    ink);
    nodes[1][1].at = nodes[0][1].at;
    ::d_nodes2d_draw_node(&bare,
                          1u,
                          &ink,
                          &plain);
    D_TEST_EXPECT( (made.count(7u) == 1u) &&
                   (r2::svg(made) == r2::svg(plain)) );

    return true;
}

NS_END  // testing
NS_END  // djinterp
