/*******************************************************************************
* djinterp [meta]                                   concepts_tests_container.cpp
*
*   Tests for concepts.hpp section 3.6: container and allocator
* concepts.  Covers: has_value_type, has_size_type, has_iterator,
* has_const_iterator, sizeable, has_max_size_c, bounded_c, allocator_c.
*
*   Edge cases of particular interest:
*     - has_max_size_c requires both a `size_type` nested alias AND a
*       `max_size` static member; either one missing -> not satisfied.
*     - sizeable requires `size_type`, a `size()` method, AND that the
*       method's return type be convertible to std::size_t.
*     - bounded_c is a two-arg concept (type plus a unary trait
*       *template*); the second argument is a `template<typename>
*       typename`, not a concept, because C++20 doesn't permit passing
*       concepts as template-template parameters.  We use
*       std::is_class_v's wrapping trait as the predicate side.
*     - allocator_c is checked against both std::allocator<int> and
*       the suite's minimal_allocator fixture.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/meta/concepts_tests_container.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.22
*                                                            revised: 2027.01.01
*******************************************************************************/

// std
#include <memory>       // std::allocator
#include <type_traits>  // std::is_class, std::is_union
#include <vector>       // std::vector
// djinterp
#include "concepts_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

/*
concepts_tests_container
  Each concept of the group, met by the fixtures that should meet it and
refused by the others.
*/
bool
concepts_tests_container()
{
    bool verdict = true;

    using fixtures::sized_container;
    using fixtures::bounded_container;
    using fixtures::max_size_field;
    using fixtures::no_size_member;
    using fixtures::no_size_type;
    using fixtures::trivial_class;
    using fixtures::minimal_allocator;

    // -------------------------------------------------------------------
    // has_value_type / has_size_type / has_iterator / has_const_iterator
    // -------------------------------------------------------------------

    D_CHECK_IS    (has_value_type_c<sized_container>);
    D_CHECK_IS    (has_value_type_c<std::vector<int>>);
    D_CHECK_IS_NOT(has_value_type_c<trivial_class>);
    D_CHECK_IS_NOT(has_value_type_c<int>);

    D_CHECK_IS    (has_size_type_c<sized_container>);
    D_CHECK_IS    (has_size_type_c<no_size_member>);  // has only size_type
    D_CHECK_IS_NOT(has_size_type_c<no_size_type>);    // has only size()
    D_CHECK_IS_NOT(has_size_type_c<trivial_class>);

    D_CHECK_IS    (has_iterator<sized_container>);
    D_CHECK_IS    (has_iterator<std::vector<int>>);
    D_CHECK_IS_NOT(has_iterator<trivial_class>);

    D_CHECK_IS    (has_const_iterator<sized_container>);
    D_CHECK_IS    (has_const_iterator<std::vector<int>>);
    D_CHECK_IS_NOT(has_const_iterator<trivial_class>);

    // -------------------------------------------------------------------
    // sizeable - size_type + size() returning a size_type-convertible
    // -------------------------------------------------------------------

    D_CHECK_IS    (sizeable<sized_container>);
    D_CHECK_IS    (sizeable<bounded_container>);
    D_CHECK_IS    (sizeable<std::vector<int>>);

    //   asymmetric negatives - missing either half breaks sizeable
    D_CHECK_IS_NOT(sizeable<no_size_member>);              // no size()
    D_CHECK_IS_NOT(sizeable<no_size_type>);                // no size_type
    D_CHECK_IS_NOT(sizeable<trivial_class>);
    D_CHECK_IS_NOT(sizeable<int>);

    // -------------------------------------------------------------------
    // has_max_size_c - size_type + static max_size convertible to size_type
    // -------------------------------------------------------------------

    D_CHECK_IS    (has_max_size_c<bounded_container>);
    D_CHECK_IS_NOT(has_max_size_c<sized_container>);       // no max_size
    D_CHECK_IS_NOT(has_max_size_c<no_size_type>);          // no size_type
    D_CHECK_IS_NOT(has_max_size_c<max_size_field>);        // not static
    D_CHECK_IS_NOT(has_max_size_c<int>);

    // -------------------------------------------------------------------
    // bounded_c - the predicate-template version
    // -------------------------------------------------------------------
    //   bounded_c<T, UnaryTrait> = UnaryTrait<T>::value && has_max_size_c<T>
    // We pass std::is_class as the predicate.

    D_CHECK_IS    ((bounded_c<bounded_container, std::is_class>));
    // no max_size
    D_CHECK_IS_NOT((bounded_c<sized_container,   std::is_class>));
    // !is_class
    D_CHECK_IS_NOT((bounded_c<int,               std::is_class>));
    // !is_union
    D_CHECK_IS_NOT((bounded_c<bounded_container, std::is_union>));

    // -------------------------------------------------------------------
    // allocator_c
    // -------------------------------------------------------------------

    D_CHECK_IS    (allocator_c<std::allocator<int>>);
    D_CHECK_IS    (allocator_c<std::allocator<double>>);
    D_CHECK_IS    (allocator_c<minimal_allocator<int>>);
    D_CHECK_IS_NOT(allocator_c<int>);
    D_CHECK_IS_NOT(allocator_c<trivial_class>);
    // no allocate
    D_CHECK_IS_NOT(allocator_c<sized_container>);

    return verdict;
}

NS_END  // testing
NS_END  // djinterp
