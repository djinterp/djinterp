/*******************************************************************************
* djinterp [re_std]                                           min_max_result.hpp
*
* ranges::min_max_result:
*   The least of some values, and the greatest, or where they are. The members
* are min and max.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::min_max_result, part of re_std's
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
* path:      /inc/re_std/cpp/algorithm/min_max_result.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_MIN_MAX_RESULT_HPP
#define RE_STD_ALGORITHM_MIN_MAX_RESULT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../type_traits/type_traits.hpp"  // conditional, enable_if, is_...
#include "../utility/move.hpp"             // move


namespace re_std
{

namespace ranges
{

// min_max_result
//   struct: the least of some values, and the greatest.
template<typename Type>
struct min_max_result
{
    RE_STD_NO_UNIQUE_ADDRESS Type min;
    RE_STD_NO_UNIQUE_ADDRESS Type max;

    /**
     * @brief Gives the same as another type, which this converts to.
     *
     * @return the result.
     */
    template<typename ToType,
             typename enable_if<
                 is_convertible<const Type&, ToType>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    operator min_max_result<ToType>() const&
    {
        return { min, max };
    }

    /**
     * @brief Gives the same as another type, which this converts to, moved.
     *
     * @return the result.
     */
    template<typename ToType,
             typename enable_if<is_convertible<Type, ToType>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    operator min_max_result<ToType>() &&
    {
        return { re_std::move(min), re_std::move(max) };
    }
};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_MIN_MAX_RESULT_HPP
