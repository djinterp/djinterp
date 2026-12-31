/*******************************************************************************
* re_std [iterator]                                         counted_iterator.hpp
*
* counted_iterator class header:
*   counted_iterator - an iterator that carries its own remaining length.
*
*   WHY THIS EXISTS.
*   It turns "the first n elements" into a RANGE without needing a second
* iterator.  Advancing an ordinary iterator n times to find the end is O(n)
* for a non-random-access iterator and impossible for an input iterator that
* cannot be traversed twice.  counted_iterator carries the count instead and
* reports exhaustion by comparing equal to default_sentinel.
*
*   THE COUNT RUNS DOWN, NOT UP.  count() is the number of steps REMAINING, so
* it decrements on ++ and increments on --.  Reaching zero is what makes the
* iterator equal to default_sentinel.
*
*   operator- BETWEEN TWO counted_iteratorS IS REVERSED, and this is the one
* piece of the interface that reliably surprises people:
*
*       a - b   ==   b.count() - a.count()
*
*   That is not a typo in the standard.  Counts run DOWN, so the iterator that
* has advanced further has the SMALLER count; subtracting the counts in the
* obvious order would give the distance with the wrong sign.  There is a test
* for this precisely because it looks like a bug.
*
*   PRECONDITION: never advance past the count.  std leaves that undefined and
* re_std does the same rather than paying for a check on every increment; the
* whole point of the adaptor is that the bound is known, so overshooting it is
* a caller error, not a case to handle.
*
*   STD IS C++20; re_std IS C++11 - a nine-year back-port.  std specifies it in
* terms of the C++20 iterator concepts, but the adaptor itself needs only
* iterator_traits, which re_std has from C++11.
*
* HOW TO USE
* ----------
*   Include this header for re_std::counted_iterator, re_std::iterator_type and
* re_std::operator, part of re_std's <iterator>; it needs C++11 or later.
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
* path:      /include/re_std/cpp/iterator/counted_iterator.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_ITERATOR_COUNTED_ITERATOR_HPP
#define RE_STD_ITERATOR_COUNTED_ITERATOR_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../type_traits/type_traits.hpp"  // type_traits
#include "../utility/utility.hpp"          // operator
#include "../memory/addressof.hpp"         // addressof
#include "./iterator_traits.hpp"           // iterator_traits
#include "./default_sentinel.hpp"          // default_sentinel_t


namespace re_std
{

// counted_iterator
//   class: adapts Iter, carrying the number of steps remaining.
template<typename Iter>
class counted_iterator
{
    // traits
    //   type: iterator_traits<Iter>, which the member types repeat.
    typedef iterator_traits<Iter> traits;

    Iter                             m_current;
    typename traits::difference_type m_length;

public:
    // iterator_type
    //   type: Iter, the iterator adapted.
    typedef Iter iterator_type;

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
     * @brief Makes a counted_iterator with a value-initialized iterator and a
     *        count of 0.
     */
    RE_STD_CONSTEXPR
    counted_iterator()
        : m_current(),
          m_length(0)
    {}

    /**
     * @brief Makes a counted_iterator over _it with _n steps left.
     *
     * @param[in] _it  the iterator.
     * @param[in] _n   the steps left.
     * @pre    _n is not negative.
     */
    RE_STD_CONSTEXPR
    counted_iterator(
        Iter            _it,
        difference_type _n
    )
        : m_current(_it),
          m_length(_n)
    {}

    /**
     * @brief Returns the wrapped iterator.
     *
     * @return it.
     */
    RE_STD_CONSTEXPR
    const Iter& base() const
    {
        return m_current;
    }

    /**
     * @brief Returns the steps left, not the steps taken.
     *
     * @return the count.
     */
    RE_STD_CONSTEXPR
    difference_type count() const RE_STD_NOEXCEPT
    {
        return m_length;
    }

    /**
     * @brief Dereferences the wrapped iterator.
     *
     * @note    RE_STD_CONSTEXPR_CPP14, not RE_STD_CONSTEXPR: at C++11 constexpr
     *          on a member function implies const, so the two overloads would
     *          be one signature and the class would not compile. C++14 dropped
     *          that (N3598).
     *
     * @pre count() > 0.
     * @return *base().
     */
    RE_STD_CONSTEXPR_CPP14
    reference operator*()
    {
        return *m_current;
    }

    /**
     * @brief Dereferences the wrapped iterator, through a const
     *        counted_iterator.
     *
     * @pre count() > 0.
     * @return *base().
     */
    RE_STD_CONSTEXPR
    reference operator*() const
    {
        return *m_current;
    }

    /**
     * @brief Returns the wrapped iterator, for member access.
     *
     * @return it.
     */
    RE_STD_CONSTEXPR
    pointer operator->() const
    {
        return m_current;
    }

    /**
     * @brief Steps forward, one step fewer left.
     *
     * @pre count() > 0.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14
    counted_iterator& operator++()
    {
        ++m_current;
        --m_length;

        return *this;
    }

    /**
     * @brief Steps forward (postfix).
     *
     * @pre count() > 0.
     * @return the iterator before.
     */
    RE_STD_CONSTEXPR_CPP14
    counted_iterator operator++(
        int
    )
    {
        counted_iterator tmp = *this;
        ++(*this);

        return tmp;
    }

    /**
     * @brief Steps back, one step more left.
     *
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14
    counted_iterator& operator--()
    {
        --m_current;
        ++m_length;

        return *this;
    }

    /**
     * @brief Steps back (postfix).
     *
     * @return the iterator before.
     */
    RE_STD_CONSTEXPR_CPP14
    counted_iterator operator--(
        int
    )
    {
        counted_iterator tmp = *this;
        --(*this);

        return tmp;
    }

    /**
     * @brief Moves forward by _n, _n steps fewer left.
     *
     * @param[in] _n  the distance.
     * @pre    _n <= count().
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14
    counted_iterator& operator+=(
        difference_type _n
    )
    {
        m_current += _n;
        m_length  -= _n;

        return *this;
    }

    /**
     * @brief Moves back by _n, _n steps more left.
     *
     * @param[in] _n  the distance.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14
    counted_iterator& operator-=(
        difference_type _n
    )
    {
        m_current -= _n;
        m_length  += _n;

        return *this;
    }

    /**
     * @brief Returns the counted_iterator _n ahead.
     *
     * @param[in] _n  the distance.
     * @pre    _n <= count().
     * @return the new iterator.
     */
    RE_STD_CONSTEXPR
    counted_iterator operator+(
        difference_type _n
    ) const
    {
        return counted_iterator(m_current + _n,
                                m_length - _n);
    }

    /**
     * @brief Returns the counted_iterator _n back.
     *
     * @param[in] _n  the distance.
     * @return the new iterator.
     */
    RE_STD_CONSTEXPR
    counted_iterator operator-(
        difference_type _n
    ) const
    {
        return counted_iterator(m_current - _n,
                                m_length + _n);
    }

    /**
     * @brief Returns the element _n ahead.
     *
     * @param[in] _n  the distance.
     * @pre    _n < count().
     * @return base()[_n].
     */
    RE_STD_CONSTEXPR
    reference operator[](
        difference_type _n
    ) const
    {
        return m_current[_n];
    }
};

