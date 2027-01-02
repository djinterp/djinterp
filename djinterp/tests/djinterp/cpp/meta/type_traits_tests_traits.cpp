/*******************************************************************************
* djinterp [meta]                                   type_traits_tests_traits.cpp
*
*   Unit tests for the "container-shape" detection traits in Section 3
* of type_traits.hpp:
*     - has_max_size            + _v
*     - has_nested_template_type + _v
*     - has_variadic_constructor + _v
*     - is_allocator            + _v
*     - is_bounded              + _v
*     - is_nonvoid              + _v
*     - is_sized                + _v
*     - is_valid_size_type      + _v
*
*   Each trait is exercised against:
*     - a positive subject crafted to satisfy the predicate exactly
*     - a negative subject lacking the feature(s)
*     - a near-miss subject (e.g. has size_type but no max_size, or
*       size_type that isn't size_t-convertible) where the trait's
*       composite predicate must reject correctly
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/meta/type_traits_tests_traits.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.20
*                                                            revised: 2027.01.01
*******************************************************************************/
// std
#include <cstddef>      // std::size_t
#include <memory>       // std::allocator
#include <type_traits>  // std::is_class, std::is_arithmetic
#include <vector>       // std::vector
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "./type_traits_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

namespace
{

// has_max_size_subject_t
//   subject: size_type AND `static constexpr` max_size of EXACTLY
// `const size_type` (the trait checks this with std::is_same). Positive
// case.
struct has_max_size_subject_t
{
    using size_type = std::size_t;
    static constexpr const size_type max_size = 1024;
};

// has_max_size_wrong_type_t
//   subject: size_type and max_size exist, but max_size is `const int`
// (not the type's own size_type).  The trait demands type-identity via
// std::is_same - this should be rejected.
struct has_max_size_wrong_type_t
{
    using size_type = std::size_t;
    static constexpr const int max_size = 1024;
};

// has_max_size_field_t
//   subject: max_size is `const size_type`, but a field of each object and not
// a constant of the class. Negative case.
struct has_max_size_field_t
{
    using size_type = std::size_t;
    const size_type max_size;
};

// no_max_size_t
//   subject: has size_type but no max_size. Negative case.
struct no_max_size_t
{
    using size_type = std::size_t;
};

// has_nested_template_type_subject_t
//   subject: has nested template alias `type<X> = X`. Positive case.
struct has_nested_template_type_subject_t
{
    template<typename _X>
    using type = _X;
};

// has_nested_template_type_negative_t
//   subject: has a NON-template `type` (regular typedef). Negative case
// for has_nested_template_type because the probe is
// `typename _Type::template type<int>`, which fails unless `type` is
// a template.
struct has_nested_template_type_negative_t
{
    using type = int;  // non-template - can't be instantiated with <int>
};

// has_variadic_constructor_subject_t
//   subject: a class with a single-arg ctor accepting itself by value
// (the trait probes `decltype(_Type(std::declval<_Type>()))`).  Positive
// case.
struct has_variadic_constructor_subject_t
{
    has_variadic_constructor_subject_t() = default;

    has_variadic_constructor_subject_t(
        const has_variadic_constructor_subject_t& _other
    ) = default;
};

// not_constructible_from_self_t
//   subject: copy ctor deleted -> probe fails.  Negative case.
struct not_constructible_from_self_t
{
    not_constructible_from_self_t() = default;

    not_constructible_from_self_t(
        const not_constructible_from_self_t& _other
    ) = delete;
};

// is_sized_strange_t
//   subject: size() exists and returns size_t, but size_type is unrelated
// (a struct, not convertible to size_t).  Should be rejected by is_sized.
struct is_sized_strange_t
{
    struct opaque
    {};

    using size_type = opaque;

    // size
    //   method: there to be found, by its name and its type.
    std::size_t size() const
    {
        return 0;
    }
};

// is_sized_negative_t
//   subject: has size_type but no size() method.  Negative case.
struct is_sized_negative_t
{
    using size_type = std::size_t;
};

}  // namespace


