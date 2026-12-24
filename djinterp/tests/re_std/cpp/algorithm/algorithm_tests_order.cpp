/*******************************************************************************
* djinterp [re_std]                                    algorithm_tests_order.cpp
*
* re_std's algorithms, block "order": what sorts, what keeps a heap, what merges
* two sorted ranges, and what gives the least and the greatest.
*
*
* requires:  C++98 <--> C++23
* path:      /tests/re_std/cpp/algorithm/algorithm_tests_order.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

#include "./algorithm_tests.hpp"  // corresponding header
// std
#include <algorithm>  // what each is compared with
#include <complex>    // std::complex, a std type with no swap of its own
// re_std
#include "../../../../inc/re_std/cpp/algorithm/includes.hpp"
#include "../../../../inc/re_std/cpp/algorithm/inplace_merge.hpp"
#include "../../../../inc/re_std/cpp/algorithm/is_heap.hpp"
#include "../../../../inc/re_std/cpp/algorithm/is_heap_until.hpp"
#include "../../../../inc/re_std/cpp/algorithm/lexicographical_compare.hpp"
#include "../../../../inc/re_std/cpp/algorithm/make_heap.hpp"
#include "../../../../inc/re_std/cpp/algorithm/max.hpp"
#include "../../../../inc/re_std/cpp/algorithm/max_element.hpp"
#include "../../../../inc/re_std/cpp/algorithm/merge.hpp"
#include "../../../../inc/re_std/cpp/algorithm/min.hpp"
#include "../../../../inc/re_std/cpp/algorithm/min_element.hpp"
#include "../../../../inc/re_std/cpp/algorithm/minmax.hpp"
#include "../../../../inc/re_std/cpp/algorithm/minmax_element.hpp"
#include "../../../../inc/re_std/cpp/algorithm/nth_element.hpp"
#include "../../../../inc/re_std/cpp/algorithm/partial_sort.hpp"
#include "../../../../inc/re_std/cpp/algorithm/partial_sort_copy.hpp"
#include "../../../../inc/re_std/cpp/algorithm/pop_heap.hpp"
#include "../../../../inc/re_std/cpp/algorithm/push_heap.hpp"
#include "../../../../inc/re_std/cpp/algorithm/set_difference.hpp"
#include "../../../../inc/re_std/cpp/algorithm/set_intersection.hpp"
#include "../../../../inc/re_std/cpp/algorithm/set_symmetric_difference.hpp"
#include "../../../../inc/re_std/cpp/algorithm/set_union.hpp"
#include "../../../../inc/re_std/cpp/algorithm/sort.hpp"
#include "../../../../inc/re_std/cpp/algorithm/sort_heap.hpp"
#include "../../../../inc/re_std/cpp/algorithm/stable_sort.hpp"


NS_DJINTERP
NS_TESTING

namespace
{
    // DByReal
    //   struct: an order for complex numbers.
    struct DByReal
    {
        bool operator()(
            const std::complex<double>& _left,
            const std::complex<double>& _right
        ) const
        {
            return (_left.real() < _right.real());
        }
    };

    // same_keys
    //   function: true when two vectors have the same keys in one order; which
    // of two equal elements comes first is not said.
    bool
    same_keys(
        const elements_type& _left,
        const elements_type& _right
    )
    {
        return ( (_left.size() == _right.size()) &&
                 (std::equal(_left.begin(), _left.end(), _right.begin())) );
    }
}

/*
tests_algorithm_sort
  Elements put in order.
  Tests the following:
  - sort gives the sorted keys, by < and by an ordering given
  - stable_sort gives std's order of equal elements too
  - partial_sort and partial_sort_copy give the first of them, and nth_element
    the one at a place, with none greater before it
  - sort of a std type that has no swap of its own
*/
bool
tests_algorithm_sort()
{
    for (unsigned seed = 1u; seed <= ROUNDS; ++seed)
    {
        const DCase   c(seed);
        elements_type a(c.few);
        elements_type b(c.few);

        re_std::sort(b.begin(), b.end());
        D_TEST_REQUIRE(same_keys(b, c.sorted));
        re_std::sort(b.begin(), b.end(), DGreater());
        std::reverse(b.begin(), b.end());
        D_TEST_REQUIRE(same_keys(b, c.sorted));
        b = c.few;
        re_std::stable_sort(b.begin(), b.end());
        D_TEST_REQUIRE(same(b, c.sorted));
        b = c.few;
        std::stable_sort(a.begin(), a.end(), DGreater());
        re_std::stable_sort(b.begin(), b.end(), DGreater());
        D_TEST_REQUIRE(same(a, b));

        const std::ptrdiff_t at = static_cast<std::ptrdiff_t>(c.at);
        elements_type        first(c.at);
        const elements_type  front(c.sorted.begin(), c.sorted.begin() + at);

        b = c.few;
        D_TEST_REQUIRE(re_std::partial_sort_copy(b.begin(), b.end(),
                                                 first.begin(), first.end()) ==
                       first.end());
        D_TEST_REQUIRE(same_keys(first, front));
        re_std::partial_sort(b.begin(), b.begin() + at, b.end());
        D_TEST_REQUIRE(same_keys(elements_type(b.begin(), b.begin() + at),
                                 front));

        if (c.at < b.size())
        {
            b = c.few;
            re_std::nth_element(b.begin(), b.begin() + at, b.end());
            D_TEST_REQUIRE(b[c.at] == c.sorted[c.at]);

            for (std::size_t i = 0u; i < b.size(); ++i)
            {
                D_TEST_REQUIRE((i < c.at) ? !(b[c.at] < b[i])
                                          : !(b[i] < b[c.at]));
            }
        }

        std::vector<std::complex<double> > numbers;

        for (std::size_t i = 0u; i < c.few.size(); ++i)
        {
            numbers.push_back(std::complex<double>(c.few[i].key, 1.0));
        }

        re_std::sort(numbers.begin(), numbers.end(), DByReal());

        for (std::size_t i = 0u; i < numbers.size(); ++i)
        {
            D_TEST_REQUIRE(numbers[i].real() == c.sorted[i].key);
        }
    }

    return true;
}

