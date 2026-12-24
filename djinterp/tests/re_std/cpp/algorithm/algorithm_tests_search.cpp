/*******************************************************************************
* djinterp [re_std]                                   algorithm_tests_search.cpp
*
* re_std's algorithms, block "search": what finds an element or a run of them,
* counts them, or says whether they are all, any, sorted or the same.
*
*
* requires:  C++98 <--> C++23
* path:      /tests/re_std/cpp/algorithm/algorithm_tests_search.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

#include "./algorithm_tests.hpp"  // corresponding header
// std
#include <algorithm>  // what each is compared with
#include <list>       // std::list, for an iterator that is no pointer
// re_std
#include "../../../../inc/re_std/cpp/algorithm/adjacent_find.hpp"
#include "../../../../inc/re_std/cpp/algorithm/all_of.hpp"
#include "../../../../inc/re_std/cpp/algorithm/any_of.hpp"
#include "../../../../inc/re_std/cpp/algorithm/binary_search.hpp"
#include "../../../../inc/re_std/cpp/algorithm/count.hpp"
#include "../../../../inc/re_std/cpp/algorithm/count_if.hpp"
#include "../../../../inc/re_std/cpp/algorithm/equal.hpp"
#include "../../../../inc/re_std/cpp/algorithm/equal_range.hpp"
#include "../../../../inc/re_std/cpp/algorithm/find.hpp"
#include "../../../../inc/re_std/cpp/algorithm/find_end.hpp"
#include "../../../../inc/re_std/cpp/algorithm/find_first_of.hpp"
#include "../../../../inc/re_std/cpp/algorithm/find_if.hpp"
#include "../../../../inc/re_std/cpp/algorithm/find_if_not.hpp"
#include "../../../../inc/re_std/cpp/algorithm/is_partitioned.hpp"
#include "../../../../inc/re_std/cpp/algorithm/is_permutation.hpp"
#include "../../../../inc/re_std/cpp/algorithm/is_sorted.hpp"
#include "../../../../inc/re_std/cpp/algorithm/is_sorted_until.hpp"
#include "../../../../inc/re_std/cpp/algorithm/lower_bound.hpp"
#include "../../../../inc/re_std/cpp/algorithm/mismatch.hpp"
#include "../../../../inc/re_std/cpp/algorithm/none_of.hpp"
#include "../../../../inc/re_std/cpp/algorithm/partition_point.hpp"
#include "../../../../inc/re_std/cpp/algorithm/search.hpp"
#include "../../../../inc/re_std/cpp/algorithm/search_n.hpp"
#include "../../../../inc/re_std/cpp/algorithm/upper_bound.hpp"


NS_DJINTERP
NS_TESTING

/*
tests_algorithm_find
  Where an element, or a run of them, is.
  Tests the following:
  - find, find_if, find_first_of, find_end, search and search_n give std's
    place, the end included
  - the run looked for is one that is there, one that may be, and an empty one
*/
bool
tests_algorithm_find()
{
    for (unsigned seed = 1u; seed <= ROUNDS; ++seed)
    {
        const DCase   c(seed);
        elements_type a(c.few);
        elements_type b(c.few);

        D_TEST_REQUIRE((std::find(a.begin(), a.end(), c.wanted) - a.begin()) ==
                       (re_std::find(b.begin(), b.end(), c.wanted) - b.begin()));
        D_TEST_REQUIRE((std::find_if(a.begin(), a.end(), DOdd()) - a.begin()) ==
                       (re_std::find_if(b.begin(), b.end(), DOdd()) - b.begin()));
        D_TEST_REQUIRE((std::find_first_of(a.begin(), a.end(),
                                   c.other.begin(), c.other.end()) - a.begin()) ==
                       (re_std::find_first_of(b.begin(), b.end(),
                                   c.other.begin(), c.other.end()) - b.begin()));
        D_TEST_REQUIRE((std::find_end(a.begin(), a.end(),
                              c.other.begin(), c.other.end()) - a.begin()) ==
                       (re_std::find_end(b.begin(), b.end(),
                              c.other.begin(), c.other.end()) - b.begin()));
        D_TEST_REQUIRE((std::search(a.begin(), a.end(),
                            c.other.begin(), c.other.end()) - a.begin()) ==
                       (re_std::search(b.begin(), b.end(),
                            c.other.begin(), c.other.end()) - b.begin()));

        // a run that is there
        const elements_type run(c.few.begin() +
                                    static_cast<std::ptrdiff_t>(c.at / 2u),
                                c.few.begin() +
                                    static_cast<std::ptrdiff_t>(c.at));

        D_TEST_REQUIRE((std::find_end(a.begin(), a.end(),
                              run.begin(), run.end()) - a.begin()) ==
                       (re_std::find_end(b.begin(), b.end(),
                              run.begin(), run.end()) - b.begin()));
        D_TEST_REQUIRE((std::search(a.begin(), a.end(),
                            run.begin(), run.end(), DGreater()) - a.begin()) ==
                       (re_std::search(b.begin(), b.end(),
                            run.begin(), run.end(), DGreater()) - b.begin()));
        D_TEST_REQUIRE((std::search_n(a.begin(), a.end(), 2, c.wanted) - a.begin()) ==
                       (re_std::search_n(b.begin(), b.end(), 2, c.wanted) - b.begin()));
        D_TEST_REQUIRE(same(a, b));
    }

    return true;
}

