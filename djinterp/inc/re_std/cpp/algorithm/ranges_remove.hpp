/*******************************************************************************
* djinterp [re_std]                                            ranges_remove.hpp
*
* ranges::remove:
*   Moves the elements that do not equal a value together, to the front, in
* their order.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::remove, part of re_std's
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
* path:      /inc/re_std/cpp/algorithm/ranges_remove.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_REMOVE_HPP
#define RE_STD_ALGORITHM_RANGES_REMOVE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../functional/identity.hpp"      // identity
#include "../functional/invoke.hpp"        // invoke
#include "../functional/ranges_comparisons.hpp"  // ranges::less, equal_to
#include "../iterator/algorithm_requirements.hpp"  // is_permutable and its kin
#include "../iterator/iter_move.hpp"       // ranges::iter_move
#include "../iterator/projected.hpp"       // projected_value_t
#include "../ranges/borrowed_subrange_t.hpp"  // borrowed_subrange_t
#include "../ranges/iterator_t.hpp"        // iterator_t
#include "../ranges/range_checks.hpp"      // is_input_range and its kin
#include "../ranges/ranges_access.hpp"     // ranges::begin, end, size
#include "../ranges/subrange.hpp"          // subrange
#include "../type_traits/type_traits.hpp"  // enable_if, invoke_result, is_...
#include "../utility/move.hpp"             // move
#include "./ranges_requirements.hpp"       // is_input_run and its kin


namespace re_std
{

namespace internal
{

    // ranges_remove_fn
    //   struct: ranges::remove.
    struct ranges_remove_fn
    {
        /**
         * @brief Moves the elements that do not equal a value together, to the
         *        front, in their order.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _value  the value.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the places that are left over at the end.
         */
        template<typename Iter,
                 typename Sent,
                 typename Proj = identity,
                 typename Type = projected_value_t<Iter, Proj>,
                 typename enable_if<
                     conjunction<
                         is_forward_run<Iter, Sent>,
                         is_permutable<Iter>,
                         is_related_to<ranges::equal_to,
                                       Iter,
                                       Proj,
                                       Type>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::subrange<Iter>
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
         * @return the places that are left over at the end.
         */
        template<typename Range,
                 typename Proj = identity,
                 typename Type = projected_value_t<
                     ranges::iterator_t<Range>,
                     Proj>,
                 typename enable_if<
                     conjunction<
                         is_forward_range<Range>,
                         is_permutable<ranges::iterator_t<Range>>,
                         is_related_to<ranges::equal_to,
                                       ranges::iterator_t<Range>,
                                       Proj,
                                       Type>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::borrowed_subrange_t<Range>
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
         * @return the places that are left over at the end.
         */
        template<typename Iter,
                 typename Sent,
                 typename Proj,
                 typename Type>
        static RE_STD_CONSTEXPR_CPP14
        ranges::subrange<Iter>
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
            if (_first == _last)
            {
                return ranges::subrange<Iter>(_first, _first);
            }

            Iter out = _first;
            while (++_first != _last)
            {
                if (!as_bool(re_std::invoke(_proj, *_first) == _value))
                {
                    *out = ranges::iter_move(_first);
                    ++out;
                }
            }

            return ranges::subrange<Iter>(re_std::move(out),
                                          re_std::move(_first));
        }
    };

}  // internal

namespace ranges
{

// remove
//   object: moves the elements that do not equal a value together, to the
// front, in their order.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_remove_fn remove{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_REMOVE_HPP
