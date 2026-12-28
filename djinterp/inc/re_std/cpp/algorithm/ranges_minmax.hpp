/*******************************************************************************
* djinterp [re_std]                                            ranges_minmax.hpp
*
* ranges::minmax:
*   Gives the least and the greatest of some values.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::minmax, part of re_std's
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
* path:      /inc/re_std/cpp/algorithm/ranges_minmax.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_MINMAX_HPP
#define RE_STD_ALGORITHM_RANGES_MINMAX_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <initializer_list>  // initializer_list
// re_std
#include "../concepts/concept_traits.hpp"  // is_copyable, is_movable
#include "../functional/identity.hpp"      // identity
#include "../functional/invoke.hpp"        // invoke
#include "../functional/ranges_comparisons.hpp"  // ranges::less, equal_to
#include "../functional/ref.hpp"           // ref
#include "../iterator/algorithm_requirements.hpp"  // is_permutable and its kin
#include "../iterator/iter_value_t.hpp"    // iter_value_t
#include "../memory/addressof.hpp"         // addressof
#include "../ranges/iterator_t.hpp"        // iterator_t
#include "../ranges/range_checks.hpp"      // is_input_range and its kin
#include "../ranges/range_value_t.hpp"     // range_value_t
#include "../ranges/ranges_access.hpp"     // ranges::begin, end, size
#include "../type_traits/type_traits.hpp"  // enable_if, invoke_result, is_...
#include "../utility/move.hpp"             // move
#include "./min_max_result.hpp"            // min_max_result
#include "./ranges_asking.hpp"             // holds, relates
#include "./ranges_least.hpp"              // is_kept_in_place
#include "./ranges_minmax_element.hpp"     // ranges::minmax_element
#include "./ranges_requirements.hpp"       // is_input_run and its kin


namespace re_std
{

namespace internal
{

    // ranges_minmax_fn
    //   struct: ranges::minmax.
    struct ranges_minmax_fn
    {
        /**
         * @brief Gives the lesser and the greater of two values, the first and
         *        the second where neither is.
         *
         * @param[in] _a     the one.
         * @param[in] _b     the other.
         * @param[in] _comp  whether one element comes before another, called by
         *                   invoke: < where none is given.
         * @param[in] _proj  what is asked of each element, or given of it, by
         *                   invoke.
         * @return both.
         */
        template<typename Type,
                 typename Proj = identity,
                 typename Comp = ranges::less,
                 typename enable_if<
                     is_ordered_by<Comp,
                                   const Type*,
                                   Proj,
                                   const Type*,
                                   Proj>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::min_max_result<const Type&>
        operator()(
            const Type& _a,
            const Type& _b,
            Comp        _comp = Comp(),
            Proj        _proj = Proj()
        ) const
        {
            if (relates(_comp,
                        _proj,
                        re_std::addressof(_b),
                        _proj,
                        re_std::addressof(_a)))
            {
                return { _b, _a };
            }

            return { _a, _b };
        }

        /**
         * @brief Gives the least and the greatest value of a list, the first
         *        and the last of those that are.
         *
         * @param[in] _list  the values, one at least.
         * @param[in] _comp  whether one element comes before another, called by
         *                   invoke: < where none is given.
         * @param[in] _proj  what is asked of each element, or given of it, by
         *                   invoke.
         * @return a copy of either.
         */
        template<typename Type,
                 typename Proj = identity,
                 typename Comp = ranges::less,
                 typename enable_if<
                     conjunction<
                         is_copyable<Type>,
                         is_ordered_by<Comp,
                                       const Type*,
                                       Proj,
                                       const Type*,
                                       Proj>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::min_max_result<Type>
        operator()(
            std::initializer_list<Type> _list,
            Comp                        _comp = Comp(),
            Proj                        _proj = Proj()
        ) const
        {
            return run(_list.begin(), _list.end(), _comp, _proj, true_type());
        }

        /**
         * @brief The same of a range.
         *
         * @param[in] _range  the range, of one element at least.
         * @param[in] _comp   whether one element comes before another, called
         *                    by invoke: < where none is given.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return a copy of either.
         */
        template<typename Range,
                 typename Proj = identity,
                 typename Comp = ranges::less,
                 typename enable_if<
                     conjunction<
                         is_input_range<Range>,
                         is_ordered_by<Comp,
                                       ranges::iterator_t<Range>,
                                       Proj,
                                       ranges::iterator_t<Range>,
                                       Proj>,
                         is_indirectly_copyable_storable<
                             ranges::iterator_t<Range>,
                             ranges::range_value_t<Range>*>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::min_max_result<ranges::range_value_t<Range> >
        operator()(
            Range&& _range,
            Comp    _comp = Comp(),
            Proj    _proj = Proj()
        ) const
        {
            return run(ranges::begin(_range),
                       ranges::end(_range),
                       _comp,
                       _proj,
                       is_kept_in_place<ranges::iterator_t<Range> >());
        }

    private:
        /**
         * @brief Finds where they are.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _comp   whether one element comes before another, called
         *                    by invoke: < where none is given.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return a copy of either.
         */
        template<typename Iter,
                 typename Sent,
                 typename Comp,
                 typename Proj>
        static RE_STD_CONSTEXPR_CPP14
        ranges::min_max_result<iter_value_t<Iter> >
        run(
            Iter  _first,
            Sent  _last,
            Comp& _comp,
            Proj& _proj,
            true_type
        )
        {
            const ranges::min_max_result<Iter> found =
                ranges::minmax_element(re_std::move(_first),
                                       re_std::move(_last),
                                       re_std::ref(_comp),
                                       re_std::ref(_proj));

            return both(found.min,
                        found.max,
                        is_rvalue_reference<iter_reference_t<Iter> >());
        }

        /**
         * @brief Copies what is at two places.
         *
         * @param[in] _least     where the least element is.
         * @param[in] _greatest  where the greatest one is.
         * @return both.
         */
        template<typename Iter>
        static RE_STD_CONSTEXPR_CPP14
        ranges::min_max_result<iter_value_t<Iter> >
        both(
            const Iter& _least,
            const Iter& _greatest,
            false_type
        )
        {
            return { *_least, *_greatest };
        }

        /**
         * @brief Moves what is at two places, which may be one: then it is
         *        there once only, and the other is a copy.
         *
         * @param[in] _least     where the least element is.
         * @param[in] _greatest  where the greatest one is.
         * @return both.
         */
        template<typename Iter>
        static RE_STD_CONSTEXPR_CPP14
        ranges::min_max_result<iter_value_t<Iter> >
        both(
            const Iter& _least,
            const Iter& _greatest,
            true_type
        )
        {
            iter_value_t<Iter> least = *_least;

            if (_least == _greatest)
            {
                return { least, least };
            }

            return { re_std::move(least), *_greatest };
        }

        /**
         * @brief Keeps a copy of either.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _comp   whether one element comes before another, called
         *                    by invoke: < where none is given.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return both.
         */
        template<typename Iter,
                 typename Sent,
                 typename Comp,
                 typename Proj>
        static RE_STD_CONSTEXPR_CPP14
        ranges::min_max_result<iter_value_t<Iter> >
        run(
            Iter  _first,
            Sent  _last,
            Comp& _comp,
            Proj& _proj,
            false_type
        )
        {
            typedef iter_value_t<Iter> value_type;

            value_type least    = *_first;
            value_type greatest = least;
            if (++_first == _last)
            {
                return { re_std::move(least), re_std::move(greatest) };
            }
            if (relates(_comp, _proj, _first, _proj, re_std::addressof(least)))
            {
                least = *_first;
            }
            else
            {
                greatest = *_first;
            }

            // two at a time, of which only the lesser can be the least
            while (++_first != _last)
            {
                value_type one = *_first;

                if (++_first == _last)
                {
                    if (relates(_comp,
                                _proj,
                                re_std::addressof(one),
                                _proj,
                                re_std::addressof(least)))
                    {
                        least = re_std::move(one);
                    }
                    else if (!relates(_comp,
                                      _proj,
                                      re_std::addressof(one),
                                      _proj,
                                      re_std::addressof(greatest)))
                    {
                        greatest = re_std::move(one);
                    }
                    break;
                }

                value_type  other  = *_first;
                const bool  falls  = relates(_comp,
                                             _proj,
                                             re_std::addressof(other),
                                             _proj,
                                             re_std::addressof(one));
                value_type& lower  = falls ? other : one;
                value_type& higher = falls ? one : other;
                if (relates(_comp,
                            _proj,
                            re_std::addressof(lower),
                            _proj,
                            re_std::addressof(least)))
                {
                    least = re_std::move(lower);
                }
                if (!relates(_comp,
                             _proj,
                             re_std::addressof(higher),
                             _proj,
                             re_std::addressof(greatest)))
                {
                    greatest = re_std::move(higher);
                }
            }

            return { re_std::move(least), re_std::move(greatest) };
        }
    };

}  // internal

namespace ranges
{

// minmax_result
//   type: what ranges::minmax gives.
template<typename Type>
using minmax_result = min_max_result<Type>;

// minmax
//   object: gives the least and the greatest of some values.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_minmax_fn minmax{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_MINMAX_HPP
