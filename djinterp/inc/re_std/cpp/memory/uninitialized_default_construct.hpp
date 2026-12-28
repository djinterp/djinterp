/*******************************************************************************
* djinterp [re_std]                          uninitialized_default_construct.hpp
*
* uninitialized_default_construct:
*   Makes objects of nothing in memory that holds none yet, as new T does: a
* number has no value then. What was made is ended again where one of them
* throws, and the exception goes on.
*
*   PORTABILITY:
*   - std has it from C++17; re_std from C++11.
*   - constexpr from C++20 on; std's is from C++26.
*
* HOW TO USE
* ----------
*   uninitialized_default_construct(place, place + 3);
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
* path:      /inc/re_std/cpp/memory/uninitialized_default_construct.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.01
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_MEMORY_UNINITIALIZED_DEFAULT_CONSTRUCT_HPP
#define RE_STD_MEMORY_UNINITIALIZED_DEFAULT_CONSTRUCT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./raw_default.hpp"       // raw_default
#include "./addressof.hpp"         // addressof
#include "./raw_memory_guard.hpp"  // raw_memory_guard


namespace re_std
{

/**
 * @brief Makes objects of nothing in memory that holds none yet, as new T does:
 *        a number has no value then.
 *
 * @note  What was made is ended again where one of them throws, and the
 *        exception goes on.
 * @param[in] _first  the first place.
 * @param[in] _last   one past the last place.
 */
template<typename ForwardIt>
RE_STD_CONSTEXPR_CPP20
void
uninitialized_default_construct(
    ForwardIt _first,
    ForwardIt _last
)
{
    internal::raw_memory_guard<ForwardIt> guard(_first);

    for (; _first != _last; ++_first)
    {
        internal::raw_default(re_std::addressof(*_first));
    }
    guard.done();

    return;
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_UNINITIALIZED_DEFAULT_CONSTRUCT_HPP
