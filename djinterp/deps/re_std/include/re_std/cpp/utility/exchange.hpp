/*******************************************************************************
* re_std [utility]                                                  exchange.hpp
*
* value-replacing utility:
*   Provides re_std::exchange, which replaces the value of an object
* with a new one and returns the old value. Equivalent to:
*
*     T old = std::move(obj);
*     obj   = std::forward<U>(new_value);
*     return old;
*
*   STANDARD STATUS:
*   Added in C++14. Made constexpr in C++20 (P1132R7). re_std provides
* on C++11+ (without constexpr), C++14+ (with constexpr - the body is
* multi-statement, which requires C++14 relaxed constexpr).
*
*   Requires rvalue references; gated accordingly.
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
* requires:  C++11 <--> C++26
* path:      /include/re_std/cpp/utility/exchange.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.02
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_UTILITY_EXCHANGE_HPP
#define RE_STD_UTILITY_EXCHANGE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_HAS_RVALUE_REFERENCES

#include "move.hpp"     // move
#include "forward.hpp"  // forward


namespace re_std
{

// =============================================================================
// EXCHANGE
// =============================================================================

#if RE_STD_LANG_IS_CPP14_OR_HIGHER

    /**
     * @brief Replaces _obj's value with _new_value and returns the old value
     *        (constexpr from C++14).
     *
     * @param[in,out] _obj        the object.
     * @param[in]     _new_value  the value to give it, forwarded.
     * @return _obj's previous value.
     */
    template<typename Type,
             typename Other>
    RE_STD_CONSTEXPR
    Type
    exchange(
        Type&   _obj,
        Other&& _new_value
    )
    {
        Type old = re_std::move(_obj);
        _obj = re_std::forward<Other>(_new_value);

        return old;
    }

#else  // C++11

    /**
     * @brief Replaces _obj's value with _new_value and returns the old value:
     *        C++11, not constexpr.
     *
     * @param[in,out] _obj        the object.
     * @param[in]     _new_value  the value to give it, forwarded.
     * @return _obj's previous value.
     */
    template<typename Type,
             typename Other>
    Type
    exchange(
        Type&   _obj,
        Other&& _new_value
    )
    {
        Type old = re_std::move(_obj);
        _obj = re_std::forward<Other>(_new_value);

        return old;
    }

#endif

}  // re_std

#endif  // RE_STD_LANG_HAS_RVALUE_REFERENCES


#endif  // RE_STD_UTILITY_EXCHANGE_HPP
