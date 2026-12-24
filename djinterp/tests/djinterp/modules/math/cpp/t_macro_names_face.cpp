/*******************************************************************************
* djinterp [math]                                         t_macro_names_face.cpp
*
*   The whole of the C++ math module, math.hpp, included after every short word
* that <windows.h> and the headers it includes make a macro: near, far, small,
* hyper, interface, pascal and cdecl, and min and max, which Microsoft's define
* in C++ too unless NOMINMAX is. No header of the module may use one of the
* first seven as a name, nor write min or max bare before a parenthesis -
* (std::numeric_limits<T>::max)() is the form - so that this file compiles is
* the test; a check each of the smallest and largest of a vector, whose kernels
* bear the two names, and of a norm.
*   The words are defined here as those headers define them, after the standard
* library's headers, so that the test is the same on every system.
*
*   Build (from the repo root), at any level from C++98:
*     c++ -std=c++98 -Wall -Wextra -Werror -pedantic-errors -Iinc              \
*         tests/djinterp/modules/math/cpp/t_macro_names_face.cpp               \
*         -o t_macro_names -lm
*
*
* requires:  C++98 <--> C++26
* path:      /tests/djinterp/modules/math/cpp/t_macro_names_face.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/
// std
//   each the module or the parts of djinterp under it include, by level: read
// before the words below, so that none meets them
#include <algorithm>   // std::min, std::max
#include <cassert>     // assert
#include <cctype>      // std::isspace
#include <cfloat>      // DBL_MAX
#include <climits>     // CHAR_BIT
#include <cmath>       // std::sqrt
#include <complex>     // std::complex
#include <cstddef>     // std::size_t
#include <cstdio>      // std::printf
#include <cstdlib>     // std::malloc
#include <cstring>     // std::memcpy
#include <functional>  // std::less
#include <iomanip>     // std::setw
#include <ios>         // std::ios_base
#include <iterator>    // std::back_inserter
#include <limits>      // std::numeric_limits
#include <locale>      // std::locale
#include <map>         // std::map
#include <memory>      // std::allocator
#include <new>         // std::bad_alloc
#include <ostream>     // std::ostream
#include <sstream>     // std::ostringstream
#include <stdexcept>   // std::out_of_range
#include <string>      // std::string
#include <utility>     // std::pair
#include <vector>      // std::vector
#if (__cplusplus >= 201103L)
    #include <array>             // std::array
    #include <initializer_list>  // std::initializer_list
    #include <system_error>      // std::errc
    #include <tuple>             // std::tuple
    #include <type_traits>       // std::enable_if
    #include <unordered_map>     // std::unordered_map
#endif
#if (__cplusplus >= 201703L)
    #include <optional>     // std::optional
    #include <string_view>  // std::string_view
#endif
#if (__cplusplus >= 202002L)
    #include <bit>       // std::bit_cast
    #include <compare>   // std::strong_ordering
    #include <concepts>  // std::floating_point
    #include <numbers>   // std::numbers::pi
#endif


// the words <windows.h> and the headers it includes define, as they do
#undef near
#undef far
#undef small
#undef hyper
#undef interface
#undef pascal
#undef cdecl
#undef min
#undef max
#define near
#define far
#define small     char
#define hyper     long
#define interface struct
#define pascal
#define cdecl
#define min(a, b) (((a) < (b)) ? (a) : (b))
#define max(a, b) (((a) > (b)) ? (a) : (b))

// tested
#include "../../../../../inc/djinterp/modules/math/cpp/math.hpp"

namespace
{
    long g_checks   = 0;
    long g_failures = 0;

    void
    d_tests_expect(
        bool        _ok,
        const char* _what
    )
    {
        ++g_checks;

        if (!_ok)
        {
            ++g_failures;
            std::printf("  FAIL: %s\n", _what);
        }

        return;
    }

    // d_tests_vector
    //   the least and the largest component, and the norm, of (3, 4).
    template<typename Type>
    void
    d_tests_vector()
    {
        const djinterp::math::linalg::vector<Type, 2> v(Type(3), Type(4));

        d_tests_expect((v.min_coeff() == Type(3)), "the least of (3, 4) is 3");
        d_tests_expect((v.max_coeff() == Type(4)),
                       "the largest of (3, 4) is 4");
        d_tests_expect((v.norm() == Type(5)), "the norm of (3, 4) is 5");

        return;
    }
}  // namespace

int
main()
{
    d_tests_vector<float>();
    d_tests_vector<double>();
    d_tests_vector<long double>();

    std::printf("t_macro_names_face: %ld checks, %ld failures\n",
                g_checks,
                g_failures);

    return (g_failures == 0) ? 0 : 1;
}
