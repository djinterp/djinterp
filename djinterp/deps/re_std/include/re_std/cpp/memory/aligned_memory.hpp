/*******************************************************************************
* re_std [memory]                                             aligned_memory.hpp
*
* room at any alignment:
*   What allocator, make_shared and pmr's new_delete_resource ask operator new
* for. operator new gives room that is aligned for the types that come with the
* language. A type may ask for more, as one that is made for a vector register
* or for a cache line does, and from C++17 operator new can be asked for that.
* Below C++17 it is asked for more room than is wanted, and what is given begins
* where it is aligned, with the place that operator new gave noted before it.
*
* HOW TO USE
* ----------
*   Internal: allocator and the headers named above include it.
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
* path:      /include/re_std/cpp/memory/aligned_memory.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE ALIGNMENTS
    --------------
2.  NO ROOM
    -------
3.  ROOM
    ----
*/

#ifndef RE_STD_MEMORY_ALIGNED_MEMORY_HPP
#define RE_STD_MEMORY_ALIGNED_MEMORY_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

// std
#include <cstddef>  // size_t
#if RE_STD_HAS_HEADER_NEW
    #include <new>  // bad_alloc, align_val_t
#endif
#if !RE_STD_HAS_EXCEPTIONS
    #include <cstdlib>  // abort
#endif


namespace re_std
{

namespace internal
{


//==============================================================================
// 1.  THE ALIGNMENTS
//==============================================================================

    // widest_scalar
    //   union: one of each kind of scalar that may be aligned most.
    union widest_scalar
    {
        // m_integer, m_floating, m_pointer, m_function
        //   member: never read: the union is aligned as the strictest of them.
        long        m_integer;
        long double m_floating;
        void*       m_pointer;
        void (*m_function)();
    };

    // after_a_char
    //   struct: such a union with as little before it as can be: what is
    // between the two is its alignment.
    struct after_a_char
    {
        // m_char, m_scalar
        //   member: never read.
        char          m_char;
        widest_scalar m_scalar;
    };

    // max_alignment
    //   trait: the alignment of max_align_t, which a type that comes with the
    // language does not go beyond.
    struct max_alignment
    {
        // value
        //   constant: that alignment.
        #if RE_STD_LANG_IS_CPP11_OR_HIGHER
            static constexpr std::size_t value = alignof(std::max_align_t);
        #else
            static const std::size_t value =
                sizeof(after_a_char) - sizeof(widest_scalar);
        #endif
    };

    // new_alignment
    //   trait: the alignment that operator new gives without being asked.
    struct new_alignment
    {
        // value
        //   constant: that alignment. Where the compiler does not say it, that
        // of two pointers, which is what malloc keeps to everywhere.
        #ifdef __STDCPP_DEFAULT_NEW_ALIGNMENT__
            static const std::size_t value = __STDCPP_DEFAULT_NEW_ALIGNMENT__;
        #else
            static const std::size_t value = 2 * sizeof(void*);
        #endif
    };


//==============================================================================
// 2.  NO ROOM
//==============================================================================

    /**
     * @brief Says that there is no room: throws bad_alloc, or ends the program
     *        where exceptions are off.
     */
    inline
    void
    throw_bad_alloc()
    {
        #if ( (RE_STD_HAS_EXCEPTIONS) && (RE_STD_HAS_HEADER_NEW) )
            throw std::bad_alloc();
        #else
            std::abort();
        #endif
    }


//==============================================================================
// 3.  ROOM
//==============================================================================

    // aligned_memory
    //   struct: takes room from operator new and gives it back.
    struct aligned_memory
    {
        /**
         * @brief Takes room.
         *
         * @note    operator new aligns what it gives for objects of the size
         *          that it is asked for, and the size of an object, and of an
         *          array of them, is a multiple of its alignment.
         *
         * @param[in] _size       how much, in bytes, a multiple of the
         *                        alignment.
         * @param[in] _alignment  the alignment, a power of two.
         * @return the room; throws bad_alloc where there is none.
         */
        static
        void*
        take(
            std::size_t _size,
            std::size_t _alignment
        )
        {
            if (_alignment <= new_alignment::value)
            {
                return ::operator new(_size);
            }

            #if ( defined(__cpp_aligned_new) && (__cpp_aligned_new >= 201606L) )
                return ::operator new(
                    _size,
                    static_cast<std::align_val_t>(_alignment));
            #else
                // as much more as takes a pointer and then the way to the next
                // place that is aligned
                const std::size_t more = sizeof(void*) + _alignment;

                if (_size > static_cast<std::size_t>(-1) - more)
                {
                    internal::throw_bad_alloc();
                }

                char* const       room  =
                    static_cast<char*>(::operator new(_size + more));
                const std::size_t place =
                    reinterpret_cast<std::size_t>(room) + more;
                char* const       given =
                    room + (more - (place & (_alignment - 1)));

                *(reinterpret_cast<void**>(given) - 1) = room;

                return given;
            #endif
        }

        /**
         * @brief Gives room back.
         *
         * @param[in] _room       the room, from take.
         * @param[in] _alignment  the alignment that it was taken with.
         */
        static
        void
        give(
            void*       _room,
            std::size_t _alignment
        ) RE_STD_NOEXCEPT
        {
            if (_alignment <= new_alignment::value)
            {
                ::operator delete(_room);

                return;
            }

            #if ( defined(__cpp_aligned_new) && (__cpp_aligned_new >= 201606L) )
                ::operator delete(_room,
                                  static_cast<std::align_val_t>(_alignment));
            #else
                if (_room != 0)
                {
                    ::operator delete(*(static_cast<void**>(_room) - 1));
                }
            #endif

            return;
        }
    };

}  // internal

}  // re_std


#endif  // RE_STD_MEMORY_ALIGNED_MEMORY_HPP
