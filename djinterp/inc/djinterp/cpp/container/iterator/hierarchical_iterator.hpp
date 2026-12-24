/*******************************************************************************
* djinterp [container]                                 hierarchical_iterator.hpp
*
* DHierarchicalIterator: a forward walk over the leaves of nested ranges.
*   The foundational hierarchical iterator: a flattening traversal that unfolds
* one level of nesting. Where the flat iterator visits a container's own leaf
* positions, this visits the leaves beneath a node summand - given a container
* whose elements are themselves containers (the formal T = tau + F[T], with F[T]
* the node summand, a container of components), it enumerates the leaves of
* every inner range in turn, skipping empty ones. Applied where the inner
* elements are leaves it flattens a depth-2 structure to its elements; deeper
* nesting unfolds a level at a time.
*   It realises the iterability axes as the flat iterator does, within the
* limits nesting imposes (the spec, Iterability):
*     Stage.   Observation and comparison are D_CONSTEXPR. Advancing must skip
*              past exhausted and empty inner ranges - a loop - so the
*              traversal is constexpr from C++14 (relaxed constexpr) and a
*              runtime operation before that; there is no cheaper functional
*              form, since locating the next leaf is inherently a search.
*     Mode.    Constness follows the outer iterator - a const outer iterator
*              yields const leaves - and may additionally be forced const by
*              the type parameter, giving a read-only traversal over a mutable
*              structure.
*   The category is forward: a flattening admits neither random access nor a
* cheap step backward.
*   Portability. C++11 baseline. Observation and comparison are constexpr
* throughout; traversal and construction are constexpr from C++14.
*
* HOW TO USE
* ----------
*   Include it and walk a container of containers with
* make_hierarchical_view(outer) (make_const_hierarchical_view for read-only);
* empty inner ranges are skipped.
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
* path:      /inc/djinterp/cpp/container/iterator/hierarchical_iterator.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.30
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  RANGE WRAPPER + FACTORIES
    -------------------------
*/

#ifndef DJINTERP_CONTAINER_ITERATOR_HIERARCHICAL_ITERATOR_HPP
#define DJINTERP_CONTAINER_ITERATOR_HIERARCHICAL_ITERATOR_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>      // std::ptrdiff_t
#include <iterator>     // std::begin, std::end, std::forward_iterator_tag
#include <type_traits>  // std::remove_reference, std::conditional
#include <utility>      // std::declval
// djinterp
#include "../../djinterp.hpp"  // framework root


NS_DJINTERP

// DHierarchicalIterator
//   class: a forward iterator flattening the leaves beneath an outer range
// whose elements are inner ranges. Parameterised on the outer iterator type
// and on a force-const flag; the leaf constness is the outer iterator's,
// tightened by the flag.
template<typename OuterIter,
         bool     Const = false>
class DHierarchicalIterator
{
private:
    // the inner range is what the outer iterator dereferences to; the inner
    // iterator traverses it, and its dereference is the leaf.
    using inner_iterator = decltype(std::begin(*std::declval<OuterIter&>()));
    using leaf_natural_reference = decltype(*std::declval<inner_iterator&>());
    using leaf_value =
        typename std::remove_reference<leaf_natural_reference>::type;

public:
    using value_type =
        typename std::remove_cv<leaf_value>::type;
    using reference =
        typename std::conditional<Const,
            const leaf_value&, leaf_natural_reference>::type;
    using pointer =
        typename std::remove_reference<reference>::type*;
    using difference_type   = std::ptrdiff_t;
    using iterator_category = std::forward_iterator_tag;

    // construction

    // DHierarchicalIterator (default)
    //   a singular past-the-end iterator.
    DHierarchicalIterator()
        : m_outer(),
          m_outer_end(),
          m_inner()
    {}

    // DHierarchicalIterator (range)
    //   an iterator at the first leaf of [_outer, _outer_end), skipping any
    // leading empty inner ranges. (Constexpr from C++14 - it settles by
    // looping.)
    D_CONSTEXPR_CPP14
    DHierarchicalIterator(
        OuterIter _outer,
        OuterIter _outer_end
    )
        : m_outer(_outer),
          m_outer_end(_outer_end),
          m_inner()
    {
        if (m_outer != m_outer_end)
        {
            m_inner = std::begin(*m_outer);
        }

        m_settle();
    }

