/*******************************************************************************
* djinterp [re_std]                                         ranges_tests_std.cpp
*
*   re_std's views against std's: every adaptor over random vectors, lists,
* forward lists and streams, rows joined, and the views of several ranges. And
* re_std's traits of a range against std's concepts, as the program compiles.
*
*
* requires:  C++20 <--> C++26
* path:      /tests/re_std/cpp/ranges/ranges_tests_std.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.27
*******************************************************************************/
// std
#include <forward_list>  // std::forward_list
#include <list>          // std::list
#include <ranges>        // std::views
#include <sstream>       // std::istringstream
#include <string>        // std::string, std::to_string
#include <utility>       // std::declval
#include <vector>        // std::vector
// djinterp
#include "./ranges_tests_std.hpp"  // the adaptors, what is compared


NS_DJINTERP
NS_TESTING

namespace
{
    // asked_alike
    //   constant: whether re_std's traits say of a range what std's concepts
    // do.
    template<typename Range>
    constexpr bool asked_alike =
        ( (re_std::input_range<Range>::value ==
               std::ranges::input_range<Range>)          &&
          (re_std::forward_range<Range>::value ==
               std::ranges::forward_range<Range>)        &&
          (re_std::bidirectional_range<Range>::value ==
               std::ranges::bidirectional_range<Range>)  &&
          (re_std::random_access_range<Range>::value ==
               std::ranges::random_access_range<Range>)  &&
          (re_std::contiguous_range<Range>::value ==
               std::ranges::contiguous_range<Range>) );

    // a view of an int's double, and one of the odd ones
    typedef decltype(std::declval<std::vector<int>&>() |
                     std::views::transform([](int _x) { return _x * 2; }))
        doubled;
    typedef decltype(std::declval<std::list<int>&>() |
                     std::views::filter([](int _x) { return (_x % 2) == 1; }))
        odd_ones;

    static_assert(asked_alike<std::vector<int>&>, "contiguous");
    static_assert(asked_alike<int(&)[3]>, "an array");
    static_assert(asked_alike<std::vector<bool>&>, "bits");
    static_assert(asked_alike<std::list<int>&>, "both ways");
    static_assert(asked_alike<const std::forward_list<int>&>, "one way");

    // iterators that leave out what iterator_traits asks for
    static_assert(asked_alike<std::ranges::iota_view<int, int> >, "numbers");
    static_assert(asked_alike<doubled>, "made as they are read");
    static_assert(asked_alike<odd_ones>, "some of a list");
    static_assert(asked_alike<std::ranges::istream_view<int> >, "read once");
    static_assert(!re_std::input_range<int>::value, "no range");

    // alone
    //   function: every adaptor over a range.
    template<typename Range>
    bool
    alone(
        std::mt19937& _random
    )
    {
        const std::vector<int> v = random_values(_random, 9u);
        Range                  r(v.begin(), v.end());
        const int              n = static_cast<int>(_random() % 7u);
        const int              k = 1 + static_cast<int>(_random() % 4u);

        return ( (over_reads(re_std::views::all(r),
                             std::views::all(r),
                             n,
                             k))                         &&
                 (over_forwards(re_std::views::all(r),
                                std::views::all(r),
                                k)) );
    }

    bool
    tests_views_as_std()
    {
        std::mt19937 random(2031u);
        for (unsigned round = 0u; round < 200u; ++round)
        {
            D_TEST_REQUIRE(alone<std::vector<int> >(random));
            D_TEST_REQUIRE(alone<std::list<int> >(random));
            D_TEST_REQUIRE(alone<std::forward_list<int> >(random));
        }

        return true;
    }

    // a stream for each of the two views, of the same numbers
    bool
    tests_views_of_streams()
    {
        std::mt19937 random(2032u);
        for (unsigned round = 0u; round < 60u; ++round)
        {
            const std::vector<int> v = random_values(random, 9u);
            const int              n = static_cast<int>(random() % 7u);
            const int              k = 1 + static_cast<int>(random() % 4u);
            std::string            text;
            for (int x : v)
            {
                text += std::to_string(x) + " ";
            }

            const auto over = [&](const auto& _next)
            {
                std::istringstream one(text);
                std::istringstream other(text);
                auto ours   = re_std::views::istream<int>(one) | _next.ours;
                auto theirs = std::views::istream<int>(other) | _next.theirs;

                static_assert(goes_alike<decltype(ours), decltype(theirs)>,
                              "goes as std's does");

                return (forward_walk(ours) == forward_walk(theirs));
            };

            D_TEST_REQUIRE(each(read_adaptors(n, k), over));
            D_TEST_REQUIRE(each(read_rows(k), over));
        }

        return true;
    }

