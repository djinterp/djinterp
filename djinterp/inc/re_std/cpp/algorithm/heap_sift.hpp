/*******************************************************************************
* djinterp [re_std]                                                heap_sift.hpp
*
* The steps of a heap, for iterators:
*   What push_heap, pop_heap, make_heap, sort_heap, partial_sort,
* partial_sort_copy and the end of sort and nth_element have in common.
*
* HOW TO USE
* ----------
*   Internal to re_std: include re_std's <algorithm> instead.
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
* path:      /inc/re_std/cpp/algorithm/heap_sift.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_HEAP_SIFT_HPP
#define RE_STD_ALGORITHM_HEAP_SIFT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

// re_std
#include "../iterator/iterator_traits.hpp"  // iterator_traits
#include "../utility/moved.hpp"             // moved


namespace re_std
{

/**
 * @brief Puts a value in a free place of a heap: those above it that it comes
 *        after go down, one by one, until one does not.
 *
 * @param[in]     _first  the first element.
 * @param[in]     _hole   the free place.
 * @param[in]     _top    the place that it goes no further than.
 * @param[in,out] _value  the value, which is moved from.
 * @param[in]     _comp   whether one comes before another.
 */
template<typename RandomIt,
         typename Distance,
         typename Compare>
RE_STD_CONSTEXPR_CPP14
void
_heap_sift_up_(
    RandomIt                                        _first,
    Distance                                        _hole,
    Distance                                        _top,
    typename iterator_traits<RandomIt>::value_type& _value,
    Compare&                                        _comp
)
{
    while (_hole > _top)
    {
        const Distance parent = static_cast<Distance>((_hole - 1) / 2);

        if (!_comp(*(_first + parent), _value))
        {
            break;
        }
        *(_first + _hole) = internal::moved(*(_first + parent));
        _hole             = parent;
    }
    *(_first + _hole) = internal::moved(_value);

    return;
}

/**
 * @brief Puts a value in a free place of a heap: the greater of the two below
 *        goes up, down to the end, and the value goes up from there.
 *
 * @note  The value comes from the end most of the time, so that it is compared
 *        on the way up alone (R. W. Floyd): some log N comparisons, and not
 *        twice as many.
 * @param[in]     _first   the first element.
 * @param[in]     _hole    the free place.
 * @param[in]     _length  how many elements the heap has.
 * @param[in,out] _value   the value, which is moved from.
 * @param[in]     _comp    whether one comes before another.
 */
template<typename RandomIt,
         typename Distance,
         typename Compare>
RE_STD_CONSTEXPR_CPP14
void
_heap_sift_down_(
    RandomIt                                        _first,
    Distance                                        _hole,
    Distance                                        _length,
    typename iterator_traits<RandomIt>::value_type& _value,
    Compare&                                        _comp
)
{
    const Distance top = _hole;

    while (_hole < static_cast<Distance>((_length - 1) / 2))
    {
        Distance child = static_cast<Distance>((2 * _hole) + 2);

        if (_comp(*(_first + child), *(_first + (child - 1))))
        {
            --child;
        }
        *(_first + _hole) = internal::moved(*(_first + child));
        _hole             = child;
    }
    if ( ((_length % 2) == 0) &&
         (_hole == static_cast<Distance>((_length - 2) / 2)) )
    {
        const Distance child = static_cast<Distance>((2 * _hole) + 1);

        *(_first + _hole) = internal::moved(*(_first + child));
        _hole             = child;
    }
    _heap_sift_up_(_first, _hole, top, _value, _comp);

    return;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_HEAP_SIFT_HPP