/*
tests_algorithm_heap
  A heap kept.
  Tests the following:
  - make_heap, and push_heap of one more, give a heap by std's own reading of
    one
  - pop_heap puts the greatest last and leaves a heap; sort_heap sorts
  - is_heap and is_heap_until agree with std's, from C++11
*/
bool
tests_algorithm_heap()
{
    for (unsigned seed = 1u; seed <= ROUNDS; ++seed)
    {
        const DCase   c(seed);
        elements_type a(c.few);
        elements_type b(c.few);

        re_std::make_heap(b.begin(), b.end());
        b.push_back(c.wanted);
        re_std::push_heap(b.begin(), b.end());

        // each parent is no less than its children
        for (std::size_t i = 1u; i < b.size(); ++i)
        {
            D_TEST_REQUIRE(!(b[(i - 1u) / 2u] < b[i]));
        }

        const DElement most = b.front();

        re_std::pop_heap(b.begin(), b.end());
        D_TEST_REQUIRE(b.back() == most);
        b.pop_back();
        D_TEST_REQUIRE(re_std::is_heap(b.begin(), b.end()));
        re_std::sort_heap(b.begin(), b.end());

        for (std::size_t i = 1u; i < b.size(); ++i)
        {
            D_TEST_REQUIRE(!(b[i] < b[i - 1u]));
        }

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
        b = c.few;
        D_TEST_REQUIRE((std::is_heap_until(a.begin(), a.end()) - a.begin()) ==
                       (re_std::is_heap_until(b.begin(), b.end()) - b.begin()));
        D_TEST_REQUIRE(std::is_heap(a.begin(), a.end()) ==
                       re_std::is_heap(b.begin(), b.end()));
#endif
    }

    return true;
}

