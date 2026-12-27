/*******************************************************************************
* djinterp [re_std]                                        macro_names_tests.cpp
*
*   Every umbrella of re_std, included after the short words that <windows.h>
* and the headers it includes make a macro: near, far, small, hyper, interface,
* pascal and cdecl, and min and max, which Microsoft's define in C++ too unless
* NOMINMAX is. No header may use one of the first seven as a name, nor write
* min or max bare before a parenthesis - (numeric_limits<T>::max)() is the form
* - so that this file compiles is most of the test; a check each of the limits
* that bear the two names is the rest.
*   The words are defined here as those headers define them, so that the test
* is the same on every system, and after every header of the standard library's:
* some libraries undefine min and max at the first of theirs, which would hide
* a fault.
*
*   Standalone until re_std's C++ suites have a home of their own: it has a
* main, prints one line a test, and returns the number that failed.
*
*
* requires:  C++98 <--> C++26
* path:      /tests/unintegrated/re_std/cpp/macro_names_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.25
*******************************************************************************/
// std
//   every header but the integers', which re_std takes itself, and before the
// macros: a standard library may use the words
#include <algorithm>
#include <cassert>
#include <cctype>
#include <cerrno>
#include <cfloat>  // DBL_MAX
#include <climits>  // INT_MAX, INT_MIN
#include <clocale>
#include <cmath>
#include <complex>
#include <csetjmp>
#include <csignal>
#include <cstdarg>
#include <cstddef>
#include <cstdio>  // printf
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <cwchar>
#include <cwctype>
#include <deque>
#include <exception>
#include <fstream>
#include <functional>
#include <iomanip>
#include <ios>
#include <iosfwd>
#include <iostream>
#include <istream>
#include <iterator>
#include <limits>
#include <list>
#include <locale>
#include <map>
#include <memory>
#include <new>
#include <numeric>
#include <ostream>
#include <queue>
#include <set>
#include <sstream>
#include <stack>
#include <stdexcept>
#include <streambuf>
#include <string>
#include <typeinfo>
#include <utility>
#include <valarray>
#include <vector>
#if (__cplusplus >= 201103L)
    #include <array>
    #include <atomic>
    #include <chrono>
    #include <condition_variable>
    #include <cuchar>
    #include <forward_list>
    #include <future>
    #include <initializer_list>
    #include <mutex>
    #include <random>
    #include <ratio>
    #include <regex>
    #include <scoped_allocator>
    #include <system_error>
    #include <thread>
    #include <tuple>
    #include <type_traits>
    #include <typeindex>
    #include <unordered_map>
    #include <unordered_set>
    #include <cfenv>
#endif
#if (__cplusplus >= 201703L)
    #include <any>
    #include <charconv>
    #include <filesystem>
    #include <memory_resource>
    #include <optional>
    #include <string_view>
    #include <variant>
#endif
#if (__cplusplus >= 202002L)
    #include <bit>
    #include <compare>
    #include <concepts>
    #include <coroutine>
    #include <numbers>
    #include <ranges>
    #include <source_location>
    #include <span>
    #include <version>
#endif

#if ( defined(__GLIBCXX__) &&                                                  \
      (__cplusplus < 201703L) )
    #include <tr1/cmath>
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

