/*******************************************************************************
* djinterp [re_std]                                              ranges_iota.hpp
*
* ranges::iota:
*   Writes a value to the first element, the one that follows it to the
* second, and so on.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::iota, part of re_std's <numeric>; it
* needs C++11 or later.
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
* path:      /inc/re_std/cpp/numeric/ranges_iota.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_NUMERIC_RANGES_IOTA_HPP
#define RE_STD_NUMERIC_RANGES_IOTA_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../algorithm/out_value_result.hpp"  // out_value_result
#include "../iterator/algorithm_requirements.hpp"  // is_permutable and its kin
#include "../iterator/iterator_checks.hpp"  // is_sized_sentinel_for
#include "../ranges/borrowed_iterator_t.hpp"  // borrowed_iterator_t
#include "../ranges/range_checks.hpp"       // is_input_range and its kin
#include "../ranges/ranges_access.hpp"      // ranges::begin, end, size
#include "../type_traits/type_traits.hpp"   // enable_if, invoke_result, is_...
#include "../utility/as_const.hpp"          // as_const
#include "../utility/move.hpp"              // move


namespace re_std
{

namespace internal
{

    // ranges_iota_fn
    //   struct: ranges::iota.
    struct ranges_iota_fn
    {
        /**
         * @brief Writes a value to the first element, the one that follows it
         *        to the second, and so on.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _value  the first value.
         * @return the end, and the value that would come next.
         */
        template<typename Out,
                 typename Sent,
                 typename Type,
                 typename enable_if<
                     conjunction<
                         is_any_iterator<Out>,
                         is_sentinel_for<Sent, Out>,
                         is_weakly_incrementable<Type>,
                         is_indirectly_writable<Out, const Type&>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::out_value_result<Out, Type>
        operator()(
            Out  _first,
            Sent _last,
            Type _value
        ) const
        {
            return run(re_std::move(_first),
                       re_std::move(_last),
                       re_std::move(_value));
        }

        /**
         * @brief The same of a range.
         *
         * @param[in] _range  the range.
         * @param[in] _value  the first value.
         * @return the end, and the value that would come next.
         */
        template<typename Range,
                 typename Type,
                 typename enable_if<
                     conjunction<
                         is_weakly_incrementable<Type>,
                         is_output_range<Range, const Type&>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::out_value_result<ranges::borrowed_iterator_t<Range>, Type>
        operator()(
            Range&& _range,
            Type    _value
        ) const
        {
            return run(ranges::begin(_range),
                       ranges::end(_range),
                       re_std::move(_value));
        }

    private:
        /**
         * @brief Does it.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _value  the first value.
         * @return the end, and the value that would come next.
         */
        template<typename Out,
                 typename Sent,
                 typename Type>
        static RE_STD_CONSTEXPR_CPP14
        ranges::out_value_result<Out, Type>
        run(
            Out  _first,
            Sent _last,
            Type _value
        )
        {
            for (; _first != _last; ++_first)
            {
                *_first = re_std::as_const(_value);
                ++_value;
            }

            return { re_std::move(_first), re_std::move(_value) };
        }
    };

}  // internal

namespace ranges
{

// iota_result
//   type: what ranges::iota gives.
template<typename Out,
         typename Type>
using iota_result = out_value_result<Out, Type>;

// iota
//   object: writes a value to the first element, the one that follows it to the
// second, and so on.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_iota_fn iota{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_NUMERIC_RANGES_IOTA_HPP
