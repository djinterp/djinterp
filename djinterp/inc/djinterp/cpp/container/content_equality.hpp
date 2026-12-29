/*******************************************************************************
* djinterp [container]                                      content_equality.hpp
*
* Content equality of two containers, at each rung of the hierarchy.
*   The value-level companion to the comparison profile: the content equalities
* of the model, computed over two container values. Where the profile compares
* types, this asks whether two containers hold the same content, and at which
* rung of the content hierarchy they agree.
*   The hierarchy, finest to coarsest, each coarser than the last:
*     =str  structural - same nesting, same positions, same values.
*     =seq  sequential - same frontier: the same leaves, in order, nesting
*                        flattened away.
*     =bag  multiset   - the same leaves with the same multiplicities, in any
*                        order.
*     =set  support    - the same distinct leaves, multiplicities and order
*                        forgotten.
*   =str implies =seq implies =bag implies =set. Each forgets something the
* finer one keeps: shape, then order, then count. All are taken relative to an
* element relation on the leaf type - here, the leaf's == .
*   The frontier descends nesting to the leaves: a container of containers
* expands, a plain container yields its elements, and a text buffer (a string,
* carrying c_str()) is treated as a leaf atom rather than a sequence of
* characters. A type's native rung is fixed by its discipline; content_equal
* compares two containers at the coarser of their natives, the finest rung both
* can be held to.
*   Cost. The frontier is materialised and the bag/set tests run in the
* straightforward quadratic form - correctness and clarity over an ordering or
* hashing the leaf type may not offer. Every equality requires only leaf == .
*   Portability. C++11 baseline. These are runtime algorithms (they allocate the
* frontier); they are ordinary function templates, not constexpr.
*
* HOW TO USE
* ----------
*   Include it and call content_equal(a, b) for the coarser of the two natives,
* or structural_content_equal, sequential_content_equal, multiset_content_equal
* or set_content_equal for one rung.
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
* path:      /inc/djinterp/cpp/container/content_equality.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.30
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FRONTIER (leaves in order)
    --------------------------
2.  THE CONTENT EQUALITIES
    ----------------------
3.  COMPARISON AT THE NATIVE LEVEL
    ------------------------------
*/

#ifndef DJINTERP_CONTAINER_CONTENT_EQUALITY_HPP
#define DJINTERP_CONTAINER_CONTENT_EQUALITY_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <iterator>     // std::begin, std::end
#include <type_traits>  // std::integral_constant, std::false_type
#include <utility>      // std::declval
#include <vector>       // std::vector
// djinterp
#include "../djinterp.hpp"                           // framework root
#include "../meta/trait_detect.hpp"                  // D_VOID_T
#include "./traits/container_comparison_traits.hpp"  // DContentLevel,
                                                     // native level
#include "./traits/element_relation_traits.hpp"      // element_type_of_t
#include "./traits/iterable_container_traits.hpp"    // is_iterable_container


NS_DJINTERP


//==============================================================================
// 1.  FRONTIER (leaves in order)
//==============================================================================

NS_INTERNAL

    // content_has_c_str_helper
    //   helper: detects a c_str() accessor - marks a text buffer, which the
    // frontier treats as a leaf rather than descending into its characters.
    template<typename Elem,
             typename = void>
    struct content_has_c_str_helper : std::false_type
    {};

    // content_has_c_str_helper specialization
    //   helper: the detected case - selected when the type exposes the member
    // function `c_str()`.
    template<typename Elem>
    struct content_has_c_str_helper<Elem,
        D_VOID_T<decltype(std::declval<const Elem&>().c_str())>>
        : std::true_type
    {};

    // recurse_into_element
    //   helper: whether the frontier descends into an element - true for a
    // nested container, false for a leaf or a text buffer.
    template<typename Elem>
    struct recurse_into_element
        : std::integral_constant<bool,
                ( is_iterable_container<clean_t<Elem>>::value &&
                  !content_has_c_str_helper<clean_t<Elem>>::value )>
    {};

    // leaf_type_helper
    //   helper: the ultimate leaf type, descending nesting until a
    // non-container (or text buffer) element is reached.
    template<typename Container,
             bool     Recurse =
                 recurse_into_element<element_type_of_t<Container>>::value>
    struct leaf_type_helper
    {
        using type = element_type_of_t<Container>;
    };

    // leaf_type_helper<Container, true>
    //   helper: the case where
    // `recurse_into_element<element_type_of_t<Container>>::value` is true; it
    // maps to `typename leaf_type_helper<
    // clean_t<element_type_of_t<Container>>>::type`.
    template<typename Container>
    struct leaf_type_helper<Container, true>
    {
        using type = typename leaf_type_helper<
            clean_t<element_type_of_t<Container>>>::type;
    };

NS_END  // internal

