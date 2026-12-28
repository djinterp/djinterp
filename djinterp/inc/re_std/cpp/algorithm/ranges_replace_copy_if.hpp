/*******************************************************************************
* djinterp [re_std]                                   ranges_replace_copy_if.hpp
*
* ranges::replace_copy_if:
*   Copies the elements to another place, a new value for each for which a
* predicate is true.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::replace_copy_if, part of re_std's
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
* path:      /inc/re_std/cpp/algorithm/ranges_replace_copy_if.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_REPLACE_COPY_IF_HPP
#define RE_STD_ALGORITHM_RANGES_REPLACE_COPY_IF_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../functional/identity.hpp"       // identity
#include "../functional/invoke.hpp"         // invoke
#include "../iterator/algorithm_requirements.hpp"  // is_permutable and its kin
#include "../iterator/iter_value_t.hpp"     // iter_value_t
#include "../iterator/iterator_checks.hpp"  // is_sized_sentinel_for
#include "../ranges/borrowed_iterator_t.hpp"  // borrowed_iterator_t
#include "../ranges/iterator_t.hpp"         // iterator_t
#include "../ranges/range_checks.hpp"       // is_input_range and its kin
#include "../ranges/ranges_access.hpp"      // ranges::begin, end, size
#include "../type_traits/type_traits.hpp"   // enable_if, invoke_result, is_...
#include "../utility/move.hpp"              // move
#include "./in_out_result.hpp"              // in_out_result
#include "./ranges_asking.hpp"              // holds, relates
#include "./ranges_requirements.hpp"        // is_input_run and its kin


namespace re_std
{

namespace internal
{

    // ranges_replace_copy_if_fn
    //   struct: ranges::replace_copy_if.
    struct ranges_replace_copy_if_fn
    {
        /**
         * @brief Copies the elements to another place, a new value for each for
         *        which a predicate is true.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _out    where to write.
         * @param[in] _pred   the predicate, called by invoke.
         * @param[in] _new    the value in its place.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the end, and where the next one would be written.
         */
        template<typename Iter,
                 typename Sent,
                 typename Out,
                 typename Pred,
                 typename Proj = identity,
                 typename New = iter_value_t<Out>,
                 typename enable_if<
                     conjunction<
                         is_input_run<Iter, Sent>,
                         is_indirectly_copyable<Iter, Out>,
                         is_output_iterator<Out, const New&>,
                         is_tested_by<Pred, Iter, Proj>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::in_out_result<Iter, Out>
        operator()(
            Iter       _first,
            Sent       _last,
            Out        _out,
            Pred       _pred,
            const New& _new,
            Proj       _proj = Proj()
        ) const
        {
            return run(
                re_std::move(_first),
                re_std::move(_last),
                re_std::move(_out),
                _pred,
                _new,
                _proj);
        }

        /**
         * @brief The same of a range.
         *
         * @param[in] _range  the range.
         * @param[in] _out    where to write.
         * @param[in] _pred   the predicate, called by invoke.
         * @param[in] _new    the value in its place.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the end, and where the next one would be written.
         */
        template<typename Range,
                 typename Out,
                 typename Pred,
                 typename Proj = identity,
                 typename New = iter_value_t<Out>,
                 typename enable_if<
                     conjunction<
                         is_input_range<Range>,
                         is_indirectly_copyable<ranges::iterator_t<Range>,
                                                Out>,
                         is_output_iterator<Out, const New&>,
                         is_tested_by<Pred,
                                      ranges::iterator_t<Range>,
                                      Proj>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::in_out_result<ranges::borrowed_iterator_t<Range>, Out>
        operator()(
            Range&&    _range,
            Out        _out,
            Pred       _pred,
            const New& _new,
            Proj       _proj = Proj()
        ) const
        {
            return run(
                ranges::begin(_range),
                ranges::end(_range),
                re_std::move(_out),
                _pred,
                _new,
                _proj);
        }

    private:
        /**
         * @brief Does it.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _out    where to write.
         * @param[in] _pred   the predicate, called by invoke.
         * @param[in] _new    the value in its place.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the end, and where the next one would be written.
         */
        template<typename Iter,
                 typename Sent,
                 typename Out,
                 typename Pred,
                 typename Proj,
                 typename New>
        static RE_STD_CONSTEXPR_CPP14
        ranges::in_out_result<Iter, Out>
        run(
            Iter       _first,
            Sent       _last,
            Out        _out,
            Pred&      _pred,
            const New& _new,
            Proj&      _proj
        )
        {
            for (; _first != _last; ++_first)
            {
                if (holds(_pred, _proj, _first))
                {
                    *_out = _new;
                }
                else
                {
                    *_out = *_first;
                }
                ++_out;
            }

            return { re_std::move(_first), re_std::move(_out) };
        }
    };

}  // internal

namespace ranges
{

// replace_copy_if_result
//   type: what ranges::replace_copy_if gives.
template<typename In,
         typename Out>
using replace_copy_if_result = in_out_result<In, Out>;

// replace_copy_if
//   object: copies the elements to another place, a new value for each for
// which a predicate is true.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_replace_copy_if_fn replace_copy_if{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_REPLACE_COPY_IF_HPP
