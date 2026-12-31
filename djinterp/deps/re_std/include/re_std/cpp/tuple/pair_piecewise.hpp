/*******************************************************************************
* re_std [tuple]                                              pair_piecewise.hpp
*
* A pair that is made of tuples:
*   re_std::pair<A, B>(re_std::piecewise_construct, one, other) makes its first
* of the elements of one tuple and its second of those of the other, each in its
* place, so that neither is copied or moved; and re_std::pair<A, B>(one) makes
* them of the two elements of a tuple, and pair = one assigns them. The members
* are pair's; what is here is how they reach the elements of a tuple, which pair
* does not know.
*
* HOW TO USE
* ----------
*   Include this header, or the umbrella <tuple>, where a pair is made so; and
* ./forward_as_tuple.hpp for the two tuples, and
* ../utility/piecewise_construct.hpp for the tag.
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
* path:      /include/re_std/cpp/tuple/pair_piecewise.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_TUPLE_PAIR_PIECEWISE_HPP
#define RE_STD_TUPLE_PAIR_PIECEWISE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t
// re_std
#include "./tuple.hpp"             // tuple
#include "./tuple_get.hpp"         // get
#include "../utility/forward.hpp"  // forward
#include "../utility/pair.hpp"     // pair, which has the constructors


namespace re_std
{

namespace internal
{

    // pair_piece
    //   struct: gives the element of a tuple that has a number.
    template<std::size_t At>
    struct pair_piece
    {
        /**
         * @brief Gives it.
         *
         * @param[in,out] _tuple  the tuple, forwarded.
         * @return the element, as get gives it of such a tuple.
         */
        template<typename Tuple>
        static RE_STD_CONSTEXPR
        auto
        of(
            Tuple&& _tuple
        ) RE_STD_NOEXCEPT
            -> decltype(re_std::get<At>(re_std::forward<Tuple>(_tuple)))
        {
            return re_std::get<At>(re_std::forward<Tuple>(_tuple));
        }
    };

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_TUPLE_PAIR_PIECEWISE_HPP
