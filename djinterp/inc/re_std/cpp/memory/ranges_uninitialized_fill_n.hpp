/*******************************************************************************
* djinterp [re_std]                              ranges_uninitialized_fill_n.hpp
*
* ranges::uninitialized_fill_n:
*   Makes a copy of a value in the first so many places of raw memory.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::uninitialized_fill_n, part of
* re_std's <memory>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/memory/ranges_uninitialized_fill_n.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_MEMORY_RANGES_UNINITIALIZED_FILL_N_HPP
#define RE_STD_MEMORY_RANGES_UNINITIALIZED_FILL_N_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../iterator/iter_difference_t.hpp"  // iter_difference_t
#include "../iterator/iter_value_t.hpp"    // iter_value_t
#include "../memory/addressof.hpp"         // addressof
#include "../type_traits/type_traits.hpp"  // enable_if, invoke_result, is_...
#include "./construct_at.hpp"              // construct_at
#include "./ranges_raw_memory.hpp"         // is_raw_run, raw_memory_guard


namespace re_std
{

namespace internal
{

    // ranges_uninitialized_fill_n_fn
    //   struct: ranges::uninitialized_fill_n.
    struct ranges_uninitialized_fill_n_fn
    {
        /**
         * @brief Makes a copy of a value in the first so many places of raw
         *        memory.
         *
         * @param[in] _first  the first place.
         * @param[in] _count  how many.
         * @param[in] _value  the value.
         * @return where it stopped.
         */
        template<typename Iter,
                 typename Type = iter_value_t<Iter>,
                 typename enable_if<
                     conjunction<
                         is_raw_place<Iter>,
                         is_made_from<iter_value_t<Iter>, const Type&>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP20
        Iter
        operator()(
            Iter                    _first,
            iter_difference_t<Iter> _count,
            const Type&             _value
        ) const
        {
            raw_memory_guard<Iter> guard(_first);

            for (; _count > 0; --_count)
            {
                re_std::construct_at(re_std::addressof(*_first), _value);
                ++_first;
            }
            guard.done();

            return _first;
        }
    };

}  // internal

namespace ranges
{

// uninitialized_fill_n
//   object: makes a copy of a value in the first so many places of raw memory.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_uninitialized_fill_n_fn
    uninitialized_fill_n{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_RANGES_UNINITIALIZED_FILL_N_HPP
