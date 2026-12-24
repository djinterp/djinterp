/*******************************************************************************
* djinterp [re_std]                                   algorithm_tests_modify.cpp
*
* re_std's algorithms, block "modify": what copies elements, changes them, drops
* some or puts them in another order.
*
*
* requires:  C++98 <--> C++23
* path:      /tests/re_std/cpp/algorithm/algorithm_tests_modify.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

#include "./algorithm_tests.hpp"  // corresponding header
// std
#include <algorithm>  // what each is compared with
#include <list>       // std::list, for an iterator that only goes forward
#include <vector>     // std::vector<bool>, whose elements are proxies
// re_std
#include "../../../../inc/re_std/cpp/algorithm/copy.hpp"
#include "../../../../inc/re_std/cpp/algorithm/copy_backward.hpp"
#include "../../../../inc/re_std/cpp/algorithm/copy_if.hpp"
#include "../../../../inc/re_std/cpp/algorithm/copy_n.hpp"
#include "../../../../inc/re_std/cpp/algorithm/fill.hpp"
#include "../../../../inc/re_std/cpp/algorithm/fill_n.hpp"
#include "../../../../inc/re_std/cpp/algorithm/next_permutation.hpp"
#include "../../../../inc/re_std/cpp/algorithm/partition.hpp"
#include "../../../../inc/re_std/cpp/algorithm/partition_copy.hpp"
#include "../../../../inc/re_std/cpp/algorithm/prev_permutation.hpp"
#include "../../../../inc/re_std/cpp/algorithm/remove.hpp"
#include "../../../../inc/re_std/cpp/algorithm/remove_copy.hpp"
#include "../../../../inc/re_std/cpp/algorithm/remove_copy_if.hpp"
#include "../../../../inc/re_std/cpp/algorithm/remove_if.hpp"
#include "../../../../inc/re_std/cpp/algorithm/replace.hpp"
#include "../../../../inc/re_std/cpp/algorithm/replace_copy.hpp"
#include "../../../../inc/re_std/cpp/algorithm/replace_if.hpp"
#include "../../../../inc/re_std/cpp/algorithm/reverse.hpp"
#include "../../../../inc/re_std/cpp/algorithm/reverse_copy.hpp"
#include "../../../../inc/re_std/cpp/algorithm/rotate.hpp"
#include "../../../../inc/re_std/cpp/algorithm/rotate_copy.hpp"
#include "../../../../inc/re_std/cpp/algorithm/stable_partition.hpp"
#include "../../../../inc/re_std/cpp/algorithm/swap_ranges.hpp"
#include "../../../../inc/re_std/cpp/algorithm/transform.hpp"
#include "../../../../inc/re_std/cpp/algorithm/unique.hpp"
#include "../../../../inc/re_std/cpp/algorithm/unique_copy.hpp"


NS_DJINTERP
NS_TESTING

/*
tests_algorithm_copy
  Copies, whole or changed on the way.
  Tests the following:
  - copy, copy_backward, copy_n and transform write std's elements and return
    its place
  - copy onto an earlier part of its own range, and copy_backward onto a later
    one
  - replace, replace_if, replace_copy, fill and fill_n
*/
bool
tests_algorithm_copy()
{
    for (unsigned seed = 1u; seed <= ROUNDS; ++seed)
    {
        const DCase   c(seed);
        elements_type a(c.few);
        elements_type b(c.few);

        elements_type to_a(c.few.size() + 2u);
        elements_type to_b(c.few.size() + 2u);

        D_TEST_REQUIRE((std::copy(a.begin(), a.end(), to_a.begin()) -
                        to_a.begin()) ==
                       (re_std::copy(b.begin(), b.end(), to_b.begin()) -
                        to_b.begin()));
        D_TEST_REQUIRE(same(to_a, to_b));
        D_TEST_REQUIRE((std::transform(a.begin(), a.end(), to_a.begin(), DNext()) -
                        to_a.begin()) ==
                       (re_std::transform(b.begin(), b.end(), to_b.begin(), DNext()) -
                        to_b.begin()));
        D_TEST_REQUIRE(same(to_a, to_b));
        D_TEST_REQUIRE((std::replace_copy(a.begin(), a.end(), to_a.begin(), c.wanted, DElement(9, 9)) -
                        to_a.begin()) ==
                       (re_std::replace_copy(b.begin(), b.end(), to_b.begin(), c.wanted, DElement(9, 9)) -
                        to_b.begin()));
        D_TEST_REQUIRE(same(to_a, to_b));
        std::copy_backward(a.begin(), a.end(), to_a.end());
        re_std::copy_backward(b.begin(), b.end(), to_b.end());
        D_TEST_REQUIRE(same(to_a, to_b));
        re_std::copy_n(b.begin(), b.size(), to_b.begin());
        std::copy(a.begin(), a.end(), to_a.begin());
        D_TEST_REQUIRE(same(to_a, to_b));

        // over themselves
        if (a.size() > 2u)
        {
            std::copy(a.begin() + 2, a.end(), a.begin());
            re_std::copy(b.begin() + 2, b.end(), b.begin());
            D_TEST_REQUIRE(same(a, b));
            std::copy_backward(a.begin(), a.end() - 1, a.end());
            re_std::copy_backward(b.begin(), b.end() - 1, b.end());
            D_TEST_REQUIRE(same(a, b));
        }

        std::replace(a.begin(), a.end(), c.wanted, DElement(8, 8));
        re_std::replace(b.begin(), b.end(), c.wanted, DElement(8, 8));
        D_TEST_REQUIRE(same(a, b));
        std::replace_if(a.begin(), a.end(), DOdd(), DElement(6, 6));
        re_std::replace_if(b.begin(), b.end(), DOdd(), DElement(6, 6));
        D_TEST_REQUIRE(same(a, b));
        std::fill_n(a.begin(), c.at, c.wanted);
        re_std::fill_n(b.begin(), c.at, c.wanted);
        D_TEST_REQUIRE(same(a, b));
        std::fill(a.begin(), a.end(), DElement(1, 2));
        re_std::fill(b.begin(), b.end(), DElement(1, 2));
        D_TEST_REQUIRE(same(a, b));
    }

    return true;
}

