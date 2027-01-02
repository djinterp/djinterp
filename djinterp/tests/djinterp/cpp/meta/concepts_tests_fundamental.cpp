/*******************************************************************************
* djinterp [meta]                                 concepts_tests_fundamental.cpp
*
*   Tests for concepts.hpp section 3.1: fundamental type concepts.
* Covers: is_void_c, is_null_pointer_c, nonvoid, is_array_c,
* bounded_array, unbounded_array, is_enum_c, scoped_enum, unscoped_enum,
* is_pointer_c, is_member_pointer_c, is_lvalue_reference_c,
* is_rvalue_reference_c, is_reference_c, is_class_c, is_union_c,
* is_function_c.
*
*   Edge cases exercised: cv-qualified void / nullptr_t variants
* (is_void_c is documented as accepting "cv-qualified void"); the
* `int[]` vs `int[5]` split between bounded_array and unbounded_array;
* the scoped / unscoped enum split; data-member pointers vs
* member-function pointers under is_member_pointer_c; lvalue / rvalue /
* both for the reference concepts; structs vs unions vs free functions
* for is_class_c / is_union_c / is_function_c.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/meta/concepts_tests_fundamental.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.22
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <cstddef>  // std::nullptr_t
// djinterp
#include "concepts_tests.hpp"  // the suite's declarations


namespace
{
    // free_function
    //   helper: a free function used to probe is_function_c.  Lives
    // in an unnamed namespace so it has no external linkage.
    void
    free_function()
    {
        return;
    }
}  // unnamed namespace

NS_DJINTERP
NS_TESTING

/*
concepts_tests_fundamental
  Each concept of the group, met by the fixtures that should meet it and
refused by the others.
*/
bool
concepts_tests_fundamental()
{
    bool verdict = true;

    using fixtures::trivial_class;
    using fixtures::union_t;
    using fixtures::unscoped_enum_t;
    using fixtures::scoped_enum_t;
    using fixtures::pointee_class;

    // -------------------------------------------------------------------
    // Void and null concepts
    // -------------------------------------------------------------------

    // is_void_c - documented as "(cv-qualified) void"
    D_CHECK_IS    (is_void_c<void>);
    D_CHECK_IS    (is_void_c<const void>);
    D_CHECK_IS    (is_void_c<volatile void>);
    D_CHECK_IS    (is_void_c<const volatile void>);
    D_CHECK_IS_NOT(is_void_c<int>);
    D_CHECK_IS_NOT(is_void_c<void*>);   // pointer-to-void is NOT void
    D_CHECK_IS_NOT(is_void_c<void()>);  // function returning void

    // is_null_pointer_c
    D_CHECK_IS    (is_null_pointer_c<std::nullptr_t>);
    D_CHECK_IS    (is_null_pointer_c<const std::nullptr_t>);
    D_CHECK_IS_NOT(is_null_pointer_c<void*>);
    D_CHECK_IS_NOT(is_null_pointer_c<int>);

    // nonvoid - the inverse of is_void_c
    D_CHECK_IS_NOT(nonvoid<void>);
    D_CHECK_IS_NOT(nonvoid<const void>);
    D_CHECK_IS    (nonvoid<int>);
    D_CHECK_IS    (nonvoid<void*>);
    D_CHECK_IS    (nonvoid<trivial_class>);

    // -------------------------------------------------------------------
    // Array concepts
    // -------------------------------------------------------------------

    // is_array_c - both bounded and unbounded
    D_CHECK_IS    (is_array_c<int[5]>);
    D_CHECK_IS    (is_array_c<int[]>);
    D_CHECK_IS    (is_array_c<int[3][4]>);
    D_CHECK_IS_NOT(is_array_c<int>);
    D_CHECK_IS_NOT(is_array_c<int*>);              // pointer is NOT array

    // bounded_array - only `T[N]`
    D_CHECK_IS    (bounded_array<int[5]>);
    D_CHECK_IS    (bounded_array<char[1]>);
    D_CHECK_IS_NOT(bounded_array<int[]>);          // unbounded
    D_CHECK_IS_NOT(bounded_array<int>);
    D_CHECK_IS_NOT(bounded_array<int*>);

    // unbounded_array - only `T[]`
    D_CHECK_IS    (unbounded_array<int[]>);
    D_CHECK_IS_NOT(unbounded_array<int[5]>);       // bounded
    D_CHECK_IS_NOT(unbounded_array<int>);
    D_CHECK_IS_NOT(unbounded_array<int*>);

    //   structural invariant: bounded_array and unbounded_array partition
    // is_array_c
    D_CHECK_IS( bounded_array<int[5]> ||
                unbounded_array<int[5]> );
    D_CHECK_IS( bounded_array<int[]> ||
                unbounded_array<int[]> );
    D_CHECK_IS_NOT( bounded_array<int[5]> &&
                    unbounded_array<int[5]> );

    // -------------------------------------------------------------------
    // Enum concepts
    // -------------------------------------------------------------------

    // is_enum_c - both scoped and unscoped
    D_CHECK_IS    (is_enum_c<unscoped_enum_t>);
    D_CHECK_IS    (is_enum_c<scoped_enum_t>);
    D_CHECK_IS_NOT(is_enum_c<int>);
    D_CHECK_IS_NOT(is_enum_c<trivial_class>);

    // scoped_enum - only enum class / enum struct
    D_CHECK_IS    (scoped_enum<scoped_enum_t>);
    D_CHECK_IS_NOT(scoped_enum<unscoped_enum_t>);
    D_CHECK_IS_NOT(scoped_enum<int>);

    // unscoped_enum - only the C-style ones
    D_CHECK_IS    (unscoped_enum<unscoped_enum_t>);
    D_CHECK_IS_NOT(unscoped_enum<scoped_enum_t>);
    D_CHECK_IS_NOT(unscoped_enum<int>);

    //   structural invariant: scoped_enum and unscoped_enum partition
    // is_enum_c
    D_CHECK_IS(scoped_enum<scoped_enum_t> ||
               unscoped_enum<scoped_enum_t>);
    D_CHECK_IS(scoped_enum<unscoped_enum_t> ||
               unscoped_enum<unscoped_enum_t>);
    D_CHECK_IS_NOT(scoped_enum<scoped_enum_t> &&
                   unscoped_enum<scoped_enum_t>);

    // -------------------------------------------------------------------
    // Pointer and reference concepts
    // -------------------------------------------------------------------

    // is_pointer_c
    D_CHECK_IS    (is_pointer_c<int*>);
    D_CHECK_IS    (is_pointer_c<const int*>);
    D_CHECK_IS    (is_pointer_c<void*>);
    D_CHECK_IS    (is_pointer_c<int**>);
    D_CHECK_IS_NOT(is_pointer_c<int>);
    // reference, not pointer
    D_CHECK_IS_NOT(is_pointer_c<int&>);
    D_CHECK_IS_NOT(is_pointer_c<int pointee_class::*>);       // member pointer

    // is_member_pointer_c - both data and function member pointers
    D_CHECK_IS    (is_member_pointer_c<int pointee_class::*>);
    D_CHECK_IS    (is_member_pointer_c<void (pointee_class::*)()>);
    D_CHECK_IS_NOT(is_member_pointer_c<int*>);                // plain pointer
    D_CHECK_IS_NOT(is_member_pointer_c<int>);

    // is_lvalue_reference_c
    D_CHECK_IS    (is_lvalue_reference_c<int&>);
    D_CHECK_IS    (is_lvalue_reference_c<const int&>);
    D_CHECK_IS_NOT(is_lvalue_reference_c<int&&>);
    D_CHECK_IS_NOT(is_lvalue_reference_c<int>);

    // is_rvalue_reference_c
    D_CHECK_IS    (is_rvalue_reference_c<int&&>);
    D_CHECK_IS_NOT(is_rvalue_reference_c<int&>);
    D_CHECK_IS_NOT(is_rvalue_reference_c<int>);

    // is_reference_c - accepts BOTH lvalue and rvalue
    D_CHECK_IS    (is_reference_c<int&>);
    D_CHECK_IS    (is_reference_c<int&&>);
    D_CHECK_IS    (is_reference_c<const int&>);
    D_CHECK_IS_NOT(is_reference_c<int>);
    D_CHECK_IS_NOT(is_reference_c<int*>);

    //   structural invariant: lvalue + rvalue ref concepts partition
    // is_reference_c
    D_CHECK_IS    (is_lvalue_reference_c<int&> ||
                   is_rvalue_reference_c<int&>);
    D_CHECK_IS    (is_lvalue_reference_c<int&&> ||
                   is_rvalue_reference_c<int&&>);
    D_CHECK_IS_NOT(is_lvalue_reference_c<int&> &&
                   is_rvalue_reference_c<int&>);

    // -------------------------------------------------------------------
    // Class and function concepts
    // -------------------------------------------------------------------

    // is_class_c - structs and classes both qualify
    D_CHECK_IS    (is_class_c<trivial_class>);
    D_CHECK_IS_NOT(is_class_c<union_t>);            // union, not class
    D_CHECK_IS_NOT(is_class_c<int>);
    D_CHECK_IS_NOT(is_class_c<unscoped_enum_t>);
    D_CHECK_IS_NOT(is_class_c<int*>);

    // is_union_c
    D_CHECK_IS    (is_union_c<union_t>);
    D_CHECK_IS_NOT(is_union_c<trivial_class>);
    D_CHECK_IS_NOT(is_union_c<int>);

    //   structural invariant: classes and unions are disjoint
    D_CHECK_IS_NOT( is_class_c<trivial_class> &&
                    is_union_c<trivial_class> );
    D_CHECK_IS_NOT( is_class_c<union_t> &&
                    is_union_c<union_t> );

    // is_function_c - bare function types, NOT function pointers
    D_CHECK_IS    (is_function_c<void()>);
    D_CHECK_IS    (is_function_c<int(int, double)>);
    // function POINTER
    D_CHECK_IS_NOT(is_function_c<void(*)()>);
    // pointer to free fn
    D_CHECK_IS_NOT(is_function_c<decltype(free_function)*>);

    //   silence unused-warning for free_function in the rare case the
    // compiler's diagnostic is finicky about uses confined to decltype
    (void)&free_function;

    return verdict;
}

NS_END  // testing
NS_END  // djinterp
