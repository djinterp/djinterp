/*******************************************************************************
* djinterp [meta]                                       concepts_tests_tuple.cpp
*
*   Tests for concepts.hpp section 3.4: tuple concepts.
* Covers: is_tuple_c, tuple_like, homogeneous_tuple, empty_tuple,
* nonempty_tuple, single_element_tuple.
*
*   Edge cases of particular interest:
*     - is_tuple_c is documented as accepting cv-qualified tuples - the
*       implementation strips remove_cv before checking the
*       specialization, so `const std::tuple<int>` should match.
*     - tuple_like accepts std::array and std::pair too (they have
*       std::tuple_size / std::get specializations), in addition to
*       std::tuple itself.  This is the broader concept.
*     - homogeneous_tuple<std::tuple<int>> is true vacuously (a one-
*       element pack has no pairs that could disagree).
*     - empty_tuple and nonempty_tuple partition is_tuple_c.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/meta/concepts_tests_tuple.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.22
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <array>    // std::array
#include <utility>  // std::pair
// djinterp
#include "concepts_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

/*
concepts_tests_tuple
  Each concept of the group, met by the fixtures that should meet it and
refused by the others.
*/
bool
concepts_tests_tuple()
{
    bool verdict = true;

    using fixtures::homogeneous_tuple_t;
    using fixtures::heterogeneous_tuple_t;
    using fixtures::empty_tuple_t;
    using fixtures::single_element_tuple_t;
    using fixtures::trivial_class;

    // -------------------------------------------------------------------
    // is_tuple_c - std::tuple specializations only, cv-stripped
    // -------------------------------------------------------------------

    D_CHECK_IS    (is_tuple_c<empty_tuple_t>);
    D_CHECK_IS    (is_tuple_c<single_element_tuple_t>);
    D_CHECK_IS    (is_tuple_c<homogeneous_tuple_t>);
    D_CHECK_IS    (is_tuple_c<heterogeneous_tuple_t>);

    //   cv-qualifiers must not defeat the concept
    D_CHECK_IS    (is_tuple_c<const heterogeneous_tuple_t>);
    D_CHECK_IS    (is_tuple_c<volatile heterogeneous_tuple_t>);
    D_CHECK_IS    (is_tuple_c<const volatile heterogeneous_tuple_t>);

    //   not tuples: arrays, pairs, plain types
    D_CHECK_IS_NOT(is_tuple_c<int>);
    D_CHECK_IS_NOT(is_tuple_c<trivial_class>);
    //   the extra outer parens are required: the comma inside the
    // std::pair / std::array argument list would otherwise split the
    // expression into multiple macro arguments at the preprocessor
    // level.  Wrapping in `((expr))` makes the comma a sub-expression
    // and the preprocessor sees one argument.
    D_CHECK_IS_NOT((is_tuple_c<std::pair<int, int>>));
    D_CHECK_IS_NOT((is_tuple_c<std::array<int, 3>>));

    // -------------------------------------------------------------------
    // tuple_like - broader: anything with tuple_size / tuple_element
    // -------------------------------------------------------------------

    D_CHECK_IS    (tuple_like<empty_tuple_t>);
    D_CHECK_IS    (tuple_like<heterogeneous_tuple_t>);
    D_CHECK_IS    ((tuple_like<std::pair<int, double>>));
    D_CHECK_IS    ((tuple_like<std::array<int, 3>>));

    //   cvref does not defeat tuple_like (remove_cvref is applied)
    D_CHECK_IS    (tuple_like<const heterogeneous_tuple_t&>);

    D_CHECK_IS_NOT(tuple_like<int>);
    D_CHECK_IS_NOT(tuple_like<trivial_class>);

    //   structural invariant: every tuple is tuple_like
    D_CHECK_IS( (!is_tuple_c<heterogeneous_tuple_t>) ||
                (tuple_like<heterogeneous_tuple_t>) );
    D_CHECK_IS( (!is_tuple_c<empty_tuple_t>) ||
                (tuple_like<empty_tuple_t>) );

    // -------------------------------------------------------------------
    // homogeneous_tuple - all elements same type
    // -------------------------------------------------------------------

    D_CHECK_IS    (homogeneous_tuple<homogeneous_tuple_t>);
    D_CHECK_IS    (homogeneous_tuple<single_element_tuple_t>);   // vacuously
    D_CHECK_IS    (homogeneous_tuple<const homogeneous_tuple_t>);
    D_CHECK_IS_NOT(homogeneous_tuple<heterogeneous_tuple_t>);
    //   empty tuple is intentionally NOT classified as homogeneous -
    // the trait's "all same" predicate requires at least one type to
    // sample from.  See the helper in concepts.hpp section 3.4 -
    // is_tuple_homogeneous_impl only inherits true_type for the
    // single-element and N-element-same specializations, leaving
    // empty as the primary false_type.
    D_CHECK_IS_NOT(homogeneous_tuple<empty_tuple_t>);
    D_CHECK_IS_NOT(homogeneous_tuple<int>);                      // not a tuple

    // -------------------------------------------------------------------
    // empty_tuple - size 0
    // -------------------------------------------------------------------

    D_CHECK_IS    (empty_tuple<empty_tuple_t>);
    D_CHECK_IS    (empty_tuple<const empty_tuple_t>);
    D_CHECK_IS_NOT(empty_tuple<single_element_tuple_t>);
    D_CHECK_IS_NOT(empty_tuple<heterogeneous_tuple_t>);
    D_CHECK_IS_NOT(empty_tuple<int>);

    // -------------------------------------------------------------------
    // nonempty_tuple - size > 0
    // -------------------------------------------------------------------

    D_CHECK_IS    (nonempty_tuple<single_element_tuple_t>);
    D_CHECK_IS    (nonempty_tuple<heterogeneous_tuple_t>);
    D_CHECK_IS_NOT(nonempty_tuple<empty_tuple_t>);
    D_CHECK_IS_NOT(nonempty_tuple<int>);

    //   structural invariant: empty_tuple and nonempty_tuple partition
    // is_tuple_c
    D_CHECK_IS( (!is_tuple_c<empty_tuple_t>) ||
                (empty_tuple<empty_tuple_t> != nonempty_tuple<empty_tuple_t>) );
    D_CHECK_IS( (!is_tuple_c<heterogeneous_tuple_t>) ||
                (empty_tuple<heterogeneous_tuple_t> !=
                 nonempty_tuple<heterogeneous_tuple_t>) );

    // -------------------------------------------------------------------
    // single_element_tuple - size 1
    // -------------------------------------------------------------------

    D_CHECK_IS    (single_element_tuple<single_element_tuple_t>);
    D_CHECK_IS_NOT(single_element_tuple<empty_tuple_t>);
    D_CHECK_IS_NOT(single_element_tuple<heterogeneous_tuple_t>);
    D_CHECK_IS_NOT(single_element_tuple<int>);

    return verdict;
}

NS_END  // testing
NS_END  // djinterp
