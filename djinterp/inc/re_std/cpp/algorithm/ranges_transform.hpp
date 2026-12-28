/*******************************************************************************
* djinterp [re_std]                                         ranges_transform.hpp
*
* ranges::transform:
*   Writes what a function gives of each element, or of the elements of two
* ranges side by side.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::transform, part of re_std's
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
* path:      /inc/re_std/cpp/algorithm/ranges_transform.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_TRANSFORM_HPP
#define RE_STD_ALGORITHM_RANGES_TRANSFORM_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../functional/identity.hpp"      // identity
#include "../functional/invoke.hpp"        // invoke
#include "../iterator/algorithm_requirements.hpp"  // is_permutable and its kin
#include "../iterator/indirect_callable.hpp"  // indirect_result_t
#include "../iterator/projected.hpp"       // projected
#include "../ranges/borrowed_iterator_t.hpp"  // borrowed_iterator_t
#include "../ranges/iterator_t.hpp"        // iterator_t
#include "../ranges/range_checks.hpp"      // is_input_range and its kin
#include "../ranges/ranges_access.hpp"     // ranges::begin, end, size
#include "../type_traits/type_traits.hpp"  // enable_if, invoke_result, is_...
#include "../utility/move.hpp"             // move
#include "./in_in_out_result.hpp"          // in_in_out_result
#include "./in_out_result.hpp"             // in_out_result
#include "./ranges_requirements.hpp"       // is_input_run and its kin


namespace re_std
{

namespace internal
{

    // ranges_transform_fn
    //   struct: ranges::transform.
    struct ranges_transform_fn
    {
        /**
         * @brief Writes what a function gives of each element.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _out    where to write.
         * @param[in] _func   the function, called by invoke.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the end, and where the next one would be written.
         */
        template<typename Iter,
                 typename Sent,
                 typename Out,
                 typename Func,
                 typename Proj = identity,
                 typename enable_if<
                     conjunction<
                         is_input_run<Iter, Sent>,
                         is_weakly_incrementable<Out>,
                         is_copy_constructible<Func>,
                         is_indirectly_writable<
                             Out,
                             indirect_result_t<Func&,
                                               projected<Iter, Proj>>>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::in_out_result<Iter, Out>
        operator()(
            Iter _first,
            Sent _last,
            Out  _out,
            Func _func,
            Proj _proj = Proj()
        ) const
        {
            return run(
                re_std::move(_first),
                re_std::move(_last),
                re_std::move(_out),
                _func,
                _proj);
        }

        /**
         * @brief The same of a range.
         *
         * @param[in] _range  the range.
         * @param[in] _out    where to write.
         * @param[in] _func   the function, called by invoke.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the end, and where the next one would be written.
         */
        template<typename Range,
                 typename Out,
                 typename Func,
                 typename Proj = identity,
                 typename enable_if<
                     conjunction<
                         is_input_range<Range>,
                         is_weakly_incrementable<Out>,
                         is_copy_constructible<Func>,
                         is_indirectly_writable<
                             Out,
                             indirect_result_t<
                                 Func&,
                                 projected<ranges::iterator_t<Range>,
                                           Proj>>>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::in_out_result<ranges::borrowed_iterator_t<Range>, Out>
        operator()(
            Range&& _range,
            Out     _out,
            Func    _func,
            Proj    _proj = Proj()
        ) const
        {
            return run(
                ranges::begin(_range),
                ranges::end(_range),
                re_std::move(_out),
                _func,
                _proj);
        }

        /**
         * @brief Writes what a function gives of the elements of two ranges
         *        side by side.
         *
         * @param[in] _first1  the first element of the first range.
         * @param[in] _last1   its end.
         * @param[in] _first2  the first element of the second range.
         * @param[in] _last2   its end.
         * @param[in] _out     where to write.
         * @param[in] _func    the function, called by invoke.
         * @param[in] _proj1   what is asked of each element of the first range,
         *                     by invoke.
         * @param[in] _proj2   the same of the second.
         * @return where it stopped in each, and where the next one would be
         *         written.
         */
        template<typename Iter1,
                 typename Sent1,
                 typename Iter2,
                 typename Sent2,
                 typename Out,
                 typename Func,
                 typename Proj1 = identity,
                 typename Proj2 = identity,
                 typename enable_if<
                     conjunction<
                         is_input_run<Iter1, Sent1>,
                         is_input_run<Iter2, Sent2>,
                         is_weakly_incrementable<Out>,
                         is_copy_constructible<Func>,
                         is_indirectly_writable<
                             Out,
                             indirect_result_t<Func&,
                                               projected<Iter1, Proj1>,
                                               projected<
                                                   Iter2,
                                                   Proj2>>>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::in_in_out_result<Iter1, Iter2, Out>
        operator()(
            Iter1 _first1,
            Sent1 _last1,
            Iter2 _first2,
            Sent2 _last2,
            Out   _out,
            Func  _func,
            Proj1 _proj1 = Proj1(),
            Proj2 _proj2 = Proj2()
        ) const
        {
            return run(
                re_std::move(_first1),
                re_std::move(_last1),
                re_std::move(_first2),
                re_std::move(_last2),
                re_std::move(_out),
                _func,
                _proj1,
                _proj2);
        }

        /**
         * @brief The same of two ranges.
         *
         * @param[in] _range1  the first range.
         * @param[in] _range2  the second range.
         * @param[in] _out     where to write.
         * @param[in] _func    the function, called by invoke.
         * @param[in] _proj1   what is asked of each element of the first range,
         *                     by invoke.
         * @param[in] _proj2   the same of the second.
         * @return where it stopped in each, and where the next one would be
         *         written.
         */
        template<typename Range1,
                 typename Range2,
                 typename Out,
                 typename Func,
                 typename Proj1 = identity,
                 typename Proj2 = identity,
                 typename enable_if<
                     conjunction<
                         is_input_range<Range1>,
                         is_input_range<Range2>,
                         is_weakly_incrementable<Out>,
                         is_copy_constructible<Func>,
                         is_indirectly_writable<
                             Out,
                             indirect_result_t<
                                 Func&,
                                 projected<ranges::iterator_t<Range1>,
                                           Proj1>,
                                 projected<ranges::iterator_t<Range2>,
                                           Proj2>>>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::in_in_out_result<
            ranges::borrowed_iterator_t<Range1>,
            ranges::borrowed_iterator_t<Range2>,
            Out>
        operator()(
            Range1&& _range1,
            Range2&& _range2,
            Out      _out,
            Func     _func,
            Proj1    _proj1 = Proj1(),
            Proj2    _proj2 = Proj2()
        ) const
        {
            return run(
                ranges::begin(_range1),
                ranges::end(_range1),
                ranges::begin(_range2),
                ranges::end(_range2),
                re_std::move(_out),
                _func,
                _proj1,
                _proj2);
        }

    private:
        /**
         * @brief Does it.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _out    where to write.
         * @param[in] _func   the function, called by invoke.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the end, and where the next one would be written.
         */
        template<typename Iter,
                 typename Sent,
                 typename Out,
                 typename Func,
                 typename Proj>
        static RE_STD_CONSTEXPR_CPP14
        ranges::in_out_result<Iter, Out>
        run(
            Iter  _first,
            Sent  _last,
            Out   _out,
            Func& _func,
            Proj& _proj
        )
        {
            for (; _first != _last; ++_first)
            {
                *_out = re_std::invoke(_func, re_std::invoke(_proj, *_first));
                ++_out;
            }

            return { re_std::move(_first), re_std::move(_out) };
        }

        /**
         * @brief Does it.
         *
         * @param[in] _first1  the first element of the first range.
         * @param[in] _last1   its end.
         * @param[in] _first2  the first element of the second range.
         * @param[in] _last2   its end.
         * @param[in] _out     where to write.
         * @param[in] _func    the function, called by invoke.
         * @param[in] _proj1   what is asked of each element of the first range,
         *                     by invoke.
         * @param[in] _proj2   the same of the second.
         * @return where it stopped in each, and where the next one would be
         *         written.
         */
        template<typename Iter1,
                 typename Sent1,
                 typename Iter2,
                 typename Sent2,
                 typename Out,
                 typename Func,
                 typename Proj1,
                 typename Proj2>
        static RE_STD_CONSTEXPR_CPP14
        ranges::in_in_out_result<Iter1, Iter2, Out>
        run(
            Iter1  _first1,
            Sent1  _last1,
            Iter2  _first2,
            Sent2  _last2,
            Out    _out,
            Func&  _func,
            Proj1& _proj1,
            Proj2& _proj2
        )
        {
            while ( (_first1 != _last1) &&
                    (_first2 != _last2) )
            {
                *_out = re_std::invoke(_func,
                                       re_std::invoke(_proj1, *_first1),
                                       re_std::invoke(_proj2, *_first2));
                ++_first1;
                ++_first2;
                ++_out;
            }

            return { re_std::move(_first1),
                     re_std::move(_first2),
                     re_std::move(_out) };
        }
    };

}  // internal

namespace ranges
{

// unary_transform_result
//   type: what ranges::transform gives.
template<typename In,
         typename Out>
using unary_transform_result = in_out_result<In, Out>;

// binary_transform_result
//   type: what ranges::transform gives.
template<typename In1,
         typename In2,
         typename Out>
using binary_transform_result = in_in_out_result<In1, In2, Out>;

// transform
//   object: writes what a function gives of each element, or of the elements of
// two ranges side by side.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_transform_fn transform{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_TRANSFORM_HPP
