/*******************************************************************************
* djinterp [container]                                         flat_iterator.hpp
*
* DFlatIterator: the random-access iterator over a flat container.
*   The foundational flat iterator: a positional traversal over a flat
* container's leaf positions (structure depth 1). It is a random-access iterator
* over contiguous storage, and it realises the two independent iterability axes
* (the spec, Iterability) directly:
*     Stage.   Every observing and every functional operation (dereference,
*              comparison, and the pure `next` / `prev` / `operator+` that
*              return a new iterator) is D_CONSTEXPR, so a traversal runs at
*              compile time wherever the storage is statically addressable, and
*              at runtime otherwise. Compile-time iteration is thus functional:
*              advancing yields a fresh iterator rather than mutating one in
*              place, matching the spec's compile-time non-const =
*              functional-update reading. The in-place mutators (++, --, +=, -=)
*              are the runtime path; they become constexpr as well from C++14,
*              where a constexpr function may mutate.
*     Mode.    Constness is a type parameter. A non-const iterator grants a
*              settable reference (Type&) - it may replace the value at a
*              position, the position set unchanged - while a const iterator
*              grants only a read-only reference (const Type&). A non-const
*              iterator converts to its const counterpart, never the reverse.
*   Portability. C++11 baseline. Functional and observing operations are
* constexpr throughout; the in-place mutators are constexpr from C++14 (relaxed
* constexpr).
*
* HOW TO USE
* ----------
*   Include it and iterate contiguous storage with make_flat_iterator (or
* make_const_flat_iterator); next, prev and + return new iterators and work at
* compile time.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/container/iterator/flat_iterator.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.30
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FACTORIES
    ---------
*/

#ifndef DJINTERP_CONTAINER_ITERATOR_FLAT_ITERATOR_HPP
#define DJINTERP_CONTAINER_ITERATOR_FLAT_ITERATOR_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>      // std::ptrdiff_t, std::size_t
#include <iterator>     // std::random_access_iterator_tag
#include <type_traits>  // std::conditional, std::enable_if
// djinterp
#include "../../djinterp.hpp"  // framework root


NS_DJINTERP

// DFlatIterator
//   class: a random-access iterator over a flat container's contiguous
// storage. Parameterised on the element type and on constness; the latter
// fixes whether the per-position access is settable.
template<typename Type,
         bool     Const = false>
class DFlatIterator
{
public:
    using value_type        = Type;
    using difference_type   = std::ptrdiff_t;
    using size_type         = std::size_t;
    using iterator_category = std::random_access_iterator_tag;

    using pointer =
        typename std::conditional<Const, const Type*, Type*>::type;
    using reference =
        typename std::conditional<Const, const Type&, Type&>::type;

    // construction

    // DFlatIterator (default)
    //   a singular iterator addressing nothing.
    constexpr
    DFlatIterator() noexcept
        : m_ptr(nullptr)
    {}

    // DFlatIterator (pointer)
    //   an iterator addressing the position at _ptr.
    constexpr explicit
    DFlatIterator(
        pointer _ptr
    ) noexcept
        : m_ptr(_ptr)
    {}

    // DFlatIterator (const conversion)
    //   a non-const iterator converts to its const counterpart (never the
    // reverse). Enabled only when THIS is the const flavour, taking the
    // non-const.
    template<bool C = Const,
             typename = typename std::enable_if<C>::type>
    constexpr
    DFlatIterator(
        const DFlatIterator<Type, false>& _other
    ) noexcept
        : m_ptr(_other.raw())
    {}

    // access (observing - constexpr throughout)

    // operator*
    //   the reference at the current position (settable when non-const).
    constexpr
    reference operator*() const noexcept
    {
        return *m_ptr;
    }

    // operator->
    //   a pointer to the current position.
    constexpr
    pointer operator->() const noexcept
    {
        return m_ptr;
    }

    // operator[]
    //   the reference _n positions away.
    constexpr
    reference operator[](
        difference_type _n
    ) const noexcept
    {
        return m_ptr[_n];
    }

    // raw
    //   the underlying pointer (exposed for the const conversion above).
    constexpr
    pointer raw() const noexcept
    {
        return m_ptr;
    }

    // functional traversal (returns a NEW iterator
    // Constexpr in C++11)