//==============================================================================
// 1.  has_max_size  (compile-time)
//==============================================================================

D_STATIC_ASSERT(has_max_size<has_max_size_subject_t>::value == true,
                "has_max_size<positive subject> -> true");
D_STATIC_ASSERT(has_max_size<has_max_size_wrong_type_t>::value == false,
                "has_max_size: max_size wrong type -> false (strict type "
                "identity)");
D_STATIC_ASSERT(has_max_size<no_max_size_t>::value == false,
                "has_max_size: no max_size -> false");
D_STATIC_ASSERT(has_max_size<has_max_size_field_t>::value == false,
                "has_max_size: a field -> false");
D_STATIC_ASSERT(has_max_size<int>::value == false,
                "has_max_size<int> -> false");

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    D_STATIC_ASSERT(has_max_size_v<has_max_size_subject_t> == true,
                    "has_max_size_v: matches struct (true)");
    D_STATIC_ASSERT(has_max_size_v<no_max_size_t> == false,
                    "has_max_size_v: matches struct (false)");
#endif


//==============================================================================
// 2.  has_nested_template_type  (compile-time)
//==============================================================================

D_STATIC_ASSERT(
    has_nested_template_type<has_nested_template_type_subject_t>::value == true,
    "has_nested_template_type: nested alias template -> true");
D_STATIC_ASSERT(
    has_nested_template_type<has_nested_template_type_negative_t>::value ==
    false,
    "has_nested_template_type: non-template `type` -> false");
D_STATIC_ASSERT(has_nested_template_type<int>::value == false,
                "has_nested_template_type<int> -> false");

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    D_STATIC_ASSERT(
        has_nested_template_type_v<has_nested_template_type_subject_t> == true,
        "has_nested_template_type_v: matches struct (true)");
    D_STATIC_ASSERT(
        has_nested_template_type_v<has_nested_template_type_negative_t> ==
        false,
        "has_nested_template_type_v: matches struct (false)");
#endif


//==============================================================================
// 3.  has_variadic_constructor  (compile-time)
//==============================================================================
//   The trait's probe is `decltype(_Type(std::declval<_Type>()))` -
// i.e. constructible from itself.  Any copy- or move-constructible type
// passes; only types that delete or hide the relevant constructor fail.

D_STATIC_ASSERT(
    has_variadic_constructor<has_variadic_constructor_subject_t>::value == true,
    "has_variadic_constructor<copy-constructible> -> true");
D_STATIC_ASSERT(has_variadic_constructor<int>::value == true,
                "has_variadic_constructor<int> -> true (builtin)");
D_STATIC_ASSERT(
    has_variadic_constructor<not_constructible_from_self_t>::value == false,
    "has_variadic_constructor<copy-deleted> -> false");

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    D_STATIC_ASSERT(has_variadic_constructor_v<int> == true,
                    "has_variadic_constructor_v: matches struct (true)");
    D_STATIC_ASSERT(
        has_variadic_constructor_v<not_constructible_from_self_t> == false,
        "has_variadic_constructor_v: matches struct (false)");
#endif


//==============================================================================
// 4.  is_allocator  (compile-time)
//==============================================================================
//   The probes ask the allocator itself for value_type, allocate(n) and
// deallocate(p, n). They used to go through std::allocator_traits, with
// two faults this suite pinned: std::allocator_traits<int> was a
// hard error, so no negative case compiled, and the allocate probe passed
// an rvalue where an lvalue is taken, so no allocator qualified. Both are
// fixed (2026-11-09), so the negative cases are checked as well.

D_STATIC_ASSERT(is_allocator<std::allocator<int>>::value == true,
                "is_allocator<allocator<int>> -> true");
D_STATIC_ASSERT(is_allocator<std::allocator<char>>::value == true,
                "is_allocator<allocator<char>> -> true");
D_STATIC_ASSERT(is_allocator<int>::value == false,
                "is_allocator<int> -> false");
