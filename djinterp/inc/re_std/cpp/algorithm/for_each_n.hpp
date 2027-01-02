/*******************************************************************************
* djinterp [re_std]                                               for_each_n.hpp
*
* for_each_n algorithm header:
*   Counted variant of for_each. Invokes _f on the first _n elements
* starting at _first and returns the iterator one past the last visited
* element (i.e. _first + _n).
*
*   PORTABILITY:
*   - std::for_each_n is C++17; re_std back-ports to C++98 (just a
*     counted loop; no language blocker).
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*   - The (void) cast on the iterator-increment guards against
*     operator-comma overloads on weird proxy iterators (matches
*     libstdc++ idiom).
*
* HOW TO USE
* ----------
*   Include this header for re_std::for_each_n, part of re_std's <algorithm>.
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
* path:      /inc/re_std/cpp/algorithm/for_each_n.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_FOR_EACH_N_HPP
#define RE_STD_ALGORITHM_FOR_EACH_N_HPP 1

// re_std
#include "../../config.hpp"   // RE_STD_* configuration
#include "./whole_count.hpp"  // whole_count


namespace re_std
{

/**
 * @brief Calls _f on _n elements from _first, in order.
 *
 * @param[in] _first  the first element.
 * @param[in] _n      how many; zero or negative visits none.
 * @param[in] _f      the function.
 * @return one past the last element visited; _first when none is.
 */
template<typename InputIt,
         typename Size,
         typename Func>
RE_STD_CONSTEXPR_CPP14
InputIt
for_each_n(
    InputIt _first,
    Size    _n,
    Func    _f
)
{
    typedef typename internal::whole_count<Size>::type whole;

    for (whole left = static_cast<whole>(_n); left > 0; --left)
    {
        _f(*_first);
        ++_first;
    }

    return _first;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_FOR_EACH_N_HPP
