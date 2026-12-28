/*******************************************************************************
* djinterp [re_std]                                               destroy_at.hpp
*
* destroy_at:
*   Ends the object at a place, whose memory stays: _p->~T(). From C++20 on it
* takes a place of an array too, and ends its elements from the last to the
* first, as those of any other array end (LWG 3889). constexpr from C++20, as
* std's.
*
* HOW TO USE
* ----------
*   Include this header for every facility of re_std's <memory> at once: it
* includes each header of its folder, memory/.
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
* path:      /inc/re_std/cpp/memory/destroy_at.hpp
* link(s):   TBA
* author(s): re_std contributors                             created: 2026.05.01
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_MEMORY_DESTROY_AT_HPP
#define RE_STD_MEMORY_DESTROY_AT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t
// re_std
#include "../type_traits/enable_if.hpp"  // enable_if
#include "../type_traits/extent.hpp"     // extent
#include "../type_traits/is_array.hpp"   // is_array
#include "./addressof.hpp"               // addressof


namespace re_std
{

// =============================================================================
// destroy_at  -  scalar overload
// =============================================================================

/**
 * @brief Destroys the non-array T at _p.
 *
 * @note    constexpr from C++20, as std's is: a void constexpr body needs
 *          C++14, and a destructor call in a constant expression C++20.
 *
 * @param[in] _p  the object.
 */
template<typename T>
RE_STD_CONSTEXPR_CPP20
typename enable_if<!is_array<T>::value, void>::type
destroy_at(
    T* _p
)
{
    _p->~T();

    return;
}

// =============================================================================
// destroy_at  -  array overload (C++20+)
// =============================================================================

/**
 * @brief Destroys each element of the array at _p, the last one first, each by
 *        destroy_at in turn, so arrays of arrays work (C++20).
 *
 * @param[in] _p  the array.
 */
#if RE_STD_LANG_IS_CPP20_OR_HIGHER

    template<typename T>
    constexpr
    typename enable_if<is_array<T>::value, void>::type
    destroy_at(
        T* _p
    )
    {
        static_assert(extent<T>::value != 0,
                      "destroy_at: how many elements the array has must be "
                      "known");

        for (std::size_t i = extent<T>::value; i > 0; --i)
        {
            re_std::destroy_at(re_std::addressof((*_p)[i - 1]));
        }

        return;
    }

#endif

}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_DESTROY_AT_HPP
