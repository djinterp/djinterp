/*******************************************************************************
* djinterp [re_std]                                              whole_count.hpp
*
* whole_count:
*   The type that an algorithm counts in, which takes a count of elements. std
* asks of a count that it converts to an integral type, and no more: it may be a
* number with a fraction, or an object of a class that cannot be decremented or
* compared.
*
* HOW TO USE
* ----------
*   Internal to re_std: include re_std's <algorithm> instead.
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
* requires:  C++98 <--> C++26
* path:      /inc/re_std/cpp/algorithm/whole_count.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_WHOLE_COUNT_HPP
#define RE_STD_ALGORITHM_WHOLE_COUNT_HPP 1

// re_std
#include "../../config.hpp"                // RE_STD_* configuration
#include "../type_traits/conditional.hpp"  // conditional
#include "../type_traits/is_integral.hpp"  // is_integral
#include "../type_traits/is_same.hpp"      // is_same


namespace re_std
{

namespace internal
{

    // widest_count
    //   type: what counts where the type of a count cannot do it itself.
#if RE_STD_HAS_LONG_LONG
    RE_STD_LONG_LONG_DIAG_PUSH
    typedef long long widest_count;
    RE_STD_LONG_LONG_DIAG_POP
#else
    typedef long widest_count;
#endif

    // whole_count
    //   trait: the integral type that a count of a type is counted in: the same
    // where it is one, but for bool, of which one cannot be taken.
    template<typename Size>
    struct whole_count
        : conditional<
              ( (is_integral<Size>::value) &&
                (!is_same<Size, bool>::value) ),
              Size,
              widest_count>
    {};

}  // internal
}  // re_std


#endif  // RE_STD_ALGORITHM_WHOLE_COUNT_HPP