/*
tests_algorithm_sets
  Two sorted ranges as one.
  Tests the following:
  - merge, set_union, set_intersection, set_difference and
    set_symmetric_difference write std's elements, taking the same one of two
    equal
  - inplace_merge of two sorted parts
  - includes, and lexicographical_compare each way
*/
bool
tests_algorithm_sets()
{
    for (unsigned seed = 1u; seed <= ROUNDS; ++seed)
    {
        const DCase   c(seed);
        elements_type a(c.few);
        elements_type b(c.few);

        elements_type to_a(c.few.size() + c.other.size());
        elements_type to_b(c.few.size() + c.other.size());

        D_TEST_REQUIRE((std::merge(c.sorted.begin(), c.sorted.end(),
                                c.other_sorted.begin(), c.other_sorted.end(),
                                to_a.begin()) - to_a.begin()) ==
                       (re_std::merge(c.sorted.begin(), c.sorted.end(),
                                   c.other_sorted.begin(),
                                   c.other_sorted.end(),
                                   to_b.begin()) - to_b.begin()));
        D_TEST_REQUIRE(same(to_a, to_b));
        D_TEST_REQUIRE((std::set_union(c.sorted.begin(), c.sorted.end(),
                                c.other_sorted.begin(), c.other_sorted.end(),
                                to_a.begin()) - to_a.begin()) ==
                       (re_std::set_union(c.sorted.begin(), c.sorted.end(),
                                   c.other_sorted.begin(),
                                   c.other_sorted.end(),
                                   to_b.begin()) - to_b.begin()));
        D_TEST_REQUIRE(same(to_a, to_b));
        D_TEST_REQUIRE((std::set_intersection(c.sorted.begin(), c.sorted.end(),
                                c.other_sorted.begin(), c.other_sorted.end(),
                                to_a.begin()) - to_a.begin()) ==
                       (re_std::set_intersection(c.sorted.begin(), c.sorted.end(),
                                   c.other_sorted.begin(),
                                   c.other_sorted.end(),
                                   to_b.begin()) - to_b.begin()));
        D_TEST_REQUIRE(same(to_a, to_b));
        D_TEST_REQUIRE((std::set_difference(c.sorted.begin(), c.sorted.end(),
                                c.other_sorted.begin(), c.other_sorted.end(),
                                to_a.begin()) - to_a.begin()) ==
                       (re_std::set_difference(c.sorted.begin(), c.sorted.end(),
                                   c.other_sorted.begin(),
                                   c.other_sorted.end(),
                                   to_b.begin()) - to_b.begin()));
        D_TEST_REQUIRE(same(to_a, to_b));
        D_TEST_REQUIRE((std::set_symmetric_difference(c.sorted.begin(), c.sorted.end(),
                                c.other_sorted.begin(), c.other_sorted.end(),
                                to_a.begin()) - to_a.begin()) ==
                       (re_std::set_symmetric_difference(c.sorted.begin(), c.sorted.end(),
                                   c.other_sorted.begin(),
                                   c.other_sorted.end(),
                                   to_b.begin()) - to_b.begin()));
        D_TEST_REQUIRE(same(to_a, to_b));
        D_TEST_REQUIRE(std::includes(c.sorted.begin(), c.sorted.end(),
                                     c.other_sorted.begin(),
                                     c.other_sorted.end()) ==
                       re_std::includes(c.sorted.begin(), c.sorted.end(),
                                        c.other_sorted.begin(),
                                        c.other_sorted.end()));
        D_TEST_REQUIRE(std::lexicographical_compare(a.begin(), a.end(),
                                                    c.other.begin(),
                                                    c.other.end()) ==
                       re_std::lexicographical_compare(b.begin(), b.end(),
                                                       c.other.begin(),
                                                       c.other.end()));
        D_TEST_REQUIRE(std::lexicographical_compare(c.other.begin(),
                                                    c.other.end(),
                                                    a.begin(), a.end()) ==
                       re_std::lexicographical_compare(c.other.begin(),
                                                       c.other.end(),
                                                       b.begin(), b.end()));

        const std::ptrdiff_t at = static_cast<std::ptrdiff_t>(c.at);

        std::stable_sort(a.begin(), a.begin() + at);
        std::stable_sort(a.begin() + at, a.end());
        b = a;
        std::inplace_merge(a.begin(), a.begin() + at, a.end());
        re_std::inplace_merge(b.begin(), b.begin() + at, b.end());
        D_TEST_REQUIRE(same(a, b));
    }

    return true;
}

/*
tests_algorithm_extremes
  The least and the greatest.
  Tests the following:
  - min and max give std's one of two equal, by < and by an ordering given
  - min_element, max_element and minmax_element give std's place
  - from C++11, min, max and minmax of a list
*/
bool
tests_algorithm_extremes()
{
    for (unsigned seed = 1u; seed <= ROUNDS; ++seed)
    {
        const DCase   c(seed);
        elements_type a(c.few);
        elements_type b(c.few);

        const DElement twin(c.wanted.key, 1);
        const DElement more(c.wanted.key + 1, 2);

        D_TEST_REQUIRE( (&(re_std::min)(c.wanted, twin) == &c.wanted)  &&
                        (&(re_std::max)(c.wanted, twin) == &c.wanted)  &&
                        (&(re_std::min)(more, twin) == &twin)          &&
                        (&(re_std::max)(twin, more) == &more) );
        D_TEST_REQUIRE( (&(re_std::min)(twin, more, DGreater()) == &more) &&
                        (&(re_std::max)(twin, more, DGreater()) == &twin) );
        D_TEST_REQUIRE(re_std::minmax(more, twin).first.number == 1);
        D_TEST_REQUIRE((std::min_element(a.begin(), a.end()) - a.begin()) ==
                       (re_std::min_element(b.begin(), b.end()) - b.begin()));
        D_TEST_REQUIRE((std::max_element(a.begin(), a.end()) - a.begin()) ==
                       (re_std::max_element(b.begin(), b.end()) - b.begin()));
        D_TEST_REQUIRE((std::max_element(a.begin(), a.end(), DGreater()) - a.begin()) ==
                       (re_std::max_element(b.begin(), b.end(), DGreater()) - b.begin()));

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
        D_TEST_REQUIRE((std::minmax_element(a.begin(), a.end()).second -
                        a.begin()) ==
                       (re_std::minmax_element(b.begin(), b.end()).second -
                        b.begin()));
        D_TEST_REQUIRE( ((re_std::min)({ more, twin, c.wanted }).number == 1) &&
                        ((re_std::max)({ twin, more, c.wanted }).number == 2) );
        D_TEST_REQUIRE(re_std::minmax({ twin, c.wanted }).second.number == 777);
#endif
    }

    return true;
}

NS_END  // testing
NS_END  // djinterp