/*
tests_algorithm_count
  How many there are, and where two ranges part.
  Tests the following:
  - count and count_if give std's numbers, and adjacent_find its place
  - mismatch gives the place a changed element is at; equal says no there, and
    yes without it
  - the forms with a second end find two lengths unequal
*/
bool
tests_algorithm_count()
{
    for (unsigned seed = 1u; seed <= ROUNDS; ++seed)
    {
        const DCase   c(seed);
        elements_type a(c.few);
        elements_type b(c.few);

        D_TEST_REQUIRE(std::count(a.begin(), a.end(), c.wanted) ==
                       re_std::count(b.begin(), b.end(), c.wanted));
        D_TEST_REQUIRE(std::count_if(a.begin(), a.end(), DOdd()) ==
                       re_std::count_if(b.begin(), b.end(), DOdd()));
        D_TEST_REQUIRE((std::adjacent_find(a.begin(), a.end()) - a.begin()) ==
                       (re_std::adjacent_find(b.begin(), b.end()) - b.begin()));
        D_TEST_REQUIRE((std::adjacent_find(a.begin(), a.end(), DGreater()) - a.begin()) ==
                       (re_std::adjacent_find(b.begin(), b.end(), DGreater()) - b.begin()));
        D_TEST_REQUIRE( (re_std::equal(a.begin(), a.end(), b.begin()))  &&
                        (re_std::equal(a.begin(), a.end(),
                                       b.begin(), b.end())) );

        // one element of the second changed
        if (c.at < b.size())
        {
            b[c.at].key += 1;

            D_TEST_REQUIRE((re_std::mismatch(a.begin(), a.end(),
                                             b.begin()).first - a.begin()) ==
                           static_cast<std::ptrdiff_t>(c.at));
            D_TEST_REQUIRE( (!re_std::equal(a.begin(), a.end(), b.begin()))  &&
                            (!re_std::equal(a.begin(), a.end(),
                                            b.begin(), b.end())) );
            b[c.at].key -= 1;
        }

        // the second longer
        b.push_back(c.wanted);
        D_TEST_REQUIRE( (re_std::equal(a.begin(), a.end(), b.begin()))  &&
                        (!re_std::equal(a.begin(), a.end(),
                                        b.begin(), b.end()))            &&
                        (!re_std::equal(b.begin(), b.end(),
                                        a.begin(), a.end())) );
        D_TEST_REQUIRE(re_std::mismatch(b.begin(), b.end(),
                                        a.begin(), a.end()).second == a.end());
    }

    return true;
}

