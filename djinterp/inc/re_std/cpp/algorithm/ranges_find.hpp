/*******************************************************************************
* djinterp [re_std]                                              ranges_find.hpp
*
* ranges::find:
*   Finds the first element that equals a value.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::find, part of re_std's <algorithm>;
* it needs C++11 or later.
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
* path:      /inc/re_std/cpp/algorithm/ranges_find.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_FIND_HPP
#define RE_STD_ALGORITHM_RANGES_FIND_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../functional/identity.hpp"      // identity
#include "../functional/invoke.hpp"        // invoke
#include "../functional/ranges_comparisons.hpp"  // ranges::less, equal_to
#include "../iterator/projected.hpp"       // projected_value_t
#include "../ranges/borrowed_iterator_t.hpp"  // borrowed_iterator_t
#include "../ranges/iterator_t.hpp"        // iterator_t
#include "../ranges/range_checks.hpp"      // is_input_range and its kin
#include "../ranges/ranges_access.hpp"     // ranges::begin, end, size
#include "../type_traits/type_traits.hpp"  // enable_if, invoke_result, is_...
#include "../utility/move.hpp"             // move
#include "./ranges_requirements.hpp"       // is_input_run and its kin


namespace re_std
{

namespace internal
{

    // ranges_find_fn
    //   struct: ranges::find.
    struct ranges_find_fn
    {
        /**
         * @brief Finds the first element that equals a value.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _value  the value.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return an iterator at it, or the end.
         */
        template<typename Iter,
                 typename Sent,
                 typename Proj = identity,
                 typename Type = projected_value_t<Iter, Proj>,
                 typename enable_if<
                     conjunction<
                         is_input_run<Iter, Sent>,
                         is_related_to<ranges::equal_to,
                                       Iter,
                                       Proj,
                                       Type>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        Iter
        operator()(
            Iter        _first,
            Sent        _last,
            const Type& _value,
            Proj        _proj = Proj()
        ) const
        {
            return run(
                re_std::move(_first),
                re_std::move(_last),
                _value,
                _proj);
        }

        /**
         * @brief The same of a range.
         *
         * @param[in] _range  the range.
         * @param[in] _value  the value.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return an iterator at it, or the end.
         */
        template<typename Range,
                 typename Proj = identity,
                 typename Type = projected_value_t<
                     ranges::iterator_t<Range>,
                     Proj>,
                 typename enable_if<
                     conjunction<
                         is_input_range<Range>,
                         is_related_to<ranges::equal_to,
                                       ranges::iterator_t<Range>,
                                       Proj,
                                       Type>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::borrowed_iterator_t<Range>
        operator()(
            Range&&     _range,
            const Type& _value,
            Proj        _proj = Proj()
        ) const
        {
            return run(
                ranges::begin(_range),
                ranges::end(_range),
                _value,
                _proj);
        }

    private:
        /**
         * @brief Does it.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _value  the value.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return an iterator at it, or the end.
         */
        template<typename Iter,
                 typename Sent,
                 typename Proj,
                 typename Type>
        static RE_STD_CONSTEXPR_CPP14
        Iter
        run(
            Iter        _first,
            Sent        _last,
            const Type& _value,
            Proj&       _proj
        )
        {
            while ( (_first != _last) &&
                    (!as_bool(re_std::invoke(_proj, *_first) == _value)) )
            {
                ++_first;
            }

            return _first;
        }
    };

}  // internal

namespace ranges
{

// find
//   object: finds the first element that equals a value.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_find_fn find{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_FIND_HPP
