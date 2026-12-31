/*******************************************************************************
* re_std [deque]                                              deque_internal.hpp
*
* What a deque is made of:
*   how many elements a block holds, how a block is found by its slot in the map
* of blocks, the iterator, and how the elements of a deque are read many at once
* where they are bytes.
*
*   A BLOCK HOLDS as many elements as fit in 512 bytes, but a power of two of
* them, so that a place is found by a shift and a mask, and no fewer than four.
*
*   THE ITERATOR HOLDS THREE POINTERS: to its element, to the first of that
* one's block, and to the block's slot. Where the last block is full, the end is
* the first place of the next slot, which the map always has, whether there is a
* block or not.
*
* HOW TO USE
* ----------
*   Include ./deque.hpp or the umbrella ./deque instead. Nothing in this header
* is for a program.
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
* path:      /include/re_std/cpp/deque/deque_internal.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE BLOCKS
    ----------
2.  THE ITERATOR
    ------------
3.  MANY ELEMENTS AT ONCE
    ---------------------
*/

#ifndef RE_STD_DEQUE_INTERNAL_HPP
#define RE_STD_DEQUE_INTERNAL_HPP 1

// re_std
#include "../../config.hpp"                   // RE_STD_* configuration
#include "../iterator/std_iterator_tags.hpp"  // std_random_access_tag
#include "../memory/container_elements.hpp"   // container_run
#include "../memory/container_memory.hpp"     // container_address
#include "../type_traits/conditional.hpp"     // conditional
#include "../type_traits/enable_if.hpp"       // enable_if
#include "../type_traits/is_same.hpp"         // is_same
#include "../type_traits/remove_const.hpp"    // remove_const

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    // std
    #include <compare>  // strong_ordering
#endif

// std
#include <cstddef>  // size_t, ptrdiff_t


namespace re_std
{

namespace internal
{


//==============================================================================
// 1.  THE BLOCKS
//==============================================================================

    // deque_count
    //   trait: the greatest power of two that is not above Fits, but 4 at
    // least.
    template<std::size_t Fits,
             bool        IsMore = (Fits >= 8)>
    struct deque_count
    {
        // value
        //   constant: twice that of half as many.
        static const std::size_t value = 2 * deque_count<Fits / 2>::value;
    };

    // deque_count<Fits, false>
    //   trait: 4.
    template<std::size_t Fits>
    struct deque_count<Fits, false>
    {
        // value
        //   constant: 4.
        static const std::size_t value = 4;
    };

    // deque_block
    //   trait: a block of a deque of a Type.
    template<typename Type>
    struct deque_block
    {
        // count
        //   constant: how many elements it holds.
        static const std::size_t count =
            deque_count<512 / sizeof(Type)>::value;
    };

    /**
     * @brief Gives the address that the block in a slot begins at.
     *
     * @param[in] _slot  the slot.
     * @return the address, or null, where the slot has no block.
     */
    template<typename Type>
    RE_STD_CONSTEXPR
    Type*
    deque_start(
        Type* const* _slot
    ) RE_STD_NOEXCEPT
    {
        return *_slot;
    }

    /**
     * @brief Gives the address that the block in a slot begins at, where
     *        pointers are of the allocator's own kind.
     *
     * @param[in] _slot  the slot.
     * @return the address, or null, where the slot has no block.
     */
    template<typename Pointer>
    RE_STD_CONSTEXPR_CPP20
    typename iterator_traits<Pointer>::value_type*
    deque_start(
        const Pointer* _slot
    )
    {
        typedef typename iterator_traits<Pointer>::value_type Type;

        return (*_slot == Pointer()) ? static_cast<Type*>(0)
                                     : internal::container_address(*_slot);
    }


//==============================================================================
// 2.  THE ITERATOR
//==============================================================================

    // deque_iterator
    //   class: an iterator of the elements of a deque. Element is const for one
    // that reads; Pointer is the allocator's pointer to an element, and
    // Difference what it counts places in.
    template<typename Element,
             typename Pointer,
             typename Difference>
    class deque_iterator
    {
        // every one, for the one that reads takes from the one that writes
        template<typename, typename, typename>
        friend class deque_iterator;

    public:
        // value_type
        //   type: the element, without const.
        typedef typename remove_const<Element>::type value_type;

        // difference_type, pointer, reference
        //   type: Difference, and what -> and * give.
        typedef Difference difference_type;
        typedef Element*   pointer;
        typedef Element&   reference;

        // iterator_category
        //   type: std's random access tag, which std's algorithms ask for.
        typedef std_random_access_tag iterator_category;

        /**
         * @brief Makes an iterator that refers to nothing.
         */
        RE_STD_CONSTEXPR
        deque_iterator() RE_STD_NOEXCEPT
            : m_at(0),
              m_block(0),
              m_slot(0)
        {}

