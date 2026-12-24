/*******************************************************************************
* djinterp [re_std]                                         ranges_tests_std.cpp
*
*   re_std's views against std's: every adaptor, and every adaptor over every
* other, over the same random vectors and lists; the same elements wanted from
* the two of them, and the same answers to size() and empty().
*
*
* requires:  C++20 <--> C++26
* path:      /tests/re_std/cpp/ranges/ranges_tests_std.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/
// std
#include <ranges>  // std::views
#include <tuple>   // std::tuple, std::apply
// djinterp
#include "./ranges_tests.hpp"


NS_DJINTERP
NS_TESTING

namespace
{
    // paired
    //   struct: one adaptor of re_std's, and the same one of std's.
    template<typename Ours,
             typename Theirs>
    struct paired
    {
        Ours   ours;
        Theirs theirs;
    };

    // adaptors
    //   function: every adaptor both have, bound to the same arguments.
    auto adaptors(
        int _n,
        int _k
    )
    {
        const auto odd     = [](int _x) { return (_x % 2) == 1; };
        const auto small   = [](int _x) { return _x < 3; };
        const auto squared = [](int _x) { return _x * _x; };

        (void)_k;

#if ( defined(__cpp_lib_ranges_chunk)     && \
      defined(__cpp_lib_ranges_slide)     && \
      defined(__cpp_lib_ranges_stride)    && \
      defined(__cpp_lib_ranges_chunk_by)  && \
      defined(__cpp_lib_ranges_as_const) )
        #define D_VIEWS_CXX23 1
#else
        #define D_VIEWS_CXX23 0
#endif

        return std::tuple{
            paired{ re_std::views::take(_n), std::views::take(_n) },
            paired{ re_std::views::drop(_n), std::views::drop(_n) },
            paired{ re_std::views::transform(squared),
                    std::views::transform(squared) },
            paired{ re_std::views::filter(odd), std::views::filter(odd) },
            paired{ re_std::views::take_while(small),
                    std::views::take_while(small) },
            paired{ re_std::views::drop_while(small),
                    std::views::drop_while(small) },
            paired{ re_std::views::reverse, std::views::reverse },
            paired{ re_std::views::common, std::views::common },
            paired{ re_std::views::all, std::views::all }
#if D_VIEWS_CXX23
            ,
            paired{ re_std::views::stride(_k), std::views::stride(_k) },
            paired{ re_std::views::as_const, std::views::as_const }
#endif
        };
    }

    // row_adaptors
    //   function: the adaptors that make a range of ranges.
    auto row_adaptors(
        int _k
    )
    {
        const auto ascending = [](int _a, int _b) { return _a <= _b; };

        (void)_k;
        (void)ascending;

        return std::tuple{
            paired{ re_std::views::split(0), std::views::split(0) }
#if D_VIEWS_CXX23
            ,
            paired{ re_std::views::chunk(_k), std::views::chunk(_k) },
            paired{ re_std::views::slide(_k), std::views::slide(_k) },
            paired{ re_std::views::chunk_by(ascending),
                    std::views::chunk_by(ascending) }
#endif
        };
    }

    // agree
    //   function: whether the two views give the same.
    template<typename Ours,
             typename Theirs>
    bool agree(
        Ours   _ours,
        Theirs _theirs
    )
    {
        bool right = (forward_walk(_ours) == forward_walk(_theirs));

        if constexpr (requires { _ours.empty(); _theirs.empty(); })
        {
            right = ( right && (_ours.empty() == _theirs.empty()) );
        }
        if constexpr (requires { _ours.size(); _theirs.size(); })
        {
            right = ( right &&
                      (static_cast<std::size_t>(_ours.size()) ==
                       static_cast<std::size_t>(_theirs.size())) );
        }

        return right;
    }

    // each
    //   function: whether a check holds for every adaptor.
    template<typename Adaptors,
             typename Check>
    bool each(
        const Adaptors& _adaptors,
        const Check&    _check
    )
    {
        return std::apply(
            [&_check](const auto&... _a) { return (_check(_a) && ...); },
            _adaptors);
    }

    template<typename Range>
    bool pipelines(
        std::mt19937& _random
    )
    {
        const std::vector<int> v = random_values(_random, 12u);
        Range                  r(v.begin(), v.end());
        const int              n    = static_cast<int>(_random() % 7u);
        const int              k    = 1 + static_cast<int>(_random() % 4u);
        const auto             flat = adaptors(n, k);
        const auto             rows = row_adaptors(k);

        return each(flat, [&](const auto& _first)
        {
            auto ours   = r | _first.ours;
            auto theirs = r | _first.theirs;

            return ( (agree(ours, theirs))  &&
                     (each(flat, [&](const auto& _second)
                      {
                          return agree(ours | _second.ours,
                                       theirs | _second.theirs);
                      }))                   &&
                     (each(rows, [&](const auto& _second)
                      {
                          return agree(ours | _second.ours,
                                       theirs | _second.theirs);
                      })) );
        });
    }

    bool tests_views_as_std()
    {
        std::mt19937 random(2031u);
        for (unsigned round = 0u; round < 200u; ++round)
        {
            D_TEST_REQUIRE(pipelines<std::vector<int> >(random));
            D_TEST_REQUIRE(pipelines<std::list<int> >(random));
        }

        return true;
    }

}  // namespace

NS_END  // testing
NS_END  // djinterp

int main(
    int   _argc,
    char* _argv[]
)
{
    using namespace ::djinterp::testing;

    static const struct dj_test_case_spec ROWS[] =
    {
        D_TEST_CASE(tests_views_as_std, "every pair of adaptors")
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