/**
 * @brief Measures the distance from _b to _a by their counts, reversed on
 *        purpose: counts run down, so the one further on has the smaller count.
 *
 * @param[in] _a  the left iterator.
 * @param[in] _b  the right iterator.
 * @return _b.count() - _a.count().
 */
template<typename Iter1,
         typename Iter2>
RE_STD_CONSTEXPR
typename iterator_traits<Iter2>::difference_type
operator-(
    const counted_iterator<Iter1>& _a,
    const counted_iterator<Iter2>& _b
)
{
    return _b.count() - _a.count();
}

/**
 * @brief Measures the distance from the end to _a: negative, as std says.
 *
 * @param[in] _a  the iterator.
 * @return -_a.count().
 */
template<typename Iter>
RE_STD_CONSTEXPR
typename iterator_traits<Iter>::difference_type
operator-(
    const counted_iterator<Iter>& _a,
    default_sentinel_t
)
{
    return -_a.count();
}

/**
 * @brief Measures the distance from _b to the end.
 *
 * @param[in] _b  the iterator.
 * @return _b.count().
 */
template<typename Iter>
RE_STD_CONSTEXPR
typename iterator_traits<Iter>::difference_type
operator-(
    default_sentinel_t,
    const counted_iterator<Iter>& _b
)
{
    return _b.count();
}

/**
 * @brief Returns the counted_iterator _n ahead of _it, the distance on the
 *        left.
 *
 * @param[in] _n   the distance.
 * @param[in] _it  the iterator.
 * @return _it + _n.
 */
template<typename Iter>
RE_STD_CONSTEXPR
counted_iterator<Iter>
operator+(
    typename iterator_traits<Iter>::difference_type _n,
    const counted_iterator<Iter>&                   _it
)
{
    return _it + _n;
}