        /**
         * @brief Makes an iterator of an element.
         *
         * @param[in] _slot   the slot of its block.
         * @param[in] _index  its number in the block.
         */
        RE_STD_CONSTEXPR_CPP14
        deque_iterator(
            const Pointer* _slot,
            std::size_t    _index
        ) RE_STD_NOEXCEPT
            : m_at(internal::deque_start(_slot)),
              m_block(m_at),
              m_slot(_slot)
        {
            m_at += _index;
        }

        /**
         * @brief Makes an iterator that reads from one that writes.
         *
         * @param[in] _other  the iterator.
         */
        template<typename Other>
        RE_STD_CONSTEXPR
        deque_iterator(
            const deque_iterator<Other, Pointer, Difference>& _other,
            typename enable_if
            <
                ( (is_same<const Other, Element>::value)  &&
                  (!is_same<Other, Element>::value) ),
                int
            >::type = 0
        ) RE_STD_NOEXCEPT
            : m_at(_other.m_at),
              m_block(_other.m_block),
              m_slot(_other.m_slot)
        {}

        /**
         * @brief Finds how many elements there are from this one to the end of
         *        its block.
         *
         * @return the count, with this one.
         */
        RE_STD_CONSTEXPR_CPP14
        std::size_t
        left() const RE_STD_NOEXCEPT
        {
            return deque_block<value_type>::count -
                   static_cast<std::size_t>(m_at - m_block);
        }

        /**
         * @brief Gives the element.
         *
         * @return the element.
         */
        RE_STD_CONSTEXPR
        reference
        operator*() const RE_STD_NOEXCEPT
        {
            return *m_at;
        }

        /**
         * @brief Gives a pointer to the element, for a member of it.
         *
         * @return the pointer.
         */
        RE_STD_CONSTEXPR
        pointer
        operator->() const RE_STD_NOEXCEPT
        {
            return m_at;
        }

        /**
         * @brief Gives the element some places on.
         *
         * @param[in] _count  how many places.
         * @return the element.
         */
        RE_STD_CONSTEXPR_CPP14
        reference
        operator[](
            difference_type _count
        ) const RE_STD_NOEXCEPT
        {
            return *(*this + _count);
        }

        /**
         * @brief Steps to the next element.
         *
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP14
        deque_iterator&
        operator++() RE_STD_NOEXCEPT
        {
            ++m_at;

            if (m_at == m_block + deque_block<value_type>::count)
            {
                ++m_slot;
                m_block = internal::deque_start(m_slot);
                m_at    = m_block;
            }

            return *this;
        }

        /**
         * @brief Steps to the next element.
         *
         * @return the iterator before the step.
         */
        RE_STD_CONSTEXPR_CPP14
        deque_iterator
        operator++(
            int
        ) RE_STD_NOEXCEPT
        {
            const deque_iterator before(*this);

            ++*this;

            return before;
        }

        /**
         * @brief Steps to the element before.
         *
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP14
        deque_iterator&
        operator--() RE_STD_NOEXCEPT
        {
            if (m_at == m_block)
            {
                --m_slot;
                m_block = internal::deque_start(m_slot);
                m_at    = m_block + deque_block<value_type>::count;
            }

            --m_at;

            return *this;
        }

        /**
         * @brief Steps to the element before.
         *
         * @return the iterator before the step.
         */
        RE_STD_CONSTEXPR_CPP14
        deque_iterator
        operator--(
            int
        ) RE_STD_NOEXCEPT
        {
            const deque_iterator before(*this);

            --*this;

            return before;
        }

        /**
         * @brief Steps some places on.
         *
         * @param[in] _count  how many places; back, if it is negative.
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP14
        deque_iterator&
        operator+=(
            difference_type _count
        ) RE_STD_NOEXCEPT
        {
            const difference_type size =
                static_cast<difference_type>(deque_block<value_type>::count);
            const difference_type index =
                static_cast<difference_type>(m_at - m_block) + _count;

            if ( (index >= 0) &&
                 (index < size) )
            {
                m_at += _count;
            }
            else
            {
                // the slot is rounded down, for a place before this block too
                const difference_type slots =
                    (index >= 0) ? (index / size)
                                 : (-((size - 1 - index) / size));

                m_slot  += slots;
                m_block  = internal::deque_start(m_slot);
                m_at     = m_block + (index - (slots * size));
            }

            return *this;
        }

        /**
         * @brief Steps some places back.
         *
         * @param[in] _count  how many places; on, if it is negative.
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP14
        deque_iterator&
        operator-=(
            difference_type _count
        ) RE_STD_NOEXCEPT
        {
            return (*this += -_count);
        }

        /**
         * @brief Gives the iterator some places on.
         *
         * @param[in] _at     the iterator.
         * @param[in] _count  how many places.
         * @return the iterator there.
         */
        friend RE_STD_CONSTEXPR_CPP14
        deque_iterator
        operator+(
            const deque_iterator& _at,
            difference_type       _count
        ) RE_STD_NOEXCEPT
        {
            deque_iterator there(_at);

            there += _count;

            return there;
        }

