/*******************************************************************************
* djinterp [re_std]                                               ranges_max.hpp
*
* ranges::max:
*   Gives the greatest of some values.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::max, part of re_std's <algorithm>;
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
* path:      /inc/re_std/cpp/algorithm/ranges_max.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_MAX_HPP
#define RE_STD_ALGORITHM_RANGES_MAX_HPP 1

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
#include "../iterator/algorithm_requirements.hpp"  // is_permutable and its kin
#include "../iterator/iter_value_t.hpp"    // iter_value_t
#include "../memory/addressof.hpp"         // addressof
#include "../ranges/iterator_t.hpp"        // iterator_t
#include "../ranges/range_checks.hpp"      // is_input_range and its kin
#include "../ranges/range_value_t.hpp"     // range_value_t
#include "../ranges/ranges_access.hpp"     // ranges::begin, end, size
#include "../type_traits/type_traits.hpp"  // enable_if, invoke_result, is_...
#include "./ranges_asking.hpp"             // holds, relates
#include "./ranges_least.hpp"              // is_kept_in_place
#include "./ranges_requirements.hpp"       // is_input_run and its kin


namespace re_std
{

namespace internal
{

    // ranges_max_fn
    //   struct: ranges::max.
    struct ranges_max_fn
    {
        /**
         * @brief Gives the greater of two values, the first where neither is.
         *
         * @param[in] _a     the one.
         * @param[in] _b     the other.
         * @param[in] _comp  whether one element comes before another, called by
         *                   invoke: < where none is given.
         * @param[in] _proj  what is asked of each element, or given of it, by
         *                   invoke.
         * @return it.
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
        const Type&
        operator()(
            const Type& _a,
            const Type& _b,
            Comp        _comp = Comp(),
            Proj        _proj = Proj()
        ) const
        {
            return relates(_comp,
                           _proj,
                           re_std::addressof(_a),
                           _proj,
                           re_std::addressof(_b))
                   ? _b
                   : _a;
        }

        /**
         * @brief Gives the greatest value of a list, the first of those that
         *        are.
         *
         * @param[in] _list  the values, one at least.
         * @param[in] _comp  whether one element comes before another, called by
         *                   invoke: < where none is given.
         * @param[in] _proj  what is asked of each element, or given of it, by
         *                   invoke.
         * @return a copy of it.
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
        Type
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
         * @return a copy of it.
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
        ranges::range_value_t<Range>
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
         * @brief Remembers where it is.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _comp   whether one element comes before another, called
         *                    by invoke: < where none is given.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return a copy of it.
         */
        template<typename Iter,
                 typename Sent,
                 typename Comp,
                 typename Proj>
        static RE_STD_CONSTEXPR_CPP14
        iter_value_t<Iter>
        run(
            Iter  _first,
            Sent  _last,
            Comp& _comp,
            Proj& _proj,
            true_type
        )
        {
            Iter found = _first;

            while (++_first != _last)
            {
                if (relates(_comp, _proj, found, _proj, _first))
                {
                    found = _first;
                }
            }

            return *found;
        }

        /**
         * @brief Keeps a copy of it.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _comp   whether one element comes before another, called
         *                    by invoke: < where none is given.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return it.
         */
        template<typename Iter,
                 typename Sent,
                 typename Comp,
                 typename Proj>
        static RE_STD_CONSTEXPR_CPP14
        iter_value_t<Iter>
        run(
            Iter  _first,
            Sent  _last,
            Comp& _comp,
            Proj& _proj,
            false_type
        )
        {
            iter_value_t<Iter> found = *_first;

            while (++_first != _last)
            {
                if (relates(_comp,
                            _proj,
                            re_std::addressof(found),
                            _proj,
                            _first))
                {
                    found = *_first;
                }
            }

            return found;
        }
    };

}  // internal

namespace ranges
{

// max
//   object: gives the greatest of some values.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_max_fn max{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_MAX_HPP
