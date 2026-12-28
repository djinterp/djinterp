/*******************************************************************************
* djinterp [re_std]                                    ranges_partition_copy.hpp
*
* ranges::partition_copy:
*   Copies the elements for which a predicate is true to one place, and the
* others to another.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::partition_copy, part of re_std's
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
* path:      /inc/re_std/cpp/algorithm/ranges_partition_copy.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_PARTITION_COPY_HPP
#define RE_STD_ALGORITHM_RANGES_PARTITION_COPY_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../functional/identity.hpp"      // identity
#include "../functional/invoke.hpp"        // invoke
#include "../iterator/algorithm_requirements.hpp"  // is_permutable and its kin
#include "../ranges/borrowed_iterator_t.hpp"  // borrowed_iterator_t
#include "../ranges/iterator_t.hpp"        // iterator_t
#include "../ranges/range_checks.hpp"      // is_input_range and its kin
#include "../ranges/ranges_access.hpp"     // ranges::begin, end, size
#include "../type_traits/type_traits.hpp"  // enable_if, invoke_result, is_...
#include "../utility/move.hpp"             // move
#include "./in_out_out_result.hpp"         // in_out_out_result
#include "./ranges_asking.hpp"             // holds, relates
#include "./ranges_requirements.hpp"       // is_input_run and its kin


namespace re_std
{

namespace internal
{

    // ranges_partition_copy_fn
    //   struct: ranges::partition_copy.
    struct ranges_partition_copy_fn
    {
        /**
         * @brief Copies the elements for which a predicate is true to one
         *        place, and the others to another.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _out1   where to write those for which it is true.
         * @param[in] _out2   where to write the others.
         * @param[in] _pred   the predicate, called by invoke.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the end, and where the next one would be written in either.
         */
        template<typename Iter,
                 typename Sent,
                 typename Out1,
                 typename Out2,
                 typename Pred,
                 typename Proj = identity,
                 typename enable_if<
                     conjunction<
                         is_input_run<Iter, Sent>,
                         is_weakly_incrementable<Out1>,
                         is_weakly_incrementable<Out2>,
                         is_indirectly_copyable<Iter, Out1>,
                         is_indirectly_copyable<Iter, Out2>,
                         is_tested_by<Pred, Iter, Proj>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::in_out_out_result<Iter, Out1, Out2>
        operator()(
            Iter _first,
            Sent _last,
            Out1 _out1,
            Out2 _out2,
            Pred _pred,
            Proj _proj = Proj()
        ) const
        {
            return run(
                re_std::move(_first),
                re_std::move(_last),
                re_std::move(_out1),
                re_std::move(_out2),
                _pred,
                _proj);
        }

        /**
         * @brief The same of a range.
         *
         * @param[in] _range  the range.
         * @param[in] _out1   where to write those for which it is true.
         * @param[in] _out2   where to write the others.
         * @param[in] _pred   the predicate, called by invoke.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the end, and where the next one would be written in either.
         */
        template<typename Range,
                 typename Out1,
                 typename Out2,
                 typename Pred,
                 typename Proj = identity,
                 typename enable_if<
                     conjunction<
                         is_input_range<Range>,
                         is_weakly_incrementable<Out1>,
                         is_weakly_incrementable<Out2>,
                         is_indirectly_copyable<ranges::iterator_t<Range>,
                                                Out1>,
                         is_indirectly_copyable<ranges::iterator_t<Range>,
                                                Out2>,
                         is_tested_by<Pred,
                                      ranges::iterator_t<Range>,
                                      Proj>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::in_out_out_result<
            ranges::borrowed_iterator_t<Range>,
            Out1,
            Out2>
        operator()(
            Range&& _range,
            Out1    _out1,
            Out2    _out2,
            Pred    _pred,
            Proj    _proj = Proj()
        ) const
        {
            return run(
                ranges::begin(_range),
                ranges::end(_range),
                re_std::move(_out1),
                re_std::move(_out2),
                _pred,
                _proj);
        }

    private:
        /**
         * @brief Does it.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _out1   where to write those for which it is true.
         * @param[in] _out2   where to write the others.
         * @param[in] _pred   the predicate, called by invoke.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the end, and where the next one would be written in either.
         */
        template<typename Iter,
                 typename Sent,
                 typename Out1,
                 typename Out2,
                 typename Pred,
                 typename Proj>
        static RE_STD_CONSTEXPR_CPP14
        ranges::in_out_out_result<Iter, Out1, Out2>
        run(
            Iter  _first,
            Sent  _last,
            Out1  _out1,
            Out2  _out2,
            Pred& _pred,
            Proj& _proj
        )
        {
            for (; _first != _last; ++_first)
            {
                if (holds(_pred, _proj, _first))
                {
                    *_out1 = *_first;
                    ++_out1;
                }
                else
                {
                    *_out2 = *_first;
                    ++_out2;
                }
            }

            return { re_std::move(_first),
                     re_std::move(_out1),
                     re_std::move(_out2) };
        }
    };

}  // internal

namespace ranges
{

// partition_copy_result
//   type: what ranges::partition_copy gives.
template<typename In,
         typename Out1,
         typename Out2>
using partition_copy_result = in_out_out_result<In, Out1, Out2>;

// partition_copy
//   object: copies the elements for which a predicate is true to one place, and
// the others to another.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_partition_copy_fn partition_copy{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_PARTITION_COPY_HPP