// re_std
//   each umbrella there is
#include "../../../../inc/re_std/cpp/array/array_umbrella"
#include "../../../../inc/re_std/cpp/bit/bit"
#include "../../../../inc/re_std/cpp/bitset/bitset"
#include "../../../../inc/re_std/cpp/cfloat/cfloat"
#include "../../../../inc/re_std/cpp/charconv/charconv"
#include "../../../../inc/re_std/cpp/chrono/chrono"
#include "../../../../inc/re_std/cpp/chrono/chrono_ostream.hpp"
#include "../../../../inc/re_std/cpp/chrono/chrono_parse.hpp"
#include "../../../../inc/re_std/cpp/chrono/time_zones.hpp"
#include "../../../../inc/re_std/cpp/climits/climits"
#include "../../../../inc/re_std/cpp/cmath/cmath"
#include "../../../../inc/re_std/cpp/compare/compare"
#include "../../../../inc/re_std/cpp/complex/complex"
#include "../../../../inc/re_std/cpp/coroutine/coroutine"
#include "../../../../inc/re_std/cpp/cstddef/cstddef"
#include "../../../../inc/re_std/cpp/cstdint/cstdint"
#include "../../../../inc/re_std/cpp/cstdlib/cstdlib"
#include "../../../../inc/re_std/cpp/deque/deque"
#include "../../../../inc/re_std/cpp/expected/expected_umbrella"
#include "../../../../inc/re_std/cpp/format/format"
#include "../../../../inc/re_std/cpp/format/format_locale.hpp"
#include "../../../../inc/re_std/cpp/forward_list/forward_list"
#include "../../../../inc/re_std/cpp/initializer_list/initializer_list"
#include "../../../../inc/re_std/cpp/limits/limits"
#include "../../../../inc/re_std/cpp/list/list"
#include "../../../../inc/re_std/cpp/map/map"
#include "../../../../inc/re_std/cpp/new/new_umbrella"
#include "../../../../inc/re_std/cpp/numbers/numbers"
#include "../../../../inc/re_std/cpp/optional/optional"
#include "../../../../inc/re_std/cpp/print/print"
#include "../../../../inc/re_std/cpp/print/print_ostream.hpp"
#include "../../../../inc/re_std/cpp/queue/queue"
#include "../../../../inc/re_std/cpp/random/random"
#include "../../../../inc/re_std/cpp/ranges/ranges"
#include "../../../../inc/re_std/cpp/ratio/ratio"
#include "../../../../inc/re_std/cpp/set/set"
#include "../../../../inc/re_std/cpp/source_location/source_location"
#include "../../../../inc/re_std/cpp/span/span"
#include "../../../../inc/re_std/cpp/stack/stack"
#include "../../../../inc/re_std/cpp/string/string"
#include "../../../../inc/re_std/cpp/string_view/string_view"
#include "../../../../inc/re_std/cpp/system_error/system_error"
#include "../../../../inc/re_std/cpp/tuple/tuple"
#include "../../../../inc/re_std/cpp/typeindex/typeindex"
#include "../../../../inc/re_std/cpp/typeinfo/typeinfo"
#include "../../../../inc/re_std/cpp/valarray/valarray"
#include "../../../../inc/re_std/cpp/variant/variant_umbrella"
#include "../../../../inc/re_std/cpp/vector/vector"
#include "../../../../inc/re_std/cpp/version/version"

namespace
{
    /**
     * @brief Reports a test.
     *
     * @param[in] _name    its name.
     * @param[in] _passed  whether it passed.
     * @return 1 if it failed, 0 if not.
     */
    int report(
        const char* _name,
        bool        _passed
    )
    {
        std::printf("%-20s %s\n", _name, _passed ? "passed" : "FAILED");

        return _passed ? 0 : 1;
    }

    /**
     * @brief Tests the limits, whose names are two of the macros.
     *
     * @return true if each is right.
     */
    bool limits_right()
    {
        return ( ((re_std::numeric_limits<int>::max)() == INT_MAX)   &&
                 ((re_std::numeric_limits<int>::min)() == INT_MIN)   &&
                 (re_std::numeric_limits<int>::lowest() == INT_MIN)  &&
                 ((re_std::numeric_limits<double>::max)() == DBL_MAX) );
    }

    /**
     * @brief Tests an engine's two ends, which bear the names too.
     *
     * @return true if both are right.
     */
    bool engine_right()
    {
        return ( ((re_std::minstd_rand::min)() == 1u) &&
                 ((re_std::minstd_rand::max)() == 2147483646u) );
    }

    /**
     * @brief Tests a vector of numbers and one of bits, as they grow.
     *
     * @return true if both hold what was put in.
     */
    bool vectors_right()
    {
        re_std::vector<int>  numbers(3, 7);
        re_std::vector<bool> bits(70, true);

        numbers.insert(numbers.begin(), 100, 9);
        bits.insert(bits.begin(), 100, false);
        numbers.resize(5);
        bits.reserve(1000);

        return ( (numbers.back() == 9)  &&
                 (bits.size() == 170)   &&
                 (!bits[99])            &&
                 (bits[100]) );
    }