D_STATIC_ASSERT(is_allocator<std::vector<int>>::value == false,
                "is_allocator<vector<int>> -> false (no allocate)");

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    D_STATIC_ASSERT(is_allocator_v<std::allocator<int>> == true,
                    "is_allocator_v matches struct (true)");
    D_STATIC_ASSERT(is_allocator_v<int> == false,
                    "is_allocator_v matches struct (false)");
#endif


//==============================================================================
// 5.  is_bounded  (compile-time)
//==============================================================================
//   is_bounded<T, Trait> := Trait<T>::value AND has_max_size<T>::value.

// has_max_size_subject_t satisfies has_max_size; is_class is also true
D_STATIC_ASSERT((is_bounded<has_max_size_subject_t,
                            std::is_class>::value == true),
                "is_bounded<positive, is_class> -> true (both predicates "
                "pass)");

// passes has_max_size but fails the secondary trait
D_STATIC_ASSERT((is_bounded<has_max_size_subject_t,
                            std::is_arithmetic>::value == false),
                "is_bounded<positive, is_arithmetic> -> false (secondary trait "
                "fails)");

// fails has_max_size
D_STATIC_ASSERT((is_bounded<no_max_size_t, std::is_class>::value == false),
                "is_bounded<no_max_size, is_class> -> false");

// fails both
D_STATIC_ASSERT((is_bounded<int, std::is_class>::value == false),
                "is_bounded<int, is_class> -> false");

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    D_STATIC_ASSERT((is_bounded_v<has_max_size_subject_t,
                                  std::is_class> == true),
                    "is_bounded_v matches struct (true)");
    D_STATIC_ASSERT((is_bounded_v<int, std::is_class> == false),
                    "is_bounded_v matches struct (false)");
#endif


//==============================================================================
// 6.  is_nonvoid  (compile-time)
//==============================================================================

// positive cases
D_STATIC_ASSERT(is_nonvoid<int>::value == true,
                "is_nonvoid<int> -> true");
D_STATIC_ASSERT(is_nonvoid<int*>::value == true,
                "is_nonvoid<int*> -> true (pointer to void is still nonvoid)");
D_STATIC_ASSERT(is_nonvoid<void*>::value == true,
                "is_nonvoid<void*> -> true (pointer to void is itself "
                "nonvoid)");
D_STATIC_ASSERT(is_nonvoid<std::vector<int>>::value == true,
                "is_nonvoid<vector<int>> -> true");

// negative cases (cv-void)
D_STATIC_ASSERT(is_nonvoid<void>::value == false,
                "is_nonvoid<void> -> false");
D_STATIC_ASSERT(is_nonvoid<const void>::value == false,
                "is_nonvoid<const void> -> false");
D_STATIC_ASSERT(is_nonvoid<volatile void>::value == false,
                "is_nonvoid<volatile void> -> false");

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    D_STATIC_ASSERT(is_nonvoid_v<int> == true,
                    "is_nonvoid_v: matches struct (true)");
    D_STATIC_ASSERT(is_nonvoid_v<void> == false,
                    "is_nonvoid_v: matches struct (false)");
#endif


//==============================================================================
// 7.  is_sized  (compile-time)
//==============================================================================
//   Requires: size_type typedef, size() method, both convertible to
// std::size_t.

using DSizedSubject = type_traits_test_types::with_size_and_size_type;

// positive case
D_STATIC_ASSERT(is_sized<DSizedSubject>::value == true,
                "is_sized<with_size_and_size_type> -> true");

// also positive: std::vector<int>
D_STATIC_ASSERT(is_sized<std::vector<int>>::value == true,
                "is_sized<vector<int>> -> true");

// negative: missing size()
D_STATIC_ASSERT(is_sized<is_sized_negative_t>::value == false,
                "is_sized: missing size() -> false");

// negative: size_type isn't convertible to size_t
D_STATIC_ASSERT(is_sized<is_sized_strange_t>::value == false,
                "is_sized: size_type not convertible to size_t -> false");

