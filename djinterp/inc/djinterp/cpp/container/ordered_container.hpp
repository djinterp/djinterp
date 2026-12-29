/*******************************************************************************
* djinterp [container]                                     ordered_container.hpp
*
* The order axis: positional order and the operations that read it.
*   The order axis (the spec, Sortedness): whether a container has positional
* identity. A container is ordered iff a position function is part of its
* structure - it may be written as a finite sequence (e_1, ..., e_n) in which
* each position is meaningful, so a permutation of the elements is a different
* container. It is unordered iff no position function is part of its structure -
* two containers differing only by a permutation are equal; there is no
* meaningful first, second, or next element.
*   Note this is positional identity, not storage layout or presentation: an
* associative container (set, multiset, map) is unordered here - its identity is
* its bag, permutations are equal - even though a comparator lets it be
* enumerated in sorted order. That monotone enumeration is the Sortedness axis's
* concern (sorted_container.hpp), not a positional order. The distinguishing
* structural tell is thus a key_type: a keyed / associative container is
* unordered; an iterable without one is a positional sequence, and ordered.
*   This header upgrades the former sequential_container.hpp: it corrects the
* verdict (positional identity excludes all associatives, not only the
* hash-ordered ones), and provides the CRTP base of order-dependent operations
* and the free order algorithms for any ordered container. Element order being
* defined, these read positions without knowing the backing. Sortedness -
* whether those positions are in comparator order - is layered on top in
* sorted_container.hpp.
*   Portability. C++11 baseline; `_v` companions degrade with the language as
* the rest do.
*
* HOW TO USE
* ----------
*   Include it and derive a container from DOrderedBase<Derived> for front,
* back, nth, reverse, rotate, shift and the order predicates, or call
* starts_with, ends_with and contains_subsequence on any ordered container.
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
* path:      /inc/djinterp/cpp/container/ordered_container.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.03.24
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ORDER-AXIS TRAITS + SEQUENTIAL LAYOUT
    -------------------------------------
2.  DOrderedBase (CRTP order operations)
    ------------------------------------
3.  FREE-FUNCTION ORDER ALGORITHMS
    ------------------------------
*/

#ifndef DJINTERP_CONTAINER_ORDERED_CONTAINER_HPP
#define DJINTERP_CONTAINER_ORDERED_CONTAINER_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <algorithm>    // std::fill, std::is_sorted, std::move
#include <cstddef>      // std::size_t, std::ptrdiff_t
#include <iterator>     // std::begin, std::end, std::advance
#include <type_traits>  // std::enable_if
#include <utility>      // std::declval, std::move
// djinterp
#include "../djinterp.hpp"                        // framework root
#include "../meta/trait_detect.hpp"  // D_TYPE_TRAIT_* detection macros,
                                     // D_VOID_T
#include "./traits/ordered_container_traits.hpp"  // order-axis classifiers


NS_DJINTERP


//==============================================================================
// 1.  ORDER-AXIS TRAITS + SEQUENTIAL LAYOUT
//==============================================================================
//   The order-axis CLASSIFIERS - is_ordered_container / is_unordered_container,
// the DOrderingKind enum + ordering_kind_of, and the DSequentialLayout enum +
// sequential_layout_of - are owned by ordered_container_traits.hpp (included
// above) and re-exported through it.  This file provides the order OPERATIONS
// (the DOrderedBase CRTP mixin and the free order algorithms) only.  Earlier
// revisions carried a verbatim copy of the classifiers here; the duplicates
// were removed to end the one-definition-rule conflict wherever both this file
// and the traits header met in a translation unit.


//==============================================================================
// 2.  DOrderedBase (CRTP order operations)
//==============================================================================

//   Order-dependent operations for any ordered container. The derived class
// exposes begin() / end() (and size() for the rotate / shift operations); this
// base never allocates or owns data. Return types are written with trailing
// decltype so the operations remain C++11-clean.

template<typename Derived>
class DOrderedBase
{
protected:
    DOrderedBase() = default;

    ~DOrderedBase() = default;

public:
    // --- positional access ---

    // front
    //   returns a reference to the first element.
    template<typename D = Derived>
    auto front() const
        -> decltype(*std::begin(std::declval<const D&>()))
    {
        return *std::begin(m_self());
    }

    // back
    //   returns a reference to the last element.
    template<typename D = Derived>
    auto back() const
        -> decltype(*std::begin(std::declval<const D&>()))
    {
        auto _it = std::end(m_self());
        --_it;

        return *_it;
    }

    // nth
    //   returns an iterator to the _n-th element.
    template<typename D = Derived>
    auto nth(
        std::size_t _n
    ) const
        -> decltype(std::begin(std::declval<const D&>()))
    {
        auto _it = std::begin(m_self());
        std::advance(_it,
                     _n);

        return _it;
    }

    // --- order predicates ---

    // is_sorted
    //   true iff the elements are in non-descending default order along their
    // positions - a checkable property of THIS container's contents.
    bool is_sorted() const
    {
        return std::is_sorted(std::begin(m_self()),
                              std::end(m_self()));
    }

    // is_sorted (custom comparator)
    template<typename Compare>
    bool is_sorted(
        Compare _cmp
    ) const
    {
        return std::is_sorted(std::begin(m_self()),
                              std::end(m_self()),
                              _cmp);
    }

    // is_palindrome
    //   true iff the sequence reads the same forwards and backwards.
    bool is_palindrome() const
    {
        auto _fwd = std::begin(m_self());
        auto _rev = std::end(m_self());

        // an empty sequence is trivially a palindrome.
        if (_fwd == _rev)
        {
            return true;
        }

        --_rev;

        while (_fwd != _rev)
        {
            if (!(*_fwd == *_rev))
            {
                return false;
            }

            ++_fwd;

            if (_fwd == _rev)
            {
                break;
            }

            --_rev;
        }

        return true;
    }

