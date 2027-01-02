/*******************************************************************************
* re_std [utility]                                                 make_pair.hpp
*
* pair factory function:
*   Constructs a `pair` deducing element types from arguments.
*
*   Tiered implementation:
*     C++11+   perfect-forwarding overload using unwrap_ref_decay<T>,
*              which decays the argument and then unwraps a
*              reference_wrapper<X> to X&, exactly as [pairs.spec]
*              specifies.
*     C++98/03 pass-by-value overload. References and cv-qualifiers
*              are stripped naturally by parameter passing. Move-only
*              types are unsupported (irrelevant pre-C++11).
*
*   REFERENCE_WRAPPER UNWRAP (completed 2026-08-25):
*   make_pair(ref(n)) yields pair<int&, ...>, not
* pair<reference_wrapper<int>, ...>. This is what makes
*
*       int n = 0;
*       auto p = make_pair(re_std::ref(n), 1);
*       p.first = 42;                       // writes through to n
*
* behave as the standard requires. The C++98 pass-by-value overload
* cannot unwrap - reference_wrapper is C++11+ - so the deviation
* survives only on that tier.
*
* HOW TO USE
* ----------
*   Include this header for every facility of re_std's <utility> at once: it
* includes each header of its folder, utility/.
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
* requires:  C++98 <--> C++26
* path:      /include/re_std/cpp/utility/make_pair.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.30
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_UTILITY_MAKE_PAIR_HPP
#define RE_STD_UTILITY_MAKE_PAIR_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
#include "pair.hpp"          // pair

#if RE_STD_LANG_HAS_RVALUE_REFERENCES
    #include "forward.hpp"  // forward
    #include "../type_traits/decay.hpp"  // decay
                                         // decay + reference_wrapper unwrap,
                                         // per [pairs.spec]/p7
    #include "../functional/unwrap_ref_decay.hpp"  // unwrap_ref_decay
#endif


namespace re_std
{

// =============================================================================
// MAKE_PAIR
// =============================================================================

#if RE_STD_LANG_HAS_RVALUE_REFERENCES

    /**
     * @brief Makes a pair from forwarded arguments, each type decayed and a
     *        reference_wrapper unwrapped to a reference, as std::make_pair.
     *
     * @param[in] _x  the first value, forwarded.
     * @param[in] _y  the second value, forwarded.
     * @return a pair<V1, V2>, Vi unwrap_ref_decay<Ti>.
     */
    template<typename T1,
             typename T2>
    RE_STD_CONSTEXPR
    pair<typename unwrap_ref_decay<T1>::type,
         typename unwrap_ref_decay<T2>::type>
    make_pair(
        T1&& _x,
        T2&& _y
    )
    {
        return pair<typename unwrap_ref_decay<T1>::type,
                    typename unwrap_ref_decay<T2>::type>(
            re_std::forward<T1>(_x),
            re_std::forward<T2>(_y));
    }

#else

    /**
     * @brief Makes a pair from copied arguments: C++98, by value, which drops
     *        references and cv-qualifiers.
     *
     * @param[in] _x  the first value.
     * @param[in] _y  the second value.
     * @return a pair<T1, T2>.
     */
    template<typename T1,
             typename T2>
    pair<T1, T2>
    make_pair(
        T1 _x,
        T2 _y
    )
    {
        return pair<T1, T2>(_x,
                            _y);
    }

#endif

}  // re_std


#endif  // RE_STD_UTILITY_MAKE_PAIR_HPP
