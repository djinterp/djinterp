/*******************************************************************************
* djinterp [re_std]                                         reverse_iterator.hpp
*
* reverse_iterator class header:
* iterator adaptor that wraps a bidirectional (or random-access)
* iterator and presents the inverse traversal: ++r is conceptually
* --base, *r dereferences the element BEFORE the wrapped iterator's
* current position.
*
* the off-by-one rule:
*
*   reverse_iterator's stored base() points one PAST the logical
*   element it dereferences. So:
*
*       r.base() == it          implies *r == *(it - 1)
*
*   This is why rbegin() = reverse_iterator(end()) and rend() =
*   reverse_iterator(begin()): the past-the-end iterator becomes the
*   first reverse element, and begin becomes the past-the-end-of-
*   reverse position.
*
* surface:
*   - default ctor, value ctor, converting copy ctor from
*     reverse_iterator<U>
*   - operator*, operator->, operator[]
*   - operator++, --, +=, -=, +, -
*   - base()
*   - the standard six relational operators
*
* levels: C++98 and up. Below C++11, operator- takes two reverse iterators
* over one iterator type, as std's did in C++98: the mixed form needs
* decltype to name its result.
*
* constexpr availability:
*   - non-mutating ops (default ctor, value ctor, base, etc.) are
*     `constexpr` on every tier from C++11+.
*   - mutating ops (op++, op--, op+=, op-=, even op*, op->, op[] —
*     because they internally mutate a local copy of base) are only
*     `constexpr` on C++14+. C++11 forbids constexpr non-static
*     non-const member functions, so they are unqualified there.
*     Local RE_STD_CONSTEXPR_CPP14 macro below; gated on
*     RE_STD_LANG_IS_CPP14_OR_HIGHER.
*
* HOW TO USE
* ----------
*   Include this header for re_std::iterator_type and re_std::operator, part of
* re_std's <iterator>.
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
* path:      /inc/re_std/cpp/iterator/reverse_iterator.hpp
* link(s):   TBA
* author(s): re_std contributors                             created: 2026.05.08
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_ITERATOR_REVERSE_ITERATOR_HPP
#define RE_STD_ITERATOR_REVERSE_ITERATOR_HPP 1

// re_std
#include "../../config.hpp"       // RE_STD_* configuration
#include "./iterator_traits.hpp"  // iterator_traits


namespace re_std
{

// reverse_iterator
//   class: iterator adaptor that walks its iterator's range backwards.
template<typename Iter>
class reverse_iterator
{
public:
    // iterator_type
    //   type: Iter, the iterator adapted.
    typedef Iter iterator_type;

    // iterator_category
    //   type: Iter's iterator category.
    typedef typename iterator_traits<Iter>::iterator_category iterator_category;

    // value_type
    //   type: Iter's value type.
    typedef typename iterator_traits<Iter>::value_type value_type;

    // difference_type
    //   type: Iter's difference type.
    typedef typename iterator_traits<Iter>::difference_type difference_type;

    // pointer
    //   type: Iter's pointer.
    typedef typename iterator_traits<Iter>::pointer pointer;

    // reference
    //   type: Iter's reference.
    typedef typename iterator_traits<Iter>::reference reference;

protected:
    Iter current;

public:
    // ---- constructors ----

    RE_STD_CONSTEXPR
    reverse_iterator()
        : current()
    {}

    RE_STD_CONSTEXPR explicit
    reverse_iterator(
        iterator_type _x
    )
        : current(_x)
    {}

    template<typename U>
    RE_STD_CONSTEXPR
    reverse_iterator(
        const reverse_iterator<U>& _o
    )
        : current(_o.base())
    {}

    template<typename U>
    RE_STD_CONSTEXPR_CPP14
    reverse_iterator& operator=(
        const reverse_iterator<U>& _o
    )
    {
        current = _o.base();

        return *this;
    }

    // ---- access ----

    RE_STD_CONSTEXPR
    iterator_type base() const
    {
        return current;
    }

    RE_STD_CONSTEXPR_CPP14
    reference operator*() const
    {
        // off-by-one: r.current points one past the logical element.
        Iter tmp = current;

        return *--tmp;
    }

    RE_STD_CONSTEXPR_CPP14
    pointer operator->() const
    {
        Iter tmp = current;
        --tmp;

        return m_to_pointer(tmp);
    }

    RE_STD_CONSTEXPR_CPP14
    reference operator[](
        difference_type _n
    ) const
    {
        return *(*this + _n);
    }

    // ---- arithmetic ----

    RE_STD_CONSTEXPR_CPP14
    reverse_iterator& operator++()
    {
        --current;

        return *this;
    }

    RE_STD_CONSTEXPR_CPP14
    reverse_iterator operator++(
        int
    )
    {
        reverse_iterator r = *this;
        --current;

        return r;
    }

    RE_STD_CONSTEXPR_CPP14
    reverse_iterator& operator--()
    {
        ++current;

        return *this;
    }

    RE_STD_CONSTEXPR_CPP14
    reverse_iterator operator--(
        int
    )
    {
        reverse_iterator r = *this;
        ++current;

        return r;
    }

    RE_STD_CONSTEXPR_CPP14
    reverse_iterator operator+(
        difference_type _n
    ) const
    {
        return reverse_iterator(current - _n);
    }

    RE_STD_CONSTEXPR_CPP14
    reverse_iterator& operator+=(
        difference_type _n
    )
    {
        current -= _n;

        return *this;
    }

    RE_STD_CONSTEXPR_CPP14
    reverse_iterator operator-(
        difference_type _n
    ) const
    {
        return reverse_iterator(current + _n);
    }

    RE_STD_CONSTEXPR_CPP14
    reverse_iterator& operator-=(
        difference_type _n
    )
    {
        current += _n;

        return *this;
    }

private:
    // operator-> helper: raw pointer pass-through, class iterator
    // dispatch via member operator->.
    template<typename T>
    static RE_STD_CONSTEXPR
    T* m_to_pointer(
        T* _p
    )
    {
        return _p;
    }

    template<typename It>
    static RE_STD_CONSTEXPR_CPP14
    pointer m_to_pointer(
        It _it
    )
    {
        return _it.operator->();
    }
};

// ---- non-member relational ----

template<typename A,
         typename B>
RE_STD_CONSTEXPR
bool
operator==(
    const reverse_iterator<A>& _x,
    const reverse_iterator<B>& _y
)
{
    return _x.base() == _y.base();
}

template<typename A,
         typename B>
RE_STD_CONSTEXPR
bool
operator!=(
    const reverse_iterator<A>& _x,
    const reverse_iterator<B>& _y
)
{
    return _x.base() != _y.base();
}

// FLIPPED ordering: r1 < r2 iff base(r1) > base(r2). The reverse
// iterator at the larger base is the "earlier" one in reverse order.
template<typename A,
         typename B>
RE_STD_CONSTEXPR
bool
operator<(
    const reverse_iterator<A>& _x,
    const reverse_iterator<B>& _y
)
{
    return _x.base() > _y.base();
}

template<typename A,
         typename B>
RE_STD_CONSTEXPR
bool
operator>(
    const reverse_iterator<A>& _x,
    const reverse_iterator<B>& _y
)
{
    return _x.base() < _y.base();
}

template<typename A,
         typename B>
RE_STD_CONSTEXPR
bool
operator<=(
    const reverse_iterator<A>& _x,
    const reverse_iterator<B>& _y
)
{
    return _x.base() >= _y.base();
}

template<typename A,
         typename B>
RE_STD_CONSTEXPR
bool
operator>=(
    const reverse_iterator<A>& _x,
    const reverse_iterator<B>& _y
)
{
    return _x.base() <= _y.base();
}

// ---- non-member arithmetic ----

template<typename Iter>
RE_STD_CONSTEXPR
reverse_iterator<Iter>
operator+(
    typename reverse_iterator<Iter>::difference_type _n,
    const reverse_iterator<Iter>&                    _r
)
{
    return reverse_iterator<Iter>(_r.base() - _n);
}

// operator-
//   function: the distance between two reverse iterators. From C++11 their
// iterator types may differ, as std's may, and the result is whatever
// subtracting the bases gives; C++98 cannot name that type, so there both
// have one iterator type, as std's had in C++98.
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
template<typename A,
         typename B>
RE_STD_CONSTEXPR
auto
operator-(
    const reverse_iterator<A>& _x,
    const reverse_iterator<B>& _y
) -> decltype(_y.base() - _x.base())
{
    return _y.base() - _x.base();
}
#else
template<typename Iter>
typename reverse_iterator<Iter>::difference_type
operator-(
    const reverse_iterator<Iter>& _x,
    const reverse_iterator<Iter>& _y
)
{
    return _y.base() - _x.base();
}
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

// ---- make_reverse_iterator ----
// added in C++14 std; provided unconditionally on C++11+.

template<typename Iter>
RE_STD_CONSTEXPR
reverse_iterator<Iter>
make_reverse_iterator(
    Iter _it
)
{
    return reverse_iterator<Iter>(_it);
}

}  // re_std


#endif  // RE_STD_ITERATOR_REVERSE_ITERATOR_HPP
