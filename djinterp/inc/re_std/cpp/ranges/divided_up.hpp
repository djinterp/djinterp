/*******************************************************************************
* djinterp [re_std]                                               divided_up.hpp
*
* A number of elements divided into parts:
*   How many parts of a size there are, the last one may be smaller; how many
* elements that one lacks; and what the end is of a view that goes through a
* range so.
*
* HOW TO USE
* ----------
*   Internal to re_std: include re_std's <ranges> instead.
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
* path:      /inc/re_std/cpp/ranges/divided_up.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_DIVIDED_UP_HPP
#define RE_STD_RANGES_DIVIDED_UP_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../type_traits/type_traits.hpp"  // conditional, enable_if, is_...
#include "./range_checks.hpp"              // is_range and its kin


namespace re_std
{

namespace internal
{

    // stepped_end_way
    //   trait: what the end of a view is that goes through a Base by so many
    // elements at once: 2 an iterator that knows what the last step lacks, 1 an
    // iterator, for none goes back from it, 0 none.
    template<typename Base>
    struct stepped_end_way
        : integral_constant<
              int,
              ( ( (is_forward_range<Base>::value)  &&
                  (is_common_range<Base>::value)   &&
                  (is_sized_range<Base>::value) )
                ? 2
                : ( ( (is_common_range<Base>::value) &&
                      (!is_bidirectional_range<Base>::value) )
                    ? 1
                    : 0 ) )>
    {};

    /**
     * @brief Divides, and rounds up.
     *
     * @param[in] _number  the number, not less than 0.
     * @param[in] _by      what it is divided by.
     * @return the least number of parts that has them all.
     */
    template<typename Integer>
    RE_STD_CONSTEXPR_INLINE
    Integer
    divided_up(
        Integer _number,
        Integer _by
    )
    {
        return static_cast<Integer>(
            static_cast<Integer>(_number / _by) +
            static_cast<Integer>((_number % _by) != 0));
    }

    /**
     * @brief Says how many the last part lacks.
     *
     * @param[in] _number  the number, not less than 0.
     * @param[in] _by      the size of a part.
     * @return how many; 0, where it is full.
     */
    template<typename Integer>
    RE_STD_CONSTEXPR_INLINE
    Integer
    lacked_by_last(
        Integer _number,
        Integer _by
    )
    {
        return static_cast<Integer>(
            static_cast<Integer>(_by -
                                 static_cast<Integer>(_number % _by)) % _by);
    }

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_DIVIDED_UP_HPP