        /**
         * @brief Gives the iterator some places on.
         *
         * @param[in] _count  how many places.
         * @param[in] _at     the iterator.
         * @return the iterator there.
         */
        friend RE_STD_CONSTEXPR_CPP14
        deque_iterator
        operator+(
            difference_type       _count,
            const deque_iterator& _at
        ) RE_STD_NOEXCEPT
        {
            return _at + _count;
        }

        /**
         * @brief Gives the iterator some places back.
         *
         * @param[in] _at     the iterator.
         * @param[in] _count  how many places.
         * @return the iterator there.
         */
        friend RE_STD_CONSTEXPR_CPP14
        deque_iterator
        operator-(
            const deque_iterator& _at,
            difference_type       _count
        ) RE_STD_NOEXCEPT
        {
            return _at + -_count;
        }

        /**
         * @brief Counts the places from one iterator to another.
         *
         * @param[in] _lhs  the one it is counted to.
         * @param[in] _rhs  the one it is counted from.
         * @return the places; negative, where _lhs comes first.
         */
        friend RE_STD_CONSTEXPR
        difference_type
        operator-(
            const deque_iterator& _lhs,
            const deque_iterator& _rhs
        ) RE_STD_NOEXCEPT
        {
            return static_cast<difference_type>(
                ( (_lhs.m_slot - _rhs.m_slot) *
                  static_cast<std::ptrdiff_t>(
                      deque_block<value_type>::count) ) +
                (_lhs.m_at - _lhs.m_block)              -
                (_rhs.m_at - _rhs.m_block));
        }

        /**
         * @brief Tests whether two iterators are at one element.
         *
         * @param[in] _lhs  one.
         * @param[in] _rhs  the other.
         * @return true when they are.
         */
        friend RE_STD_CONSTEXPR
        bool
        operator==(
            const deque_iterator& _lhs,
            const deque_iterator& _rhs
        ) RE_STD_NOEXCEPT
        {
            return (_lhs.m_at == _rhs.m_at);
        }

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

        /**
         * @brief Orders two iterators by the places they are at.
         *
         * @param[in] _lhs  one.
         * @param[in] _rhs  the other.
         * @return their order.
         */
        friend constexpr
        std::strong_ordering
        operator<=>(
            const deque_iterator& _lhs,
            const deque_iterator& _rhs
        ) noexcept
        {
            if (_lhs.m_slot != _rhs.m_slot)
            {
                return (_lhs.m_slot <=> _rhs.m_slot);
            }

            return (_lhs.m_at <=> _rhs.m_at);
        }

#else

        /**
         * @brief Tests whether two iterators are at different elements.
         *
         * @param[in] _lhs  one.
         * @param[in] _rhs  the other.
         * @return true when they are.
         */
        friend RE_STD_CONSTEXPR
        bool
        operator!=(
            const deque_iterator& _lhs,
            const deque_iterator& _rhs
        ) RE_STD_NOEXCEPT
        {
            return (_lhs.m_at != _rhs.m_at);
        }

        /**
         * @brief Tests whether an iterator is before another.
         *
         * @param[in] _lhs  one.
         * @param[in] _rhs  the other.
         * @return true when it is.
         */
        friend RE_STD_CONSTEXPR
        bool
        operator<(
            const deque_iterator& _lhs,
            const deque_iterator& _rhs
        ) RE_STD_NOEXCEPT
        {
            return (_lhs.m_slot == _rhs.m_slot) ? (_lhs.m_at < _rhs.m_at)
                                                : (_lhs.m_slot < _rhs.m_slot);
        }

        /**
         * @brief Tests whether an iterator is after another.
         *
         * @param[in] _lhs  one.
         * @param[in] _rhs  the other.
         * @return true when it is.
         */
        friend RE_STD_CONSTEXPR
        bool
        operator>(
            const deque_iterator& _lhs,
            const deque_iterator& _rhs
        ) RE_STD_NOEXCEPT
        {
            return (_rhs < _lhs);
        }

        /**
         * @brief Tests whether an iterator is not after another.
         *
         * @param[in] _lhs  one.
         * @param[in] _rhs  the other.
         * @return true when it is.
         */
        friend RE_STD_CONSTEXPR
        bool
        operator<=(
            const deque_iterator& _lhs,
            const deque_iterator& _rhs
        ) RE_STD_NOEXCEPT
        {
            return !(_rhs < _lhs);
        }

