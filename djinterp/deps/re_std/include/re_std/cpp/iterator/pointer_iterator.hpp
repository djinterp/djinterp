/*******************************************************************************
* re_std [iterator]                                         pointer_iterator.hpp
*
* An iterator that holds a pointer:
*   internal::pointer_iterator<Pointer, Container> walks the elements of a
* container that keeps them side by side. re_std's basic_string has two of it,
* for its iterator and its const_iterator.
*
*   WHY NOT THE POINTER ITSELF, as basic_string_view and span have it. A
* string's members take a place as a number or as an iterator, and 0 is a null
* pointer too: with pointers for iterators, text.erase(0) and text.insert(0, 1,
* c) would be ambiguous. A class of its own is no number. Its second argument is
* there to keep the iterators of two kinds of container apart.
*
*   THE TAGS ARE STD'S, so that std's algorithms and containers take it;
* re_std's iterator_traits reads them as its own. On C++20 it is a contiguous
* iterator, and std::to_address and std::string_view take it.
*
* HOW TO USE
* ----------
*   A header of a container includes this one for the container's iterators; a
* program has no need to.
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
* path:      /include/re_std/cpp/iterator/pointer_iterator.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WHICH POINTERS WIDEN
    --------------------
2.  THE ITERATOR
    ------------
3.  ITERATORS TOGETHER
    ------------------
*/

#ifndef RE_STD_ITERATOR_POINTER_ITERATOR_HPP
#define RE_STD_ITERATOR_POINTER_ITERATOR_HPP 1

// re_std
#include "../../config.hpp"         // RE_STD_* configuration
#include "./iterator_traits.hpp"    // iterator_traits
#include "./std_iterator_tags.hpp"  // std_random_access_tag, std_contiguous_tag

// std
#include <cstddef>  // ptrdiff_t

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    // std
    #include <compare>  // strong_ordering
#endif


namespace re_std
{

namespace internal
{


//==============================================================================
// 1.  WHICH POINTERS WIDEN
//==============================================================================

    // pointer_iterator_widens
    //   trait: a type where From is a pointer that To adds const to, and none
    // elsewhere.
    template<typename From,
             typename To>
    struct pointer_iterator_widens
    {
    };

    // pointer_iterator_widens<Type*, const Type*>
    //   trait: int: the pointer gains const.
    template<typename Type>
    struct pointer_iterator_widens<Type*, const Type*>
    {
        // type
        //   type: int.
        typedef int type;
    };


//==============================================================================
// 2.  THE ITERATOR
//==============================================================================

    // pointer_iterator
    //   class: an iterator over the elements of a Container, which lie side by
    // side; it holds a pointer to one.
    template<typename Pointer,
             typename Container>
    class pointer_iterator
    {
    public:
        // pointer
        //   type: Pointer.
        typedef Pointer pointer;

        // value_type
        //   type: the element, without const.
        typedef typename iterator_traits<Pointer>::value_type value_type;

        // reference
        //   type: a reference to the element.
        typedef typename iterator_traits<Pointer>::reference reference;

        // difference_type
        //   type: std::ptrdiff_t.
        typedef typename iterator_traits<Pointer>::difference_type
            difference_type;

        // iterator_category
        //   type: std's random access tag, which std's algorithms ask for and
        // re_std's iterator_traits reads as its own.
        typedef std_random_access_tag iterator_category;

        #if RE_STD_LANG_IS_CPP20_OR_HIGHER
            // iterator_concept
            //   type: std's contiguous tag: the elements lie side by side.
            typedef std_contiguous_tag iterator_concept;
        #endif

        // ---- construction ----

        /**
         * @brief Makes an iterator that refers to nothing.
         */
        RE_STD_CONSTEXPR
        pointer_iterator() RE_STD_NOEXCEPT
            : m_at()
        {}

        /**
         * @brief Makes an iterator to what a pointer points to.
         *
         * @param[in] _at  the pointer.
         */
        RE_STD_CONSTEXPR explicit
        pointer_iterator(
            Pointer _at
        ) RE_STD_NOEXCEPT
            : m_at(_at)
        {}

