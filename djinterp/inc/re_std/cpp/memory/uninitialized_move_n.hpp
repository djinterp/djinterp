/*******************************************************************************
* djinterp [re_std]                                     uninitialized_move_n.hpp
*
* uninitialized_move_n:
*   Moves so many elements to memory that holds no objects yet. What was made
* is ended again where one of them throws, and the exception goes on.
*
*   PORTABILITY:
*   - std has it from C++17; re_std from C++11.
*   - constexpr from C++20 on; std's is from C++26.
*
* HOW TO USE
* ----------
*   pair<int*, int*> ends = uninitialized_move_n(from, 3, place);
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
* path:      /inc/re_std/cpp/memory/uninitialized_move_n.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.01
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_MEMORY_UNINITIALIZED_MOVE_N_HPP
#define RE_STD_MEMORY_UNINITIALIZED_MOVE_N_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../utility/pair.hpp"     // pair
#include "./raw_make.hpp"          // raw_make
#include "./addressof.hpp"         // addressof
#include "./raw_memory_guard.hpp"  // raw_memory_guard


namespace re_std
{

/**
 * @brief Moves so many elements to memory that holds no objects yet.
 *
 * @note  What was made is ended again where one of them throws, and the
 *        exception goes on.
 * @param[in] _first    the first element.
 * @param[in] _n        how many; none where it is 0 or less.
 * @param[in] _d_first  the first place.
 * @return where the next element is, and one past the last object that was
 *         made.
 */
template<typename InputIt,
         typename Size,
         typename ForwardIt>
RE_STD_CONSTEXPR_CPP20
pair<InputIt, ForwardIt>
uninitialized_move_n(
    InputIt   _first,
    Size      _n,
    ForwardIt _d_first
)
{
    internal::raw_memory_guard<ForwardIt> guard(_d_first);

    for (; _n > 0; ++_d_first, (void)++_first, --_n)
    {
        internal::raw_make(re_std::addressof(*_d_first),
                           internal::raw_moved<InputIt>{ _first });
    }
    guard.done();

    return pair<InputIt, ForwardIt>(_first, _d_first);
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_UNINITIALIZED_MOVE_N_HPP