        /**
         * @brief Tests whether an iterator is not before another.
         *
         * @param[in] _lhs  one.
         * @param[in] _rhs  the other.
         * @return true when it is.
         */
        friend RE_STD_CONSTEXPR
        bool
        operator>=(
            const deque_iterator& _lhs,
            const deque_iterator& _rhs
        ) RE_STD_NOEXCEPT
        {
            return !(_lhs < _rhs);
        }

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

    private:
        // m_at, m_block, m_slot
        //   the element, the first one of its block, and the slot of that.
        value_type*    m_at;
        value_type*    m_block;
        const Pointer* m_slot;
    };


//==============================================================================
// 3.  MANY ELEMENTS AT ONCE
//==============================================================================

    // deque_place
    //   trait: a place in a deque of a Type with an Allocator.
    template<typename Type,
             typename Allocator>
    struct deque_place
    {
        // type
        //   type: the iterator that reads.
        typedef deque_iterator
                <
                    const Type,
                    typename container_memory<Allocator>::pointer,
                    typename container_memory<Allocator>::difference_type
                >
                    type;
    };

    // deque_run
    //   class: new elements that are copies of those of a deque from a place
    // on, a block at a time. For elements that are bytes, whose copies cannot
    // throw.
    template<typename Type,
             typename Allocator>
    class deque_run
    {
        // place, part
        //   types: where they are read, and what is read at once.
        typedef typename deque_place<Type, Allocator>::type place;
        typedef container_run<const Type*, Type, Allocator> part;

        place m_at;

        /**
         * @brief Finds how many of the next elements lie side by side.
         *
         * @param[in] _first  where the first goes.
         * @param[in] _last   the end of them.
         * @return the count.
         */
        RE_STD_CONSTEXPR_CPP20
        std::ptrdiff_t
        m_step(
            const Type* _first,
            const Type* _last
        ) const RE_STD_NOEXCEPT
        {
            const std::ptrdiff_t left =
                static_cast<std::ptrdiff_t>(m_at.left());

            return ((_last - _first) < left) ? (_last - _first) : left;
        }

    public:
        /**
         * @brief Takes the place.
         *
         * @param[in] _at  an iterator there.
         */
        RE_STD_CONSTEXPR_CPP20 explicit
        deque_run(
            const place& _at
        ) RE_STD_NOEXCEPT
            : m_at(_at)
        {}

        /**
         * @brief Makes elements.
         *
         * @param[in,out] _allocator  the allocator.
         * @param[out]    _first      where the first is to be.
         * @param[in]     _last       the end of them.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        build(
            Allocator& _allocator,
            Type*      _first,
            Type*      _last
        )
        {
            while (_first != _last)
            {
                const std::ptrdiff_t step = m_step(_first,
                                                   _last);

                part(m_at.operator->()).build(_allocator,
                                              _first,
                                              _first + step);
                _first += step;
                m_at   += static_cast<typename place::difference_type>(step);
            }

            return;
        }

        /**
         * @brief Gives elements that are there new values.
         *
         * @param[out] _first  the first.
         * @param[in]  _last   the end.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        assign(
            Type* _first,
            Type* _last
        )
        {
            while (_first != _last)
            {
                const std::ptrdiff_t step = m_step(_first,
                                                   _last);

                part(m_at.operator->()).assign(_first,
                                               _first + step);
                _first += step;
                m_at   += static_cast<typename place::difference_type>(step);
            }

            return;
        }
    };

    // deque_reading
    //   class: new elements that are copies of those of a deque from a place
    // on: a block at a time where they are bytes, and one by one otherwise.
    template<typename Type,
             typename Allocator>
    class deque_reading
        : public conditional
          <
              container_work<Type, Allocator>::by_bytes::value,
              deque_run<Type, Allocator>,
              container_run
              <
                  typename deque_place<Type, Allocator>::type,
                  Type,
                  Allocator
              >
          >::type
    {
        // place, base
        //   types: where they are read, and what reads them.
        typedef typename deque_place<Type, Allocator>::type place;
        typedef typename conditional
                <
                    container_work<Type, Allocator>::by_bytes::value,
                    deque_run<Type, Allocator>,
                    container_run<place, Type, Allocator>
                >::type
                    base;

    public:
        /**
         * @brief Takes the place.
         *
         * @param[in] _at  an iterator there.
         */
        RE_STD_CONSTEXPR_CPP20 explicit
        deque_reading(
            const place& _at
        )
            : base(_at)
        {}
    };

}  // internal

}  // re_std


#endif  // RE_STD_DEQUE_INTERNAL_HPP
