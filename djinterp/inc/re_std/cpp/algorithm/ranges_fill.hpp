/*******************************************************************************
* djinterp [re_std]                                              ranges_fill.hpp
*
* ranges::fill:
*   Writes a value to every element.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::fill, part of re_std's <algorithm>;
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
* path:      /inc/re_std/cpp/algorithm/ranges_fill.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_FILL_HPP
#define RE_STD_ALGORITHM_RANGES_FILL_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../iterator/iter_value_t.hpp"    // iter_value_t
#include "../ranges/borrowed_iterator_t.hpp"  // borrowed_iterator_t
#include "../ranges/range_checks.hpp"      // is_input_range and its kin
#include "../ranges/range_value_t.hpp"     // range_value_t
#include "../ranges/ranges_access.hpp"     // ranges::begin, end, size
#include "../type_traits/type_traits.hpp"  // enable_if, invoke_result, is_...
#include "./ranges_requirements.hpp"       // is_input_run and its kin


namespace re_std
{

namespace internal
{

    // ranges_fill_fn
    //   struct: ranges::fill.
    struct ranges_fill_fn
    {
        /**
         * @brief Writes a value to every element.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _value  the value.
         * @return the end.
         */
        template<typename Out,
                 typename Sent,
                 typename Type = iter_value_t<Out>,
                 typename enable_if<
                     is_output_run<Out, Sent, const Type&>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        Out
        operator()(
            Out         _first,
            Sent        _last,
            const Type& _value
        ) const
        {
            for (; _first != _last; ++_first)
            {
                *_first = _value;
            }

            return _first;
        }

        /**
         * @brief The same of a range.
         *
         * @param[in] _range  the range.
         * @param[in] _value  the value.
         * @return the end.
         */
        template<typename Range,
                 typename Type = ranges::range_value_t<Range>,
                 typename enable_if<
                     is_output_range<Range, const Type&>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::borrowed_iterator_t<Range>
        operator()(
            Range&&     _range,
            const Type& _value
        ) const
        {
            return (*this)(ranges::begin(_range), ranges::end(_range), _value);
        }
    };

}  // internal

namespace ranges
{

// fill
//   object: writes a value to every element.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_fill_fn fill{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_FILL_HPP
