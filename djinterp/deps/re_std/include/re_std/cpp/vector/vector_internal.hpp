/*******************************************************************************
* re_std [vector]                                            vector_internal.hpp
*
* What a vector does with its elements to let new ones in between:
*   they move apart, and come back if the new ones do not. All else that is done
* with them is in ../memory/container_elements.hpp, which a deque shares.
*
* HOW TO USE
* ----------
*   A header of re_std's <vector> includes this one; a program has no need to.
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
* path:      /include/re_std/cpp/vector/vector_internal.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.25
*******************************************************************************/

#ifndef RE_STD_VECTOR_INTERNAL_HPP
#define RE_STD_VECTOR_INTERNAL_HPP 1

// re_std
#include "../../config.hpp"                      // RE_STD_* configuration
#include "../memory/container_elements.hpp"      // container_work ...
#include "../memory/container_memory.hpp"        // container_memory
#include "../type_traits/integral_constant.hpp"  // false_type, true_type

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    // re_std
    #include "../type_traits/is_constant_evaluated.hpp"  // the function
#endif

// std
#include <cstring>  // memmove


namespace re_std
{

namespace internal
{

    // vector_gap
    //   class: a gap that is opened between elements for new ones. Unless it is
    // filled the elements come back at its end, as far as they can: where a
    // move throws once more, the rest of them is lost.
    template<typename Type,
             typename Allocator>
    class vector_gap
    {
        typedef container_work<Type, Allocator>                 work;
        typedef typename container_memory<Allocator>::size_type size_type;

        Allocator& m_allocator;
        size_type& m_size;    // of the vector
        Type*      m_at;      // where the gap is
        size_type  m_count;   // how wide it is; 0 once it is filled
        size_type  m_behind;  // how many elements were behind it
        size_type  m_left;    // how many of those have not been moved yet

        vector_gap(const vector_gap&);
        vector_gap& operator=(const vector_gap&);

        /**
         * @brief Moves an element.
         *
         * @param[in,out] _from  where it is.
         * @param[out]    _to    where to; there is none.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        m_move(
            Type* _from,
            Type* _to
        )
        {
            work::make(m_allocator,
                       _to,
                       internal::container_pass(*_from));
            work::unmake(m_allocator,
                         _from,
                         _from + 1);

            return;
        }

        /**
         * @brief Moves the elements behind the gap as bytes.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        m_open(
            true_type
        ) RE_STD_NOEXCEPT
        {
            if (m_behind != 0)
            {
                std::memmove(static_cast<void*>(m_at + m_count),
                             static_cast<const void*>(m_at),
                             m_behind * sizeof(Type));
                m_left = 0;
            }

            return;
        }

        /**
         * @brief Moves the elements behind the gap one by one, the last one
         *        first.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        m_open(
            false_type
        )
        {
            while (m_left != 0)
            {
                m_move(m_at + m_left - 1,
                       m_at + m_left - 1 + m_count);
                --m_left;
            }

            return;
        }

    public:
        /**
         * @brief Says where a gap is to be.
         *
         * @param[in,out] _allocator  the allocator.
         * @param[in,out] _size       the size of the vector.
         * @param[in]     _at         where.
         * @param[in]     _count      how wide.
         * @param[in]     _behind     how many elements are behind it.
         */
        RE_STD_CONSTEXPR_CPP20
        vector_gap(
            Allocator& _allocator,
            size_type& _size,
            Type*      _at,
            size_type  _count,
            size_type  _behind
        ) RE_STD_NOEXCEPT
            : m_allocator(_allocator),
              m_size(_size),
              m_at(_at),
              m_count(_count),
              m_behind(_behind),
              m_left(_behind)
        {}

        /**
         * @brief Closes the gap, if nothing has filled it.
         */
        RE_STD_CONSTEXPR_CPP20
        ~vector_gap()
        {
            if (m_count == 0)
            {
                return;
            }

            size_type back = m_left;

            #if RE_STD_HAS_EXCEPTIONS
                try
                {
                    for (; back != m_behind; ++back)
                    {
                        m_move(m_at + m_count + back,
                               m_at + back);
                    }
                }
                catch (...)
                {
                    work::unmake(m_allocator,
                                 m_at + m_count + back,
                                 m_at + m_count + m_behind);
                }
            #else
                for (; back != m_behind; ++back)
                {
                    m_move(m_at + m_count + back,
                           m_at + back);
                }
            #endif

            m_size -= m_behind - back;
        }

        /**
         * @brief Opens the gap.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        open()
        {
            #if RE_STD_LANG_IS_CPP20_OR_HIGHER
                if (re_std::is_constant_evaluated())
                {
                    m_open(false_type());

                    return;
                }
            #endif

            m_open(typename work::by_bytes());

            return;
        }

        /**
         * @brief Says that the gap is filled.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        fill() RE_STD_NOEXCEPT
        {
            m_size += m_count;
            m_count = 0;

            return;
        }
    };

}  // internal

}  // re_std


#endif  // RE_STD_VECTOR_INTERNAL_HPP
