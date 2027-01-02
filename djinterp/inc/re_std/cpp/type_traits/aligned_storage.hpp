/*******************************************************************************
* djinterp [re_std]                                          aligned_storage.hpp
*
* aligned_storage trait:
*   Yields a POD struct type suitable for use as uninitialized storage
* for any object whose size is at most Len bytes and whose alignment
* requirement is a divisor of Align. Align's default is the strictest that an
* object of at most Len bytes can ask for.
*
*   STANDARD STATUS:
*   Introduced in C++11. Deprecated in C++23 (P1413R3) on the grounds
* that users can equivalently write a small struct directly:
*     struct buf { alignas(N) unsigned char data[Len]; };
* re_std retains the trait on all C++11+ tiers per project policy
* ("available where the language permits"). Migrating new code to the
* equivalent struct form is encouraged when feasible.
*
*   No [[deprecated]] attribute is emitted by default. If you want the
* compiler to surface std's deprecation, see the integration patches doc
* for a one-line addition.
*
*   ALIGNMENT DEFAULT:
*   As the standard has it, the default is the strictest alignment that an
* object of at most Len bytes can ask for: 1 for one byte, 4 for four to seven,
* and so on, up to that of a local union of the fundamental types (char through
* long double, plus pointers and a function pointer).
* This is intentionally NOT std::max_align_t - using it would pull a
* std-namespace name into the trait's default-argument expression, which
* is awkward for a trait whose entire raison d'etre is to be std-free.
* The local union approach matches the practical behavior of
* std::max_align_t on every platform we target.
*
*   PORTABILITY:
*   Available on C++11 and later. C++98/03 omits the trait (no alignas,
* no alignof). Vendor-specific alignment attributes
* (`__attribute__((aligned))`, `__declspec(align)`) could provide a
* C++03 fallback but are not implemented here.
*
*   DEPENDENCIES:
*   <cstddef> for std::size_t. No re_std traits required.
*
* HOW TO USE
* ----------
*   Include this header for re_std::aligned_storage and
* re_std::aligned_storage_t, part of re_std's <type_traits>; it needs C++11 or
* later.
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
* path:      /inc/re_std/cpp/type_traits/aligned_storage.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.30
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_TYPE_TRAITS_ALIGNED_STORAGE_HPP
#define RE_STD_TYPE_TRAITS_ALIGNED_STORAGE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t


namespace re_std
{

    namespace internal
    {

        // max_align_helper
        //   union: holds one member of each fundamental type whose
        //          alignment can be implementation-extreme. The
        //          alignment of this union (computed via alignof) is
        //          the platform's effective max alignment, the upper
        //          bound of aligned_storage's default for Align.
        union max_align_helper
        {
            char        m_char;
            short       m_short;
            int         m_int;
            long        m_long;
            long long   m_long_long;
            float       m_float;
            double      m_double;
            long double m_long_double;
            void*       m_void_ptr;
            void       (*m_func_ptr)();
        };

        // storage_alignment
        //   trait: the default for Align: the strictest alignment that an
        // object type of at most Len bytes can ask for, short of asking for
        // more than the platform's fundamental types do. As a type's size is a
        // multiple of its alignment, that is the largest power of two within
        // Len, with the fundamental types' as the upper bound.
        template<std::size_t Len,
                 std::size_t Align = alignof(max_align_helper),
                 bool        Fits  = ( Align <= ((Len != 0) ? Len : 1) )>
        struct storage_alignment
        {
            static const std::size_t value = Align;
        };

        // storage_alignment<Len, Align, false>
        //   trait: where Len has no room for one so aligned: half as much.
        template<std::size_t Len,
                 std::size_t Align>
        struct storage_alignment<Len, Align, false>
            : storage_alignment<Len, (Align / 2)>
        {};

    }  // internal

    // aligned_storage
    //   trait: yields `type` as a POD struct suitable for use as
    //          uninitialized storage for an object of at most Len
    //          bytes and at least Align-byte alignment.
    template<std::size_t Len,
             std::size_t Align = internal::storage_alignment<Len>::value>
    struct aligned_storage
    {
        // type
        //   struct: Len bytes of raw storage, aligned to Align.
        struct type
        {
            alignas(Align) unsigned char m_data[Len];
        };
    };

    // aligned_storage_t
    //   alias: convenience alias yielding aligned_storage<...>::type
    //          directly. Available wherever alias templates are.
    #if RE_STD_LANG_HAS_ALIAS_TEMPLATES
        template<std::size_t Len,
                 std::size_t Align = internal::storage_alignment<Len>::value>
        using aligned_storage_t = typename aligned_storage<Len, Align>::type;
    #endif

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_TYPE_TRAITS_ALIGNED_STORAGE_HPP
