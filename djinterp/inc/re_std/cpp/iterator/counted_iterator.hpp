/*******************************************************************************
* djinterp [re_std]                                         counted_iterator.hpp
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
* path:      /inc/re_std/cpp/iterator/counted_iterator.hpp
* link(s):   TBA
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

    RE_STD_CONSTEXPR
    counted_iterator()
        : m_current(),
          m_length(0)
    {}

    RE_STD_CONSTEXPR
    counted_iterator(
        Iter            _it,
        difference_type _n
    )
        : m_current(_it),
          m_length(_n)
    {}

    RE_STD_CONSTEXPR
    const Iter& base() const
    {
        return m_current;
    }

    //   steps REMAINING, not steps taken.
    RE_STD_CONSTEXPR
    difference_type count() const RE_STD_NOEXCEPT
    {
        return m_length;
    }

    //   the non-const overload is RE_STD_CONSTEXPR_CPP14, not RE_STD_CONSTEXPR, and
    // that is not a stylistic choice: in C++11 `constexpr` on a member
    // function IMPLIES const, so marking both overloads RE_STD_CONSTEXPR makes
    // them the same signature and the class fails to compile - at C++11 only.
    // C++14 dropped the implication (N3598), which is why the pair is legal
    // from there.  Caught by the tier matrix; it compiles cleanly at every
    // other tier.
    RE_STD_CONSTEXPR_CPP14
    reference operator*()
    {
        return *m_current;
    }

    RE_STD_CONSTEXPR
    reference operator*() const
    {
        return *m_current;
    }

    RE_STD_CONSTEXPR
    pointer operator->() const
    {
        return m_current;
    }

    RE_STD_CONSTEXPR_CPP14
    counted_iterator& operator++()
    {
        ++m_current;
        --m_length;

        return *this;
    }

    RE_STD_CONSTEXPR_CPP14
    counted_iterator operator++(
        int
    )
    {
        counted_iterator tmp = *this;
        ++(*this);

        return tmp;
    }

    RE_STD_CONSTEXPR_CPP14
    counted_iterator& operator--()
    {
        --m_current;
        ++m_length;

        return *this;
    }

    RE_STD_CONSTEXPR_CPP14
    counted_iterator operator--(
        int
    )
    {
        counted_iterator tmp = *this;
        --(*this);

        return tmp;
    }

    RE_STD_CONSTEXPR_CPP14
    counted_iterator& operator+=(
        difference_type _n
    )
    {
        m_current += _n;
        m_length  -= _n;

        return *this;
    }

    RE_STD_CONSTEXPR_CPP14
    counted_iterator& operator-=(
        difference_type _n
    )
    {
        m_current -= _n;
        m_length  += _n;

        return *this;
    }

    RE_STD_CONSTEXPR
    counted_iterator operator+(
        difference_type _n
    ) const
    {
        return counted_iterator(m_current + _n,
                                m_length - _n);
    }

    RE_STD_CONSTEXPR
    counted_iterator operator-(
        difference_type _n
    ) const
    {
        return counted_iterator(m_current - _n,
                                m_length + _n);
    }

    RE_STD_CONSTEXPR
    reference operator[](
        difference_type _n
    ) const
    {
        return m_current[_n];
    }
};

// operator- (counted_iterator, counted_iterator)
//   function: distance between two counted iterators.  REVERSED on purpose -
// counts run down, so the further-advanced iterator has the smaller count.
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

// operator- (counted_iterator, default_sentinel_t)
//   function: negative distance to the end - std specifies this sign.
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

//   exhaustion.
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