        /**
         * @brief Makes a const iterator from one that writes.
         *
         * @param[in] _other  the iterator.
         */
        template<typename Other>
        RE_STD_CONSTEXPR
        pointer_iterator(
            const pointer_iterator<Other, Container>& _other,
            typename pointer_iterator_widens<Other, Pointer>::type = 0
        ) RE_STD_NOEXCEPT
            : m_at(_other.base())
        {}

        // ---- access ----

        /**
         * @brief Gives the pointer.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR
        Pointer
        base() const RE_STD_NOEXCEPT
        {
            return m_at;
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
         * @brief Gives the pointer, for a member of the element.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR
        Pointer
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
        RE_STD_CONSTEXPR
        reference
        operator[](
            difference_type _count
        ) const RE_STD_NOEXCEPT
        {
            return m_at[_count];
        }

        // ---- steps ----

        /**
         * @brief Steps to the next element.
         *
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP14
        pointer_iterator&
        operator++() RE_STD_NOEXCEPT
        {
            ++m_at;

            return *this;
        }

        /**
         * @brief Steps to the next element.
         *
         * @return the iterator before the step.
         */
        RE_STD_CONSTEXPR_CPP14
        pointer_iterator
        operator++(
            int
        ) RE_STD_NOEXCEPT
        {
            return pointer_iterator(m_at++);
        }

        /**
         * @brief Steps to the element before.
         *
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP14
        pointer_iterator&
        operator--() RE_STD_NOEXCEPT
        {
            --m_at;

            return *this;
        }

        /**
         * @brief Steps to the element before.
         *
         * @return the iterator before the step.
         */
        RE_STD_CONSTEXPR_CPP14
        pointer_iterator
        operator--(
            int
        ) RE_STD_NOEXCEPT
        {
            return pointer_iterator(m_at--);
        }

        /**
         * @brief Steps some places on.
         *
         * @param[in] _count  how many places.
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP14
        pointer_iterator&
        operator+=(
            difference_type _count
        ) RE_STD_NOEXCEPT
        {
            m_at += _count;

            return *this;
        }

        /**
         * @brief Steps some places back.
         *
         * @param[in] _count  how many places.
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP14
        pointer_iterator&
        operator-=(
            difference_type _count
        ) RE_STD_NOEXCEPT
        {
            m_at -= _count;

            return *this;
        }

        /**
         * @brief Gives the iterator some places on.
         *
         * @param[in] _count  how many places.
         * @return the iterator.
         */
        RE_STD_CONSTEXPR
        pointer_iterator
        operator+(
            difference_type _count
        ) const RE_STD_NOEXCEPT
        {
            return pointer_iterator(m_at + _count);
        }

        /**
         * @brief Gives the iterator some places back.
         *
         * @param[in] _count  how many places.
         * @return the iterator.
         */
        RE_STD_CONSTEXPR
        pointer_iterator
        operator-(
            difference_type _count
        ) const RE_STD_NOEXCEPT
        {
            return pointer_iterator(m_at - _count);
        }

    private:
        Pointer m_at;
    };


//==============================================================================
// 3.  ITERATORS TOGETHER
//==============================================================================

    /**
     * @brief Gives the iterator some places on.
     *
     * @param[in] _count  how many places.
     * @param[in] _at     the iterator.
     * @return the iterator.
     */
    template<typename Pointer,
             typename Container>
    RE_STD_CONSTEXPR
    pointer_iterator<Pointer, Container>
    operator+(
        typename pointer_iterator<Pointer, Container>::difference_type _count,
        const pointer_iterator<Pointer, Container>& _at
    ) RE_STD_NOEXCEPT
    {
        return _at + _count;
    }

    /**
     * @brief Counts the places from one iterator to another.
     *
     * @param[in] _lhs  the left iterator.
     * @param[in] _rhs  the right iterator.
     * @return the places from _rhs to _lhs.
     */
    template<typename Left,
             typename Right,
             typename Container>
    RE_STD_CONSTEXPR
    std::ptrdiff_t
    operator-(
        const pointer_iterator<Left, Container>&  _lhs,
        const pointer_iterator<Right, Container>& _rhs
    ) RE_STD_NOEXCEPT
    {
        return _lhs.base() - _rhs.base();
    }