/*
tests_algorithm_bounds
  Where a key is in sorted elements.
  Tests the following:
  - lower_bound, upper_bound, equal_range and binary_search give what std's
    do, in a vector and in a list
*/
bool
tests_algorithm_bounds()
{
    for (unsigned seed = 1u; seed <= ROUNDS; ++seed)
    {
        const DCase   c(seed);
        elements_type a(c.few);
        elements_type b(c.few);

        a = c.sorted;
        b = c.sorted;

        D_TEST_REQUIRE((std::lower_bound(a.begin(), a.end(), c.wanted) - a.begin()) ==
                       (re_std::lower_bound(b.begin(), b.end(), c.wanted) - b.begin()));
        D_TEST_REQUIRE((std::upper_bound(a.begin(), a.end(), c.wanted) - a.begin()) ==
                       (re_std::upper_bound(b.begin(), b.end(), c.wanted) - b.begin()));
        D_TEST_REQUIRE((std::equal_range(a.begin(), a.end(),
                                         c.wanted).second - a.begin()) ==
                       (re_std::equal_range(b.begin(), b.end(),
                                            c.wanted).second - b.begin()));
        D_TEST_REQUIRE(std::binary_search(a.begin(), a.end(), c.wanted) ==
                       re_std::binary_search(b.begin(), b.end(), c.wanted));

        const std::list<DElement> chain(c.sorted.begin(), c.sorted.end());

        D_TEST_REQUIRE(re_std::lower_bound(chain.begin(), chain.end(),
                                           c.wanted) ==
                       std::lower_bound(chain.begin(), chain.end(),
                                        c.wanted));
    }

    return true;
}

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
/*
tests_algorithm_quantifiers
  What holds of all the elements, or of any; from C++11, where std has them.
  Tests the following:
  - all_of, any_of, none_of and find_if_not agree with std's
  - is_sorted and is_sorted_until, of elements sorted and not
  - is_partitioned and partition_point
  - is_permutation of a shuffled copy, and of one with an element changed
*/
bool
tests_algorithm_quantifiers()
{
    for (unsigned seed = 1u; seed <= ROUNDS; ++seed)
    {
        const DCase   c(seed);
        elements_type a(c.few);
        elements_type b(c.few);

        D_TEST_REQUIRE(std::all_of(a.begin(), a.end(), DOdd()) ==
                       re_std::all_of(b.begin(), b.end(), DOdd()));
        D_TEST_REQUIRE(std::any_of(a.begin(), a.end(), DOdd()) ==
                       re_std::any_of(b.begin(), b.end(), DOdd()));
        D_TEST_REQUIRE(std::none_of(a.begin(), a.end(), DOdd()) ==
                       re_std::none_of(b.begin(), b.end(), DOdd()));
        D_TEST_REQUIRE((std::find_if_not(a.begin(), a.end(), DOdd()) - a.begin()) ==
                       (re_std::find_if_not(b.begin(), b.end(), DOdd()) - b.begin()));
        D_TEST_REQUIRE((std::is_sorted_until(a.begin(), a.end()) - a.begin()) ==
                       (re_std::is_sorted_until(b.begin(), b.end()) - b.begin()));
        D_TEST_REQUIRE(std::is_sorted(a.begin(), a.end()) ==
                       re_std::is_sorted(b.begin(), b.end()));
        D_TEST_REQUIRE(re_std::is_sorted(c.sorted.begin(), c.sorted.end()));
        D_TEST_REQUIRE(std::is_partitioned(a.begin(), a.end(), DOdd()) ==
                       re_std::is_partitioned(b.begin(), b.end(), DOdd()));

        // the same elements in another order
        std::rotate(b.begin(),
                    b.begin() + static_cast<std::ptrdiff_t>(c.at),
                    b.end());
        D_TEST_REQUIRE(re_std::is_permutation(a.begin(), a.end(), b.begin()));

        if (!b.empty())
        {
            b[0].key += 1;
            D_TEST_REQUIRE(std::is_permutation(a.begin(), a.end(),
                                               b.begin()) ==
                           re_std::is_permutation(a.begin(), a.end(),
                                                  b.begin()));
        }

        std::stable_partition(a.begin(), a.end(), DOdd());
        D_TEST_REQUIRE(re_std::partition_point(a.begin(), a.end(), DOdd()) ==
                       std::partition_point(a.begin(), a.end(), DOdd()));
    }

    return true;
}
#else
/*
tests_algorithm_quantifiers
  Skipped below C++11, where std has none of them to compare with.
*/
bool
tests_algorithm_quantifiers()
{
    D_TEST_SKIP("std has these from C++11");
}
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

NS_END  // testing
NS_END  // djinterp