    /**
     * @brief Tests a list, as it grows and is sorted.
     *
     * @return true if it holds what was put in, in order.
     */
    bool list_right()
    {
        re_std::list<int> numbers(3, 7);

        numbers.push_back(5);
        numbers.push_front(9);
        numbers.sort();
        numbers.unique();

        return ( (numbers.size() == 3)   &&
                 (numbers.front() == 5)  &&
                 (numbers.back() == 9) );
    }

    /**
     * @brief Tests a forward_list, as it grows and is sorted.
     *
     * @return true if it holds what was put in, in order.
     */
    bool forward_list_right()
    {
        re_std::forward_list<int>           numbers(3, 7);
        re_std::forward_list<int>::iterator at = numbers.begin();

        numbers.insert_after(at, 5);
        numbers.push_front(9);
        numbers.sort();
        numbers.unique();
        at = numbers.begin();

        return ( (*at == 5)    &&
                 (*++at == 7)  &&
                 (*++at == 9)  &&
                 (++at == numbers.end()) );
    }

    /**
     * @brief Tests a set and a multiset, as elements come and go.
     *
     * @return true if they hold what was put in, in order.
     */
    bool set_right()
    {
        re_std::set<int>      numbers;
        re_std::multiset<int> many;

        for (int i = 0; i < 9; ++i)
        {
            numbers.insert((i * 4) % 6);
            many.insert((i * 4) % 6);
        }

        numbers.erase(numbers.begin());

        return ( (numbers.size() == 2)     &&
                 (*numbers.begin() == 2)   &&
                 (*numbers.rbegin() == 4)  &&
                 (many.size() == 9)        &&
                 (many.count(2) == 3) );
    }

    /**
     * @brief Tests a map and a multimap, as elements come and go.
     *
     * @return true if each key finds what it was put in with.
     */
    bool map_right()
    {
        re_std::map<int, int>      squares;
        re_std::multimap<int, int> many;

        for (int i = 0; i < 9; ++i)
        {
            squares[(i * 4) % 6] = i * i;
            many.insert(re_std::pair<const int, int>((i * 4) % 6, i));
        }

        squares.erase(squares.begin());

        return ( (squares.size() == 2)            &&
                 (squares.at(4) == 49)            &&
                 (squares.begin()->second == 64)  &&
                 (many.size() == 9)               &&
                 (many.lower_bound(4)->second == 1) );
    }

    /**
     * @brief Tests a deque, as it grows at both ends and between.
     *
     * @return true if it holds what was put in.
     */
    bool deque_right()
    {
        re_std::deque<int> numbers(3, 7);

        numbers.push_front(9);
        numbers.insert(numbers.begin() + 2, 500, 5);
        numbers.erase(numbers.begin() + 1, numbers.end() - 3);
        numbers.push_back(8);

        return ( (numbers.size() == 5)   &&
                 (numbers.front() == 9)  &&
                 (numbers[1] == 5)       &&
                 (numbers.back() == 8) );
    }

    /**
     * @brief Tests the three adaptors, each with what it gives back first.
     *
     * @return true if each gives the one it should.
     */
    bool adaptors_right()
    {
        re_std::stack<int>          last;
        re_std::queue<int>          first;
        re_std::priority_queue<int> greatest;

        for (int i = 0; i < 9; ++i)
        {
            last.push((i * 4) % 9);
            first.push((i * 4) % 9);
            greatest.push((i * 4) % 9);
        }

        first.pop();
        greatest.pop();

        return ( (last.top() == 5)      &&
                 (first.front() == 4)   &&
                 (greatest.top() == 7)  &&
                 (greatest.size() == 8) );
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Tests a duration's two ends.
     *
     * @return true if both are right.
     */
    bool duration_right()
    {
        typedef re_std::chrono::duration<int> whole;

        return ( ((whole::max)().count() == INT_MAX) &&
                 ((whole::min)().count() == INT_MIN) );
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER
}

int main()
{
    int failed = 0;

    failed += report("limits", limits_right());
    failed += report("engine", engine_right());
    failed += report("vectors", vectors_right());
    failed += report("list", list_right());
    failed += report("forward_list", forward_list_right());
    failed += report("set", set_right());
    failed += report("map", map_right());
    failed += report("deque", deque_right());
    failed += report("adaptors", adaptors_right());
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    failed += report("duration", duration_right());
#endif

    return failed;
}
