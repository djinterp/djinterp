/*******************************************************************************
* djinterp [re_std]                                             ranges_tests.hpp
*
*   What both suites of re_std's ranges read a view with: walked forward, back
* and by jumps, each element as a number, or as a row of them where it is a
* range or a tuple of its own.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/re_std/cpp/ranges/ranges_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

#ifndef DJINTERP_TESTING_RE_STD_RANGES_
#define DJINTERP_TESTING_RE_STD_RANGES_ 1

// std
#include <cstddef>       // std::ptrdiff_t
#include <forward_list>  // std::forward_list
#include <list>          // std::list
#include <map>           // std::map
#include <random>        // std::mt19937
#include <string>        // std::string, std::to_string
#include <type_traits>   // std::is_convertible
#include <utility>       // std::pair
#include <vector>        // std::vector
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// re_std
#include "../../../../inc/re_std/cpp/ranges/ranges"


NS_DJINTERP
NS_TESTING

// numbers
//   type: what a walk gives: each element's number, a row's behind the mark.
using numbers = std::vector<long>;

// row_mark
//   constant: stands before a row's elements, and is no element's number.
constexpr long row_mark = -1000L;

// put
//   function: appends an element's number.
template<typename Type>
typename std::enable_if<std::is_convertible<Type, long>::value>::type
put(
    numbers&    _out,
    const Type& _value
)
{
    _out.push_back(static_cast<long>(_value));

    return;
}

// put
//   function: appends a row: the mark, then the row's elements.
template<typename Range>
typename std::enable_if<!std::is_convertible<Range, long>::value>::type
put(
    numbers&     _out,
    const Range& _row
)
{
    _out.push_back(row_mark);

    Range row = _row;
    auto  end = row.end();
    for (auto it = row.begin(); it != end; ++it)
    {
        put(_out, *it);
    }

    return;
}

// forward_walk
//   function: every element from begin() to end().
template<typename View>
numbers forward_walk(
    View&& _view
)
{
    numbers out;

    auto end = _view.end();
    for (auto it = _view.begin(); it != end; ++it)
    {
        put(out, *it);
    }

    return out;
}

// backward_walk
//   function: every element from the last to the first.
template<typename View>
numbers backward_walk(
    View&& _view
)
{
    std::vector<numbers> rows;

    auto it    = _view.end();
    auto begin = _view.begin();
    while (it != begin)
    {
        --it;
        rows.push_back(numbers());
        put(rows.back(), *it);
    }

    // laid out forward again, to be held to the same numbers
    numbers out;
    while (!rows.empty())
    {
        out.insert(out.end(), rows.back().begin(), rows.back().end());
        rows.pop_back();
    }

    return out;
}

// jumps_agree
//   function: whether every jump from one position to another lands where the
// steps between them do, for a random-access view.
template<typename View>
bool jumps_agree(
    View&& _view
)
{
    const auto     begin = _view.begin();
    const auto     end   = _view.end();
    std::ptrdiff_t count = 0;
    for (auto it = begin; it != end; ++it)
    {
        ++count;
    }

    bool right = ((end - begin) == count);
    auto from  = begin;
    for (std::ptrdiff_t i = 0; i <= count; ++i)
    {
        auto to = begin;
        for (std::ptrdiff_t j = 0; j <= count; ++j)
        {
            auto jump = from;
            jump += (j - i);

            right = ( right                     &&
                      (jump == to)              &&
                      ((from + (j - i)) == to)  &&
                      ((from - (i - j)) == to)  &&
                      ((to - from) == (j - i))  &&
                      ((from < to) == (i < j))  &&
                      ((from >= to) == (i >= j)) );
            // the end has no element
            if (j < count)
            {
                numbers stepped;
                numbers indexed;
                put(stepped, *to);
                put(indexed, begin[j]);
                right = ( right && (stepped == indexed) );
                ++to;
            }
        }
        // nor a position after it
        if (i < count)
        {
            ++from;
        }
    }

    return right;
}

// random_values
//   function: up to _most small numbers.
inline std::vector<int> random_values(
    std::mt19937& _random,
    unsigned      _most
)
{
    std::vector<int> values(_random() % (_most + 1u));
    for (int& value : values)
    {
        value = static_cast<int>(_random() % 5u);
    }

    return values;
}

NS_END  // testing
NS_END  // djinterp


#endif  // DJINTERP_TESTING_RE_STD_RANGES_
