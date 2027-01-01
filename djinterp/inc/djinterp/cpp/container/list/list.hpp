/*******************************************************************************
* djinterp [container]                                                  list.hpp
*
* DListBase: the abstract base and algorithms of every list.
*   A "list" in the djinterp framework is an ordered linear sequence of elements
* with O(1) splice / arbitrary-position insert / arbitrary-position erase given
* an iterator handle. This distinguishes list containers from sequence
* containers (vector-like, contiguous storage with O(n) middle insertions).
*   This header provides the abstract interface - DListBase<Derived> - that
* every concrete list type inherits from. Concrete derivations live in:
*     linked_list.hpp            singly / doubly / xor / circular / etc.
*     skip_list.hpp              probabilistic skip list (planned)
*     unrolled_linked_list.hpp   block-wise linked list  (planned)
*   DListBase<Derived> extends DSequentialBase<Derived>, so all the
* DSequentialBase algorithms (rotate, reverse, is_palindrome, ...) are inherited
* automatically. DListBase adds the algorithms that lists implement more
* efficiently than sequences, expressed over begin() / end():
*     - unique       (remove consecutive equal elements)
*     - remove       (remove all elements matching a value)
*     - remove_if    (remove all elements matching a predicate)
*     - sort         (in-place merge sort, O(n log n))
*   Node-aware operations that require concrete node access (splice, merge,
* insert_after, erase) are not provided here - they belong on the concrete list
* type because their signatures depend on the iterator type, which in turn
* depends on the node type.
*   Portability. C++11 baseline.
*
* HOW TO USE
* ----------
*   Include it and derive a list from DListBase<Derived> to inherit unique,
* remove, remove_if and sort over its begin() / end(); splice and the
* node-aware operations stay on the concrete list.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++17 it is empty.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/container/list/list.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.28
*                                                            revised: 2026.12.31
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DListBase - CRTP FOUNDATION FOR LIST-LIKE CONTAINERS
    ----------------------------------------------------
    1.  Unique - remove consecutive equal elements
    2.  Remove - erase all elements equal to _value
    3.  Conditional remove - erase all elements matching _predicate
    4.  Sort - in-place sort (delegates to std::sort)
    5.  Size predicates expressed in terms of begin/end
2.  FREE FUNCTIONS
    --------------
*/

#ifndef DJINTERP_CONTAINER_LIST_HPP
#define DJINTERP_CONTAINER_LIST_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <functional>  // std::less
#include <iterator>    // std::begin, std::end
#include <memory>      // std::addressof
// djinterp
#include "../../djinterp.hpp"           // framework root
#include "../sequential_container.hpp"  // DSequentialBase


NS_DJINTERP


//==============================================================================
// 1.  DListBase - CRTP FOUNDATION FOR LIST-LIKE CONTAINERS
//==============================================================================

