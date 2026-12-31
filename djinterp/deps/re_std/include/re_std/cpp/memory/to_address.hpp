/*******************************************************************************
* re_std [memory]                                                 to_address.hpp
*
* obtain the raw address represented by a (possibly fancy) pointer.
*
* overloads:
*   to_address(T* _p)         -> T*       (raw pointer pass-through)
*   to_address(const Ptr& _p) -> auto      (fancy pointer)
*
* the fancy-pointer overload defers to pointer_traits<Ptr>::to_address
* when that member exists; otherwise falls back to to_address(p.operator->()).
* This matches the C++20 std::to_address contract on all tiers.
*
* design note:
*   to_address is unusual in that it is well-defined on a pointer that
*   does not point to a constructed object. It is the recommended way
*   to interoperate with allocator-traits returns (which may be fancy
*   pointers) without a dereference. Notably:
*
*       T* raw = re_std::to_address(allocator_traits<A>::allocate(a, 1));
*
*   is well-formed even though the storage is uninitialised.
*
* added in std C++20; re_std back-ports unconditionally to C++11+.
*
* HOW TO USE
* ----------
*   Include this header for every facility of re_std's <memory> at once: it
* includes each header of its folder, memory/.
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
* path:      /include/re_std/cpp/memory/to_address.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.02
*                                                            revised: 2026.12.24
*******************************************************************************/

#ifndef RE_STD_MEMORY_TO_ADDRESS_HPP
#define RE_STD_MEMORY_TO_ADDRESS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    #include "./pointer_traits.hpp"            // pointer_traits
    #include "../type_traits/is_function.hpp"  // is_function


namespace re_std
{
/**
 * @brief Declares the raw pointer overload ahead of its definition: the
 *        implementation names re_std::to_address in a trailing return type,
 *        looked up where it is written.
 *
 * @param[in] _p  the pointer.
 * @return _p.
 */
template<typename T>
RE_STD_CONSTEXPR
T*
to_address(
    T* _p
) RE_STD_NOEXCEPT;

namespace internal
{

    // detection: does pointer_traits<Ptr> have a static to_address?
    // We do not implement the detection trait fully here — instead, a
    // 2-overload tag-style approach via overload resolution works on
    // any C++11+ compiler.

    /**
     * @brief Declares the fallback: the address through _p.operator->(),
     *        followed recursively.
     *
     * @param[in] _p  the fancy pointer.
     * @return the raw address.
     */
    template<typename Ptr>
    RE_STD_CONSTEXPR
    auto to_address_impl(const Ptr& _p, long /*tag*/) RE_STD_NOEXCEPT
        -> decltype(re_std::to_address(_p.operator->()));

    /**
     * @brief Declares the preferred way: pointer_traits<Ptr>::to_address, where
     *        it exists; otherwise the overload drops out and the fallback is
     *        taken.
     *
     * @param[in] _p  the fancy pointer.
     * @return the raw address.
     */
    template<typename Ptr>
    RE_STD_CONSTEXPR
    auto to_address_impl(const Ptr& _p, int /*tag*/) RE_STD_NOEXCEPT
        -> decltype(pointer_traits<Ptr>::to_address(_p));

}  // internal
/**
 * @brief Returns a raw pointer unchanged (C++20); a function pointer is
 *        refused.
 *
 * @param[in] _p  the pointer.
 * @return _p.
 */
template<typename T>
RE_STD_CONSTEXPR
T*
to_address(
    T* _p
) RE_STD_NOEXCEPT
{
    // function pointers are explicitly excluded by the standard.
    static_assert(!is_function<T>::value,
                  "re_std::to_address: function pointers are not allowed");

    return _p;
}

/**
 * @brief Returns the raw address a fancy pointer holds: by
 *        pointer_traits<Ptr>::to_address where it exists, else by operator->(),
 *        as C++17's std does.
 *
 * @param[in] _p  the fancy pointer.
 * @return the raw address.
 */
template<typename Ptr>
RE_STD_CONSTEXPR
auto
to_address(
    const Ptr& _p
) RE_STD_NOEXCEPT -> decltype(internal::to_address_impl(_p, 0))
{
    return internal::to_address_impl(_p,
                                     0);
}

namespace internal
{

    /**
     * @brief Gets the raw address through _p.operator->(), recursively: defined
     *        here, after to_address, so the recursion resolves.
     *
     * @param[in] _p  the fancy pointer.
     * @return the raw address.
     */
    template<typename Ptr>
    RE_STD_CONSTEXPR
    auto
    to_address_impl(
        const Ptr& _p,
        long
    ) RE_STD_NOEXCEPT -> decltype(re_std::to_address(_p.operator->()))
    {
        return re_std::to_address(_p.operator->());
    }

    /**
     * @brief Gets the raw address by pointer_traits<Ptr>::to_address.
     *
     * @param[in] _p  the fancy pointer.
     * @return the raw address.
     */
    template<typename Ptr>
    RE_STD_CONSTEXPR
    auto
    to_address_impl(
        const Ptr& _p,
        int
    ) RE_STD_NOEXCEPT -> decltype(pointer_traits<Ptr>::to_address(_p))
    {
        return pointer_traits<Ptr>::to_address(_p);
    }

}  // internal
}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_TO_ADDRESS_HPP
