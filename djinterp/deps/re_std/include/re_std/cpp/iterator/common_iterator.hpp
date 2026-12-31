/*******************************************************************************
* re_std [iterator]                                          common_iterator.hpp
*
* common_iterator class header:
*   common_iterator - erases an iterator/sentinel pair into a single type.
*
*   WHY IT IS NEEDED.
*   A C++20 range may end at a SENTINEL whose type differs from its iterator's.
* That is efficient - the sentinel can be an empty type testing a null
* terminator - but it is incompatible with every pre-C++20 algorithm, all of
* which take two iterators of the SAME type. common_iterator holds either an
* iterator or a sentinel in one type, so `common_iterator<I,S>(first)` and
* `common_iterator<I,S>(last)` form a pair the old algorithms accept.
*
*   THE STORAGE IS A TAGGED UNION, and it has to be: I and S are unrelated
* types, only one is ever live, and a struct holding both would require S to
* be default-constructible and would pay for the larger of the two plus
* padding on every copy. The union means the object is exactly as big as the
* larger alternative.
*
*   THE COMPARISON RULES ARE THE SUBTLE PART.
*     iterator vs iterator  -> compare the iterators
*     iterator vs sentinel  -> compare iterator against sentinel (the real test)
*     sentinel vs sentinel  -> TRUE, unconditionally
*
*   That last one is easy to get wrong by trying to compare the sentinels
*   themselves. Two common_iterators both holding a sentinel both denote the
*   end of the range, so they are equal whatever the sentinels contain - and S
*   is not required to be equality-comparable with itself at all, so comparing
*   them may not even compile.
*
*   PRECONDITION: dereferencing or incrementing while holding the SENTINEL is
* undefined. It is the end; there is nothing there. std says the same.
*
*   STD IS C++20; re_std IS C++11 - a nine-year back-port. std specifies it
* with the C++20 iterator concepts, but the adaptor itself needs only
* iterator_traits and a union, both available at C++11.
*
* HOW TO USE
* ----------
*   Include this header for re_std::common_iterator, part of re_std's
* <iterator>; it needs C++11 or later.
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
* path:      /include/re_std/cpp/iterator/common_iterator.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_ITERATOR_COMMON_ITERATOR_HPP
#define RE_STD_ITERATOR_COMMON_ITERATOR_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../type_traits/type_traits.hpp"  // type_traits
#include "../utility/utility.hpp"          // operator
#include "../memory/addressof.hpp"         // addressof
#include "./iterator_traits.hpp"           // iterator_traits


namespace re_std
{

// common_iterator
//   class: holds either an Iter or a Sent, presenting one iterator type.
template<typename Iter,
         typename Sent>
class common_iterator
{
    // traits
    //   type: iterator_traits<Iter>, which the member types repeat.
    typedef iterator_traits<Iter> traits;

    // anonymous union
    //   union: the iterator or the sentinel, as m_is_iter says.
    union
    {
        Iter m_iter;
        Sent m_sent;
    };
    bool m_is_iter;

    /**
     * @brief Destroys the member alive: the iterator or the sentinel.
     */
    void m_destroy()
    {
        if (m_is_iter)
        {
            m_iter.~Iter();
        }
        else
        {
            m_sent.~Sent();
        }

        return;
    }

    /**
     * @brief Copy-constructs, in place, the member alive in _other.
     *
     * @param[in] _other  the common_iterator to copy.
     * @pre    No member is alive here.
     */
    void m_construct_from(
        const common_iterator& _other
    )
    {
        m_is_iter = _other.m_is_iter;
        if (m_is_iter)
        {
            ::new (static_cast<void*>(re_std::addressof(m_iter)))
                Iter(_other.m_iter);
        }
        else
        {
            ::new (static_cast<void*>(re_std::addressof(m_sent)))
                Sent(_other.m_sent);
        }

        return;
    }

