/*******************************************************************************
* djinterp [meta]                                      concepts_tests_macros.cpp
*
*   Tests for concepts.hpp section 1: the D_CONCEPT_HAS_* macro family.
* Each macro emits a unary concept; this TU instantiates one concept per
* macro using the `method_haver` / `method_lacker` fixtures and checks
* both the positive (method present) and negative (method absent) sides.
*
*   The macros are instantiated at file scope here, in an unnamed
* namespace, so the emitted concept names cannot collide with anything
* in djinterp or with the suite-internal fixtures.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/meta/concepts_tests_macros.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.22
*                                                            revised: 2027.01.01
*******************************************************************************/

// djinterp
#include "concepts_tests.hpp"  // the suite's declarations


// -----------------------------------------------------------------------------
// macro instantiations (file scope, unnamed namespace)
// -----------------------------------------------------------------------------
// Each macro below produces a concept whose name is given as the first
// argument.  The macros are namespace-agnostic by design, so they're
// emitted here at unnamed-namespace scope to keep their names local.

namespace
{

    // D_CONCEPT_HAS_METHOD : detects T.foo() with no args
    D_CONCEPT_HAS_METHOD(has_foo,
                         foo)

    // D_CONCEPT_HAS_METHOD_ARGS : detects T.bar(int)
    D_CONCEPT_HAS_METHOD_ARGS(has_bar_int,
                              bar,
                              int)

    // D_CONCEPT_HAS_METHOD_TYPED : detects T.baz() -> int
    D_CONCEPT_HAS_METHOD_TYPED(has_baz_returns_int,
                               baz,
                               int)

    //   negative cross-check: the same method exists, but the requested
    // return type is wrong; the concept must NOT be satisfied.
    D_CONCEPT_HAS_METHOD_TYPED(has_baz_returns_double,
                               baz,
                               double)

    // D_CONCEPT_HAS_METHOD_ARGS_TYPED : detects T.qux(int) -> int
    D_CONCEPT_HAS_METHOD_ARGS_TYPED(has_qux_int_returns_int,
                                    qux,
                                    int,
                                    int)

    //   negative cross-check: right arg type, wrong return type
    D_CONCEPT_HAS_METHOD_ARGS_TYPED(has_qux_int_returns_void,
                                    qux,
                                    void,
                                    int)

    // D_CONCEPT_HAS_TYPE : detects nested type T::nested
    D_CONCEPT_HAS_TYPE(has_nested_type,
                       nested)

    //   negative cross-check: the type alias name is wrong
    D_CONCEPT_HAS_TYPE(has_missing_type,
                       missing_type_name)

    // D_CONCEPT_HAS_STATIC_MEMBER : detects T::kStatic
    D_CONCEPT_HAS_STATIC_MEMBER(has_kStatic,
                                kStatic)

    //   negative cross-check: the static member name is wrong
    D_CONCEPT_HAS_STATIC_MEMBER(has_missing_static,
                                missing_static_name)

}  // unnamed namespace

NS_DJINTERP
NS_TESTING

/*
concepts_tests_macros
  Each concept of the group, met by the fixtures that should meet it and
refused by the others.
*/
bool
concepts_tests_macros()
{
    bool verdict = true;

    using fixtures::method_haver;
    using fixtures::method_lacker;
    using fixtures::kstatic_enumerator;
    using fixtures::kstatic_field;
    using fixtures::kstatic_method;

    // - D_CONCEPT_HAS_METHOD ------------------------------------------------
    D_CHECK_IS    (has_foo<method_haver>);
    D_CHECK_IS_NOT(has_foo<method_lacker>);
    //   negative case: a type that has bar but not foo also fails has_foo,
    // because foo() specifically is what's being detected
    D_CHECK_IS_NOT(has_foo<int>);

    // - D_CONCEPT_HAS_METHOD_ARGS -------------------------------------------
    D_CHECK_IS    (has_bar_int<method_haver>);
    D_CHECK_IS_NOT(has_bar_int<method_lacker>);
    //   negative: method exists but with a different signature - e.g. on
    // a type that has foo() (no args) but not bar(int)
    D_CHECK_IS_NOT(has_bar_int<int>);

    // - D_CONCEPT_HAS_METHOD_TYPED ------------------------------------------
    D_CHECK_IS    (has_baz_returns_int<method_haver>);
    D_CHECK_IS_NOT(has_baz_returns_int<method_lacker>);
    //   the method exists but returns int, not double - the typed
    // form must reject it
    D_CHECK_IS_NOT(has_baz_returns_double<method_haver>);

    // - D_CONCEPT_HAS_METHOD_ARGS_TYPED -------------------------------------
    D_CHECK_IS    (has_qux_int_returns_int<method_haver>);
    D_CHECK_IS_NOT(has_qux_int_returns_int<method_lacker>);
    //   right arg type, wrong return type
    D_CHECK_IS_NOT(has_qux_int_returns_void<method_haver>);

    // - D_CONCEPT_HAS_TYPE --------------------------------------------------
    D_CHECK_IS    (has_nested_type<method_haver>);
    D_CHECK_IS_NOT(has_nested_type<method_lacker>);
    D_CHECK_IS_NOT(has_missing_type<method_haver>);
    //   primitive types have no nested types
    D_CHECK_IS_NOT(has_nested_type<int>);

    // - D_CONCEPT_HAS_STATIC_MEMBER -----------------------------------------
    D_CHECK_IS    (has_kStatic<method_haver>);
    D_CHECK_IS_NOT(has_kStatic<method_lacker>);
    D_CHECK_IS_NOT(has_missing_static<method_haver>);
    D_CHECK_IS_NOT(has_kStatic<int>);
    //   a field and a member function are not static; an enumerator counts
    D_CHECK_IS_NOT(has_kStatic<kstatic_field>);
    D_CHECK_IS_NOT(has_kStatic<kstatic_method>);
    D_CHECK_IS    (has_kStatic<kstatic_enumerator>);

    return verdict;
}

NS_END  // testing
NS_END  // djinterp
