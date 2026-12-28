/*******************************************************************************
* djinterp [re_std]                                            ranges_unique.hpp
*
* ranges::unique:
*   Moves the first of each row of equal elements together, to the front.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::unique, part of re_std's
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
* path:      /inc/re_std/cpp/algorithm/ranges_unique.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_UNIQUE_HPP
#define RE_STD_ALGORITHM_RANGES_UNIQUE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../functional/identity.hpp"        // identity
#include "../functional/invoke.hpp"          // invoke
#include "../functional/ranges_comparisons.hpp"  // ranges::less, equal_to
#include "../iterator/algorithm_requirements.hpp"  // is_permutable and its kin
#include "../iterator/iter_move.hpp"         // ranges::iter_move
#include "../iterator/range_operations.hpp"  // ranges::advance and its kin
#include "../ranges/borrowed_subrange_t.hpp"  // borrowed_subrange_t
#include "../ranges/iterator_t.hpp"          // iterator_t
#include "../ranges/range_checks.hpp"        // is_input_range and its kin
#include "../ranges/ranges_access.hpp"       // ranges::begin, end, size
#include "../ranges/subrange.hpp"            // subrange
#include "../type_traits/type_traits.hpp"    // enable_if, invoke_result, is_...
#include "../utility/move.hpp"               // move
#include "./ranges_asking.hpp"               // holds, relates
#include "./ranges_requirements.hpp"         // is_input_run and its kin


namespace re_std
{

namespace internal
{

    // ranges_unique_fn
    //   struct: ranges::unique.
    struct ranges_unique_fn
    {
        /**
         * @brief Moves the first of each row of equal elements together, to the
         *        front.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _rel    whether two elements are the same, called by
         *                    invoke: == where none is given.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the places that are left over at the end.
         */
        template<typename Iter,
                 typename Sent,
                 typename Rel = ranges::equal_to,
                 typename Proj = identity,
                 typename enable_if<
                     conjunction<
                         is_forward_run<Iter, Sent>,
                         is_permutable<Iter>,
                         is_same_by<Rel, Iter, Proj>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::subrange<Iter>
        operator()(
            Iter _first,
            Sent _last,
            Rel  _rel  = Rel(),
            Proj _proj = Proj()
        ) const
        {
            return run(
                re_std::move(_first),
                re_std::move(_last),
                _rel,
                _proj);
        }

        /**
         * @brief The same of a range.
         *
         * @param[in] _range  the range.
         * @param[in] _rel    whether two elements are the same, called by
         *                    invoke: == where none is given.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the places that are left over at the end.
         */
        template<typename Range,
                 typename Rel = ranges::equal_to,
                 typename Proj = identity,
                 typename enable_if<
                     conjunction<
                         is_forward_range<Range>,
                         is_permutable<ranges::iterator_t<Range>>,
                         is_same_by<Rel,
                                    ranges::iterator_t<Range>,
                                    Proj>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::borrowed_subrange_t<Range>
        operator()(
            Range&& _range,
            Rel     _rel  = Rel(),
            Proj    _proj = Proj()
        ) const
        {
            return run(
                ranges::begin(_range),
                ranges::end(_range),
                _rel,
                _proj);
        }

    private:
        /**
         * @brief Does it.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _rel    whether two elements are the same, called by
         *                    invoke: == where none is given.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the places that are left over at the end.
         */
        template<typename Iter,
                 typename Sent,
                 typename Rel,
                 typename Proj>
        static RE_STD_CONSTEXPR_CPP14
        ranges::subrange<Iter>
        run(
            Iter  _first,
            Sent  _last,
            Rel&  _rel,
            Proj& _proj
        )
        {
            if (_first == _last)
            {
                return ranges::subrange<Iter>(_first, _first);
            }

            // nothing is moved before the first that is equal to the one before
            // it
            Iter out = _first;
            while (true)
            {
                ++_first;
                if (_first == _last)
                {
                    return ranges::subrange<Iter>(_first, _first);
                }
                if (relates(_rel, _proj, out, _proj, _first))
                {
                    break;
                }
                out = _first;
            }

            while (++_first != _last)
            {
                if (!relates(_rel, _proj, out, _proj, _first))
                {
                    ++out;
                    *out = ranges::iter_move(_first);
                }
            }

            return ranges::subrange<Iter>(ranges::next(re_std::move(out)),
                                          re_std::move(_first));
        }
    };

}  // internal

namespace ranges
{

// unique
//   object: moves the first of each row of equal elements together, to the
// front.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_unique_fn unique{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_UNIQUE_HPP