    /**
     * @brief Tests whether one iterator is at the same place as another.
     *
     * @param[in] _lhs  the left iterator.
     * @param[in] _rhs  the right iterator.
     * @return true when it is.
     */
    template<typename Left,
             typename Right,
             typename Container>
    RE_STD_CONSTEXPR
    bool
    operator==(
        const pointer_iterator<Left, Container>&  _lhs,
        const pointer_iterator<Right, Container>& _rhs
    ) RE_STD_NOEXCEPT
    {
        return _lhs.base() == _rhs.base();
    }

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Orders two iterators.
     *
     * @param[in] _lhs  the left iterator.
     * @param[in] _rhs  the right iterator.
     * @return the order of their places.
     */
    template<typename Left,
             typename Right,
             typename Container>
    constexpr
    std::strong_ordering
    operator<=>(
        const pointer_iterator<Left, Container>&  _lhs,
        const pointer_iterator<Right, Container>& _rhs
    ) noexcept
    {
        return _lhs.base() <=> _rhs.base();
    }

#else

    /**
     * @brief Tests whether one iterator is elsewhere than another.
     *
     * @param[in] _lhs  the left iterator.
     * @param[in] _rhs  the right iterator.
     * @return true when it is.
     */
    template<typename Left,
             typename Right,
             typename Container>
    RE_STD_CONSTEXPR
    bool
    operator!=(
        const pointer_iterator<Left, Container>&  _lhs,
        const pointer_iterator<Right, Container>& _rhs
    ) RE_STD_NOEXCEPT
    {
        return _lhs.base() != _rhs.base();
    }

    /**
     * @brief Tests whether one iterator is before another.
     *
     * @param[in] _lhs  the left iterator.
     * @param[in] _rhs  the right iterator.
     * @return true when it is.
     */
    template<typename Left,
             typename Right,
             typename Container>
    RE_STD_CONSTEXPR
    bool
    operator<(
        const pointer_iterator<Left, Container>&  _lhs,
        const pointer_iterator<Right, Container>& _rhs
    ) RE_STD_NOEXCEPT
    {
        return _lhs.base() < _rhs.base();
    }

    /**
     * @brief Tests whether one iterator is not after another.
     *
     * @param[in] _lhs  the left iterator.
     * @param[in] _rhs  the right iterator.
     * @return true when it is.
     */
    template<typename Left,
             typename Right,
             typename Container>
    RE_STD_CONSTEXPR
    bool
    operator<=(
        const pointer_iterator<Left, Container>&  _lhs,
        const pointer_iterator<Right, Container>& _rhs
    ) RE_STD_NOEXCEPT
    {
        return _lhs.base() <= _rhs.base();
    }

    /**
     * @brief Tests whether one iterator is after another.
     *
     * @param[in] _lhs  the left iterator.
     * @param[in] _rhs  the right iterator.
     * @return true when it is.
     */
    template<typename Left,
             typename Right,
             typename Container>
    RE_STD_CONSTEXPR
    bool
    operator>(
        const pointer_iterator<Left, Container>&  _lhs,
        const pointer_iterator<Right, Container>& _rhs
    ) RE_STD_NOEXCEPT
    {
        return _lhs.base() > _rhs.base();
    }

    /**
     * @brief Tests whether one iterator is not before another.
     *
     * @param[in] _lhs  the left iterator.
     * @param[in] _rhs  the right iterator.
     * @return true when it is.
     */
    template<typename Left,
             typename Right,
             typename Container>
    RE_STD_CONSTEXPR
    bool
    operator>=(
        const pointer_iterator<Left, Container>&  _lhs,
        const pointer_iterator<Right, Container>& _rhs
    ) RE_STD_NOEXCEPT
    {
        return _lhs.base() >= _rhs.base();
    }

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

}  // internal

}  // re_std


#endif  // RE_STD_ITERATOR_POINTER_ITERATOR_HPP
