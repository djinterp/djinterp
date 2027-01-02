/*******************************************************************************
* re_std [memory]                                                    destroy.hpp
*
* range destruction:
*   re_std::destroy(_first, _last) calls destroy_at on each element of
* the half-open range [_first, _last).
*
*   re_std::destroy_n(_first, _n) calls destroy_at on each of the
* first _n elements starting at _first, and returns the iterator just
* past the last destroyed element.
*
* portability:
*   Both functions are C++17 in std. re_std back-ports to C++11+
* (the implementations dereference forward iterators and take
* addresses, which is fine on any C++ compiler, but destroy_at itself
* needs C++11+).
*
* constexpr:
*   Both functions are constexpr from C++20+ (matches std). On C++11
* and C++14 the bodies are non-constexpr because they iterate.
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
* path:      /include/re_std/cpp/memory/destroy.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.01
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_MEMORY_DESTROY_HPP
#define RE_STD_MEMORY_DESTROY_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    #include "./addressof.hpp"   // addressof
    #include "./destroy_at.hpp"  // destroy_at


namespace re_std
{

// =============================================================================
// destroy
// =============================================================================

/**
 * @brief Destroys every element of [_first, _last), by destroy_at on each
 *        address; constexpr from C++20.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 */
#if RE_STD_LANG_IS_CPP20_OR_HIGHER

    template<typename ForwardIt>
    constexpr
    void
    destroy(
        ForwardIt _first,
        ForwardIt _last
    )
    {
        for (; _first != _last; ++_first)
        {
            re_std::destroy_at(re_std::addressof(*_first));
        }

        return;
    }

#else

    /**
     * @brief Destroys every element of [_first, _last), by destroy_at on each
     *        address (before C++20).
     *
     * @param[in] _first  the first element.
     * @param[in] _last   one past the last element.
     */
    template<typename ForwardIt>
    void
    destroy(
        ForwardIt _first,
        ForwardIt _last
    )
    {
        for (; _first != _last; ++_first)
        {
            re_std::destroy_at(re_std::addressof(*_first));
        }

        return;
    }

#endif

// =============================================================================
// destroy_n
// =============================================================================

/**
 * @brief Destroys _n elements from _first; constexpr from C++20.
 *
 * @param[in] _first  the first element.
 * @param[in] _n      how many.
 * @return one past the last element destroyed.
 */
#if RE_STD_LANG_IS_CPP20_OR_HIGHER

    template<typename ForwardIt,
             typename Size>
    constexpr
    ForwardIt
    destroy_n(
        ForwardIt _first,
        Size      _n
    )
    {
        for (; _n > 0; (void)++_first, --_n)
        {
            re_std::destroy_at(re_std::addressof(*_first));
        }

        return _first;
    }

#else

    /**
     * @brief Destroys _n elements from _first (before C++20).
     *
     * @param[in] _first  the first element.
     * @param[in] _n      how many.
     * @return one past the last element destroyed.
     */
    template<typename ForwardIt,
             typename Size>
    ForwardIt
    destroy_n(
        ForwardIt _first,
        Size      _n
    )
    {
        for (; _n > 0; (void)++_first, --_n)
        {
            re_std::destroy_at(re_std::addressof(*_first));
        }

        return _first;
    }

#endif

}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_DESTROY_HPP
