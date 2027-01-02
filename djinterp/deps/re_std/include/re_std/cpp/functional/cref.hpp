/*******************************************************************************
* re_std [functional]                                                   cref.hpp
*
* cref function header:
* function: factory producing `reference_wrapper<const Type>`.
*   The const counterpart to `re_std::ref`. The overload set is
* identical: lvalue-accepting, rvalue-deleted, and reference_wrapper-
* idempotent.
*
* HOW TO USE
* ----------
*   Include this header for re_std::cref, part of re_std's <functional>.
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
* path:      /include/re_std/cpp/functional/cref.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.07
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_FUNCTIONAL_CREF_HPP
#define RE_STD_FUNCTIONAL_CREF_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_HAS_RVALUE_REFERENCES

#include "./reference_wrapper.hpp"  // reference_wrapper


namespace re_std
{

/**
 * @brief Wraps an lvalue in a reference_wrapper<const Type>.
 *
 * @param[in] _v  the object.
 * @return reference_wrapper<const Type>(_v).
 */
template<typename Type>
RE_STD_CONSTEXPR
reference_wrapper<const Type>
cref(
    const Type& _v
) noexcept
{
    return reference_wrapper<const Type>(_v);
}

/**
 * @brief Declared deleted: a reference to a temporary would dangle.
 */
template<typename Type>
void
cref(
    const Type&&
) = delete;

/**
 * @brief Re-wraps a reference_wrapper<Type> as a reference_wrapper<const Type>.
 *
 * @param[in] _v  the wrapper.
 * @return reference_wrapper<const Type>(_v.get()).
 */
template<typename Type>
RE_STD_CONSTEXPR
reference_wrapper<const Type>
cref(
    reference_wrapper<Type> _v
) noexcept
{
    return reference_wrapper<const Type>(_v.get());
}

}  // re_std
#endif // RE_STD_LANG_HAS_RVALUE_REFERENCES


#endif  // RE_STD_FUNCTIONAL_CREF_HPP
