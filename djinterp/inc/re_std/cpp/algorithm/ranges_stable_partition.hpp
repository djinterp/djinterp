/*******************************************************************************
* djinterp [re_std]                                  ranges_stable_partition.hpp
*
* ranges::stable_partition:
*   Puts the elements for which a predicate is true before all others, both in
* the order that they had.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::stable_partition, part of re_std's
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
* path:      /inc/re_std/cpp/algorithm/ranges_stable_partition.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_STABLE_PARTITION_HPP
#define RE_STD_ALGORITHM_RANGES_STABLE_PARTITION_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t
// re_std
#include "../functional/identity.hpp"        // identity
#include "../functional/invoke.hpp"          // invoke
#include "../iterator/algorithm_requirements.hpp"  // is_permutable and its kin
#include "../iterator/iter_difference_t.hpp"  // iter_difference_t
#include "../iterator/iter_move.hpp"         // ranges::iter_move
#include "../iterator/iter_value_t.hpp"      // iter_value_t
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
#include "./ranges_rotate.hpp"               // ranges::rotate
#include "./sort_buffer.hpp"                 // sort_buffer


namespace re_std
{

namespace internal
{

    // ranges_stable_partition_fn
    //   struct: ranges::stable_partition.
    struct ranges_stable_partition_fn
    {
        /**
         * @brief Puts the elements for which a predicate is true before all
         *        others, both in the order that they had.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _pred   the predicate, called by invoke.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the others.
         */
        template<typename Iter,
                 typename Sent,
                 typename Pred,
                 typename Proj = identity,
                 typename enable_if<
                     conjunction<
                         is_bidirectional_run<Iter, Sent>,
                         is_permutable<Iter>,
                         is_tested_by<Pred, Iter, Proj>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP20
        ranges::subrange<Iter>
        operator()(
            Iter _first,
            Sent _last,
            Pred _pred,
            Proj _proj = Proj()
        ) const
        {
            return run(
                re_std::move(_first),
                re_std::move(_last),
                _pred,
                _proj);
        }

        /**
         * @brief The same of a range.
         *
         * @param[in] _range  the range.
         * @param[in] _pred   the predicate, called by invoke.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the others.
         */
        template<typename Range,
                 typename Pred,
                 typename Proj = identity,
                 typename enable_if<
                     conjunction<
                         is_bidirectional_range<Range>,
                         is_permutable<ranges::iterator_t<Range>>,
                         is_tested_by<Pred,
                                      ranges::iterator_t<Range>,
                                      Proj>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP20
        ranges::borrowed_subrange_t<Range>
        operator()(
            Range&& _range,
            Pred    _pred,
            Proj    _proj = Proj()
        ) const
        {
            return run(
                ranges::begin(_range),
                ranges::end(_range),
                _pred,
                _proj);
        }

    private:
        /**
         * @brief Does it.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _pred   the predicate, called by invoke.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the others.
         */
        template<typename Iter,
                 typename Sent,
                 typename Pred,
                 typename Proj>
        static RE_STD_CONSTEXPR_CPP20
        ranges::subrange<Iter>
        run(
            Iter  _first,
            Sent  _last,
            Pred& _pred,
            Proj& _proj
        )
        {
            while ( (_first != _last) &&
                    (holds(_pred, _proj, _first)) )
            {
                ++_first;
            }
            if (_first == _last)
            {
                return ranges::subrange<Iter>(_first, _first);
            }

            const Iter                       end   = ranges::next(_first,
                                                                  re_std::move(
                                                                      _last));
            const iter_difference_t<Iter>    count =
                ranges::distance(_first, end);
            sort_buffer<iter_value_t<Iter> > buffer(
                static_cast<std::size_t>(count));

            return ranges::subrange<
                Iter>(by_halves(_first, end, count, buffer, _pred, _proj, true),
                      end);
        }

        /**
         * @brief Sets those aside for which it is false, where there is room
         *        for them, or does so with either half, and turns what is
         *        between.
         *
         * @param[in]     _first     the first element.
         * @param[in]     _last      the end.
         * @param[in]     _count     how many.
         * @param[in,out] _buffer    room for elements.
         * @param[in]     _pred      the predicate, called by invoke.
         * @param[in]     _proj      what is asked of each element, or given of
         *                           it, by invoke.
         * @param[in]     _is_known  whether it is known to be false of the
         *                           first.
         * @return where the others begin.
         */
        template<typename Iter,
                 typename Pred,
                 typename Proj>
        static RE_STD_CONSTEXPR_CPP20
        Iter
        by_halves(
            Iter                              _first,
            Iter                              _last,
            iter_difference_t<Iter>           _count,
            sort_buffer<iter_value_t<Iter> >& _buffer,
            Pred&                             _pred,
            Proj&                             _proj,
            bool                              _is_known
        )
        {
            if (_count == 1)
            {
                return ( ( (!_is_known) &&
                           (holds(_pred, _proj, _first)) )
                         ? _last
                         : _first );
            }
            if (static_cast<std::size_t>(_count) <= _buffer.size())
            {
                Iter out = _first;

                if (_is_known)
                {
                    _buffer.push(_first);
                    ++_first;
                }
                for (; _first != _last; ++_first)
                {
                    if (holds(_pred, _proj, _first))
                    {
                        *out = ranges::iter_move(_first);
                        ++out;
                    }
                    else
                    {
                        _buffer.push(_first);
                    }
                }

                const Iter found = out;
                for (iter_value_t<Iter>* aside = _buffer.begin();
                     aside != _buffer.end();
                     ++aside)
                {
                    *out = re_std::move(*aside);
                    ++out;
                }
                _buffer.clear();

                return found;
            }

            const iter_difference_t<Iter> half   = _count / 2;
            const Iter                    middle = ranges::next(_first, half);
            const Iter                    left   =
                by_halves(_first,
                          middle,
                          half,
                          _buffer,
                          _pred,
                          _proj,
                          _is_known);
            const Iter                    right  =
                by_halves(middle,
                          _last,
                          _count - half,
                          _buffer,
                          _pred,
                          _proj,
                          false);

            return ranges::rotate(left, middle, right).begin();
        }
    };

}  // internal

namespace ranges
{

// stable_partition
//   object: puts the elements for which a predicate is true before all others,
// both in the order that they had.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_stable_partition_fn
    stable_partition{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_STABLE_PARTITION_HPP
