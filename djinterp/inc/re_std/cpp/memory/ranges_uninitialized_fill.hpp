/*******************************************************************************
* djinterp [re_std]                                ranges_uninitialized_fill.hpp
*
* ranges::uninitialized_fill:
*   Makes a copy of a value in each place of raw memory.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::uninitialized_fill, part of re_std's
* <memory>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/memory/ranges_uninitialized_fill.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_MEMORY_RANGES_UNINITIALIZED_FILL_HPP
#define RE_STD_MEMORY_RANGES_UNINITIALIZED_FILL_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../iterator/iter_value_t.hpp"    // iter_value_t
#include "../memory/addressof.hpp"         // addressof
#include "../ranges/borrowed_iterator_t.hpp"  // borrowed_iterator_t
#include "../ranges/range_value_t.hpp"     // range_value_t
#include "../ranges/ranges_access.hpp"     // ranges::begin, end, size
#include "../type_traits/type_traits.hpp"  // enable_if, invoke_result, is_...
#include "../utility/move.hpp"             // move
#include "./construct_at.hpp"              // construct_at
#include "./ranges_raw_memory.hpp"         // is_raw_run, raw_memory_guard


namespace re_std
{

namespace internal
{

    // ranges_uninitialized_fill_fn
    //   struct: ranges::uninitialized_fill.
    struct ranges_uninitialized_fill_fn
    {
        /**
         * @brief Makes a copy of a value in each place of raw memory.
         *
         * @param[in] _first  the first place.
         * @param[in] _last   the end.
         * @param[in] _value  the value.
         * @return the end.
         */
        template<typename Iter,
                 typename Sent,
                 typename Type = iter_value_t<Iter>,
                 typename enable_if<
                     conjunction<
                         is_raw_places<Iter, Sent>,
                         is_made_from<iter_value_t<Iter>, const Type&>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP20
        Iter
        operator()(
            Iter        _first,
            Sent        _last,
            const Type& _value
        ) const
        {
            return run(re_std::move(_first), re_std::move(_last), _value);
        }

        /**
         * @brief The same of a range.
         *
         * @param[in] _range  the range.
         * @param[in] _value  the value.
         * @return the end.
         */
        template<typename Range,
                 typename Type = ranges::range_value_t<Range>,
                 typename enable_if<
                     conjunction<
                         is_raw_room<Range>,
                         is_made_from<ranges::range_value_t<Range>,
                                      const Type&>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP20
        ranges::borrowed_iterator_t<Range>
        operator()(
            Range&&     _range,
            const Type& _value
        ) const
        {
            return run(ranges::begin(_range), ranges::end(_range), _value);
        }

    private:
        /**
         * @brief Does it.
         *
         * @param[in] _first  the first place.
         * @param[in] _last   the end.
         * @param[in] _value  the value.
         * @return the end.
         */
        template<typename Iter,
                 typename Sent,
                 typename Type>
        static RE_STD_CONSTEXPR_CPP20
        Iter
        run(
            Iter        _first,
            Sent        _last,
            const Type& _value
        )
        {
            raw_memory_guard<Iter> guard(_first);

            for (; _first != _last; ++_first)
            {
                re_std::construct_at(re_std::addressof(*_first), _value);
            }
            guard.done();

            return _first;
        }
    };

}  // internal

namespace ranges
{

// uninitialized_fill
//   object: makes a copy of a value in each place of raw memory.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_uninitialized_fill_fn
    uninitialized_fill{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_RANGES_UNINITIALIZED_FILL_HPP
