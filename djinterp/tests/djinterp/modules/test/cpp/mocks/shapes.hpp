/*******************************************************************************
* djinterp [test]                                                     shapes.hpp
*
* Interfaces scripts/dtest/dtest_mocks.py writes mock classes of for DTest's
* tests of it (mocks_tests.cpp): a canvas of each kind of method a mock writes
* or leaves out, a layer that inherits it, a pen built with an argument, and a
* class of no virtual method, which is not mocked.
*
*
* requires:  C++17
* path:      /tests/djinterp/modules/test/cpp/mocks/shapes.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.28
*******************************************************************************/

#ifndef DJINTERP_TESTS_CPP_TEST_MOCKS_SHAPES_HPP
#define DJINTERP_TESTS_CPP_TEST_MOCKS_SHAPES_HPP 1

// std
#include <map>     // std::map
#include <string>  // std::string


namespace dj_tests_shapes
{

// DTestsCanvas
//   class: what a drawing draws on.
class DTestsCanvas
{
public:
    virtual ~DTestsCanvas() = default;

    virtual void line(int _x0, int _y0, int _x1, int _y1) = 0;
    virtual bool fill(const std::string& _color) = 0;
    virtual std::map<std::string, int> palette() const = 0;
    virtual int area() const noexcept = 0;
    virtual void log(const char* _format, ...) = 0;
    virtual void done() final
    {}
};

// DTestsLayer
//   class: a canvas with a depth.
class DTestsLayer : public DTestsCanvas
{
public:
    virtual int depth() const = 0;
};

// DTestsPen
//   class: a pen, made of a width.
class DTestsPen
{
public:
    explicit DTestsPen(int _width)
        : m_width(_width)
    {}

    virtual ~DTestsPen() = default;

    virtual int width() const
    {
        return m_width;
    }

private:
    int m_width;
};

// DTestsPoint
//   struct: a point, of no virtual method.
struct DTestsPoint
{
    int x;
    int y;
};

}  // namespace dj_tests_shapes


#endif  // DJINTERP_TESTS_CPP_TEST_MOCKS_SHAPES_HPP
