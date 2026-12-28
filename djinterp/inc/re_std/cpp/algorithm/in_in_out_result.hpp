/*******************************************************************************
* djinterp [re_std]                                         in_in_out_result.hpp
*
* ranges::in_in_out_result:
*   Where an algorithm of two ranges stopped to read in each, and where to
* write. The members are in1, in2 and out.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::in_in_out_result, part of re_std's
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
* path:      /inc/re_std/cpp/algorithm/in_in_out_result.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_IN_IN_OUT_RESULT_HPP
#define RE_STD_ALGORITHM_IN_IN_OUT_RESULT_HPP 1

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

// in_in_out_result
//   struct: where an algorithm of two ranges stopped to read in each, and where
// to write.
template<typename In1,
         typename In2,
         typename Out>
struct in_in_out_result
{
    RE_STD_NO_UNIQUE_ADDRESS In1 in1;
    RE_STD_NO_UNIQUE_ADDRESS In2 in2;
    RE_STD_NO_UNIQUE_ADDRESS Out out;

    /**
     * @brief Gives the same as other types, which these convert to.
     *
     * @return the result.
     */
    template<typename ToIn1,
             typename ToIn2,
             typename ToOut,
             typename enable_if<
                 ( (is_convertible<const In1&, ToIn1>::value)  &&
                   (is_convertible<const In2&, ToIn2>::value)  &&
                   (is_convertible<const Out&, ToOut>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    operator in_in_out_result<ToIn1, ToIn2, ToOut>() const&
    {
        return { in1, in2, out };
    }

    /**
     * @brief Gives the same as other types, which these convert to, moved.
     *
     * @return the result.
     */
    template<typename ToIn1,
             typename ToIn2,
             typename ToOut,
             typename enable_if<
                 ( (is_convertible<In1, ToIn1>::value)  &&
                   (is_convertible<In2, ToIn2>::value)  &&
                   (is_convertible<Out, ToOut>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    operator in_in_out_result<ToIn1, ToIn2, ToOut>() &&
    {
        return {
            re_std::move(in1),
            re_std::move(in2),
            re_std::move(out)
        };
    }
};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_IN_IN_OUT_RESULT_HPP