// negative: builtin
D_STATIC_ASSERT(is_sized<int>::value == false,
                "is_sized<int> -> false");

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    D_STATIC_ASSERT(is_sized_v<DSizedSubject> == true,
                    "is_sized_v: matches struct (true)");
    D_STATIC_ASSERT(is_sized_v<int> == false,
                    "is_sized_v: matches struct (false)");
#endif


//==============================================================================
// 8.  is_valid_size_type  (compile-time)
//==============================================================================
//   is_valid_size_type<T> := is_unsigned<T> AND is_arithmetic<T>.

// positive cases - unsigned arithmetic
D_STATIC_ASSERT(is_valid_size_type<std::size_t>::value == true,
                "is_valid_size_type<size_t> -> true");
D_STATIC_ASSERT(is_valid_size_type<unsigned int>::value == true,
                "is_valid_size_type<unsigned int> -> true");
D_STATIC_ASSERT(is_valid_size_type<unsigned char>::value == true,
                "is_valid_size_type<unsigned char> -> true");
D_STATIC_ASSERT(is_valid_size_type<unsigned long long>::value == true,
                "is_valid_size_type<unsigned long long> -> true");

// negative cases - signed arithmetic
D_STATIC_ASSERT(is_valid_size_type<int>::value == false,
                "is_valid_size_type<int> -> false (signed)");
D_STATIC_ASSERT(is_valid_size_type<long>::value == false,
                "is_valid_size_type<long> -> false (signed)");

// negative cases - non-arithmetic
D_STATIC_ASSERT(is_valid_size_type<void>::value == false,
                "is_valid_size_type<void> -> false");
D_STATIC_ASSERT(is_valid_size_type<int*>::value == false,
                "is_valid_size_type<int*> -> false");
D_STATIC_ASSERT(is_valid_size_type<std::vector<int>>::value == false,
                "is_valid_size_type<vector<int>> -> false");

// negative case - floating point (arithmetic but signed)
D_STATIC_ASSERT(is_valid_size_type<float>::value == false,
                "is_valid_size_type<float> -> false");
D_STATIC_ASSERT(is_valid_size_type<double>::value == false,
                "is_valid_size_type<double> -> false");

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    D_STATIC_ASSERT(is_valid_size_type_v<std::size_t> == true,
                    "is_valid_size_type_v: matches struct (true)");
    D_STATIC_ASSERT(is_valid_size_type_v<int> == false,
                    "is_valid_size_type_v: matches struct (false)");
#endif


//==============================================================================
// 9.  RUNTIME DRIVER
//==============================================================================

