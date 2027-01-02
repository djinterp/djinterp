/*******************************************************************************
* djinterp [meta]                                        concepts_tests_pack.cpp
*
*   Tests for concepts.hpp section 3.11: parameter pack concepts.
* Covers: single_type, empty_pack, nonempty_pack, all_same,
* all_convertible_to, all_derived_from, single_type_arg,
* single_tuple_arg, nonvoid_pack.
*
*   Edge cases of particular interest:
*     - single_type / empty_pack / nonempty_pack partition every pack
*       by arity (0, 1, >1).
*     - all_same requires a leading type parameter (`_First`) plus the
*       rest pack, so the empty case is the one-type-only case
*       <_First> with an empty rest pack - which vacuously satisfies
*       the concept.
*     - single_tuple_arg is the new concept added during the audit;
*       it parallels djinterp::is_single_tuple_arg and accepts exactly
*       one parameter that must be a std::tuple specialization.
*     - all_derived_from / all_convertible_to vacuously hold on empty
*       packs because the fold expression's identity is `true`.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/meta/concepts_tests_pack.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.22
*                                                            revised: 2026.12.29
*******************************************************************************/

// djinterp
#include "concepts_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

/*
concepts_tests_pack
  Each concept of the group, met by the fixtures that should meet it and
refused by the others.
*/
bool
concepts_tests_pack()
{
    bool verdict = true;

    using fixtures::polymorphic_class;
    using fixtures::derived_from_polymorphic;
    using fixtures::trivial_class;
    using fixtures::empty_tuple_t;
    using fixtures::single_element_tuple_t;
    using fixtures::heterogeneous_tuple_t;

    // -------------------------------------------------------------------
    // single_type - exactly one element in the pack
    // -------------------------------------------------------------------

    D_CHECK_IS    ((single_type<int>));
    D_CHECK_IS    ((single_type<void>));                     // void counts
    D_CHECK_IS    ((single_type<trivial_class>));
    D_CHECK_IS_NOT((single_type<>));                         // empty
    D_CHECK_IS_NOT((single_type<int, double>));              // two
    D_CHECK_IS_NOT((single_type<int, int, int>));            // three

    // -------------------------------------------------------------------
    // empty_pack
    // -------------------------------------------------------------------

    D_CHECK_IS    ((empty_pack<>));
    D_CHECK_IS_NOT((empty_pack<int>));
    D_CHECK_IS_NOT((empty_pack<int, double>));

    // -------------------------------------------------------------------
    // nonempty_pack
    // -------------------------------------------------------------------

    D_CHECK_IS_NOT((nonempty_pack<>));
    D_CHECK_IS    ((nonempty_pack<int>));
    D_CHECK_IS    ((nonempty_pack<int, double>));
    D_CHECK_IS    ((nonempty_pack<int, double, char>));

    //   structural invariants over the arity-partition trio
    D_CHECK_IS    (empty_pack<>          != nonempty_pack<>);
    D_CHECK_IS    (empty_pack<int>       != nonempty_pack<int>);
    D_CHECK_IS_NOT(( (single_type<>) &&
                     (nonempty_pack<>) ));
    D_CHECK_IS    (( (single_type<int>) &&
                     (nonempty_pack<int>) ));

    // -------------------------------------------------------------------
    // all_same - leading type + rest pack, all identical
    // -------------------------------------------------------------------
    //   The concept is single-arg-minimum (the leading _First is not
    // optional); rest is a variadic pack.

    //   one arg: vacuously all_same (no rest to disagree with)
    D_CHECK_IS    ((all_same<int>));
    D_CHECK_IS    ((all_same<void>));

    //   two-plus: every entry must equal _First
    D_CHECK_IS    ((all_same<int, int>));
    D_CHECK_IS    ((all_same<int, int, int>));
    D_CHECK_IS    ((all_same<int, int, int, int>));
    D_CHECK_IS_NOT((all_same<int, long>));
    D_CHECK_IS_NOT((all_same<int, int, long>));
    D_CHECK_IS_NOT((all_same<int, long, int>));

    //   cv-qualifiers and references count - all_same uses same_as
    D_CHECK_IS_NOT((all_same<int, const int>));
    D_CHECK_IS_NOT((all_same<int, int&>));

    // -------------------------------------------------------------------
    // all_convertible_to - every type convertible to target
    // -------------------------------------------------------------------

    //   empty pack: vacuously true
    D_CHECK_IS    ((all_convertible_to<int>));

    //   one or more: convertibility holds
    D_CHECK_IS    ((all_convertible_to<long,    int>));
    D_CHECK_IS    ((all_convertible_to<long,    int, short, char>));
    D_CHECK_IS    ((all_convertible_to<double,  int, float, char>));

    //   one element breaks the chain
    // none of these is int*
    D_CHECK_IS_NOT((all_convertible_to<int*,    int, double>));
    // trivial_class not int-convertible
    D_CHECK_IS_NOT((all_convertible_to<int,     int, trivial_class>));

    // -------------------------------------------------------------------
    // all_derived_from - every type derived from base
    // -------------------------------------------------------------------

    //   empty: vacuously true
    D_CHECK_IS    ((all_derived_from<polymorphic_class>));

    //   the base is derived_from itself; a derived type is too
    D_CHECK_IS    ((all_derived_from<polymorphic_class, polymorphic_class>));
    D_CHECK_IS    ((all_derived_from<polymorphic_class,
                                     derived_from_polymorphic>));
    D_CHECK_IS    ((all_derived_from<polymorphic_class,
                                     polymorphic_class,
                                     derived_from_polymorphic>));

    //   trivial_class is unrelated to polymorphic_class
    D_CHECK_IS_NOT((all_derived_from<polymorphic_class,
                                     derived_from_polymorphic,
                                     trivial_class>));
    D_CHECK_IS_NOT((all_derived_from<polymorphic_class, int>));

    // -------------------------------------------------------------------
    // single_type_arg - pack of exactly one element of type _Type
    // -------------------------------------------------------------------

    D_CHECK_IS    ((single_type_arg<int, int>));
    D_CHECK_IS_NOT((single_type_arg<int, long>));            // wrong type
    D_CHECK_IS_NOT((single_type_arg<int>));                  // empty rest pack
    D_CHECK_IS_NOT((single_type_arg<int, int, int>));        // two args
    D_CHECK_IS_NOT((single_type_arg<int, const int>));       // cv counts

    // -------------------------------------------------------------------
    // single_tuple_arg - pack of exactly one element that IS a tuple
    // -------------------------------------------------------------------
    //   New concept added during the audit; parallels
    // djinterp::is_single_tuple_arg.

    D_CHECK_IS    ((single_tuple_arg<empty_tuple_t>));
    D_CHECK_IS    ((single_tuple_arg<single_element_tuple_t>));
    D_CHECK_IS    ((single_tuple_arg<heterogeneous_tuple_t>));

    //   empty pack: fails the size check
    D_CHECK_IS_NOT((single_tuple_arg<>));

    //   single non-tuple element: fails the content check
    D_CHECK_IS_NOT((single_tuple_arg<int>));
    D_CHECK_IS_NOT((single_tuple_arg<trivial_class>));
    D_CHECK_IS_NOT((single_tuple_arg<void>));

    //   two-plus elements: fails the size check, even if both ARE tuples
    D_CHECK_IS_NOT((single_tuple_arg<empty_tuple_t, empty_tuple_t>));
    D_CHECK_IS_NOT((single_tuple_arg<heterogeneous_tuple_t, int>));

    // -------------------------------------------------------------------
    // nonvoid_pack - every type is non-void
    // -------------------------------------------------------------------

    //   empty pack: vacuously true (no void to find)
    D_CHECK_IS    ((nonvoid_pack<>));

    //   all non-void
    D_CHECK_IS    ((nonvoid_pack<int>));
    D_CHECK_IS    ((nonvoid_pack<int, double, char>));
    // pointer-to-void is non-void
    D_CHECK_IS    ((nonvoid_pack<void*>));

    //   any void breaks it
    D_CHECK_IS_NOT((nonvoid_pack<void>));
    D_CHECK_IS_NOT((nonvoid_pack<int, void>));
    D_CHECK_IS_NOT((nonvoid_pack<void, int>));
    D_CHECK_IS_NOT((nonvoid_pack<int, void, char>));
    // cv-qualified void counts
    D_CHECK_IS_NOT((nonvoid_pack<const void>));

    return verdict;
}

NS_END  // testing
NS_END  // djinterp