    // --- mutating order operations (in place on the derived container) ---

    // reverse
    //   reverses the element order.
    void reverse()
    {
        std::reverse(std::begin(m_self()),
                     std::end(m_self()));

        return;
    }

    // rotate_left
    //   rotates the elements left by _n positions.
    void rotate_left(
        std::size_t _n
    )
    {
        const std::size_t _sz = m_self().size();

        // no place to turn an empty sequence to.
        if (_sz == 0)
        {
            return;
        }

        auto _mid = std::begin(m_self());
        std::advance(_mid,
                     _n % _sz);

        std::rotate(std::begin(m_self()),
                    _mid,
                    std::end(m_self()));

        return;
    }

    // rotate_right
    //   rotates the elements right by _n positions.
    void rotate_right(
        std::size_t _n
    )
    {
        std::size_t _sz = m_self().size();

        // nothing to rotate in an empty sequence.
        if (_sz == 0)
        {
            return;
        }

        rotate_left(_sz - (_n % _sz));

        return;
    }

    // shift_left
    //   shifts the elements left by _n, filling vacated positions with _fill,
    // which may be one of them.
    template<typename Value>
    void shift_left(
        std::size_t  _n,
        const Value& _fill
    )
    {
        std::size_t _sz = m_self().size();

        // a shift at or beyond the size clears to fill.
        if (_n >= _sz)
        {
            std::fill(std::begin(m_self()),
                      std::end(m_self()),
                      _fill);

            return;
        }

        // nothing moves, and none is moved into itself.
        if (_n == 0)
        {
            return;
        }

        // before the elements move
        const auto _value = _fill;

        auto _src = std::begin(m_self());
        std::advance(_src,
                     _n);

        // where the elements end now, past the last one moved
        auto _tail = std::move(_src,
                               std::end(m_self()),
                               std::begin(m_self()));
        std::fill(_tail,
                  std::end(m_self()),
                  _value);

        return;
    }

    // shift_right
    //   shifts the elements right by _n, filling vacated positions with
    // _fill, which may be one of them. Needs iterators that go back.
    template<typename Value>
    void shift_right(
        std::size_t  _n,
        const Value& _fill
    )
    {
        std::size_t _sz = m_self().size();

        // a shift at or beyond the size clears to fill.
        if (_n >= _sz)
        {
            std::fill(std::begin(m_self()),
                      std::end(m_self()),
                      _fill);

            return;
        }

        // nothing moves, and none is moved into itself.
        if (_n == 0)
        {
            return;
        }

        // before the elements move
        const auto _value = _fill;

        auto _src = std::end(m_self());
        std::advance(_src,
                     -static_cast<std::ptrdiff_t>(_n));
        std::move_backward(std::begin(m_self()),
                           _src,
                           std::end(m_self()));

        auto _head = std::begin(m_self());
        std::advance(_head,
                     _n);
        std::fill(std::begin(m_self()),
                  _head,
                  _value);

        return;
    }

private:
    // self
    //   the derived reference, via the CRTP downcast.
    Derived& m_self()
    {
        return static_cast<Derived&>(*this);
    }

    const Derived& m_self() const
    {
        return static_cast<const Derived&>(*this);
    }
};


//==============================================================================
// 3.  FREE-FUNCTION ORDER ALGORITHMS
//==============================================================================

// starts_with
//   function: true iff _container begins with _prefix.
template<typename Container,
         typename Prefix>
typename std::enable_if<
        ( is_ordered_container<Container>::value &&
          is_ordered_container<Prefix>::value ),
    bool
>::type
starts_with(
    const Container& _container,
    const Prefix&    _prefix
)
{
    auto _c_it  = std::begin(_container);
    auto _c_end = std::end(_container);
    auto _p_it  = std::begin(_prefix);
    auto _p_end = std::end(_prefix);

    // walk the prefix, matching element-wise.
    for (; _p_it != _p_end; ++_c_it, ++_p_it)
    {
        if ( (_c_it == _c_end) ||
             (!(*_c_it == *_p_it)) )
        {
            return false;
        }
    }

    return true;
}

// ends_with
//   function: true iff _container ends with _suffix.
template<typename Container,
         typename Suffix>
typename std::enable_if<
        ( is_ordered_container<Container>::value &&
          is_ordered_container<Suffix>::value ),
    bool
>::type
ends_with(
    const Container& _container,
    const Suffix&    _suffix
)
{
    auto _c_sz = _container.size();
    auto _s_sz = _suffix.size();

    // a longer suffix cannot fit.
    if (_s_sz > _c_sz)
    {
        return false;
    }

    auto _c_it = std::begin(_container);
    std::advance(_c_it,
                 _c_sz - _s_sz);

    auto _s_it = std::begin(_suffix);

    // match the aligned tail element-wise.
    for (; _s_it != std::end(_suffix); ++_c_it, ++_s_it)
    {
        if (!(*_c_it == *_s_it))
        {
            return false;
        }
    }

    return true;
}

// contains_subsequence
//   function: true iff _sub appears as a contiguous subsequence of _container.
template<typename Container,
         typename Sub>
typename std::enable_if<
        ( is_ordered_container<Container>::value &&
          is_ordered_container<Sub>::value ),
    bool
>::type
contains_subsequence(
    const Container& _container,
    const Sub&       _sub
)
{
    return ( std::search(std::begin(_container),
                         std::end(_container),
                         std::begin(_sub),
                         std::end(_sub))
             != std::end(_container) );
}

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_ORDERED_CONTAINER_HPP
