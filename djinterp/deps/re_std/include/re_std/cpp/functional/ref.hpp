/*******************************************************************************
* re_std [functional]                                                    ref.hpp
*
* ref function header:
* function: factory producing `reference_wrapper<Type>`.
*   Two overloads: one accepting an lvalue (returns a wrapper to it)
* and one explicitly deleted for rvalues (mirrors `reference_wrapper`'s
* own deleted rvalue ctor). The reference_wrapper-of-reference_wrapper
* overload unwraps one level so `ref(ref(x))` is just `ref(x)`.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ref, part of re_std's <functional>.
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
* path:      /include/re_std/cpp/functional/ref.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.07
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_FUNCTIONAL_REF_HPP
#define RE_STD_FUNCTIONAL_REF_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_HAS_RVALUE_REFERENCES

#include "./reference_wrapper.hpp"  // reference_wrapper


namespace re_std
{

/**
 * @brief Wraps an lvalue in a reference_wrapper.
 *
 * @param[in,out] _v  the object.
 * @return reference_wrapper<Type>(_v).
 */
template<typename Type>
RE_STD_CONSTEXPR
reference_wrapper<Type>
ref(
    Type& _v
) noexcept
{
    return reference_wrapper<Type>(_v);
}

/**
 * @brief Declared deleted: a reference to a temporary would dangle.
 */
template<typename Type>
void
ref(
    const Type&&
) = delete;

/**
 * @brief Returns a reference_wrapper unchanged.
 *
 * @param[in] _v  the wrapper.
 * @return _v.
 */
template<typename Type>
RE_STD_CONSTEXPR
reference_wrapper<Type>
ref(
    reference_wrapper<Type> _v
) noexcept
{
    return _v;
}

}  // re_std
#endif // RE_STD_LANG_HAS_RVALUE_REFERENCES


#endif  // RE_STD_FUNCTIONAL_REF_HPP
