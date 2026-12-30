/*******************************************************************************
* djinterp [meta]                                   concepts_tests_composite.cpp
*
*   Tests for concepts.hpp section 3.2: composite type concepts.
* Covers: is_arithmetic_c, is_fundamental_c, is_scalar_c, is_object_c,
* is_compound_c.
*
*   These are the high-level "category" concepts of the type system,
* defined as inclusion relationships rather than independent properties.
* We exercise representative members of each category AND verify the
* inclusion structure:
*     arithmetic   -> fundamental, scalar, object  (positive)
*     scalar       -> object                       (positive)
*     fundamental  -> NOT compound                 (disjoint)
*     compound     -> NOT fundamental              (disjoint)
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/meta/concepts_tests_composite.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.22
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <cstddef>  // std::nullptr_t
// djinterp
#include "concepts_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

/*
concepts_tests_composite
  Each concept of the group, met by the fixtures that should meet it and
refused by the others.
*/
bool
concepts_tests_composite()
{
    bool verdict = true;

    using fixtures::trivial_class;
    using fixtures::unscoped_enum_t;

    // -------------------------------------------------------------------
    // is_arithmetic_c - integers + floating point + (cv-qualified,
    // ref-stripped)
    // -------------------------------------------------------------------

    D_CHECK_IS    (is_arithmetic_c<int>);
    D_CHECK_IS    (is_arithmetic_c<unsigned long>);
    D_CHECK_IS    (is_arithmetic_c<float>);
    D_CHECK_IS    (is_arithmetic_c<double>);
    D_CHECK_IS    (is_arithmetic_c<char>);
    D_CHECK_IS    (is_arithmetic_c<bool>);
    D_CHECK_IS    (is_arithmetic_c<const int>);          // cv preserved
    D_CHECK_IS_NOT(is_arithmetic_c<void>);
    D_CHECK_IS_NOT(is_arithmetic_c<int*>);
    // enum is not arithmetic
    D_CHECK_IS_NOT(is_arithmetic_c<unscoped_enum_t>);
    D_CHECK_IS_NOT(is_arithmetic_c<trivial_class>);

    // -------------------------------------------------------------------
    // is_fundamental_c - arithmetic + void + nullptr_t
    // -------------------------------------------------------------------

    D_CHECK_IS    (is_fundamental_c<int>);
    D_CHECK_IS    (is_fundamental_c<double>);
    D_CHECK_IS    (is_fundamental_c<void>);
    D_CHECK_IS    (is_fundamental_c<std::nullptr_t>);
    D_CHECK_IS    (is_fundamental_c<const void>);
    D_CHECK_IS_NOT(is_fundamental_c<int*>);              // pointer is compound
    D_CHECK_IS_NOT(is_fundamental_c<trivial_class>);
    D_CHECK_IS_NOT(is_fundamental_c<unscoped_enum_t>);

    // -------------------------------------------------------------------
    // is_scalar_c - arithmetic + enum + pointer + member-pointer + nullptr_t
    // -------------------------------------------------------------------

    D_CHECK_IS    (is_scalar_c<int>);
    D_CHECK_IS    (is_scalar_c<int*>);
    D_CHECK_IS    (is_scalar_c<unscoped_enum_t>);
    D_CHECK_IS    (is_scalar_c<std::nullptr_t>);
    D_CHECK_IS_NOT(is_scalar_c<void>);                   // void is NOT scalar
    D_CHECK_IS_NOT(is_scalar_c<trivial_class>);
    D_CHECK_IS_NOT(is_scalar_c<int[3]>);  // array is NOT scalar
    D_CHECK_IS_NOT(is_scalar_c<int&>);    // reference is NOT scalar

    // -------------------------------------------------------------------
    // is_object_c - scalar + array + union + class
    // -------------------------------------------------------------------

    D_CHECK_IS    (is_object_c<int>);
    D_CHECK_IS    (is_object_c<int[3]>);
    D_CHECK_IS    (is_object_c<trivial_class>);
    D_CHECK_IS_NOT(is_object_c<void>);   // void is NOT object
    D_CHECK_IS_NOT(is_object_c<int&>);   // reference is NOT object
    D_CHECK_IS_NOT(is_object_c<int()>);  // function is NOT object

    // -------------------------------------------------------------------
    // is_compound_c - everything except fundamental
    // -------------------------------------------------------------------

    D_CHECK_IS    (is_compound_c<int*>);
    D_CHECK_IS    (is_compound_c<int[3]>);
    D_CHECK_IS    (is_compound_c<int&>);
    D_CHECK_IS    (is_compound_c<trivial_class>);
    D_CHECK_IS    (is_compound_c<unscoped_enum_t>);
    D_CHECK_IS    (is_compound_c<int()>);                // function is compound
    D_CHECK_IS_NOT(is_compound_c<int>);                  // fundamental
    D_CHECK_IS_NOT(is_compound_c<void>);                 // fundamental
    D_CHECK_IS_NOT(is_compound_c<std::nullptr_t>);       // fundamental

    // -------------------------------------------------------------------
    // Inclusion / partition invariants
    // -------------------------------------------------------------------
    //   These cross-checks verify that the composite concepts wire into
    // the categories the standard says they do.  If anyone ever swaps
    // a concept's definition out from under us, one of these will
    // catch it.

    //   arithmetic implies fundamental, scalar, AND object
    D_CHECK_IS( (!is_arithmetic_c<int>) ||
                (is_fundamental_c<int>) );
    D_CHECK_IS( (!is_arithmetic_c<int>) ||
                (is_scalar_c<int>) );
    D_CHECK_IS( (!is_arithmetic_c<int>) ||
                (is_object_c<int>) );

    //   scalar implies object
    D_CHECK_IS( (!is_scalar_c<int*>) ||
                (is_object_c<int*>) );

    //   fundamental and compound are disjoint
    D_CHECK_IS_NOT( is_fundamental_c<int> &&
                    is_compound_c<int> );
    D_CHECK_IS_NOT( is_fundamental_c<int*> &&
                    is_compound_c<int*> );

    //   fundamental OR compound covers everything except... actually,
    // every type is exactly one of fundamental or compound
    D_CHECK_IS( is_fundamental_c<int> ||
                is_compound_c<int> );
    D_CHECK_IS( is_fundamental_c<void> ||
                is_compound_c<void> );
    D_CHECK_IS( is_fundamental_c<int*> ||
                is_compound_c<int*> );
    D_CHECK_IS( is_fundamental_c<trivial_class> ||
                is_compound_c<trivial_class> );

    return verdict;
}

NS_END  // testing
NS_END  // djinterp