/*
tests_algorithm_remove
  Elements dropped.
  Tests the following:
  - remove, remove_if and unique leave std's elements before the place they
    return
  - remove_copy, remove_copy_if and unique_copy write them
*/
bool
tests_algorithm_remove()
{
    for (unsigned seed = 1u; seed <= ROUNDS; ++seed)
    {
        const DCase   c(seed);
        elements_type a(c.few);
        elements_type b(c.few);

        elements_type to_a(c.few.size() + 2u);
        elements_type to_b(c.few.size() + 2u);

        D_TEST_REQUIRE((std::remove_copy(a.begin(), a.end(), to_a.begin(), c.wanted) -
                        to_a.begin()) ==
                       (re_std::remove_copy(b.begin(), b.end(), to_b.begin(), c.wanted) -
                        to_b.begin()));
        D_TEST_REQUIRE(same(to_a, to_b));
        D_TEST_REQUIRE((std::remove_copy_if(a.begin(), a.end(), to_a.begin(), DOdd()) -
                        to_a.begin()) ==
                       (re_std::remove_copy_if(b.begin(), b.end(), to_b.begin(), DOdd()) -
                        to_b.begin()));
        D_TEST_REQUIRE(same(to_a, to_b));
        D_TEST_REQUIRE((std::unique_copy(a.begin(), a.end(), to_a.begin()) -
                        to_a.begin()) ==
                       (re_std::unique_copy(b.begin(), b.end(), to_b.begin()) -
                        to_b.begin()));
        D_TEST_REQUIRE(same(to_a, to_b));

        a.erase(std::unique(a.begin(), a.end()), a.end());
        b.erase(re_std::unique(b.begin(), b.end()), b.end());
        D_TEST_REQUIRE(same(a, b));
        a.erase(std::remove(a.begin(), a.end(), c.wanted), a.end());
        b.erase(re_std::remove(b.begin(), b.end(), c.wanted), b.end());
        D_TEST_REQUIRE(same(a, b));
        a.erase(std::remove_if(a.begin(), a.end(), DOdd()), a.end());
        b.erase(re_std::remove_if(b.begin(), b.end(), DOdd()), b.end());
        D_TEST_REQUIRE(same(a, b));
    }

    return true;
}

