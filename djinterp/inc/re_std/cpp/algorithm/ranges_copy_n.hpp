/*******************************************************************************
* djinterp [re_std]                                            ranges_copy_n.hpp
*
* ranges::copy_n:
*   Copies the first so many elements to another place.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::copy_n, part of re_std's
* <algorithm>; it needs C++11 or later.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The language level config.hpp finds
* chooses what it declares.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/re_std/cpp/algorithm/ranges_copy_n.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_COPY_N_HPP
#define RE_STD_ALGORITHM_RANGES_COPY_N_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../iterator/algorithm_requirements.hpp"  // is_permutable and its kin
#include "../iterator/iter_difference_t.hpp"  // iter_difference_t
#include "../type_traits/type_traits.hpp"  // enable_if, invoke_result, is_...
#include "../utility/move.hpp"             // move
#include "./in_out_result.hpp"             // in_out_result


namespace re_std
{

namespace internal
{

    // ranges_copy_n_fn
    //   struct: ranges::copy_n.
    struct ranges_copy_n_fn
    {
        /**
         * @brief Copies the first so many elements to another place.
         *
         * @param[in] _first  the first element.
         * @param[in] _count  how many.
         * @param[in] _out    where to write.
         * @return where it stopped, and where the next one would be written.
         */
        template<typename Iter,
                 typename Out,
                 typename enable_if<
                     conjunction<
                         is_input_iterator<Iter>,
                         is_weakly_incrementable<Out>,
                         is_indirectly_copyable<Iter, Out>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::in_out_result<Iter, Out>
        operator()(
            Iter                    _first,
            iter_difference_t<Iter> _count,
            Out                     _out
        ) const
        {
            for (; _count > 0; --_count)
            {
                *_out = *_first;
                ++_first;
                ++_out;
            }

            return { re_std::move(_first), re_std::move(_out) };
        }
    };

}  // internal

namespace ranges
{

// copy_n_result
//   type: what ranges::copy_n gives.
template<typename In,
         typename Out>
using copy_n_result = in_out_result<In, Out>;

// copy_n
//   object: copies the first so many elements to another place.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_copy_n_fn copy_n{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_COPY_N_HPP