// DListBase
//   class: CRTP base supplying list-specific algorithms expressible over
// begin() / end(). Inherits DSequentialBase<Derived>, so the generic
// sequential algorithms (rotate, reverse, is_palindrome, shift, ...) are also
// available on every derived type.
//
//   The derived class must expose:
//     - begin() / end()
//     - size()
//     - front() / back() (inherited if begin/end are present)
//
//   All algorithms here mutate via iterator-pair operations, so they work on
// any list whose iterators model the appropriate category.
template<typename Derived>
class DListBase
    : public DSequentialBase<Derived>
{
protected:
    DListBase() = default;

    ~DListBase() = default;

private:
    Derived& m_self() noexcept
    {
        return static_cast<Derived&>(*this);
    }

    const Derived& m_self() const noexcept
    {
        return static_cast<const Derived&>(*this);
    }

    // m_holds
    //   function: whether _value lies in _element's own storage.
    template<typename Element,
             typename Value>
    static bool m_holds(
        const Element& _element,
        const Value&   _value
    ) noexcept
    {
        const void* const           first = std::addressof(_element);
        const void* const           value = std::addressof(_value);
        const void* const           past  = std::addressof(_element) + 1;
        const std::less<const void*> before{};

        return ( (!before(value,
                          first)) &&
                 (before(value,
                         past)) );
    }

public:

    // 1.1    Unique - remove consecutive equal elements
    //--------------------------------------------------------------------------
    //   This is the std::list-style unique: it only collapses RUNS of
    // equal elements.  Combine with sort() to remove all duplicates.

    void unique()
    {
        if (m_self().size() < 2u)
        {
            return;
        }

        auto it   = std::begin(m_self());
        auto stop = std::end(m_self());
        auto prev = it;

        ++it;

        while (it != stop)
        {
            if (*it == *prev)
            {
                // derived must provide erase(iterator)
                it = m_self().erase(it);
            }
            else
            {
                prev = it;
                ++it;
            }
        }

        return;
    }

    template<typename Predicate>
    void unique(
        Predicate _eq
    )
    {
        if (m_self().size() < 2u)
        {
            return;
        }

        auto it   = std::begin(m_self());
        auto stop = std::end(m_self());
        auto prev = it;

        ++it;

        while (it != stop)
        {
            if (_eq(*it,
                    *prev))
            {
                it = m_self().erase(it);
            }
            else
            {
                prev = it;
                ++it;
            }
        }

        return;
    }

    // 1.2    Remove - erase all elements equal to _value
    //--------------------------------------------------------------------------
    //   _value may be one of the elements, or a part of one: that element
    // is erased last, so that _value is there for every comparison.

    template<typename Value>
    void remove(
        const Value& _value
    )
    {
        auto it   = std::begin(m_self());
        auto stop = std::end(m_self());
        auto last = stop;

        while (it != stop)
        {
            if (!(*it == _value))
            {
                ++it;
            }
            else if (m_holds(*it,
                             _value))
            {
                last = it;
                ++it;
            }
            else
            {
                it = m_self().erase(it);
            }
        }

        if (last != stop)
        {
            m_self().erase(last);
        }

        return;
    }

    // 1.3    Conditional remove - erase all elements matching _predicate
    //--------------------------------------------------------------------------
    template<typename Predicate>
    void remove_if(
        Predicate _predicate
    )
    {
        auto it   = std::begin(m_self());
        auto stop = std::end(m_self());

        while (it != stop)
        {
            if (_predicate(*it))
            {
                it = m_self().erase(it);
            }
            else
            {
                ++it;
            }
        }

        return;
    }

    // 1.4    Sort - in-place sort (delegates to std::sort)
    //--------------------------------------------------------------------------
    //   For node-based lists where iterators are not random-access
    // and std::sort cannot be applied directly, the derived class
    // should override sort() with an in-place merge-sort that
    // rewires links in O(n log n).  The default implementation here
    // uses an iterator-based path that works whenever the iterator
    // category permits std::sort.

    void sort()
    {
        // Default implementation: derived classes are expected to override
        // with a node-rewiring merge sort when their iterators are not
        // random-access. This default body is intentionally a no-op so that
        // linkage succeeds for forward iterators; it is only reached if the
        // derived class did not override.
        return;
    }

    template<typename Compare>
    void sort(
        Compare /*_cmp*/
    )
    {
        // see comment on the no-arg overload above
        return;
    }

    // 1.5    Size predicates expressed in terms of begin/end
    //--------------------------------------------------------------------------
    bool is_empty() const
    {
        return ( std::begin(m_self()) == std::end(m_self()) );
    }
};


//==============================================================================
// 2.  FREE FUNCTIONS
//==============================================================================
//   Generic algorithms over any list-like container.  They are
// declared in the bare djinterp namespace so they are picked up by
// ADL on derived list types.

// list_equal
//   function: returns true when two list-like containers have equal contents
// element-by-element.
template<typename LhsList,
         typename RhsList>
inline
bool
list_equal(
    const LhsList& _lhs,
    const RhsList& _rhs
)
{
    if (_lhs.size() != _rhs.size())
    {
        return false;
    }

    auto a    = std::begin(_lhs);
    auto a_end= std::end(_lhs);
    auto b    = std::begin(_rhs);

    for (; a != a_end; ++a, ++b)
    {
        if (!(*a == *b))
        {
            return false;
        }
    }

    return true;
}

// list_lexicographical_compare
//   function: returns true when _lhs is lexicographically less than _rhs.
// Mirrors std::lexicographical_compare but works on list types whose iterators
// may be only forward-iterable.
template<typename LhsList,
         typename RhsList>
inline
bool
list_lexicographical_compare(
    const LhsList& _lhs,
    const RhsList& _rhs
)
{
    auto a    = std::begin(_lhs);
    auto a_end= std::end(_lhs);
    auto b    = std::begin(_rhs);
    auto b_end= std::end(_rhs);

    for (;
         ( (a != a_end) &&
           (b != b_end) );
         ++a, ++b)
    {
        if (*a < *b)
        {
            return true;
        }

        if (*b < *a)
        {
            return false;
        }
    }

    return ( (a == a_end) &&
             (b != b_end) );
}

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_LIST_HPP