// ---- comparisons ---------------------------------------------------------
//   two counted_iterators compare by COUNT, not by the underlying iterator:
// that is what makes the comparison valid for input iterators, whose
// underlying == may not be meaningful across copies.

/**
 * @brief Tests two counted_iterators over one range for the same position, by
 *        their counts.
 *
 * @param[in] _a  the left iterator.
 * @param[in] _b  the right iterator.
 * @return _a.count() == _b.count().
 */
template<typename Iter1,
         typename Iter2>
RE_STD_CONSTEXPR
bool
operator==(
    const counted_iterator<Iter1>& _a,
    const counted_iterator<Iter2>& _b
)
{
    return _a.count() == _b.count();
}

/**
 * @brief Tests two counted_iterators for different positions, by their counts.
 *
 * @param[in] _a  the left iterator.
 * @param[in] _b  the right iterator.
 * @return _a.count() != _b.count().
 */
template<typename Iter1,
         typename Iter2>
RE_STD_CONSTEXPR
bool
operator!=(
    const counted_iterator<Iter1>& _a,
    const counted_iterator<Iter2>& _b
)
{
    return _a.count() != _b.count();
}

/**
 * @brief Orders two counted_iterators with < by position: their counts,
 *        reversed.
 *
 * @param[in] _a  the left iterator.
 * @param[in] _b  the right iterator.
 * @return _b.count() < _a.count().
 */
template<typename Iter1,
         typename Iter2>
RE_STD_CONSTEXPR
bool
operator<(
    const counted_iterator<Iter1>& _a,
    const counted_iterator<Iter2>& _b
)
{
    return _b.count() < _a.count();
}

/**
 * @brief Orders two counted_iterators with > by position: their counts,
 *        reversed.
 *
 * @param[in] _a  the left iterator.
 * @param[in] _b  the right iterator.
 * @return _b.count() > _a.count().
 */
template<typename Iter1,
         typename Iter2>
RE_STD_CONSTEXPR
bool
operator>(
    const counted_iterator<Iter1>& _a,
    const counted_iterator<Iter2>& _b
)
{
    return _b.count() > _a.count();
}

/**
 * @brief Orders two counted_iterators with <= by position: their counts,
 *        reversed.
 *
 * @param[in] _a  the left iterator.
 * @param[in] _b  the right iterator.
 * @return _b.count() <= _a.count().
 */
template<typename Iter1,
         typename Iter2>
RE_STD_CONSTEXPR
bool
operator<=(
    const counted_iterator<Iter1>& _a,
    const counted_iterator<Iter2>& _b
)
{
    return _b.count() <= _a.count();
}

/**
 * @brief Orders two counted_iterators with >= by position: their counts,
 *        reversed.
 *
 * @param[in] _a  the left iterator.
 * @param[in] _b  the right iterator.
 * @return _b.count() >= _a.count().
 */
template<typename Iter1,
         typename Iter2>
RE_STD_CONSTEXPR
bool
operator>=(
    const counted_iterator<Iter1>& _a,
    const counted_iterator<Iter2>& _b
)
{
    return _b.count() >= _a.count();
}

/**
 * @brief Tests whether the counted_iterator is exhausted.
 *
 * @param[in] _a  the iterator.
 * @return _a.count() == 0.
 */
template<typename Iter>
RE_STD_CONSTEXPR
bool
operator==(
    const counted_iterator<Iter>& _a,
    default_sentinel_t
)
{
    return _a.count() == 0;
}

/**
 * @brief Tests whether the counted_iterator is exhausted, the sentinel on the
 *        left.
 *
 * @param[in] _a  the iterator.
 * @return _a.count() == 0.
 */
template<typename Iter>
RE_STD_CONSTEXPR
bool
operator==(
    default_sentinel_t,
    const counted_iterator<Iter>& _a
)
{
    return _a.count() == 0;
}

/**
 * @brief Tests whether the counted_iterator has steps left.
 *
 * @param[in] _a  the iterator.
 * @return _a.count() != 0.
 */
template<typename Iter>
RE_STD_CONSTEXPR
bool
operator!=(
    const counted_iterator<Iter>& _a,
    default_sentinel_t
)
{
    return _a.count() != 0;
}

/**
 * @brief Tests whether the counted_iterator has steps left, the sentinel on the
 *        left.
 *
 * @param[in] _a  the iterator.
 * @return _a.count() != 0.
 */
template<typename Iter>
RE_STD_CONSTEXPR
bool
operator!=(
    default_sentinel_t,
    const counted_iterator<Iter>& _a
)
{
    return _a.count() != 0;
}

}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ITERATOR_COUNTED_ITERATOR_HPP