public:
    // value_type
    //   type: Iter's value type.
    typedef typename traits::value_type value_type;

    // difference_type
    //   type: Iter's difference type.
    typedef typename traits::difference_type difference_type;

    // reference
    //   type: Iter's reference.
    typedef typename traits::reference reference;

    // pointer
    //   type: Iter's pointer.
    typedef typename traits::pointer pointer;

    // iterator_category
    //   type: Iter's iterator category.
    typedef typename traits::iterator_category iterator_category;

    /**
     * @brief Makes a common_iterator holding a value-initialized iterator.
     */
    common_iterator()
        : m_iter(),
          m_is_iter(true)
    {}

    /**
     * @brief Makes a common_iterator holding the iterator _it.
     *
     * @param[in] _it  the iterator.
     */
    common_iterator(
        Iter _it
    )
        : m_iter(_it),
          m_is_iter(true)
    {}

    /**
     * @brief Makes a common_iterator holding the sentinel _se.
     *
     * @param[in] _se  the sentinel.
     */
    common_iterator(
        Sent _se
    )
        : m_sent(_se),
          m_is_iter(false)
    {}

    /**
     * @brief Copies _other: the iterator or the sentinel it holds.
     *
     * @param[in] _other  the common_iterator to copy.
     */
    common_iterator(
        const common_iterator& _other
    )
    {
        m_construct_from(_other);
    }

    /**
     * @brief Copy-assigns: destroys what it holds, then copies what _other
     *        holds.
     *
     * @param[in] _other  the common_iterator to copy.
     * @return *this.
     */
    common_iterator& operator=(
        const common_iterator& _other
    )
    {
        if (this != &_other)
        {
            m_destroy();
            m_construct_from(_other);
        }

        return *this;
    }

    /**
     * @brief Destroys the iterator or sentinel held.
     */
    ~common_iterator()
    {
        m_destroy();
    }

    /**
     * @brief Dereferences the iterator held.
     *
     * @note    Undefined while it holds the sentinel; the header says why it is
     *          not checked.
     *
     * @pre It holds the iterator.
     * @return *iter().
     */
    reference operator*()
    {
        return *m_iter;
    }

    /**
     * @brief Dereferences the iterator held, through a const common_iterator.
     *
     * @pre It holds the iterator.
     * @return *iter().
     */
    reference operator*() const
    {
        return *m_iter;
    }

    /**
     * @brief Returns the iterator held, for member access.
     *
     * @pre It holds the iterator.
     * @return the iterator.
     */
    pointer operator->() const
    {
        return m_iter;
    }

    /**
     * @brief Steps the iterator held.
     *
     * @pre It holds the iterator.
     * @return *this.
     */
    common_iterator& operator++()
    {
        ++m_iter;

        return *this;
    }

    /**
     * @brief Steps the iterator held (postfix).
     *
     * @pre It holds the iterator.
     * @return the common_iterator before.
     */
    common_iterator operator++(
        int
    )
    {
        common_iterator tmp = *this;
        ++m_iter;

        return tmp;
    }

    /**
     * @brief Tests whether it holds the iterator, not the sentinel.
     *
     * @return true when it does.
     */
    bool holds_iterator() const RE_STD_NOEXCEPT
    {
        return m_is_iter;
    }

    /**
     * @brief Returns the iterator held.
     *
     * @pre It holds the iterator.
     * @return the iterator.
     */
    const Iter& iter() const
    {
        return m_iter;
    }

    /**
     * @brief Returns the sentinel held.
     *
     * @pre It holds the sentinel.
     * @return the sentinel.
     */
    const Sent& sent() const
    {
        return m_sent;
    }
};

/**
 * @brief Compares two common_iterators: two iterators by ==, an iterator and a
 *        sentinel by ==, and two sentinels as equal.
 *
 * @note    Two sentinels are equal unconditionally: both mean the end, and the
 *          header says why comparing them would be wrong.
 *
 * @param[in] _a  the left one.
 * @param[in] _b  the right one.
 * @return true when they denote the same position.
 */
template<typename Iter,
         typename Sent>
bool
operator==(
    const common_iterator<Iter, Sent>& _a,
    const common_iterator<Iter, Sent>& _b
)
{
    if (_a.holds_iterator() && _b.holds_iterator())
    {
        return _a.iter() == _b.iter();
    }

    if (!_a.holds_iterator() && !_b.holds_iterator())
    {
        //   both denote the end. S need not even be comparable with itself.
        return true;
    }

    return _a.holds_iterator() ? (_a.iter() == _b.sent())
                              : (_b.iter() == _a.sent());
}

/**
 * @brief Compares two common_iterators for inequality.
 *
 * @param[in] _a  the left one.
 * @param[in] _b  the right one.
 * @return !(_a == _b).
 */
template<typename Iter,
         typename Sent>
bool
operator!=(
    const common_iterator<Iter, Sent>& _a,
    const common_iterator<Iter, Sent>& _b
)
{
    return !(_a == _b);
}

}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ITERATOR_COMMON_ITERATOR_HPP
