/*******************************************************************************
* djinterp [re_std]                                             ranges_clamp.hpp
*
* ranges::clamp:
*   Gives a value, or the bound that it is beyond.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::clamp, part of re_std's <algorithm>;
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
* path:      /inc/re_std/cpp/algorithm/ranges_clamp.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_CLAMP_HPP
#define RE_STD_ALGORITHM_RANGES_CLAMP_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../functional/identity.hpp"      // identity
#include "../functional/invoke.hpp"        // invoke
#include "../functional/ranges_comparisons.hpp"  // ranges::less, equal_to
#include "../type_traits/type_traits.hpp"  // enable_if, invoke_result, is_...
#include "../utility/as_bool.hpp"          // as_bool
#include "../utility/forward.hpp"          // forward
#include "./ranges_requirements.hpp"       // is_input_run and its kin


namespace re_std
{

namespace internal
{

    // ranges_clamp_fn
    //   struct: ranges::clamp.
    struct ranges_clamp_fn
    {
        /**
         * @brief Gives a value, or the bound that it is beyond.
         *
         * @param[in] _value  the value.
         * @param[in] _low    the least that may be given.
         * @param[in] _high   the greatest, not less than that.
         * @param[in] _comp   whether one element comes before another, called
         *                    by invoke: < where none is given.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return one of the three.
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
            const Type& _value,
            const Type& _low,
            const Type& _high,
            Comp        _comp = Comp(),
            Proj        _proj = Proj()
        ) const
        {
            typedef typename invoke_result<Proj&,
                                           const Type&>::type projected_type;

            projected_type&& projected = re_std::invoke(_proj, _value);
            if (as_bool(re_std::invoke(_comp,
                                       re_std::forward<
                                           projected_type>(projected),
                                       re_std::invoke(_proj, _low))))
            {
                return _low;
            }

            return as_bool(
                       re_std::invoke(_comp,
                                      re_std::invoke(_proj, _high),
                                      re_std::forward<
                                          projected_type>(projected)))
                   ? _high
                   : _value;
        }
    };

}  // internal

namespace ranges
{

// clamp
//   object: gives a value, or the bound that it is beyond.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_clamp_fn clamp{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_CLAMP_HPP
