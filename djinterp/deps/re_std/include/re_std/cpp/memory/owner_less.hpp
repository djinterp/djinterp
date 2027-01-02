/*******************************************************************************
* re_std [memory]                                                 owner_less.hpp
*
* owner_less class header:
* control-block-based strict-weak ordering predicate for shared_ptr
* and weak_ptr. Use as the comparator in associative containers when
* you want pointers that share ownership to compare equal even if
* their element pointers differ (e.g. via the aliasing constructor).
*
* layout:
*   The primary template `owner_less<T>` is intentionally undefined
*   (matches std). Specialisations are provided for:
*     owner_less<shared_ptr<T>>
*     owner_less<weak_ptr<T>>
*     owner_less<void>           (heterogeneous; std added in C++17,
*                                 re_std back-ports unconditionally)
*
*   Each specialisation has comparison operators for both the matching
*   pointer kind and the cross kind, so that std::set<weak_ptr<T>,
*   owner_less<weak_ptr<T>>>::find() can be called with a shared_ptr
*   key.
*
* the void specialisation:
*   `is_transparent` typedef is the C++14 std-container convention
*   that lets find / count / equal_range accept any key type, not
*   just the container's. Templating operator() on both arguments
*   does the rest.
*
* HOW TO USE
* ----------
*   Include this header for re_std::owner_less, part of re_std's <memory>; it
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
* path:      /include/re_std/cpp/memory/owner_less.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.02
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_MEMORY_OWNER_LESS_HPP
#define RE_STD_MEMORY_OWNER_LESS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    #include "./shared_ptr.hpp"  // shared_ptr
    #include "./weak_ptr.hpp"    // weak_ptr


namespace re_std
{

// primary template: intentionally undefined. Matches std.
template<typename T = void>
struct owner_less;

// owner_less<shared_ptr<T> >
//   struct: orders shared_ptrs and weak_ptrs by owner, not by the pointer they
// hold.
template<typename T>
struct owner_less<shared_ptr<T> >
{
    /**
     * @brief Tests whether a shared_ptr comes before a shared_ptr by owner.
     *
     * @note    Orders by owner, the control block, not by the pointer stored.
     *
     * @param[in] _a  the left one.
     * @param[in] _b  the right one.
     * @return _a.owner_before(_b).
     */
    bool operator()(
        const shared_ptr<T>& _a,
        const shared_ptr<T>& _b
    ) const RE_STD_NOEXCEPT
    {
        return _a.owner_before(_b);
    }

    /**
     * @brief Tests whether a shared_ptr comes before a weak_ptr by owner.
     *
     * @note    Orders by owner, the control block, not by the pointer stored.
     *
     * @param[in] _a  the left one.
     * @param[in] _b  the right one.
     * @return _a.owner_before(_b).
     */
    bool operator()(
        const shared_ptr<T>& _a,
        const weak_ptr<T>&   _b
    ) const RE_STD_NOEXCEPT
    {
        return _a.owner_before(_b);
    }

    /**
     * @brief Tests whether a weak_ptr comes before a shared_ptr by owner.
     *
     * @note    Orders by owner, the control block, not by the pointer stored.
     *
     * @param[in] _a  the left one.
     * @param[in] _b  the right one.
     * @return _a.owner_before(_b).
     */
    bool operator()(
        const weak_ptr<T>&   _a,
        const shared_ptr<T>& _b
    ) const RE_STD_NOEXCEPT
    {
        return _a.owner_before(_b);
    }
};

// owner_less<weak_ptr<T> >
//   struct: orders weak_ptrs and shared_ptrs by owner, not by the pointer they
// hold.
template<typename T>
struct owner_less<weak_ptr<T> >
{
    /**
     * @brief Tests whether a weak_ptr comes before a weak_ptr by owner.
     *
     * @note    Orders by owner, the control block, not by the pointer stored.
     *
     * @param[in] _a  the left one.
     * @param[in] _b  the right one.
     * @return _a.owner_before(_b).
     */
    bool operator()(
        const weak_ptr<T>& _a,
        const weak_ptr<T>& _b
    ) const RE_STD_NOEXCEPT
    {
        return _a.owner_before(_b);
    }

    /**
     * @brief Tests whether a shared_ptr comes before a weak_ptr by owner.
     *
     * @note    Orders by owner, the control block, not by the pointer stored.
     *
     * @param[in] _a  the left one.
     * @param[in] _b  the right one.
     * @return _a.owner_before(_b).
     */
    bool operator()(
        const shared_ptr<T>& _a,
        const weak_ptr<T>&   _b
    ) const RE_STD_NOEXCEPT
    {
        return _a.owner_before(_b);
    }

    /**
     * @brief Tests whether a weak_ptr comes before a shared_ptr by owner.
     *
     * @note    Orders by owner, the control block, not by the pointer stored.
     *
     * @param[in] _a  the left one.
     * @param[in] _b  the right one.
     * @return _a.owner_before(_b).
     */
    bool operator()(
        const weak_ptr<T>&   _a,
        const shared_ptr<T>& _b
    ) const RE_STD_NOEXCEPT
    {
        return _a.owner_before(_b);
    }
};

// owner_less<void>
//   struct: orders any shared_ptr or weak_ptr by owner, whatever their types:
// transparent.
template<>
struct owner_less<void>
{
    // is_transparent
    //   type: marks the object transparent: lookup may pass it arguments of any
    // types.
    typedef void is_transparent;

    /**
     * @brief Tests whether _a comes before _b by owner, for any mix of
     *        shared_ptr and weak_ptr types (C++17's owner_less<void>).
     *
     * @note    Orders by owner, the control block, not by the pointer stored.
     *
     * @param[in] _a  the left one.
     * @param[in] _b  the right one.
     * @return _a.owner_before(_b).
     */
    template<typename A,
             typename B>
    bool operator()(
        const A& _a,
        const B& _b
    ) const RE_STD_NOEXCEPT
    {
        return _a.owner_before(_b);
    }
};

}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_OWNER_LESS_HPP
