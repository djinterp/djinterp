/*******************************************************************************
* djinterp [re_std]                                       ranges_unique_copy.hpp
*
* ranges::unique_copy:
*   Copies the first of each row of equal elements to another place.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::unique_copy, part of re_std's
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
* path:      /inc/re_std/cpp/algorithm/ranges_unique_copy.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_UNIQUE_COPY_HPP
#define RE_STD_ALGORITHM_RANGES_UNIQUE_COPY_HPP 1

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
#include "../memory/addressof.hpp"          // addressof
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

    // is_read_back
    //   trait: whether what is written by an Out can be read there as an
    // element of an Iter's: here nothing can.
    template<typename Iter,
             typename Out,
             bool     IsRead = ( (is_input_iterator<Iter>::value) &&
                                 (is_input_iterator<Out>::value) )>
    struct is_read_back
        : false_type
    {};

    // is_read_back<Iter, Out, true>
    //   trait: where the two have elements of the same type.
    template<typename Iter,
             typename Out>
    struct is_read_back<Iter, Out, true>
        : is_same<iter_value_t<Iter>, iter_value_t<Out> >
    {};

    // ranges_unique_copy_fn
    //   struct: ranges::unique_copy.
    struct ranges_unique_copy_fn
    {
        /**
         * @brief Copies the first of each row of equal elements to another
         *        place.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _out    where to write.
         * @param[in] _rel    whether two elements are the same, called by
         *                    invoke: == where none is given.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the end, and where the next one would be written.
         */
        template<typename Iter,
                 typename Sent,
                 typename Out,
                 typename Rel = ranges::equal_to,
                 typename Proj = identity,
                 typename enable_if<
                     conjunction<
                         is_input_run<Iter, Sent>,
                         is_same_by<Rel, Iter, Proj>,
                         is_weakly_incrementable<Out>,
                         is_indirectly_copyable<Iter, Out>,
                         disjunction<
                             is_forward_iterator<Iter>,
                             is_read_back<Iter, Out>,
                             is_indirectly_copyable_storable<
                                 Iter,
                                 Out>>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::in_out_result<Iter, Out>
        operator()(
            Iter _first,
            Sent _last,
            Out  _out,
            Rel  _rel  = Rel(),
            Proj _proj = Proj()
        ) const
        {
            return run(
                re_std::move(_first),
                re_std::move(_last),
                re_std::move(_out),
                _rel,
                _proj);
        }

        /**
         * @brief The same of a range.
         *
         * @param[in] _range  the range.
         * @param[in] _out    where to write.
         * @param[in] _rel    whether two elements are the same, called by
         *                    invoke: == where none is given.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the end, and where the next one would be written.
         */
        template<typename Range,
                 typename Out,
                 typename Rel = ranges::equal_to,
                 typename Proj = identity,
                 typename enable_if<
                     conjunction<
                         is_input_range<Range>,
                         is_same_by<Rel, ranges::iterator_t<Range>, Proj>,
                         is_weakly_incrementable<Out>,
                         is_indirectly_copyable<ranges::iterator_t<Range>,
                                                Out>,
                         disjunction<
                             is_forward_iterator<ranges::iterator_t<Range>>,
                             is_read_back<ranges::iterator_t<Range>, Out>,
                             is_indirectly_copyable_storable<
                                 ranges::iterator_t<Range>,
                                 Out>>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::in_out_result<ranges::borrowed_iterator_t<Range>, Out>
        operator()(
            Range&& _range,
            Out     _out,
            Rel     _rel  = Rel(),
            Proj    _proj = Proj()
        ) const
        {
            return run(
                ranges::begin(_range),
                ranges::end(_range),
                re_std::move(_out),
                _rel,
                _proj);
        }

    private:
        /**
         * @brief Chooses how to remember the one before.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _out    where to write.
         * @param[in] _rel    whether two elements are the same, called by
         *                    invoke: == where none is given.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the end, and where the next one would be written.
         */
        template<typename Iter,
                 typename Sent,
                 typename Out,
                 typename Rel,
                 typename Proj>
        static RE_STD_CONSTEXPR_CPP14
        ranges::in_out_result<Iter, Out>
        run(
            Iter  _first,
            Sent  _last,
            Out   _out,
            Rel&  _rel,
            Proj& _proj
        )
        {
            // how
            //   type: 0 where the elements can be read again, 1 where what was
            // written can, and 2 where a copy has to be kept.
            typedef integral_constant<
                int,
                ( is_forward_iterator<Iter>::value
                  ? 0
                  : (is_read_back<Iter, Out>::value ? 1 : 2) )> how;

            if (_first == _last)
            {
                return { re_std::move(_first), re_std::move(_out) };
            }

            return run_by(re_std::move(_first),
                          re_std::move(_last),
                          re_std::move(_out),
                          _rel,
                          _proj,
                          how());
        }

        /**
         * @brief Remembers where the one before is.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _out    where to write.
         * @param[in] _rel    whether two elements are the same, called by
         *                    invoke: == where none is given.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the end, and where the next one would be written.
         */
        template<typename Iter,
                 typename Sent,
                 typename Out,
                 typename Rel,
                 typename Proj>
        static RE_STD_CONSTEXPR_CPP14
        ranges::in_out_result<Iter, Out>
        run_by(
            Iter  _first,
            Sent  _last,
            Out   _out,
            Rel&  _rel,
            Proj& _proj,
            integral_constant<int, 0>
        )
        {
            Iter before = _first;

            *_out = *_first;
            ++_out;
            while (++_first != _last)
            {
                if (!relates(_rel, _proj, before, _proj, _first))
                {
                    before = _first;
                    *_out  = *_first;
                    ++_out;
                }
            }

            return { re_std::move(_first), re_std::move(_out) };
        }

        /**
         * @brief Reads the one before where it was written.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _out    where to write.
         * @param[in] _rel    whether two elements are the same, called by
         *                    invoke: == where none is given.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the end, and where the next one would be written.
         */
        template<typename Iter,
                 typename Sent,
                 typename Out,
                 typename Rel,
                 typename Proj>
        static RE_STD_CONSTEXPR_CPP14
        ranges::in_out_result<Iter, Out>
        run_by(
            Iter  _first,
            Sent  _last,
            Out   _out,
            Rel&  _rel,
            Proj& _proj,
            integral_constant<int, 1>
        )
        {
            *_out = *_first;
            while (++_first != _last)
            {
                if (!relates(_rel, _proj, _out, _proj, _first))
                {
                    ++_out;
                    *_out = *_first;
                }
            }
            ++_out;

            return { re_std::move(_first), re_std::move(_out) };
        }

        /**
         * @brief Keeps a copy of the one before.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _out    where to write.
         * @param[in] _rel    whether two elements are the same, called by
         *                    invoke: == where none is given.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the end, and where the next one would be written.
         */
        template<typename Iter,
                 typename Sent,
                 typename Out,
                 typename Rel,
                 typename Proj>
        static RE_STD_CONSTEXPR_CPP14
        ranges::in_out_result<Iter, Out>
        run_by(
            Iter  _first,
            Sent  _last,
            Out   _out,
            Rel&  _rel,
            Proj& _proj,
            integral_constant<int, 2>
        )
        {
            iter_value_t<Iter> before = *_first;

            *_out = before;
            ++_out;
            while (++_first != _last)
            {
                if (!relates(_rel,
                             _proj,
                             re_std::addressof(before),
                             _proj,
                             _first))
                {
                    before = *_first;
                    *_out  = before;
                    ++_out;
                }
            }

            return { re_std::move(_first), re_std::move(_out) };
        }
    };

}  // internal

namespace ranges
{

// unique_copy_result
//   type: what ranges::unique_copy gives.
template<typename In,
         typename Out>
using unique_copy_result = in_out_result<In, Out>;

// unique_copy
//   object: copies the first of each row of equal elements to another place.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_unique_copy_fn unique_copy{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_UNIQUE_COPY_HPP
