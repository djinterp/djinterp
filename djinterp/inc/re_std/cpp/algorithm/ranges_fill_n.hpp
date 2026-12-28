/*******************************************************************************
* djinterp [re_std]                                            ranges_fill_n.hpp
*
* ranges::fill_n:
*   Writes a value to the first so many elements.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::fill_n, part of re_std's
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
* path:      /inc/re_std/cpp/algorithm/ranges_fill_n.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_FILL_N_HPP
#define RE_STD_ALGORITHM_RANGES_FILL_N_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../iterator/iter_difference_t.hpp"  // iter_difference_t
#include "../iterator/iter_value_t.hpp"     // iter_value_t
#include "../iterator/iterator_checks.hpp"  // is_sized_sentinel_for
#include "../type_traits/type_traits.hpp"   // enable_if, invoke_result, is_...


namespace re_std
{

namespace internal
{

    // ranges_fill_n_fn
    //   struct: ranges::fill_n.
    struct ranges_fill_n_fn
    {
        /**
         * @brief Writes a value to the first so many elements.
         *
         * @param[in] _first  the first element.
         * @param[in] _count  how many.
         * @param[in] _value  the value.
         * @return where it stopped.
         */
        template<typename Out,
                 typename Type = iter_value_t<Out>,
                 typename enable_if<
                     is_output_iterator<Out, const Type&>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        Out
        operator()(
            Out                    _first,
            iter_difference_t<Out> _count,
            const Type&            _value
        ) const
        {
            for (; _count > 0; --_count)
            {
                *_first = _value;
                ++_first;
            }

            return _first;
        }
    };

}  // internal

namespace ranges
{

// fill_n
//   object: writes a value to the first so many elements.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_fill_n_fn fill_n{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_FILL_N_HPP
