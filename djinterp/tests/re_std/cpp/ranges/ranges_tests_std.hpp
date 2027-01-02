/*******************************************************************************
* djinterp [re_std]                                         ranges_tests_std.hpp
*
*   What the two suites that hold re_std's views to std's share: the adaptors
* that both have, each bound to the same arguments, and whether two views give
* the same and are the same: the same elements, the same answers to size() and
* empty(), and the same ways to go through them, const or not: whether a view is
* read once or in steps of any size, has an iterator for its end and tells its
* size.
*
*
* requires:  C++20 <--> C++26
* path:      /tests/re_std/cpp/ranges/ranges_tests_std.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef DJINTERP_TESTING_RE_STD_RANGES_STD_
#define DJINTERP_TESTING_RE_STD_RANGES_STD_ 1

// std
#include <cstddef>  // std::size_t
#include <ranges>   // std::views
#include <tuple>    // std::tuple, std::apply
// djinterp
#include "./ranges_tests.hpp"  // the functions, the walks


NS_DJINTERP
NS_TESTING

// goes_alike
//   constant: whether one of re_std's views is what std's of the same is.
template<typename Ours,
         typename Theirs>
constexpr bool goes_alike =
    ( (re_std::range<Ours>::value == std::ranges::range<Theirs>)  &&
      (re_std::input_range<Ours>::value ==
           std::ranges::input_range<Theirs>)                      &&
      (re_std::forward_range<Ours>::value ==
           std::ranges::forward_range<Theirs>)                    &&
      (re_std::bidirectional_range<Ours>::value ==
           std::ranges::bidirectional_range<Theirs>)              &&
      (re_std::random_access_range<Ours>::value ==
           std::ranges::random_access_range<Theirs>)              &&
      (re_std::contiguous_range<Ours>::value ==
           std::ranges::contiguous_range<Theirs>)                 &&
      (re_std::common_range<Ours>::value ==
           std::ranges::common_range<Theirs>)                     &&
      (re_std::sized_range<Ours>::value ==
           std::ranges::sized_range<Theirs>)                      &&
      (re_std::borrowed_range<Ours>::value ==
           std::ranges::borrowed_range<Theirs>)                   &&
      (re_std::view<Ours>::value == std::ranges::view<Theirs>) );

// paired
//   struct: one adaptor of re_std's, and the same one of std's.
template<typename Ours,
         typename Theirs>
struct paired
{
    Ours   ours;
    Theirs theirs;
};

// D_VIEWS_CXX23
//   constant: whether std has the views of C++23.
#if ( defined(__cpp_lib_ranges_chunk)              && \
      defined(__cpp_lib_ranges_slide)              && \
      defined(__cpp_lib_ranges_stride)             && \
      defined(__cpp_lib_ranges_chunk_by)           && \
      defined(__cpp_lib_ranges_as_const)           && \
      defined(__cpp_lib_ranges_as_rvalue)          && \
      defined(__cpp_lib_ranges_cartesian_product)  && \
      defined(__cpp_lib_ranges_enumerate)          && \
      defined(__cpp_lib_ranges_join_with)          && \
      defined(__cpp_lib_ranges_repeat)             && \
      defined(__cpp_lib_ranges_zip) )
    #define D_VIEWS_CXX23 1
#else
    #define D_VIEWS_CXX23 0
#endif

// read_adaptors
//   function: the adaptors that a range which is read once has, bound to the
// same arguments.
inline auto
read_adaptors(
    int _n,
    int _k
)
{
    (void)_k;

    return std::tuple{
        paired{ re_std::views::take(_n), std::views::take(_n) },
        paired{ re_std::views::drop(_n), std::views::drop(_n) },
        paired{ re_std::views::transform(squared()),
                std::views::transform(squared()) },
        paired{ re_std::views::filter(is_odd()), std::views::filter(is_odd()) },
        paired{ re_std::views::take_while(is_small()),
                std::views::take_while(is_small()) },
        paired{ re_std::views::drop_while(is_small()),
                std::views::drop_while(is_small()) },
        paired{ re_std::views::all, std::views::all }
#if D_VIEWS_CXX23
        ,
        paired{ re_std::views::stride(_k), std::views::stride(_k) },
        paired{ re_std::views::as_const, std::views::as_const }
#endif
    };
}

// forward_adaptors
//   function: those that a range has which is gone through again.
inline auto
forward_adaptors()
{
    return std::tuple{
        paired{ re_std::views::common, std::views::common }
#if D_VIEWS_CXX23
        ,
        paired{ re_std::views::pairwise_transform(mixed()),
                std::views::pairwise_transform(mixed()) },
        paired{ re_std::views::adjacent_transform<3>(mixed()),
                std::views::adjacent_transform<3>(mixed()) }
#endif
    };
}

// read_rows
//   function: the adaptors that make a range of rows, of what is read once.
inline auto
read_rows(
    int _k
)
{
    (void)_k;

    return std::tuple{
        paired{ re_std::views::lazy_split(0), std::views::lazy_split(0) }
#if D_VIEWS_CXX23
        ,
        paired{ re_std::views::chunk(_k), std::views::chunk(_k) },
        paired{ re_std::views::enumerate, std::views::enumerate }
#endif
    };
}

// forward_rows
//   function: and those of what is gone through again.
inline auto
forward_rows(
    int _k
)
{
    (void)_k;

    return std::tuple{
        paired{ re_std::views::split(0), std::views::split(0) }
#if D_VIEWS_CXX23
        ,
        paired{ re_std::views::slide(_k), std::views::slide(_k) },
        paired{ re_std::views::chunk_by(ascending()),
                std::views::chunk_by(ascending()) },
        paired{ re_std::views::pairwise, std::views::pairwise },
        paired{ re_std::views::adjacent<4>, std::views::adjacent<4> }
#endif
    };
}

// back_and_jumps
//   function: whether a view that goes backwards gives the same from its end,
// and one that goes in steps of any size the same by those.
template<typename View>
bool
back_and_jumps(
    View& _view
)
{
    bool right = true;

    if constexpr ( (re_std::bidirectional_range<View>::value) &&
                   (re_std::common_range<View>::value) )
    {
        right = (backward_walk(_view) == forward_walk(_view));
    }
    if constexpr ( (re_std::random_access_range<View>::value) &&
                   (re_std::common_range<View>::value) )
    {
        right = ( right && (jumps_agree(_view)) );
    }

    return right;
}

// agree
//   function: whether the two views give the same, and are the same.
template<typename Ours,
         typename Theirs>
bool
agree(
    Ours   _ours,
    Theirs _theirs
)
{
    static_assert(goes_alike<Ours, Theirs>, "goes as std's does");
    static_assert(goes_alike<const Ours, const Theirs>,
                  "a const one goes as std's does");

    bool right = true;

    if constexpr (requires { _ours.empty(); _theirs.empty(); })
    {
        right = (_ours.empty() == _theirs.empty());
    }
    if constexpr (requires { _ours.size(); _theirs.size(); })
    {
        right = ( right &&
                  (static_cast<std::size_t>(_ours.size()) ==
                   static_cast<std::size_t>(_theirs.size())) );
    }
    right = ( right &&
              (forward_walk(_ours) == forward_walk(_theirs)) );
    if constexpr (re_std::range<const Ours>::value)
    {
        if constexpr (re_std::forward_range<Ours>::value)
        {
            const Ours& same = _ours;

            right = ( right &&
                      (forward_walk(same) == forward_walk(_theirs)) );
        }
    }
    if constexpr (re_std::forward_range<Ours>::value)
    {
        right = ( right && (back_and_jumps(_ours)) );
    }

    return right;
}

// each
//   function: whether a check holds for every adaptor.
template<typename Adaptors,
         typename Check>
bool
each(
    const Adaptors& _adaptors,
    const Check&    _check
)
{
    return std::apply(
        [&_check](const auto&... _a) { return (_check(_a) && ...); },
        _adaptors);
}

// over_reads
//   function: whether two ranges agree under each adaptor of what is read once.
template<typename Ours,
         typename Theirs>
bool
over_reads(
    Ours   _ours,
    Theirs _theirs,
    int    _n,
    int    _k
)
{
    const auto over = [&](const auto& _next)
    {
        return agree(_ours | _next.ours, _theirs | _next.theirs);
    };

    return ( (each(read_adaptors(_n, _k), over)) &&
             (each(read_rows(_k), over)) );
}

// over_forwards
//   function: whether they do under each adaptor of what is gone through again.
template<typename Ours,
         typename Theirs>
bool
over_forwards(
    Ours   _ours,
    Theirs _theirs,
    int    _k
)
{
    const auto over = [&](const auto& _next)
    {
        return agree(_ours | _next.ours, _theirs | _next.theirs);
    };
    bool       right = ( (each(forward_adaptors(), over)) &&
                         (each(forward_rows(_k), over)) );

    if constexpr (std::ranges::bidirectional_range<Theirs>)
    {
        right = ( right &&
                  (agree(_ours | re_std::views::reverse,
                         _theirs | std::views::reverse)) );
    }

    return right;
}

NS_END  // testing
NS_END  // djinterp


#endif  // DJINTERP_TESTING_RE_STD_RANGES_STD_
