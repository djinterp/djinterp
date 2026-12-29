/*******************************************************************************
* djinterp [test]                                                mocks_tests.cpp
*
* Mock classes scripts/dtest/dtest_mocks.py wrote of shapes.hpp's interfaces
* (dtest_mocks): a canvas's mock of each method it writes, a type with a
* comma by its alias among them; a layer's, its inherited methods too; a
* pen's, made with its base's argument. Where libclang was not found to
* write them (D_TEST_WRITTEN_MOCKS 0) the tests skip. Registered tests, run by
* djinterp_c_test_main's main.
*
*
* requires:  C++17
* path:      /tests/djinterp/modules/test/cpp/mocks/mocks_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.28
*******************************************************************************/
#define D_TEST_MODULE mocks
// std
#include <map>     // std::map
#include <string>  // std::string
// djinterp
#include "djinterp/modules/test/c/test_suite.h"     // D_TEST
#include "djinterp/modules/test/cpp/test_mock.hpp"  // D_TEST_WRITTEN_MOCKS
// tests
#include "./shapes.hpp"  // the interfaces

#if D_TEST_WRITTEN_MOCKS
    #include "shapes_mocks.hpp"  // their mocks, written as the program builds
#endif

#if D_TEST_WRITTEN_MOCKS


/*
d_internal_tests_mocks_box
  The code under test: a box of four lines, filled.
*/
static bool
d_internal_tests_mocks_box(
    dj_tests_shapes::DTestsCanvas& _canvas,
    int                            _side
)
{
    _canvas.line(0, 0, _side, 0);
    _canvas.line(_side, 0, _side, _side);
    _canvas.line(_side, _side, 0, _side);
    _canvas.line(0, _side, 0, 0);

    return _canvas.fill("red");
}

#endif  // D_TEST_WRITTEN_MOCKS

D_TEST(mocks, canvas, "a canvas's written mock, each method of it")
{
#if D_TEST_WRITTEN_MOCKS
    using ::djinterp::test::anything;

    dj_tests_shapes::MockDTestsCanvas canvas;
    std::map<std::string, int>        colors;

    colors["red"] = 1;
    D_TEST_EXPECT_CALL(canvas, line(anything(), anything(), anything(),
                                    anything())).times(4);
    D_TEST_EXPECT_CALL(canvas, fill("red")).returns(true);
    D_TEST_EXPECT_CALL(canvas, palette()).returns(colors);
    D_TEST_EXPECT_CALL(canvas, area()).returns(64);
    D_TEST_EXPECT(d_internal_tests_mocks_box(canvas, 8));
    D_TEST_EXPECT(canvas.palette().at("red") == 1);
    D_TEST_EXPECT(static_cast<const dj_tests_shapes::DTestsCanvas&>(canvas)
                      .area() == 64);
#else
    D_TEST_SKIP("libclang was not found to write the mocks");
#endif

    return true;
}

D_TEST(mocks, layer, "a layer's written mock, its inherited methods too")
{
#if D_TEST_WRITTEN_MOCKS
    dj_tests_shapes::MockDTestsLayer layer;

    D_TEST_EXPECT_CALL(layer, depth()).returns(3);
    D_TEST_EXPECT_CALL(layer, fill("blue")).returns(false);
    D_TEST_EXPECT(layer.depth() == 3);
    D_TEST_EXPECT(!layer.fill("blue"));
#else
    D_TEST_SKIP("libclang was not found to write the mocks");
#endif

    return true;
}

D_TEST(mocks, pen, "a pen's written mock, made with its base's argument")
{
#if D_TEST_WRITTEN_MOCKS
    dj_tests_shapes::MockDTestsPen pen(4);

    D_TEST_EXPECT_CALL(pen, width()).returns(9);
    D_TEST_EXPECT(pen.width() == 9);
    D_TEST_EXPECT(pen.dj_tests_shapes::DTestsPen::width() == 4);
#else
    D_TEST_SKIP("libclang was not found to write the mocks");
#endif

    return true;
}
