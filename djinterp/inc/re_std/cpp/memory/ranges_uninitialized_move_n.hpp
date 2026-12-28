/*******************************************************************************
* djinterp [re_std]                              ranges_uninitialized_move_n.hpp
*
* ranges::uninitialized_move_n:
*   Makes objects in raw memory of what the first so many elements of a range
* have, as far as the shorter one goes.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::uninitialized_move_n, part of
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
* path:      /inc/re_std/cpp/memory/ranges_uninitialized_move_n.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_MEMORY_RANGES_UNINITIALIZED_MOVE_N_HPP
#define RE_STD_MEMORY_RANGES_UNINITIALIZED_MOVE_N_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../algorithm/in_out_result.hpp"   // in_out_result
#include "../iterator/iter_difference_t.hpp"  // iter_difference_t
#include "../iterator/iter_move.hpp"        // ranges::iter_move
#include "../iterator/iter_value_t.hpp"     // iter_value_t
#include "../iterator/iterator_checks.hpp"  // is_sized_sentinel_for
#include "../memory/addressof.hpp"          // addressof
#include "../type_traits/type_traits.hpp"   // enable_if, invoke_result, is_...
#include "../utility/move.hpp"              // move
#include "./construct_at.hpp"               // construct_at
#include "./ranges_raw_memory.hpp"          // is_raw_run, raw_memory_guard


namespace re_std
{

namespace internal
{

    // ranges_uninitialized_move_n_fn
    //   struct: ranges::uninitialized_move_n.
    struct ranges_uninitialized_move_n_fn
    {
        /**
         * @brief Makes objects in raw memory of what the first so many elements
         *        of a range have, as far as the shorter one goes.
         *
         * @param[in] _first  the first element.
         * @param[in] _count  how many.
         * @param[in] _out    the first place.
         * @param[in] _end    the end of the places.
         * @return where it stopped in either.
         */
        template<typename Iter,
                 typename Out,
                 typename OutEnd,
                 typename enable_if<
                     conjunction<
                         is_input_iterator<Iter>,
                         is_raw_places<Out, OutEnd>,
                         is_made_from<iter_value_t<Out>,
                                      iter_rvalue_reference_t<Iter>>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP20
        ranges::in_out_result<Iter, Out>
        operator()(
            Iter                    _first,
            iter_difference_t<Iter> _count,
            Out                     _out,
            OutEnd                  _end
        ) const
        {
            raw_memory_guard<Out> guard(_out);

            while ( (_count > 0) &&
                    (_out != _end) )
            {
                re_std::construct_at(re_std::addressof(*_out),
                                     ranges::iter_move(_first));
                ++_out;
                ++_first;
                --_count;
            }
            guard.done();

            return { re_std::move(_first), _out };
        }
    };

}  // internal

namespace ranges
{

// uninitialized_move_n_result
//   type: what ranges::uninitialized_move_n gives.
template<typename In,
         typename Out>
using uninitialized_move_n_result = in_out_result<In, Out>;

// uninitialized_move_n
//   object: makes objects in raw memory of what the first so many elements of a
// range have, as far as the shorter one goes.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_uninitialized_move_n_fn
    uninitialized_move_n{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_RANGES_UNINITIALIZED_MOVE_N_HPP