    // access (observing - constexpr throughout)

    // operator*
    //   the current leaf (settable when non-const and the outer iterator is).
    constexpr
    reference operator*() const
    {
        return static_cast<reference>(*m_inner);
    }

    // operator->
    //   a pointer to the current leaf.
    pointer operator->() const
    {
        return &(*m_inner);
    }

    // traversal (constexpr from C++14)

    // operator++ (pre)
    //   advances to the next leaf, crossing inner-range boundaries as needed.
    D_CONSTEXPR_CPP14
    DHierarchicalIterator& operator++()
    {
        ++m_inner;
        m_settle();

        return *this;
    }

    // operator++ (post)
    D_CONSTEXPR_CPP14
    DHierarchicalIterator operator++(
        int
    )
    {
        DHierarchicalIterator _tmp(*this);
        ++(*this);

        return _tmp;
    }

    // comparison (constexpr throughout)

    // operator==
    //   two iterators are equal when they rest on the same outer position and,
    // unless both are at the end, the same inner position.
    constexpr
    bool operator==(
        const DHierarchicalIterator& _o
    ) const
    {
        return (    m_outer == _o.m_outer
                 && (    m_outer == m_outer_end
                      || m_inner == _o.m_inner ) );
    }

    // operator!=
    constexpr
    bool operator!=(
        const DHierarchicalIterator& _o
    ) const
    {
        return !(*this == _o);
    }

private:
    // settle
    //   advances past exhausted / empty inner ranges until either a leaf is in
    // view or the outer range is spent.
    D_CONSTEXPR_CPP14
    void m_settle()
    {
        while (    m_outer != m_outer_end
                && m_inner == std::end(*m_outer) )
        {
            ++m_outer;

            if (m_outer != m_outer_end)
            {
                m_inner = std::begin(*m_outer);
            }
        }

        return;
    }

    OuterIter     m_outer;
    OuterIter     m_outer_end;
    inner_iterator m_inner;
};


//==============================================================================
// 1.  RANGE WRAPPER + FACTORIES
//==============================================================================

// DHierarchicalView
//   class: a lightweight range over the flattened leaves of a container of
// inner ranges, so the traversal may drive a range-for. Holds only iterators;
// it owns nothing. Constness of the leaves follows Container's.
template<typename Container,
         bool     Const = false>
class DHierarchicalView
{
private:
    using outer_iterator = decltype(std::begin(std::declval<Container&>()));

public:
    using iterator = DHierarchicalIterator<outer_iterator, Const>;

    // DHierarchicalView (container)
    explicit
    DHierarchicalView(
        Container& _c
    )
        : m_begin(std::begin(_c)),
          m_end(std::end(_c))
    {}

    // begin
    //   an iterator at the first leaf.
    D_CONSTEXPR_CPP14
    iterator begin() const
    {
        return iterator(m_begin, m_end);
    }

    // end
    //   the past-the-end iterator.
    D_CONSTEXPR_CPP14
    iterator end() const
    {
        return iterator(m_end, m_end);
    }

private:
    outer_iterator m_begin;
    outer_iterator m_end;
};

// make_hierarchical_iterator
//   factory: the flattening iterator at the first leaf of [_outer,
// _outer_end).
template<typename OuterIter>
D_CONSTEXPR_CPP14
DHierarchicalIterator<OuterIter, false>
make_hierarchical_iterator(
    OuterIter _outer,
    OuterIter _outer_end
)
{
    return DHierarchicalIterator<OuterIter, false>(_outer, _outer_end);
}

// make_hierarchical_view
//   factory: a flattened range over _c.
template<typename Container>
DHierarchicalView<Container, false>
make_hierarchical_view(
    Container& _c
)
{
    return DHierarchicalView<Container, false>(_c);
}

// make_const_hierarchical_view
//   factory: a read-only flattened range over _c.
template<typename Container>
DHierarchicalView<Container, true>
make_const_hierarchical_view(
    Container& _c
)
{
    return DHierarchicalView<Container, true>(_c);
}

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_ITERATOR_HIERARCHICAL_ITERATOR_HPP
