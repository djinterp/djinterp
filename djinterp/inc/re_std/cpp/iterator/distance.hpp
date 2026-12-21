/*******************************************************************************
* djinterp [re_std]                                                 distance.hpp
*
* distance function header:
* distance(_first, _last) returns the number of increments needed to
* go from _first to _last.
*
* complexity:
*   O(1) for random-access iterators (subtraction).
*   O(distance) otherwise (count via ++).
*
* preconditions:
*   For input/forward iterators, _last must be reachable from _first.
*   For random-access iterators, no reachability requirement —
*   subtraction works regardless.
*
* added in std C++98; constexpr in C++17.
*
* HOW TO USE
* ----------
*   Include this header for every facility of re_std's <iterator> at once: it
* includes each header of its folder, iterator/.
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
* path:      /inc/re_std/cpp/iterator/distance.hpp
* link(s):   TBA
* author(s): re_std contributors                             created: 2026.05.08
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_ITERATOR_DISTANCE_HPP
#define RE_STD_ITERATOR_DISTANCE_HPP 1

// re_std
#include "../../config.hpp"                  // RE_STD_* configuration
#include "./iterator_traits.hpp"             // iterator_traits
#include "./input_iterator_tag.hpp"          // input_iterator_tag
#include "./random_access_iterator_tag.hpp"  // random_access_iterator_tag


namespace re_std
{
namespace internal
{

    template<typename It>
    RE_STD_CONSTEXPR
    typename iterator_traits<It>::difference_type
    distance_impl(
        It _first,
        It _last,
        random_access_iterator_tag
    )
    {
        return _last - _first;
    }

    template<typename It>
    RE_STD_CONSTEXPR_CPP14
    typename iterator_traits<It>::difference_type
    distance_impl(
        It _first,
        It _last,
        input_iterator_tag
    )
    {
        typename iterator_traits<It>::difference_type n = 0;
        for (; _first != _last; ++_first)
        {
            ++n;
        }

        return n;
    }

}  // internal
template<typename It>
RE_STD_CONSTEXPR
typename iterator_traits<It>::difference_type
distance(
    It _first,
    It _last
)
{
    return internal::distance_impl
    (
        _first,
        _last,
        typename iterator_traits<It>::iterator_category()
    );
}

}  // re_std


#endif  // RE_STD_ITERATOR_DISTANCE_HPP
