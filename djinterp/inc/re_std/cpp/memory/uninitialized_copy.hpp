/*******************************************************************************
* djinterp [re_std]                                       uninitialized_copy.hpp
*
* uninitialized_copy:
*   Makes copies of the elements of a range in memory that holds no objects
* yet. What was made is ended again where one of them throws, and the
* exception goes on.
*
*   PORTABILITY:
*   - std has it from C++98; re_std from C++11.
*   - constexpr from C++20 on; std's is from C++26.
*
* HOW TO USE
* ----------
*   int* end = uninitialized_copy(v.begin(), v.end(), place);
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
* path:      /inc/re_std/cpp/memory/uninitialized_copy.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.01
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_MEMORY_UNINITIALIZED_COPY_HPP
#define RE_STD_MEMORY_UNINITIALIZED_COPY_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./raw_make.hpp"          // raw_make
#include "./addressof.hpp"         // addressof
#include "./raw_memory_guard.hpp"  // raw_memory_guard


namespace re_std
{

/**
 * @brief Makes copies of the elements of a range in memory that holds no
 *        objects yet.
 *
 * @note  What was made is ended again where one of them throws, and the
 *        exception goes on.
 * @param[in] _first    the first element.
 * @param[in] _last     one past the last element.
 * @param[in] _d_first  the first place.
 * @return one past the last object that was made.
 */
template<typename InputIt,
         typename ForwardIt>
RE_STD_CONSTEXPR_CPP20
ForwardIt
uninitialized_copy(
    InputIt   _first,
    InputIt   _last,
    ForwardIt _d_first
)
{
    internal::raw_memory_guard<ForwardIt> guard(_d_first);

    for (; _first != _last; ++_first, (void)++_d_first)
    {
        internal::raw_make(re_std::addressof(*_d_first),
                           internal::raw_copied<InputIt>{ _first });
    }
    guard.done();

    return _d_first;
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_UNINITIALIZED_COPY_HPP
