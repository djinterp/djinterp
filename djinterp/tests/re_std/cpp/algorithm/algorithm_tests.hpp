/*******************************************************************************
* djinterp [re_std]                                          algorithm_tests.hpp
*
* The suite of re_std's algorithms, of how it swaps, and of how its tuples
* compare, in DTest's C face (modules/test/c/test_suite.h), so that it runs at
* every level from C++98 to C++23. The algorithms run on a vector of random
* elements beside std's own on a copy, and must leave the same elements and
* return the same place. An element carries a number of its own besides its key,
* so that which of two equal elements goes where is compared too.
*
*
* requires:  C++98 <--> C++23
* path:      /tests/re_std/cpp/algorithm/algorithm_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_TESTS_ALGORITHM_ALGORITHM_TESTS_HPP
#define RE_STD_TESTS_ALGORITHM_ALGORITHM_TESTS_HPP 1

// std
#include <algorithm>  // std::stable_sort
#include <cstddef>    // std::size_t
#include <vector>     // std::vector
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*


NS_DJINTERP
NS_TESTING

// DElement
//   struct: a key, which orders and equals, and a number that does neither.
struct DElement
{
    int key;
    int number;

    DElement()
        : key(0),
          number(0)
    {}

    DElement(
        int _key,
        int _number
    )
        : key(_key),
          number(_number)
    {}
};

inline
bool operator<(
    const DElement& _left,
    const DElement& _right
)
{
    return (_left.key < _right.key);
}

inline
bool operator==(
    const DElement& _left,
    const DElement& _right
)
{
    return (_left.key == _right.key);
}

inline
bool operator!=(
    const DElement& _left,
    const DElement& _right
)
{
    return (_left.key != _right.key);
}

typedef std::vector<DElement> elements_type;

// DOdd, DGreater, DNext
//   structs: a predicate, an ordering and a map, for the algorithms to call.
struct DOdd
{
    bool operator()(
        const DElement& _element
    ) const
    {
        return ((_element.key % 2) != 0);
    }
};

struct DGreater
{
    bool operator()(
        const DElement& _left,
        const DElement& _right
    ) const
    {
        return (_right.key < _left.key);
    }
};

struct DNext
{
    DElement operator()(
        const DElement& _element
    ) const
    {
        return DElement(_element.key + 1, _element.number);
    }
};

// same
//   function: true when two vectors hold the same elements in one order, by
// number as well as by key.
inline
bool
same(
    const elements_type& _left,
    const elements_type& _right
)
{
    if (_left.size() != _right.size())
    {
        return false;
    }

    for (std::size_t i = 0u; i < _left.size(); ++i)
    {
        if ( (_left[i].key != _right[i].key) ||
             (_left[i].number != _right[i].number) )
        {
            return false;
        }
    }

    return true;
}

// DCase
//   struct: one round's elements: a few, another few, each sorted too, an
// element to look for, and a place in the first.
struct DCase
{
    elements_type few;
    elements_type other;
    elements_type sorted;
    elements_type other_sorted;
    DElement      wanted;
    std::size_t   at;

    explicit
    DCase(
        unsigned _seed
    )
        : few(),
          other(),
          sorted(),
          other_sorted(),
          wanted(),
          at(0u),
          m_state((_seed * 2654435761u) + 1u)
    {
        m_fill(few, m_random(40u), 1u + m_random(8u));
        m_fill(other, m_random(8u), 1u + m_random(8u));
        sorted       = few;
        other_sorted = other;
        std::stable_sort(sorted.begin(), sorted.end());
        std::stable_sort(other_sorted.begin(), other_sorted.end());
        wanted = DElement(static_cast<int>(m_random(8u)), 777);
        at     = m_random(static_cast<unsigned>(few.size()) + 1u);
    }

private:
    unsigned m_random(
        unsigned _below
    )
    {
        m_state ^= m_state << 13;
        m_state ^= m_state >> 17;
        m_state ^= m_state << 5;

        return (m_state >> 3) % _below;
    }

    void m_fill(
        elements_type& _out,
        unsigned       _size,
        unsigned       _keys
    )
    {
        for (unsigned i = 0u; i < _size; ++i)
        {
            _out.push_back(DElement(static_cast<int>(m_random(_keys)),
                                    static_cast<int>(i)));
        }

        return;
    }

    unsigned m_state;
};

// ROUNDS
//   constant: the random cases each test runs.
enum
{
    ROUNDS = 400
};

// - block: search (algorithm_tests_search.cpp)
bool tests_algorithm_find();
bool tests_algorithm_count();
bool tests_algorithm_bounds();
bool tests_algorithm_quantifiers();

// - block: modify (algorithm_tests_modify.cpp)
bool tests_algorithm_copy();
bool tests_algorithm_remove();
bool tests_algorithm_reorder();
bool tests_algorithm_partition();

// - block: order (algorithm_tests_order.cpp)
bool tests_algorithm_sort();
bool tests_algorithm_heap();
bool tests_algorithm_sets();
bool tests_algorithm_extremes();

// - block: effort (algorithm_tests_effort.cpp)
bool tests_algorithm_mixed();
bool tests_algorithm_effort();
bool tests_algorithm_counts();
bool tests_algorithm_forward();
bool tests_algorithm_copies();
bool tests_algorithm_constant();

// - block: swap (algorithm_tests_swap.cpp)
bool tests_swap_values();
bool tests_swap_members();
bool tests_swap_traits();

// - block: compare (algorithm_tests_compare.cpp)
bool tests_tuple_get_by_type();
bool tests_tuple_order();
bool tests_order_categories();

/**
 * @brief The suite as DTest runs it: a block for each file, a row a test.
 *
 * @return the module spec.
 */
const struct dj_test_module_spec* tests_re_std_algorithm_spec();

NS_END  // testing
NS_END  // djinterp


#endif  // RE_STD_TESTS_ALGORITHM_ALGORITHM_TESTS_HPP