// leaf_type_of_t
//   type: the leaf (atom) type at the bottom of a container's nesting.
template<typename Container>
using leaf_type_of_t =
    typename internal::leaf_type_helper<clean_t<Container>>::type;

NS_INTERNAL

    // leaf_collector
    //   helper: appends a container's leaves, in order, to an output sequence
    // - pushing each element at the leaf level, recursing at a nested level.
    template<typename Container,
             bool     Recurse =
                 recurse_into_element<element_type_of_t<Container>>::value>
    struct leaf_collector
    {
        template<typename Out>
        static
        void collect(
            const Container& _container,
            Out&             _out
        )
        {
            for (const auto& _element : _container)
            {
                _out.push_back(_element);
            }

            return;
        }
    };

    template<typename Container>
    struct leaf_collector<Container, true>
    {
        template<typename Out>
        static
        void collect(
            const Container& _container,
            Out&             _out
        )
        {
            for (const auto& _element : _container)
            {
                leaf_collector<clean_t<element_type_of_t<Container>>>
                    ::collect(_element,
                              _out);
            }

            return;
        }
    };

NS_END  // internal

// frontier_of
//   function: the frontier of a container - its leaves in position order, with
// all nesting flattened away.
template<typename Container>
std::vector<leaf_type_of_t<Container>>
frontier_of(
    const Container& _container
)
{
    std::vector<leaf_type_of_t<Container>> _leaves;
    internal::leaf_collector<clean_t<Container>>::collect(_container,
                                                          _leaves);

    return _leaves;
}


//==============================================================================
// 2.  THE CONTENT EQUALITIES
//==============================================================================

NS_INTERNAL

    // count_of / contains_of: multiplicity and membership by leaf == .
    template<typename Sequence,
             typename Value>
    std::size_t
    count_of(
        const Sequence& _seq,
        const Value&    _value
    )
    {
        std::size_t _n = 0;
        for (const auto& _element : _seq)
        {
            if (_element == _value)
            {
                ++_n;
            }
        }

        return _n;
    }

    template<typename Sequence,
             typename Value>
    bool
    contains_of(
        const Sequence& _seq,
        const Value&    _value
    )
    {
        for (const auto& _element : _seq)
        {
            if (_element == _value)
            {
                return true;
            }
        }

        return false;
    }

NS_END  // internal

// sequential_content_equal
//   function: =seq - the two frontiers are equal leaf-for-leaf, in order.
template<typename Left,
         typename Right>
bool
sequential_content_equal(
    const Left&  _left,
    const Right& _right
)
{
    const std::vector<leaf_type_of_t<Left>>  _fl = frontier_of(_left);
    const std::vector<leaf_type_of_t<Right>> _fr = frontier_of(_right);

    if (_fl.size() != _fr.size())
    {
        return false;
    }

    for (std::size_t _i = 0; _i < _fl.size(); ++_i)
    {
        if (!(_fl[_i] == _fr[_i]))
        {
            return false;
        }
    }

    return true;
}

// multiset_content_equal
//   function: =bag - the frontiers hold the same leaves with the same
// multiplicities, order forgotten.
template<typename Left,
         typename Right>
bool
multiset_content_equal(
    const Left&  _left,
    const Right& _right
)
{
    const std::vector<leaf_type_of_t<Left>>  _fl = frontier_of(_left);
    const std::vector<leaf_type_of_t<Right>> _fr = frontier_of(_right);

    if (_fl.size() != _fr.size())
    {
        return false;
    }

    // equal sizes and matching counts across _fl's values leave no room for an
    // unmatched value in _fr, so one direction suffices.
    for (const auto& _value : _fl)
    {
        if (internal::count_of(_fl,
                               _value) != internal::count_of(_fr,
                                                             _value))
        {
            return false;
        }
    }

    return true;
}

// set_content_equal
//   function: =set - the frontiers have the same distinct leaves, multiplicity
// and order forgotten.
template<typename Left,
         typename Right>
bool
set_content_equal(
    const Left&  _left,
    const Right& _right
)
{
    const std::vector<leaf_type_of_t<Left>>  _fl = frontier_of(_left);
    const std::vector<leaf_type_of_t<Right>> _fr = frontier_of(_right);

    for (const auto& _value : _fl)
    {
        if (!internal::contains_of(_fr,
                                   _value))
        {
            return false;
        }
    }

    for (const auto& _value : _fr)
    {
        if (!internal::contains_of(_fl,
                                   _value))
        {
            return false;
        }
    }

    return true;
}

