/*******************************************************************************
* djinterp [render]                                    render3d_tests_raster.cpp
*
* Unit tests for render3d's raster.hpp: the pixels of a triangle, and what is in
* front in each.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/modules/render/cpp/render3d_tests_raster.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/
#include "render3d_tests.hpp"  // corresponding header


namespace djinterp
{
namespace testing
{

/*
tests_raster_triangle
  two triangles that make a square cover each of its pixels
  Tests the following:
  - every pixel whose middle lies in the square is visited, no other is
  - a pixel's weights add up to 1 and give its middle back
  - a triangle beyond the picture's sides is cut at them
  - a triangle without area has no pixel
*/
bool
tests_raster_triangle()
{
    const double a[2]       = { 2.0, 1.0 };
    const double b[2]       = { 7.0, 1.0 };
    const double c[2]       = { 7.0, 5.0 };
    const double d[2]       = { 2.0, 5.0 };
    int          visits[80] = { 0 };
    bool         middles    = true;
    bool         inside     = true;
    const auto   first      = [&](
        std::size_t _at,
        double      _s,
        double      _t,
        double      _u
    )
    {
        const double x      = _s * a[0] + _t * b[0] + _u * c[0];
        const double y      = _s * a[1] + _t * b[1] + _u * c[1];
        const double column = static_cast<double>(_at % 10u);
        const double row    = static_cast<double>(_at / 10u);

        ++visits[_at];
        middles = ( (middles)             &&
                    (near(x,
                          column + 0.5))  &&
                    (near(y,
                          row + 0.5)) );

        return;
    };
    const auto   count      = [&](
        std::size_t _at,
        double,
        double,
        double
    )
    {
        ++visits[_at];

        return;
    };

    r3::raster_triangle(a,
                        b,
                        c,
                        10,
                        8,
                        first);

    // the other half, its corners the other way round
    r3::raster_triangle(a,
                        d,
                        c,
                        10,
                        8,
                        count);

    for (int i = 0; i < 80; ++i)
    {
        const bool in = ( (i % 10 >= 2)  &&
                          (i % 10 < 7)   &&
                          (i / 10 >= 1)  &&
                          (i / 10 < 5) );

        inside = ( (inside) &&
                   ((visits[i] > 0) == in) );
    }

    // the square's pixels, and no other
    D_TEST_EXPECT(inside);

    // the weights give a pixel's middle back
    D_TEST_EXPECT(middles);

    // far beyond the picture's sides
    const double wide[3][2] = { { -100.0, -100.0 },
                                { 300.0, -100.0 },
                                { -100.0, 300.0 } };
    int          once       = 0;

    for (int& each : visits)
    {
        each = 0;
    }

    r3::raster_triangle(wide[0],
                        wide[1],
                        wide[2],
                        10,
                        8,
                        count);

    for (const int each : visits)
    {
        once += (each == 1) ? 1 : 0;
    }

    // a triangle over the whole picture has each pixel once
    D_TEST_EXPECT(once == 80);

    // one without area has none
    r3::raster_triangle(a,
                        b,
                        b,
                        10,
                        8,
                        count);

    D_TEST_EXPECT(visits[12] == 1);

    return true;
}

/*
tests_raster_coverage
  DCoverage keeps what is in front
  Tests the following:
  - a pixel nothing covers has owner 0
  - the larger key wins, whichever comes first
  - of two alike the first stays
*/
bool
tests_raster_coverage()
{
    const double  back[3][3]  = { { 0.0, 0.0, 0.25 },
                                  { 4.0, 0.0, 0.25 },
                                  { 0.0, 4.0, 0.25 } };
    const double  front[3][3] = { { 0.0, 0.0, 0.75 },
                                  { 2.0, 0.0, 0.75 },
                                  { 0.0, 2.0, 0.75 } };
    r3::DCoverage one(4,
                      4);
    r3::DCoverage other(4,
                        4);

    one.offer(0u,
              back[0],
              back[1],
              back[2]);
    one.offer(1u,
              front[0],
              front[1],
              front[2]);
    one.offer(2u,
              front[0],
              front[1],
              front[2]);
    other.offer(1u,
                front[0],
                front[1],
                front[2]);
    other.offer(0u,
                back[0],
                back[1],
                back[2]);

    // the nearer is kept, the first of two alike
    D_TEST_EXPECT(one.m_owner[0] == 2u);

    // beside it the farther shows
    D_TEST_EXPECT(one.m_owner[2] == 1u);

    // where nothing is, no one owns the pixel
    D_TEST_EXPECT(one.m_owner[15] == 0u);

    // their order changes nothing
    D_TEST_EXPECT(one.m_owner == other.m_owner);

    return true;
}

}  // namespace testing
}  // namespace djinterp
