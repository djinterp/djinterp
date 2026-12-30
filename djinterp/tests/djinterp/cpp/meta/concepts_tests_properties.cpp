/*******************************************************************************
* djinterp [meta]                                  concepts_tests_properties.cpp
*
*   Tests for concepts.hpp section 3.3: type-property concepts.
* Covers: is_const_c, is_volatile_c, is_trivial_c,
* is_trivially_copyable_c, is_standard_layout_c, pod_type,
* is_empty_c, is_polymorphic_c, is_abstract_c, is_final_c,
* is_aggregate_c.
*
*   Edge cases of particular interest:
*     - is_const_c looks at the top-level cv-qualifier on the type, so
*       `const int&` is NOT const (the reference is, the int isn't);
*       `int*` is NOT const but `int* const` is.  Same shape for volatile.
*     - pod_type is the compound trivial AND standard_layout - both
*       halves must hold.
*     - abstract implies polymorphic (an abstract class always has
*       virtuals), but the reverse doesn't (polymorphic_class is
*       polymorphic but not abstract).
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/meta/concepts_tests_properties.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.22
*                                                            revised: 2026.12.29
*******************************************************************************/

// djinterp
#include "concepts_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

/*
concepts_tests_properties
  Each concept of the group, met by the fixtures that should meet it and
refused by the others.
*/
bool
concepts_tests_properties()
{
    bool verdict = true;

    using fixtures::empty_class;
    using fixtures::trivial_class;
    using fixtures::nontrivial_class;
    using fixtures::polymorphic_class;
    using fixtures::abstract_class;
    using fixtures::final_class;
    using fixtures::aggregate_class;

    // -------------------------------------------------------------------
    // CV-qualification concepts
    // -------------------------------------------------------------------

    // is_const_c
    D_CHECK_IS    (is_const_c<const int>);
    D_CHECK_IS    (is_const_c<const volatile int>);
    D_CHECK_IS    (is_const_c<int* const>);                // top-level const
    D_CHECK_IS_NOT(is_const_c<int>);
    D_CHECK_IS_NOT(is_const_c<const int*>);    // pointer-to-const
    D_CHECK_IS_NOT(is_const_c<const int&>);    // ref-to-const
    D_CHECK_IS_NOT(is_const_c<volatile int>);  // volatile, not const

    // is_volatile_c
    D_CHECK_IS    (is_volatile_c<volatile int>);
    D_CHECK_IS    (is_volatile_c<const volatile int>);
    D_CHECK_IS    (is_volatile_c<int* volatile>);          // top-level volatile
    D_CHECK_IS_NOT(is_volatile_c<int>);
    D_CHECK_IS_NOT(is_volatile_c<volatile int*>);  // pointer-to-volatile
    D_CHECK_IS_NOT(is_volatile_c<const int>);      // const, not volatile

    // -------------------------------------------------------------------
    // Triviality concepts
    // -------------------------------------------------------------------

    // is_trivial_c
    D_CHECK_IS    (is_trivial_c<int>);
    D_CHECK_IS    (is_trivial_c<trivial_class>);
    D_CHECK_IS    (is_trivial_c<empty_class>);
    D_CHECK_IS_NOT(is_trivial_c<nontrivial_class>);
    // virtuals defeat triviality
    D_CHECK_IS_NOT(is_trivial_c<polymorphic_class>);

    // is_trivially_copyable_c
    D_CHECK_IS    (is_trivially_copyable_c<int>);
    D_CHECK_IS    (is_trivially_copyable_c<trivial_class>);
    D_CHECK_IS    (is_trivially_copyable_c<empty_class>);
    D_CHECK_IS_NOT(is_trivially_copyable_c<nontrivial_class>);
    D_CHECK_IS_NOT(is_trivially_copyable_c<polymorphic_class>);

    // is_standard_layout_c
    D_CHECK_IS    (is_standard_layout_c<int>);
    D_CHECK_IS    (is_standard_layout_c<trivial_class>);
    D_CHECK_IS    (is_standard_layout_c<empty_class>);
    D_CHECK_IS    (is_standard_layout_c<aggregate_class>);
    D_CHECK_IS_NOT(is_standard_layout_c<polymorphic_class>);

    // pod_type - trivial AND standard_layout
    D_CHECK_IS    (pod_type<int>);
    D_CHECK_IS    (pod_type<trivial_class>);
    D_CHECK_IS    (pod_type<empty_class>);
    D_CHECK_IS_NOT(pod_type<nontrivial_class>);            // fails triviality
    D_CHECK_IS_NOT(pod_type<polymorphic_class>);           // fails both halves

    //   structural invariant: pod_type IS the conjunction of trivial
    // and standard_layout, no more and no less
    D_CHECK_IS(pod_type<int> ==
               ( is_trivial_c<int> &&
                 is_standard_layout_c<int> ));
    D_CHECK_IS(
        pod_type<trivial_class> == ( is_trivial_c<trivial_class> &&
                                     is_standard_layout_c<trivial_class> ));
    D_CHECK_IS(pod_type<polymorphic_class> ==
               ( is_trivial_c<polymorphic_class> &&
                 is_standard_layout_c<polymorphic_class> ));

    // -------------------------------------------------------------------
    // Lifetime / structure concepts
    // -------------------------------------------------------------------

    // is_empty_c
    D_CHECK_IS    (is_empty_c<empty_class>);
    D_CHECK_IS_NOT(is_empty_c<trivial_class>);             // has data members
    D_CHECK_IS_NOT(is_empty_c<polymorphic_class>);         // has vptr
    D_CHECK_IS_NOT(is_empty_c<int>);

    // is_polymorphic_c
    D_CHECK_IS    (is_polymorphic_c<polymorphic_class>);
    // abstract IS polymorphic
    D_CHECK_IS    (is_polymorphic_c<abstract_class>);
    D_CHECK_IS_NOT(is_polymorphic_c<empty_class>);
    D_CHECK_IS_NOT(is_polymorphic_c<trivial_class>);
    D_CHECK_IS_NOT(is_polymorphic_c<int>);

    // is_abstract_c
    D_CHECK_IS    (is_abstract_c<abstract_class>);
    // virtuals but not pure
    D_CHECK_IS_NOT(is_abstract_c<polymorphic_class>);
    D_CHECK_IS_NOT(is_abstract_c<empty_class>);
    D_CHECK_IS_NOT(is_abstract_c<int>);

    //   structural invariant: abstract implies polymorphic
    D_CHECK_IS( (!is_abstract_c<abstract_class>) ||
                (is_polymorphic_c<abstract_class>) );

    // is_final_c
    D_CHECK_IS    (is_final_c<final_class>);
    D_CHECK_IS_NOT(is_final_c<empty_class>);
    D_CHECK_IS_NOT(is_final_c<int>);

    // is_aggregate_c
    D_CHECK_IS    (is_aggregate_c<aggregate_class>);
    D_CHECK_IS    (is_aggregate_c<trivial_class>);         // also an aggregate
    D_CHECK_IS    (is_aggregate_c<empty_class>);           // empty is aggregate
    // arrays are aggregates
    D_CHECK_IS    (is_aggregate_c<int[5]>);
    // virtuals defeat aggregate
    D_CHECK_IS_NOT(is_aggregate_c<polymorphic_class>);
    // scalars are not aggregates
    D_CHECK_IS_NOT(is_aggregate_c<int>);

    return verdict;
}

NS_END  // testing
NS_END  // djinterp
