/*******************************************************************************
* djinterp [re_std]                        uninitialized_default_construct_n.hpp
*
* uninitialized_default_construct_n:
*   Makes so many objects of nothing in memory that holds none yet, as new T
* does: a number has no value then. What was made is ended again where one of
* them throws, and the exception goes on.
*
*   PORTABILITY:
*   - std has it from C++17; re_std from C++11.
*   - constexpr from C++20 on; std's is from C++26.
*
* HOW TO USE
* ----------
*   int* end = uninitialized_default_construct_n(place, 3);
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
* path:      /inc/re_std/cpp/memory/uninitialized_default_construct_n.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.01
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_MEMORY_UNINITIALIZED_DEFAULT_CONSTRUCT_N_HPP
#define RE_STD_MEMORY_UNINITIALIZED_DEFAULT_CONSTRUCT_N_HPP 1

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
 * @brief Makes so many objects of nothing in memory that holds none yet, as new
 *        T does: a number has no value then.
 *
 * @note  What was made is ended again where one of them throws, and the
 *        exception goes on.
 * @param[in] _first  the first place.
 * @param[in] _n      how many; none where it is 0 or less.
 * @return one past the last object that was made.
 */
template<typename ForwardIt,
         typename Size>
RE_STD_CONSTEXPR_CPP20
ForwardIt
uninitialized_default_construct_n(
    ForwardIt _first,
    Size      _n
)
{
    internal::raw_memory_guard<ForwardIt> guard(_first);

    for (; _n > 0; ++_first, (void)--_n)
    {
        internal::raw_default(re_std::addressof(*_first));
    }
    guard.done();

    return _first;
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_UNINITIALIZED_DEFAULT_CONSTRUCT_N_HPP