/*
tests_algorithm_reorder
  The same elements in another order.
  Tests the following:
  - reverse, rotate, swap_ranges, and the copies of the first two
  - rotate of a list, whose iterators only go forward and back
  - reverse of a std::vector<bool>, whose elements are proxies
  - next_permutation and prev_permutation through every order of four, and
    round again
*/
bool
tests_algorithm_reorder()
{
    int four_a[4] = { 1, 2, 2, 3 };
    int four_b[4] = { 1, 2, 2, 3 };

    for (unsigned seed = 1u; seed <= ROUNDS; ++seed)
    {
        const DCase   c(seed);
        elements_type a(c.few);
        elements_type b(c.few);

        std::reverse(a.begin(), a.end());
        re_std::reverse(b.begin(), b.end());
        D_TEST_REQUIRE(same(a, b));
        const std::ptrdiff_t at = static_cast<std::ptrdiff_t>(c.at);

        std::rotate(a.begin(), a.begin() + at, a.end());
        re_std::rotate(b.begin(), b.begin() + at, b.end());
        D_TEST_REQUIRE(same(a, b));
        elements_type to_a(c.few.size() + 2u);
        elements_type to_b(c.few.size() + 2u);

        std::reverse_copy(a.begin(), a.end(), to_a.begin());
        re_std::reverse_copy(b.begin(), b.end(), to_b.begin());
        D_TEST_REQUIRE(same(to_a, to_b));
        std::rotate_copy(a.begin(), a.begin() + at, a.end(), to_a.begin());
        re_std::rotate_copy(b.begin(), b.begin() + at, b.end(), to_b.begin());
        D_TEST_REQUIRE(same(to_a, to_b));
        std::swap_ranges(a.begin(), a.end(), to_a.begin());
        re_std::swap_ranges(b.begin(), b.end(), to_b.begin());
        D_TEST_REQUIRE( (same(a, b)) &&
                        (same(to_a, to_b)) );

        std::list<DElement>           chain(b.begin(), b.end());
        std::list<DElement>::iterator middle = chain.begin();

        std::advance(middle, at);
        std::rotate(a.begin(), a.begin() + at, a.end());
        re_std::rotate(chain.begin(), middle, chain.end());
        D_TEST_REQUIRE(same(a, elements_type(chain.begin(), chain.end())));

        std::vector<bool> bits_a;

        for (std::size_t i = 0u; i < c.few.size(); ++i)
        {
            bits_a.push_back(DOdd()(c.few[i]));
        }

        std::vector<bool> bits_b(bits_a);

        std::reverse(bits_a.begin(), bits_a.end());
        re_std::reverse(bits_b.begin(), bits_b.end());
        D_TEST_REQUIRE(bits_a == bits_b);
        D_TEST_REQUIRE(std::next_permutation(four_a, four_a + 4) ==
                       re_std::next_permutation(four_b, four_b + 4));
        D_TEST_REQUIRE(std::equal(four_a, four_a + 4, four_b));

        // back twice as often as not, from the end round to the start
        if ((seed % 3u) == 0u)
        {
            D_TEST_REQUIRE(std::prev_permutation(four_a, four_a + 4) ==
                           re_std::prev_permutation(four_b, four_b + 4));
            D_TEST_REQUIRE(std::equal(four_a, four_a + 4, four_b));
        }
    }

    return true;
}

/*
tests_algorithm_partition
  Elements that pass before those that do not.
  Tests the following:
  - partition puts them so, whatever their order within
  - stable_partition keeps their order, as std's does
  - partition_copy and copy_if write the two parts, from C++11, where std has
    them to compare
*/
bool
tests_algorithm_partition()
{
    for (unsigned seed = 1u; seed <= ROUNDS; ++seed)
    {
        const DCase   c(seed);
        elements_type a(c.few);
        elements_type b(c.few);

        const std::ptrdiff_t odd = re_std::partition(b.begin(), b.end(),
                                                     DOdd()) - b.begin();

        D_TEST_REQUIRE(odd == std::count_if(a.begin(), a.end(), DOdd()));

        for (std::size_t i = 0u; i < b.size(); ++i)
        {
            D_TEST_REQUIRE(DOdd()(b[i]) ==
                           (static_cast<std::ptrdiff_t>(i) < odd));
        }

        std::sort(b.begin(), b.end());
        D_TEST_REQUIRE(b == c.sorted);
        b = c.few;
        D_TEST_REQUIRE((std::stable_partition(a.begin(), a.end(), DOdd()) - a.begin()) ==
                       (re_std::stable_partition(b.begin(), b.end(), DOdd()) - b.begin()));
        D_TEST_REQUIRE(same(a, b));

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
        elements_type to_a(c.few.size() + 2u);
        elements_type to_b(c.few.size() + 2u);
        elements_type no_a(c.few.size() + 2u);
        elements_type no_b(c.few.size() + 2u);

        a = c.few;
        b = c.few;
        std::partition_copy(a.begin(), a.end(),
                            to_a.begin(), no_a.begin(), DOdd());
        re_std::partition_copy(b.begin(), b.end(),
                               to_b.begin(), no_b.begin(), DOdd());
        D_TEST_REQUIRE( (same(to_a, to_b)) &&
                        (same(no_a, no_b)) );
        std::copy_if(a.begin(), a.end(), no_a.begin(), DOdd());
        re_std::copy_if(b.begin(), b.end(), no_b.begin(), DOdd());
        D_TEST_REQUIRE(same(no_a, no_b));
#endif
    }

    return true;
}

NS_END  // testing
NS_END  // djinterp