NS_INTERNAL

    // structural_equal_helper
    //   helper: =str - a co-recursion that preserves shape. Both sides at the
    // leaf level compare elements directly; both nested recurse pair-by-pair;
    // a nesting mismatch is unequal shape and needs no element comparison.
    // forward declarations
    template<typename Left,
             typename Right,
             bool     RecurseLeft  =
                 recurse_into_element<element_type_of_t<Left>>::value,
             bool     RecurseRight =
                 recurse_into_element<element_type_of_t<Right>>::value>
    struct structural_equal_helper;

    // structural_equal_helper<Left, Right, false, false>
    //   helper: the case where neither side's element recurses.
    template<typename Left,
             typename Right>
    struct structural_equal_helper<Left, Right, false, false>
    {
        static
        bool equal(
            const Left&  _left,
            const Right& _right
        )
        {
            auto _il = std::begin(_left);
            auto _ir = std::begin(_right);
            const auto _el = std::end(_left);
            const auto _er = std::end(_right);

            for (;
                 ( (_il != _el) &&
                   (_ir != _er) );
                 ++_il, ++_ir)
            {
                if (!(*_il == *_ir))
                {
                    return false;
                }
            }

            return ( (_il == _el) &&
                     (_ir == _er) );
        }
    };

    template<typename Left,
             typename Right>
    struct structural_equal_helper<Left, Right, true, true>
    {
        static
        bool equal(
            const Left&  _left,
            const Right& _right
        )
        {
            auto _il = std::begin(_left);
            auto _ir = std::begin(_right);
            const auto _el = std::end(_left);
            const auto _er = std::end(_right);

            for (;
                 ( (_il != _el) &&
                   (_ir != _er) );
                 ++_il, ++_ir)
            {
                if (!structural_equal_helper<
                        clean_t<element_type_of_t<Left>>,
                        clean_t<element_type_of_t<Right>>>
                            ::equal(*_il,
                                    *_ir))
                {
                    return false;
                }
            }

            return ( (_il == _el) &&
                     (_ir == _er) );
        }
    };

    // nesting mismatch -> different shape
    template<typename Left,
             typename Right>
    struct structural_equal_helper<Left, Right, true, false>
    {
        static
        bool equal(
            const Left&,
            const Right&
        )
        {
            return false;
        }
    };

    template<typename Left,
             typename Right>
    struct structural_equal_helper<Left, Right, false, true>
    {
        static
        bool equal(
            const Left&,
            const Right&
        )
        {
            return false;
        }
    };

NS_END  // internal

// structural_content_equal
//   function: =str - same nesting, same positions, same values.
template<typename Left,
         typename Right>
bool
structural_content_equal(
    const Left&  _left,
    const Right& _right
)
{
    return internal::structural_equal_helper<
        clean_t<Left>, clean_t<Right>>::equal(_left,
                                              _right);
}


//==============================================================================
// 3.  COMPARISON AT THE NATIVE LEVEL
//==============================================================================

NS_INTERNAL

    // content_equal_helper: dispatch to the equality of a given content level.
    template<typename Left,
             typename Right>
    bool
    content_equal_helper(
        const Left&  _left,
        const Right& _right,
        std::integral_constant<DContentLevel, DContentLevel::str>
    )
    {
        return structural_content_equal(_left,
                                        _right);
    }

    template<typename Left,
             typename Right>
    bool
    content_equal_helper(
        const Left&  _left,
        const Right& _right,
        std::integral_constant<DContentLevel, DContentLevel::seq>
    )
    {
        return sequential_content_equal(_left,
                                        _right);
    }

    template<typename Left,
             typename Right>
    bool
    content_equal_helper(
        const Left&  _left,
        const Right& _right,
        std::integral_constant<DContentLevel, DContentLevel::bag>
    )
    {
        return multiset_content_equal(_left,
                                      _right);
    }

    template<typename Left,
             typename Right>
    bool
    content_equal_helper(
        const Left&  _left,
        const Right& _right,
        std::integral_constant<DContentLevel, DContentLevel::set>
    )
    {
        return set_content_equal(_left,
                                 _right);
    }

    // DContentLevel::none - no shared content rung; not content-equal.
    template<typename Left,
             typename Right>
    bool
    content_equal_helper(
        const Left&,
        const Right&,
        std::integral_constant<DContentLevel, DContentLevel::none>
    )
    {
        return false;
    }

NS_END  // internal

// content_equal
//   function: whether two containers hold the same content at the COARSER of
// their native rungs - the finest level both can be held to. A set and a
// sequence with the same support compare equal (at =set); two sequences by
// their frontier (at =seq); two nested containers by shape (at =str).
template<typename Left,
         typename Right>
bool
content_equal(
    const Left&  _left,
    const Right& _right
)
{
    return internal::content_equal_helper(_left,
                                          _right,
                                          std::integral_constant<DContentLevel,
                                              content_level_coarser(
                native_content_level_of<clean_t<Left>>::value,
                native_content_level_of<clean_t<Right>>::value)>{});
}

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_CONTENT_EQUALITY_HPP
