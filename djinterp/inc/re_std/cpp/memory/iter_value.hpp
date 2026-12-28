/*******************************************************************************
* djinterp [re_std]                                               iter_value.hpp
*
* internal::iter_value<It>::type, which is iterator_traits<It>::value_type:
*   It stood in for iterator_traits until <iterator> was there. Nothing of
* re_std's uses it any more; it is kept for code that does.
*
* HOW TO USE
* ----------
*   Include this header for re_std::iter_value, part of re_std's <memory>.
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
* path:      /inc/re_std/cpp/memory/iter_value.hpp
* link(s):   TBA
* author(s): re_std contributors                             created: 2026.05.02
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_MEMORY_ITER_VALUE_HPP
#define RE_STD_MEMORY_ITER_VALUE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
// re_std
#include "../iterator/iterator_traits.hpp"  // iterator_traits


namespace re_std
{
namespace internal
{

// iter_value
//   trait: the value type of an iterator.
template<typename It>
struct iter_value
{
    // type
    //   type: that of iterator_traits.
    typedef typename iterator_traits<It>::value_type type;
};

}  // internal
}  // re_std


#endif  // RE_STD_MEMORY_ITER_VALUE_HPP
