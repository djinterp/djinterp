/*******************************************************************************
* djinterp [re_std]                                             construct_at.hpp
*
* placement-new wrapper, normalised to look like a function call:
*   re_std::construct_at(_p, _args...) is equivalent to
*   ::new (static_cast<void*>(_p)) T(re_std::forward<Args>(_args)...).
* The C++20 std introduces this so that constexpr-allocator code can
* construct objects at known addresses without writing the placement-new
* expression directly (which is not constexpr until C++26).
*
* portability:
*   re_std back-ports the function to C++11+. From C++20 it is constexpr:
* GCC and Clang take a placement new in a constant expression from
* std::construct_at alone before C++26, so there, and only as the
* program compiles, it hands the work on to that one, which every std
* library's <iterator> brings along. Until 2026-12-26 it did not, and
* was no constant expression. On C++11 through C++17 the function is
* plain, matching what the language permits.
*
*   The function is there for a T that can be made of the arguments, and
* no other.
*
* C++11+ floor:
*   Requires variadic templates and perfect forwarding. On C++98/03 the
* header is empty. Code that needs construct_at on C++98 must do the
* placement-new directly.
*
* HOW TO USE
* ----------
*   Include this header for re_std::construct_at, part of re_std's <memory>; it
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
* path:      /inc/re_std/cpp/memory/construct_at.hpp
* link(s):   TBA
* author(s): re_std contributors                             created: 2026.05.01
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_MEMORY_CONSTRUCT_AT_HPP
#define RE_STD_MEMORY_CONSTRUCT_AT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    #if !RE_STD_HAS_HEADER_NEW
        // without <new>, placement-new is not declared. Skip the entire
        // body rather than emitting a hard error.
    #else

// std
#include <new>  // placement new
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    #include <exception>  // construct_at, with LLVM 18's libc++
    #include <iterator>   // construct_at
#endif
// re_std
#include "../type_traits/is_constant_evaluated.hpp"  // is_constant_evaluated
#include "../utility/declval.hpp"                    // declval
#include "../utility/forward.hpp"                    // forward

namespace re_std
{

// =============================================================================
// construct_at
// =============================================================================

/**
 * @brief Builds a T at _p from _args, by placement new; constexpr from C++20.
 *
 * @param[in] _p     the storage.
 * @param[in] _args  T's constructor's arguments, forwarded.
 * @return _p, as the new object's pointer.
 */
template<typename    T,
         typename... Args>
RE_STD_CONSTEXPR_CPP20
auto
construct_at(
    T*        _p,
    Args&&... _args
) -> decltype(::new (re_std::declval<void*>()) T(re_std::declval<Args>()...))
{
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    if (re_std::is_constant_evaluated())
    {
        return std::construct_at(_p,
                                 re_std::forward<Args>(_args)...);
    }
#endif

    return ::new (const_cast<void*>(static_cast<const volatile void*>(_p)))
        T(re_std::forward<Args>(_args)...);
}

}  // re_std
    #endif  // RE_STD_HAS_HEADER_NEW

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_CONSTRUCT_AT_HPP
