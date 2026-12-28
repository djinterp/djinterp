/*******************************************************************************
* djinterp [re_std]                                              sort_buffer.hpp
*
* sort_buffer:
*   Where stable_sort, inplace_merge and stable_partition set elements aside.
* They get on without, in more steps, where there is no memory.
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
* requires:  C++11 <--> C++26
* path:      /inc/re_std/cpp/algorithm/sort_buffer.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_SORT_BUFFER_HPP
#define RE_STD_ALGORITHM_SORT_BUFFER_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t
#include <new>      // operator new, nothrow
// re_std
#include "../iterator/iter_move.hpp"                 // ranges::iter_move
#include "../memory/aligned_memory.hpp"              // new_alignment
#include "../memory/construct_at.hpp"                // construct_at
#include "../memory/destroy_at.hpp"                  // destroy_at
#include "../type_traits/is_constant_evaluated.hpp"  // is_constant_evaluated


namespace re_std
{

namespace internal
{

    // sort_buffer
    //   class: room for elements that are set aside while others are moved: as
    // many as are asked for, or fewer where there is not that much memory; none
    // in a constant expression.
    template<typename Type>
    class sort_buffer
    {
    public:
        /**
         * @brief Asks for room; for half as much, where there is not so much,
         *        and so on.
         *
         * @param[in] _wanted  for how many elements.
         */
        RE_STD_CONSTEXPR_CPP20 explicit
        sort_buffer(
            std::size_t _wanted
        )
            : m_room(nullptr),
              m_at(nullptr),
              m_size(0),
              m_count(0)
        {
            if ( (_wanted == 0) ||
                 (in_constant_expression()) )
            {
                return;
            }

            if (_wanted > (static_cast<std::size_t>(-1) / (2 * sizeof(Type))))
            {
                _wanted = static_cast<std::size_t>(-1) / (2 * sizeof(Type));
            }
            for (; ( (_wanted > 0) && (m_at == nullptr) ); _wanted /= 2)
            {
                m_at   = taken(_wanted);
                m_size = _wanted;
            }
            if (m_at == nullptr)
            {
                m_size = 0;
            }
        }

        /**
         * @brief Ends what is in it, and gives the room back.
         */
        RE_STD_CONSTEXPR_CPP20
        ~sort_buffer()
        {
            clear();
            if (m_room != nullptr)
            {
                given_back();
            }
        }

        sort_buffer(
            const sort_buffer&
        ) = delete;

        sort_buffer&
        operator=(
            const sort_buffer&
        ) = delete;

        /**
         * @brief Says for how many elements there is room.
         *
         * @return how many.
         */
        RE_STD_CONSTEXPR
        std::size_t
        size() const RE_STD_NOEXCEPT
        {
            return m_size;
        }

        /**
         * @brief Gives the first element.
         *
         * @return a pointer to it.
         */
        RE_STD_CONSTEXPR_CPP14
        Type*
        begin() RE_STD_NOEXCEPT
        {
            return m_at;
        }

        /**
         * @brief Gives the end of what is in it.
         *
         * @return a pointer to where the next one goes.
         */
        RE_STD_CONSTEXPR_CPP14
        Type*
        end() RE_STD_NOEXCEPT
        {
            return m_at + m_count;
        }

        /**
         * @brief Moves an element into it.
         *
         * @param[in] _at  an iterator at the element.
         * @pre   There is room.
         */
        template<typename Iter>
        RE_STD_CONSTEXPR_CPP20
        void
        push(
            const Iter& _at
        )
        {
            re_std::construct_at(m_at + m_count, ranges::iter_move(_at));
            ++m_count;

            return;
        }

        /**
         * @brief Ends what is in it.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        clear() RE_STD_NOEXCEPT
        {
            for (; m_count > 0; --m_count)
            {
                re_std::destroy_at(m_at + (m_count - 1));
            }

            return;
        }

    private:
        /**
         * @brief Says whether there is no memory to be had, since the compiler
         *        asks.
         *
         * @return true if so.
         */
        static RE_STD_CONSTEXPR_CPP14
        bool
        in_constant_expression() RE_STD_NOEXCEPT
        {
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
            return re_std::is_constant_evaluated();
#else
            return false;
#endif
        }

        // over_aligned
        //   constant: whether an element asks for more than ::operator new
        // gives by itself.
        static constexpr bool over_aligned =
            (alignof(Type) > new_alignment::value);

        /**
         * @brief Asks for memory, without a throw.
         *
         * @param[in] _count  for how many elements.
         * @return where the first one goes, or null.
         */
        Type*
        taken(
            std::size_t _count
        )
        {
            const std::size_t bytes = _count * sizeof(Type);

            if (!over_aligned)
            {
                m_room = ::operator new(bytes, std::nothrow);

                return static_cast<Type*>(m_room);
            }

            // some more, for a place in it that will do
            const std::size_t alignment = alignof(Type);
            m_room = ::operator new(bytes + alignment, std::nothrow);
            if (m_room == nullptr)
            {
                return nullptr;
            }

            const std::size_t past =
                reinterpret_cast<std::size_t>(m_room) % alignment;

            return reinterpret_cast<Type*>(
                static_cast<char*>(m_room) + (alignment - past));
        }

        /**
         * @brief Gives the memory back.
         */
        void
        given_back() RE_STD_NOEXCEPT
        {
            ::operator delete(m_room, std::nothrow);
            m_room = nullptr;

            return;
        }

        void*       m_room;
        Type*       m_at;
        std::size_t m_size;
        std::size_t m_count;
    };

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_SORT_BUFFER_HPP
