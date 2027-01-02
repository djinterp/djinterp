/*******************************************************************************
* djinterp [re_std]                                   ranges_tests_std_pairs.cpp
*
*   re_std's views against std's, one on another: every adaptor over a view of
* each kind, of random vectors, lists and forward lists.
*
*
* requires:  C++20 <--> C++26
* path:      /tests/re_std/cpp/ranges/ranges_tests_std_pairs.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/
// std
#include <forward_list>  // std::forward_list
#include <list>          // std::list
#include <tuple>         // std::tuple
#include <vector>        // std::vector
// djinterp
#include "./ranges_tests_std.hpp"  // the adaptors, what is compared


NS_DJINTERP
NS_TESTING

namespace
{
    // pipelines
    //   function: some adaptors over a range, and every adaptor over those.
    template<typename Range>
    bool
    pipelines(
        std::mt19937& _random
    )
    {
        const std::vector<int> v = random_values(_random, 9u);
        Range                  r(v.begin(), v.end());
        const int              n = static_cast<int>(_random() % 7u);
        const int              k = 1 + static_cast<int>(_random() % 4u);
        const auto             twice = [&](const auto& _first)
        {
            auto ours   = r | _first.ours;
            auto theirs = r | _first.theirs;

            return ( (agree(ours, theirs))             &&
                     (over_reads(ours, theirs, n, k))  &&
                     (over_forwards(ours, theirs, k)) );
        };

        // one of each kind: a view that jumps where its range does and one that
        // does not, one that makes its elements, and two whose ends are none
        // of its iterators
        return each(std::tuple{
                        paired{ re_std::views::take(n), std::views::take(n) },
                        paired{ re_std::views::transform(squared()),
                                std::views::transform(squared()) },
                        paired{ re_std::views::filter(is_odd()),
                                std::views::filter(is_odd()) },
                        paired{ re_std::views::take_while(is_small()),
                                std::views::take_while(is_small()) } },
                    twice);
    }

    bool
    tests_views_on_views()
    {
        std::mt19937 random(2035u);
        for (unsigned round = 0u; round < 60u; ++round)
        {
            D_TEST_REQUIRE(pipelines<std::vector<int> >(random));
            D_TEST_REQUIRE(pipelines<std::list<int> >(random));
            D_TEST_REQUIRE(pipelines<std::forward_list<int> >(random));
        }

        return true;
    }

}  // namespace

NS_END  // testing
NS_END  // djinterp

int
main(
    int   _argc,
    char* _argv[]
)
{
    using namespace ::djinterp::testing;

    static const struct dj_test_case_spec ROWS[] =
    {
        D_TEST_CASE(tests_views_on_views,
                    "every adaptor over a view of each kind")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "views",
          "re_std's views against std's, one on another",
          ROWS,
          sizeof(ROWS) / sizeof(ROWS[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "ranges",
        "the views, as std's",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "re_std::ranges",
                              modules,
                              1);
}