    bool
    tests_views_of_rows()
    {
        std::mt19937 random(2033u);
        for (unsigned round = 0u; round < 200u; ++round)
        {
            std::vector<std::vector<int> > r(random() % 5u);
            for (std::vector<int>& row : r)
            {
                row = random_values(random, 2u);
            }
            std::vector<std::list<int> > l;
            for (const std::vector<int>& row : r)
            {
                l.emplace_back(row.begin(), row.end());
            }

            D_TEST_REQUIRE(agree(r | re_std::views::join,
                                 r | std::views::join));
            D_TEST_REQUIRE(agree(l | re_std::views::join,
                                 l | std::views::join));
            D_TEST_REQUIRE(agree(
                r | re_std::views::transform(copied()) | re_std::views::join,
                r | std::views::transform(copied()) | std::views::join));
#if D_VIEWS_CXX23
            const std::vector<int> between = random_values(random, 2u);

            D_TEST_REQUIRE(agree(r | re_std::views::join_with(9),
                                 r | std::views::join_with(9)));
            D_TEST_REQUIRE(agree(re_std::views::join_with(l, between),
                                 std::views::join_with(l, between)));
            D_TEST_REQUIRE(agree(
                r | re_std::views::transform(copied())
                  | re_std::views::join_with(9),
                r | std::views::transform(copied())
                  | std::views::join_with(9)));
#endif
        }

        return true;
    }

    bool
    tests_views_of_several()
    {
#if D_VIEWS_CXX23
        std::mt19937 random(2034u);
        for (unsigned round = 0u; round < 100u; ++round)
        {
            std::vector<int>       v = random_values(random, 4u);
            const std::vector<int> w = random_values(random, 4u);
            std::list<int>         l(w.begin(), w.end());
            std::forward_list<int> f(v.begin(), v.end());
            const int              n = static_cast<int>(random() % 4u);

            D_TEST_REQUIRE(agree(re_std::views::zip(v, w),
                                 std::views::zip(v, w)));
            D_TEST_REQUIRE(agree(re_std::views::zip(v, l, f),
                                 std::views::zip(v, l, f)));
            D_TEST_REQUIRE(agree(
                re_std::views::zip(v, w, re_std::views::iota(1)),
                std::views::zip(v, w, std::views::iota(1))));
            D_TEST_REQUIRE(agree(re_std::views::zip_transform(mixed(), v, w),
                                 std::views::zip_transform(mixed(), v, w)));
            D_TEST_REQUIRE(agree(re_std::views::zip_transform(mixed(), l, f),
                                 std::views::zip_transform(mixed(), l, f)));
            D_TEST_REQUIRE(agree(re_std::views::cartesian_product(v, w),
                                 std::views::cartesian_product(v, w)));
            D_TEST_REQUIRE(agree(re_std::views::cartesian_product(l, v, f),
                                 std::views::cartesian_product(l, v, f)));
            D_TEST_REQUIRE(agree(re_std::views::cartesian_product(f, l),
                                 std::views::cartesian_product(f, l)));
            D_TEST_REQUIRE(agree(re_std::views::repeat(7, n),
                                 std::views::repeat(7, n)));
            D_TEST_REQUIRE(agree(
                re_std::views::repeat(7) | re_std::views::take(n),
                std::views::repeat(7) | std::views::take(n)));
        }
#endif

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
        D_TEST_CASE(tests_views_as_std, "every adaptor"),
        D_TEST_CASE(tests_views_of_streams, "of what is read once"),
        D_TEST_CASE(tests_views_of_rows, "of a range of ranges"),
        D_TEST_CASE(tests_views_of_several, "of several ranges")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "views",
          "re_std's views against std's",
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
