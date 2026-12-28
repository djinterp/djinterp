/*******************************************************************************
* djinterp [re_std]                                          ranges_search_n.hpp
*
* ranges::search_n:
*   Finds the first place where so many elements in a row are as a value.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::search_n, part of re_std's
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
* path:      /inc/re_std/cpp/algorithm/ranges_search_n.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_SEARCH_N_HPP
#define RE_STD_ALGORITHM_RANGES_SEARCH_N_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../functional/identity.hpp"      // identity
#include "../functional/invoke.hpp"        // invoke
#include "../functional/ranges_comparisons.hpp"  // ranges::less, equal_to
#include "../iterator/iter_difference_t.hpp"  // iter_difference_t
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

    // ranges_search_n_fn
    //   struct: ranges::search_n.
    struct ranges_search_n_fn
    {
        /**
         * @brief Finds the first place where so many elements in a row are as a
         *        value.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _count  how many in a row.
         * @param[in] _value  the value.
         * @param[in] _rel    whether an element is as the value, called by
         *                    invoke: == where none is given.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the elements there, or none of them, at the end.
         */
        template<typename Iter,
                 typename Sent,
                 typename Rel = ranges::equal_to,
                 typename Proj = identity,
                 typename Type = projected_value_t<Iter, Proj>,
                 typename enable_if<
                     conjunction<
                         is_forward_run<Iter, Sent>,
                         is_related_to<Rel, Iter, Proj, Type>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::subrange<Iter>
        operator()(
            Iter                    _first,
            Sent                    _last,
            iter_difference_t<Iter> _count,
            const Type&             _value,
            Rel                     _rel  = Rel(),
            Proj                    _proj = Proj()
        ) const
        {
            return run(
                re_std::move(_first),
                re_std::move(_last),
                _count,
                _value,
                _rel,
                _proj);
        }

        /**
         * @brief The same of a range.
         *
         * @param[in] _range  the range.
         * @param[in] _count  how many in a row.
         * @param[in] _value  the value.
         * @param[in] _rel    whether an element is as the value, called by
         *                    invoke: == where none is given.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the elements there, or none of them, at the end.
         */
        template<typename Range,
                 typename Rel = ranges::equal_to,
                 typename Proj = identity,
                 typename Type = projected_value_t<
                     ranges::iterator_t<Range>,
                     Proj>,
                 typename enable_if<
                     conjunction<
                         is_forward_range<Range>,
                         is_related_to<Rel,
                                       ranges::iterator_t<Range>,
                                       Proj,
                                       Type>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::borrowed_subrange_t<Range>
        operator()(
            Range&&                                      _range,
            iter_difference_t<ranges::iterator_t<Range>> _count,
            const Type&                                  _value,
            Rel                                          _rel  = Rel(),
            Proj                                         _proj = Proj()
        ) const
        {
            return run(
                ranges::begin(_range),
                ranges::end(_range),
                _count,
                _value,
                _rel,
                _proj);
        }

    private:
        /**
         * @brief Does it.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _count  how many in a row.
         * @param[in] _value  the value.
         * @param[in] _rel    whether an element is as the value, called by
         *                    invoke: == where none is given.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the elements there, or none of them, at the end.
         */
        template<typename Iter,
                 typename Sent,
                 typename Rel,
                 typename Proj,
                 typename Type>
        static RE_STD_CONSTEXPR_CPP14
        ranges::subrange<Iter>
        run(
            Iter                    _first,
            Sent                    _last,
            iter_difference_t<Iter> _count,
            const Type&             _value,
            Rel&                    _rel,
            Proj&                   _proj
        )
        {
            if (_count <= 0)
            {
                return ranges::subrange<Iter>(_first, _first);
            }

            for (; _first != _last; ++_first)
            {
                if (!matches(_first, _value, _rel, _proj))
                {
                    continue;
                }

                Iter                    at    = _first;
                iter_difference_t<Iter> found = 1;
                while (true)
                {
                    ++at;
                    if (found == _count)
                    {
                        return ranges::subrange<Iter>(
                            re_std::move(_first),
                            re_std::move(at));
                    }
                    if (at == _last)
                    {
                        return ranges::subrange<Iter>(at, at);
                    }
                    if (!matches(at, _value, _rel, _proj))
                    {
                        break;
                    }
                    ++found;
                }
                // none begins before the one that is not
                _first = re_std::move(at);
            }

            return ranges::subrange<Iter>(_first, _first);
        }

        /**
         * @brief Says whether an element is as the value.
         *
         * @param[in] _at     an iterator at the element.
         * @param[in] _value  the value.
         * @param[in] _rel    the relation.
         * @param[in] _proj   the projection.
         * @return true if it is.
         */
        template<typename Iter,
                 typename Type,
                 typename Rel,
                 typename Proj>
        static RE_STD_CONSTEXPR
        bool
        matches(
            const Iter& _at,
            const Type& _value,
            Rel&        _rel,
            Proj&       _proj
        )
        {
            return as_bool(
                re_std::invoke(_rel, re_std::invoke(_proj, *_at), _value));
        }
    };

}  // internal

namespace ranges
{

// search_n
//   object: finds the first place where so many elements in a row are as a
// value.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_search_n_fn search_n{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_SEARCH_N_HPP
