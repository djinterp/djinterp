/*******************************************************************************
* re_std [span]                                                     as_bytes.hpp
*
* free function as_bytes:
*   Reinterprets a span as a read-only span of bytes. Mirrors
* std::as_bytes (C++20). Back-ported to C++17 — the lowest tier at which
* std::byte exists. On C++11/14 std::byte is unavailable, so this
* overload is omitted (see failure_reason in the coverage data).
*
*   Not constexpr on any tier: the implementation relies on
* reinterpret_cast, which is never a constant expression.
*
* HOW TO USE
* ----------
*   Include this header for every facility of re_std's <span> at once: it
* includes each header of its folder, span/.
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
* path:      /include/re_std/cpp/span/as_bytes.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.04
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_SPAN_AS_BYTES_HPP
#define RE_STD_SPAN_AS_BYTES_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>  // size_t, byte

#include "./dynamic_extent.hpp"  // dynamic_extent
#include "./span.hpp"            // span


namespace re_std
{

    /**
     * @brief Views the elements of _s as const bytes.
     *
     * @param[in] _s  the span.
     * @return a span of const std::byte over _s's storage; its extent is Extent
     *         * sizeof(element_type) when fixed, else dynamic.
     */
    template<typename Type,
             std::size_t Extent>
    span<const std::byte,
         (Extent == dynamic_extent ? dynamic_extent
                                    : sizeof(Type) * Extent)>
    as_bytes(
        span<Type, Extent> _s
    ) noexcept
    {
        return span<const std::byte,
                    (Extent == dynamic_extent
                         ? dynamic_extent
                         : sizeof(Type) * Extent)>(
            reinterpret_cast<const std::byte*>(_s.data()), _s.size_bytes());
    }

}  // re_std
#endif  // RE_STD_LANG_IS_CPP17_OR_HIGHER


#endif  // RE_STD_SPAN_AS_BYTES_HPP