    // next
    //   the iterator one position forward.
    constexpr
    DFlatIterator next() const noexcept
    {
        return DFlatIterator(m_ptr + 1);
    }

    // prev
    //   the iterator one position back.
    constexpr
    DFlatIterator prev() const noexcept
    {
        return DFlatIterator(m_ptr - 1);
    }

    // advanced
    //   the iterator _n positions away.
    constexpr
    DFlatIterator advanced(
        difference_type _n
    ) const noexcept
    {
        return DFlatIterator(m_ptr + _n);
    }

    // operator+ / operator-
    constexpr
    DFlatIterator operator+(
        difference_type _n
    ) const noexcept
    {
        return DFlatIterator(m_ptr + _n);
    }

    constexpr
    DFlatIterator operator-(
        difference_type _n
    ) const noexcept
    {
        return DFlatIterator(m_ptr - _n);
    }

    // operator- (distance)
    //   the number of positions from _other to this.
    constexpr
    difference_type operator-(
        const DFlatIterator& _other
    ) const noexcept
    {
        return m_ptr - _other.m_ptr;
    }

    // in-place traversal (runtime; constexpr from C++14)

    // operator++ (pre / post)
    D_CONSTEXPR_CPP14
    DFlatIterator& operator++() noexcept
    {
        ++m_ptr;

        return *this;
    }

    D_CONSTEXPR_CPP14
    DFlatIterator operator++(
        int
    ) noexcept
    {
        DFlatIterator _tmp(*this);
        ++m_ptr;

        return _tmp;
    }

    // operator-- (pre / post)
    D_CONSTEXPR_CPP14
    DFlatIterator& operator--() noexcept
    {
        --m_ptr;

        return *this;
    }

    D_CONSTEXPR_CPP14
    DFlatIterator operator--(
        int
    ) noexcept
    {
        DFlatIterator _tmp(*this);
        --m_ptr;

        return _tmp;
    }

    // operator+= / operator-=
    D_CONSTEXPR_CPP14
    DFlatIterator& operator+=(
        difference_type _n
    ) noexcept
    {
        m_ptr += _n;

        return *this;
    }

    D_CONSTEXPR_CPP14
    DFlatIterator& operator-=(
        difference_type _n
    ) noexcept
    {
        m_ptr -= _n;

        return *this;
    }

    // comparison (constexpr throughout)

    constexpr
    bool operator==(
        const DFlatIterator& _o
    ) const noexcept
    {
        return m_ptr == _o.m_ptr;
    }

    constexpr
    bool operator!=(
        const DFlatIterator& _o
    ) const noexcept
    {
        return m_ptr != _o.m_ptr;
    }

    constexpr bool operator<(const DFlatIterator& _o) const noexcept
    {
        return m_ptr < _o.m_ptr;
    }

    constexpr
    bool operator>(
        const DFlatIterator& _o
    ) const noexcept
    {
        return m_ptr > _o.m_ptr;
    }

    constexpr bool operator<=(const DFlatIterator& _o) const noexcept
    {
        return m_ptr <= _o.m_ptr;
    }

    constexpr
    bool operator>=(
        const DFlatIterator& _o
    ) const noexcept
    {
        return m_ptr >= _o.m_ptr;
    }

private:
    pointer m_ptr;
};

// operator+ (n + it)
//   the symmetric scalar-plus-iterator form.
template<typename Type,
         bool     Const>
constexpr
DFlatIterator<Type, Const>
operator+(
    typename DFlatIterator<Type, Const>::difference_type _n,
    const DFlatIterator<Type, Const>&                    _it
) noexcept
{
    return _it + _n;
}


//==============================================================================
// 1.  FACTORIES
//==============================================================================

// make_flat_iterator
//   factory: a non-const flat iterator at _ptr.
template<typename Type>
constexpr
DFlatIterator<Type, false>
make_flat_iterator(
    Type* _ptr
) noexcept
{
    return DFlatIterator<Type, false>(_ptr);
}

// make_const_flat_iterator
//   factory: a const flat iterator at _ptr.
template<typename Type>
constexpr
DFlatIterator<Type, true>
make_const_flat_iterator(
    const Type* _ptr
) noexcept
{
    return DFlatIterator<Type, true>(_ptr);
}

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_ITERATOR_FLAT_ITERATOR_HPP
