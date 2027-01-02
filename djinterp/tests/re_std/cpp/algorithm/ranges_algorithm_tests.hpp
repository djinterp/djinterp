/*******************************************************************************
* djinterp [re_std]                                   ranges_algorithm_tests.hpp
*
*   What the suites of ranges' algorithms share: elements that have a key and
* remember their place, an end that is of another type than what goes towards
* it, the ranges that they are tried over, and a count of what was right.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/re_std/cpp/algorithm/ranges_algorithm_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef DJINTERP_TEST_RE_STD_RANGES_ALGORITHM_TESTS_HPP
#define DJINTERP_TEST_RE_STD_RANGES_ALGORITHM_TESTS_HPP 1

// std
#include <algorithm>     // what each is compared with
#include <deque>         // std::deque
#include <forward_list>  // std::forward_list
#include <iterator>      // std::back_inserter, std::distance
#include <list>          // std::list
#include <random>        // std::mt19937
#include <vector>        // std::vector
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// re_std
#include "../../../../inc/re_std/cpp/algorithm/algorithm"  // tested here
#include "../../../../inc/re_std/cpp/ranges/ranges"        // the ranges


NS_DJINTERP
NS_TESTING

namespace ranges = re_std::ranges;

// record
//   struct: a key, by which it is ordered, and the place that it had at first.
struct record
{
    int key;
    int place;
};

inline
bool
operator==(
    const record& _a,
    const record& _b
)
{
    return ( (_a.key == _b.key) &&
             (_a.place == _b.place) );
}

inline
bool
operator<(
    const record& _a,
    const record& _b
)
{
    return _a.key < _b.key;
}

// ints, records
//   types: what is given, and what is expected.
using ints    = std::vector<int>;
using records = std::vector<record>;

// is_odd, odd_key
//   functors: a predicate, of a number and of a record's key.
struct is_odd
{
    RE_STD_CONSTEXPR
    bool
    operator()(
        int _x
    ) const
    {
        return ( (_x % 2) != 0 );
    }
};

struct odd_key
{
    bool
    operator()(
        const record& _r
    ) const
    {
        return ( (_r.key % 2) != 0 );
    }
};

// same_key
//   functor: whether two records have one key.
struct same_key
{
    bool
    operator()(
        const record& _a,
        const record& _b
    ) const
    {
        return _a.key == _b.key;
    }
};

// negated, squared, summed
//   functors: a number's opposite, its square, and the sum of two.
struct negated
{
    RE_STD_CONSTEXPR
    int
    operator()(
        int _x
    ) const
    {
        return -_x;
    }
};

struct squared
{
    RE_STD_CONSTEXPR
    int
    operator()(
        int _x
    ) const
    {
        return _x * _x;
    }
};

struct summed
{
    RE_STD_CONSTEXPR
    int
    operator()(
        int _a,
        int _b
    ) const
    {
        return _a + _b;
    }
};

// until
//   struct: an end that is not of the iterator's type.
template<typename Iter>
struct until
{
    Iter end;

    friend
    RE_STD_CONSTEXPR
    bool
    operator==(
        const Iter&  _at,
        const until& _last
    )
    {
        return _at == _last.end;
    }

    friend
    RE_STD_CONSTEXPR
    bool
    operator==(
        const until& _last,
        const Iter&  _at
    )
    {
        return _at == _last.end;
    }

    friend
    RE_STD_CONSTEXPR
    bool
    operator!=(
        const Iter&  _at,
        const until& _last
    )
    {
        return !(_at == _last.end);
    }

    friend
    RE_STD_CONSTEXPR
    bool
    operator!=(
        const until& _last,
        const Iter&  _at
    )
    {
        return !(_at == _last.end);
    }
};

// end_of
//   function: a container's end, as a type of its own.
template<typename Container>
auto
end_of(
    Container& _c
) -> until<decltype(_c.begin())>
{
    return { _c.end() };
}

// at
//   function: how far an iterator is from a container's beginning.
template<typename Container,
         typename Iter>
long
at(
    const Container& _c,
    Iter             _i
)
{
    return static_cast<long>(
        std::distance(_c.begin(), typename Container::const_iterator(_i)));
}

// place
//   function: a container's element of a number.
template<typename Container>
auto
place(
    Container& _c,
    long       _n
) -> decltype(_c.begin())
{
    return ranges::next(_c.begin(), _n);
}

// all_of_it
//   function: what a container has, as a vector.
template<typename Container>
std::vector<typename Container::value_type>
all_of_it(
    const Container& _c
)
{
    return std::vector<typename Container::value_type>(_c.begin(), _c.end());
}

// what
//   function: what is between two iterators, as a vector.
template<typename Iter>
std::vector<typename std::iterator_traits<Iter>::value_type>
what(
    Iter _first,
    Iter _last
)
{
    return std::vector<typename std::iterator_traits<Iter>::value_type>(_first,
                                                                       _last);
}

// verdict
//   struct: whether everything was right so far.
struct verdict
{
    bool right;

    verdict()
        : right(true)
    {}

    // same
    //   function: two values that have to be equal.
    template<typename TypeA,
             typename TypeB>
    void
    same(
        const TypeA& _a,
        const TypeB& _b
    )
    {
        right = ( (right) &&
                  (_a == _b) );

        return;
    }

    // holds
    //   function: what has to be true.
    void
    holds(
        bool _it
    )
    {
        right = ( (right) &&
                  (_it) );

        return;
    }
};

// some
//   function: up to a number of random values below another.
inline
ints
some(
    std::mt19937& _random,
    unsigned      _most,
    unsigned      _below
)
{
    ints out(_random() % (_most + 1u));
    for (int& x : out)
    {
        x = static_cast<int>(_random() % _below);
    }

    return out;
}

// some_records
//   function: the same as records.
inline
records
some_records(
    std::mt19937& _random,
    unsigned      _most,
    unsigned      _below
)
{
    records out;
    for (int x : some(_random, _most, _below))
    {
        out.push_back(record{ x, static_cast<int>(out.size()) });
    }

    return out;
}

// sorted
//   function: a sorted copy, what is equal in its order.
template<typename Type>
std::vector<Type>
sorted(
    std::vector<Type> _v
)
{
    std::stable_sort(_v.begin(), _v.end());

    return _v;
}

NS_END  // testing
NS_END  // djinterp


#endif  // DJINTERP_TEST_RE_STD_RANGES_ALGORITHM_TESTS_HPP
