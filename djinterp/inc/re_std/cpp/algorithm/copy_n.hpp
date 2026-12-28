/*******************************************************************************
* djinterp [re_std]                                                   copy_n.hpp
*
* copy_n algorithm header:
*   Copies the first _n elements starting at _first into the output
* range starting at _d_first. Returns the iterator one past the last
* element written. Non-positive _n is a no-op (returns _d_first).
*
*   PORTABILITY:
*   - std::copy_n is C++11; re_std back-ports to C++98.
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*
* HOW TO USE
* ----------
*   Include this header for re_std::copy_n, part of re_std's <algorithm>.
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
* requires:  C++98 <--> C++26
* path:      /inc/re_std/cpp/algorithm/copy_n.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_COPY_N_HPP
#define RE_STD_ALGORITHM_COPY_N_HPP 1

// re_std
#include "../../config.hpp"   // RE_STD_* configuration
#include "./whole_count.hpp"  // whole_count


namespace re_std
{

/**
 * @brief Copies _n elements from _first to the range at _d_first.
 *
 * @param[in] _first    the first element.
 * @param[in] _n        how many; zero or negative copies none.
 * @param[in] _d_first  the start of the output.
 * @return one past the last element written.
 */
template<typename InputIt,
         typename Size,
         typename OutputIt>
RE_STD_CONSTEXPR_CPP14
OutputIt
copy_n(
    InputIt  _first,
    Size     _n,
    OutputIt _d_first
)
{
    typedef typename internal::whole_count<Size>::type whole;

    whole left = static_cast<whole>(_n);
    if (left > 0)
    {
        *_d_first = *_first;
        ++_d_first;

        // an iterator that reads when it is moved, as istream_iterator does, is
        // not moved past the last element asked for
        for (--left; left > 0; --left)
        {
            ++_first;
            *_d_first = *_first;
            ++_d_first;
        }
    }

    return _d_first;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_COPY_N_HPP
