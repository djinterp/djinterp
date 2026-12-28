/*******************************************************************************
* djinterp [re_std]                                                 exchange.hpp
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
* path:      /inc/re_std/cpp/utility/exchange.hpp
* link(s):   TBA
* author(s): re_std team                                     created: 2026.05.02
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_UTILITY_EXCHANGE_HPP
#define RE_STD_UTILITY_EXCHANGE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../type_traits/is_nothrow_assignable.hpp"          // for noexcept
#include "../type_traits/is_nothrow_move_constructible.hpp"  // for noexcept
#include "./forward.hpp"                                     // forward
#include "./move.hpp"                                        // move


namespace re_std
{

// =============================================================================
// EXCHANGE
// =============================================================================

/**
 * @brief Replaces _obj's value with _new_value and returns the old value
 *        (constexpr from C++14).
 *
 * @note    noexcept when neither the move nor the assignment throws, which std
 *          says from C++23 on. A list in braces is a value of Type: exchange(p,
 *          {}).
 *
 * @param[in,out] _obj        the object.
 * @param[in]     _new_value  the value to give it, forwarded.
 * @return _obj's previous value.
 */
template<typename Type,
         typename Other = Type>
RE_STD_CONSTEXPR_CPP14
Type
exchange(
    Type&   _obj,
    Other&& _new_value
) noexcept( (is_nothrow_move_constructible<Type>::value) &&
            (is_nothrow_assignable<Type&, Other>::value) )
{
    Type old = re_std::move(_obj);

    _obj = re_std::forward<Other>(_new_value);

    return old;
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_UTILITY_EXCHANGE_HPP
