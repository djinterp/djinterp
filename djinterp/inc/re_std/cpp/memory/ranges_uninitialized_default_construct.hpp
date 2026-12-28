/*******************************************************************************
* djinterp [re_std]                   ranges_uninitialized_default_construct.hpp
*
* ranges::uninitialized_default_construct:
*   Makes an object in each place of raw memory, without a value where its
* type has no constructor.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::uninitialized_default_construct,
* part of re_std's <memory>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/memory/ranges_uninitialized_default_construct.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_MEMORY_RANGES_UNINITIALIZED_DEFAULT_CONSTRUCT_HPP
#define RE_STD_MEMORY_RANGES_UNINITIALIZED_DEFAULT_CONSTRUCT_HPP 1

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
#include "./ranges_raw_memory.hpp"         // is_raw_run, raw_memory_guard
#include "./raw_default.hpp"               // raw_default


namespace re_std
{

namespace internal
{

    // ranges_uninitialized_default_construct_fn
    //   struct: ranges::uninitialized_default_construct.
    struct ranges_uninitialized_default_construct_fn
    {
        /**
         * @brief Makes an object in each place of raw memory, without a value
         *        where its type has no constructor.
         *
         * @param[in] _first  the first place.
         * @param[in] _last   the end.
         * @return the end.
         */
        template<typename Iter,
                 typename Sent,
                 typename enable_if<
                     conjunction<
                         is_raw_places<Iter, Sent>,
                         is_default_made<iter_value_t<Iter>>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP20
        Iter
        operator()(
            Iter _first,
            Sent _last
        ) const
        {
            return run(re_std::move(_first), re_std::move(_last));
        }

        /**
         * @brief The same of a range.
         *
         * @param[in] _range  the range.
         * @return the end.
         */
        template<typename Range,
                 typename enable_if<
                     conjunction<
                         is_raw_room<Range>,
                         is_default_made<ranges::range_value_t<Range>>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP20
        ranges::borrowed_iterator_t<Range>
        operator()(
            Range&& _range
        ) const
        {
            return run(ranges::begin(_range), ranges::end(_range));
        }

    private:
        /**
         * @brief Does it.
         *
         * @param[in] _first  the first place.
         * @param[in] _last   the end.
         * @return the end.
         */
        template<typename Iter,
                 typename Sent>
        static RE_STD_CONSTEXPR_CPP20
        Iter
        run(
            Iter _first,
            Sent _last
        )
        {
            raw_memory_guard<Iter> guard(_first);

            for (; _first != _last; ++_first)
            {
                raw_default(re_std::addressof(*_first));
            }
            guard.done();

            return _first;
        }
    };

}  // internal

namespace ranges
{

// uninitialized_default_construct
//   object: makes an object in each place of raw memory, without a value where
// its type has no constructor.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_uninitialized_default_construct_fn
    uninitialized_default_construct{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_RANGES_UNINITIALIZED_DEFAULT_CONSTRUCT_HPP
