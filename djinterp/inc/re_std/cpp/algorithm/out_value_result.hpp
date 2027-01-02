/*******************************************************************************
* djinterp [re_std]                                         out_value_result.hpp
*
* ranges::out_value_result:
*   Where an algorithm stopped to write, and the value that it would have
* written next. The members are out and value.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::out_value_result, part of re_std's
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
* path:      /inc/re_std/cpp/algorithm/out_value_result.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_OUT_VALUE_RESULT_HPP
#define RE_STD_ALGORITHM_OUT_VALUE_RESULT_HPP 1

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

// out_value_result
//   struct: where an algorithm stopped to write, and the value that it would
// have written next.
template<typename Out,
         typename Value>
struct out_value_result
{
    RE_STD_NO_UNIQUE_ADDRESS Out   out;
    RE_STD_NO_UNIQUE_ADDRESS Value value;

    /**
     * @brief Gives the same as other types, which these convert to.
     *
     * @return the result.
     */
    template<typename ToOut,
             typename ToValue,
             typename enable_if<
                 ( (is_convertible<const Out&, ToOut>::value) &&
                   (is_convertible<const Value&, ToValue>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    operator out_value_result<ToOut, ToValue>() const&
    {
        return { out, value };
    }

    /**
     * @brief Gives the same as other types, which these convert to, moved.
     *
     * @return the result.
     */
    template<typename ToOut,
             typename ToValue,
             typename enable_if<
                 ( (is_convertible<Out, ToOut>::value) &&
                   (is_convertible<Value, ToValue>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    operator out_value_result<ToOut, ToValue>() &&
    {
        return { re_std::move(out), re_std::move(value) };
    }
};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_OUT_VALUE_RESULT_HPP
