/*******************************************************************************
* djinterp [re_std]                                      ranges_replace_copy.hpp
*
* ranges::replace_copy:
*   Copies the elements to another place, a new value for each that equals an
* old one.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::replace_copy, part of re_std's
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
* path:      /inc/re_std/cpp/algorithm/ranges_replace_copy.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_REPLACE_COPY_HPP
#define RE_STD_ALGORITHM_RANGES_REPLACE_COPY_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../functional/identity.hpp"       // identity
#include "../functional/invoke.hpp"         // invoke
#include "../functional/ranges_comparisons.hpp"  // ranges::less, equal_to
#include "../iterator/algorithm_requirements.hpp"  // is_permutable and its kin
#include "../iterator/iter_value_t.hpp"     // iter_value_t
#include "../iterator/iterator_checks.hpp"  // is_sized_sentinel_for
#include "../iterator/projected.hpp"        // projected_value_t
#include "../ranges/borrowed_iterator_t.hpp"  // borrowed_iterator_t
#include "../ranges/iterator_t.hpp"         // iterator_t
#include "../ranges/range_checks.hpp"       // is_input_range and its kin
#include "../ranges/ranges_access.hpp"      // ranges::begin, end, size
#include "../type_traits/type_traits.hpp"   // enable_if, invoke_result, is_...
#include "../utility/move.hpp"              // move
#include "./in_out_result.hpp"              // in_out_result
#include "./ranges_requirements.hpp"        // is_input_run and its kin


namespace re_std
{

namespace internal
{

    // ranges_replace_copy_fn
    //   struct: ranges::replace_copy.
    struct ranges_replace_copy_fn
    {
        /**
         * @brief Copies the elements to another place, a new value for each
         *        that equals an old one.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _out    where to write.
         * @param[in] _old    the value that is replaced.
         * @param[in] _new    the value in its place.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the end, and where the next one would be written.
         */
        template<typename Iter,
                 typename Sent,
                 typename Out,
                 typename Proj = identity,
                 typename Old = projected_value_t<Iter, Proj>,
                 typename New = iter_value_t<Out>,
                 typename enable_if<
                     conjunction<
                         is_input_run<Iter, Sent>,
                         is_indirectly_copyable<Iter, Out>,
                         is_output_iterator<Out, const New&>,
                         is_related_to<ranges::equal_to,
                                       Iter,
                                       Proj,
                                       Old>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::in_out_result<Iter, Out>
        operator()(
            Iter       _first,
            Sent       _last,
            Out        _out,
            const Old& _old,
            const New& _new,
            Proj       _proj = Proj()
        ) const
        {
            return run(
                re_std::move(_first),
                re_std::move(_last),
                re_std::move(_out),
                _old,
                _new,
                _proj);
        }

        /**
         * @brief The same of a range.
         *
         * @param[in] _range  the range.
         * @param[in] _out    where to write.
         * @param[in] _old    the value that is replaced.
         * @param[in] _new    the value in its place.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the end, and where the next one would be written.
         */
        template<typename Range,
                 typename Out,
                 typename Proj = identity,
                 typename Old = projected_value_t<
                     ranges::iterator_t<Range>,
                     Proj>,
                 typename New = iter_value_t<Out>,
                 typename enable_if<
                     conjunction<
                         is_input_range<Range>,
                         is_indirectly_copyable<ranges::iterator_t<Range>,
                                                Out>,
                         is_output_iterator<Out, const New&>,
                         is_related_to<ranges::equal_to,
                                       ranges::iterator_t<Range>,
                                       Proj,
                                       Old>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::in_out_result<ranges::borrowed_iterator_t<Range>, Out>
        operator()(
            Range&&    _range,
            Out        _out,
            const Old& _old,
            const New& _new,
            Proj       _proj = Proj()
        ) const
        {
            return run(
                ranges::begin(_range),
                ranges::end(_range),
                re_std::move(_out),
                _old,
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
         * @param[in] _old    the value that is replaced.
         * @param[in] _new    the value in its place.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the end, and where the next one would be written.
         */
        template<typename Iter,
                 typename Sent,
                 typename Out,
                 typename Proj,
                 typename Old,
                 typename New>
        static RE_STD_CONSTEXPR_CPP14
        ranges::in_out_result<Iter, Out>
        run(
            Iter       _first,
            Sent       _last,
            Out        _out,
            const Old& _old,
            const New& _new,
            Proj&      _proj
        )
        {
            for (; _first != _last; ++_first)
            {
                if (as_bool(re_std::invoke(_proj, *_first) == _old))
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

// replace_copy_result
//   type: what ranges::replace_copy gives.
template<typename In,
         typename Out>
using replace_copy_result = in_out_result<In, Out>;

// replace_copy
//   object: copies the elements to another place, a new value for each that
// equals an old one.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_replace_copy_fn replace_copy{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_REPLACE_COPY_HPP
