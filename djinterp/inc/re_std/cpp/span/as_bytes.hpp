/*******************************************************************************
* djinterp [re_std]                                                 as_bytes.hpp
*
* as_bytes:
*   The bytes of the elements of a span, to be read: not where they are
* volatile. Of std::byte, which C++17 brought; and never in a constant
* expression, since the elements are looked at as what they are not.
*
* HOW TO USE
* ----------
*   Include this header for re_std::as_bytes, part of re_std's <span>; it needs
* C++17 or later.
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
* requires:  C++17 <--> C++26
* path:      /inc/re_std/cpp/span/as_bytes.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.04
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_SPAN_AS_BYTES_HPP
#define RE_STD_SPAN_AS_BYTES_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>  // size_t, byte
// re_std
#include "../type_traits/type_traits.hpp"  // conditional, enable_if, is_...
#include "./dynamic_extent.hpp"            // dynamic_extent
#include "./span.hpp"                      // span


namespace re_std
{

/**
 * @brief Gives the bytes of the elements of a span, to be read.
 *
 * @param[in] _span  the span.
 * @return a span of them, which says in its type how many they are where the
 *         other does.
 */
template<typename    Type,
         std::size_t Extent,
         typename enable_if<!is_volatile<Type>::value,
                            int>::type = 0>
inline span<const std::byte,
     ( (Extent == dynamic_extent)
       ? dynamic_extent
       : (sizeof(Type) * Extent) )>
as_bytes(
    span<Type, Extent> _span
) RE_STD_NOEXCEPT
{
    return span<const std::byte,
                ( (Extent == dynamic_extent)
                  ? dynamic_extent
                  : (sizeof(Type) * Extent) )>(
        reinterpret_cast<const std::byte*>(_span.data()),
        _span.size_bytes());
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP17_OR_HIGHER


#endif  // RE_STD_SPAN_AS_BYTES_HPP