/*
type_traits_tests_traits
  What the static assertions above say, again at run time, each under a label
of its own.
*/
bool
type_traits_tests_traits()
{
    bool verdict = true;

    // ---- has_max_size ----
    record_assertion(verdict,
                     has_max_size<has_max_size_subject_t>::value == true,
                     "has_max_size: positive case");
    record_assertion(verdict,
                     has_max_size<has_max_size_wrong_type_t>::value == false,
                     "has_max_size: wrong type for max_size -> false");
    record_assertion(verdict,
                     has_max_size<no_max_size_t>::value == false,
                     "has_max_size: no max_size -> false");
    record_assertion(verdict,
                     has_max_size<int>::value == false,
                     "has_max_size<int> -> false");

    // ---- has_nested_template_type ----
    record_assertion(verdict,
                     has_nested_template_type<
            has_nested_template_type_subject_t>::value == true,
                     "has_nested_template_type: positive");
    record_assertion(verdict,
                     has_nested_template_type<
            has_nested_template_type_negative_t>::value == false,
                     "has_nested_template_type: non-template `type` -> false");
    record_assertion(verdict,
                     has_nested_template_type<int>::value == false,
                     "has_nested_template_type<int> -> false");

    // ---- has_variadic_constructor ----
    record_assertion(verdict,
                     has_variadic_constructor<
            has_variadic_constructor_subject_t>::value == true,
                     "has_variadic_constructor: positive");
    record_assertion(verdict,
                     has_variadic_constructor<int>::value == true,
                     "has_variadic_constructor<int> -> true");
    record_assertion(
        verdict,
        has_variadic_constructor<not_constructible_from_self_t>::value == false,
        "has_variadic_constructor: copy-deleted -> false");

    // ---- is_allocator ----
    record_assertion(verdict,
                     is_allocator<std::allocator<int>>::value == true,
                     "is_allocator<allocator<int>>");
    record_assertion(verdict,
                     is_allocator<std::allocator<char>>::value == true,
                     "is_allocator<allocator<char>>");
    record_assertion(verdict,
                     is_allocator<int>::value == false,
                     "is_allocator<int>");
    record_assertion(verdict,
                     is_allocator<std::vector<int>>::value == false,
                     "is_allocator<vector<int>>");

    // ---- is_bounded ----
    record_assertion(
        verdict,
        is_bounded<has_max_size_subject_t, std::is_class>::value == true,
        "is_bounded<positive, is_class>");
    record_assertion(
        verdict,
        is_bounded<has_max_size_subject_t, std::is_arithmetic>::value == false,
        "is_bounded<positive, is_arithmetic> -> false (2nd trait fails)");
    record_assertion(verdict,
                     is_bounded<no_max_size_t, std::is_class>::value == false,
                     "is_bounded<no_max_size, is_class> -> false");
    record_assertion(verdict,
                     is_bounded<int, std::is_class>::value == false,
                     "is_bounded<int, is_class> -> false");

    // ---- is_nonvoid ----
    record_assertion(verdict,
                     is_nonvoid<int>::value == true,
                     "is_nonvoid<int>");
    record_assertion(verdict,
                     is_nonvoid<int*>::value == true,
                     "is_nonvoid<int*>");
    record_assertion(verdict,
                     is_nonvoid<void*>::value == true,
                     "is_nonvoid<void*>");
    record_assertion(verdict,
                     is_nonvoid<void>::value == false,
                     "is_nonvoid<void>");
    record_assertion(verdict,
                     is_nonvoid<const void>::value == false,
                     "is_nonvoid<const void>");
    record_assertion(verdict,
                     is_nonvoid<volatile void>::value == false,
                     "is_nonvoid<volatile void>");

    // ---- is_sized ----
    record_assertion(verdict,
                     is_sized<DSizedSubject>::value == true,
                     "is_sized<sized_subject>");
    record_assertion(verdict,
                     is_sized<std::vector<int>>::value == true,
                     "is_sized<vector<int>>");
    record_assertion(verdict,
                     is_sized<is_sized_negative_t>::value == false,
                     "is_sized: missing size() -> false");
    record_assertion(verdict,
                     is_sized<is_sized_strange_t>::value == false,
                     "is_sized: size_type not convertible to size_t -> false");
    record_assertion(verdict,
                     is_sized<int>::value == false,
                     "is_sized<int> -> false");

    // ---- is_valid_size_type ----
    record_assertion(verdict,
                     is_valid_size_type<std::size_t>::value == true,
                     "is_valid_size_type<size_t>");
    record_assertion(verdict,
                     is_valid_size_type<unsigned int>::value == true,
                     "is_valid_size_type<unsigned int>");
    record_assertion(verdict,
                     is_valid_size_type<unsigned char>::value == true,
                     "is_valid_size_type<unsigned char>");
    record_assertion(verdict,
                     is_valid_size_type<int>::value == false,
                     "is_valid_size_type<int> -> false (signed)");
    record_assertion(verdict,
                     is_valid_size_type<void>::value == false,
                     "is_valid_size_type<void> -> false");
    record_assertion(verdict,
                     is_valid_size_type<int*>::value == false,
                     "is_valid_size_type<int*> -> false");
    record_assertion(verdict,
                     is_valid_size_type<float>::value == false,
                     "is_valid_size_type<float> -> false");

    return verdict;
}

NS_END  // testing
NS_END  // djinterp
