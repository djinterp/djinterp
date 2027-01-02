/*******************************************************************************
* djinterp [meta]                            type_traits_tests_macros_member.cpp
*
*   Unit tests for the member-detection macros now DECLARED in
* trait_detect.hpp (re-exported through Section 0.3 of type_traits.hpp,
* which was where they lived before the SFINAE toolkit was factored out):
*     - D_TYPE_TRAIT_EXPR_METHOD              (covered indirectly via HAS_METHOD)
*     - D_TYPE_TRAIT_EXPR_METHOD_ARGS         (single-arg form only - see below)
*     - D_TYPE_TRAIT_HAS_METHOD
*     - D_TYPE_TRAIT_HAS_METHOD_ARGS            (single-arg form only - see below)
*     - D_TYPE_TRAIT_HAS_TYPE
*     - D_TYPE_TRAIT_HAS_STATIC_MEMBER
*     - D_TYPE_TRAIT_MEMBER_TYPE_OR            (extract-or-fall-back; newly covered)
*
*   NOTE ON THE MACRO RENAME:
*   These macros were formerly spelled D_TRAIT_* and lived in type_traits.hpp
* itself.  They are now the D_TYPE_TRAIT_* family in trait_detect.hpp.  The
* DETECT_* expression builders were renamed to EXPR_* in the same pass
* (D_TRAIT_DETECT_METHOD -> D_TYPE_TRAIT_EXPR_METHOD, etc.), and the old
* D_TRAIT_IS_DETECTED engine is now D_TYPE_TRAIT_TRUE.
*
*   KNOWN BROKEN MACROS (not exercised here - bugs filed):
*
*   1. D_TYPE_TRAIT_EXPR_METHOD_ARGS for multi-arg cases:
*      The macro expands to `std::declval<__VA_ARGS__>()`, which packs
*      every argument into a single `std::declval` template-argument
*      list.  `std::declval` is unary, so any call shape with two or
*      more types fails to compile.  By extension, D_TYPE_TRAIT_HAS_METHOD_ARGS
*      only works for the SINGLE-arg call form.
*
*   2. D_TYPE_TRAIT_HAS_METHOD_TYPED and D_TYPE_TRAIT_HAS_METHOD_CONVERTIBLE:
*      Both synthesise an INHERIT_EXPR of shape
*      `std::is_same<D_TYPE_TRAIT_EXPR_METHOD_ARGS(...), RETURN_TYPE>`.
*      The synthesised expression contains a top-level comma INSIDE the
*      template-argument list (the `, RETURN_TYPE` part).  When the
*      surrounding D_TYPE_TRAIT_TRUE_AS macro processes its arguments,
*      that comma is seen as a fourth argument separator, so the macro
*      always errors with "too many arguments".  Neither macro can be
*      successfully invoked as currently written.
*
*   For each working macro the tests cover:
*     - positive (subject has the feature) and negative (does not)
*     - the trait fires `false` on a builtin (int) as a sanity check
*     - the `_v` variable-template alias matches `::value`
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/meta/type_traits_tests_macros_member.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.20
*                                                            revised: 2027.01.01
*******************************************************************************/
// std
#include <cstddef>      // std::size_t
#include <type_traits>  // std::is_same
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "./type_traits_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

namespace
{

// DContainerLike
//   subject: a "container shape" class with
//     - a `value_type` typedef
//     - a `size_type` typedef
//     - a `push_back(value_type)` method
//     - a `static const int magic` data member
//   The positive case for every macro tested here.
struct DContainerLike
{
    using value_type = int;
    using size_type  = std::size_t;
    using element_t  = value_type;  // alternate-name typedef for HAS_TYPE

    // push_back
    //   method: there to be found, by its name and its argument.
    int push_back(
        value_type _v
    )
    {
        (void)_v;

        return 0;
    }

    // erase
    //   method: there to be found, by its name and its argument.
    int erase(
        value_type _v
    )
    {
        (void)_v;

        return 0;
    }

    static const int magic = 42;
};

// DBareClass
//   subject: no value_type, no methods, no static members. Negative
// case for every macro tested here.
struct DBareClass
{};

// has_magic_field / has_magic_method / has_magic_enumerator
//   subjects: a member named `magic` that is not static, as a field and as a
// function, and one that is an enumerator.
struct has_magic_field
{
    int magic;
};

struct has_magic_method
{
    int magic() const;
};

struct has_magic_enumerator
{
    enum { magic = 42 };
};

// has_value_type_no_methods
//   subject: typedef exists but push_back / erase do not. Negative case
// for HAS_METHOD because the typedef is needed for the probe expression
// to be parseable; if value_type is missing, the failure could be
// blamed on the typedef rather than on the method.
struct has_value_type_no_methods
{
    using value_type = int;
};

// unrelated_t
//   non-converting class type: used to drive the "wrong arg type" branch
// of HAS_METHOD_ARGS without accidentally succeeding via an implicit
// numeric conversion.
struct unrelated_t
{};

}  // namespace


//==============================================================================
// 1.  D_TYPE_TRAIT_HAS_METHOD  (compile-time)
//==============================================================================
//   D_TYPE_TRAIT_HAS_METHOD probes `_Type::METHOD(_Type::value_type{})`,
// requiring both a `value_type` typedef AND a callable method.

D_TYPE_TRAIT_HAS_METHOD(has_push_back,
                        push_back)

D_STATIC_ASSERT(has_push_back<DContainerLike>::value == true,
                "D_TYPE_TRAIT_HAS_METHOD: positive case");
D_STATIC_ASSERT(has_push_back<has_value_type_no_methods>::value == false,
                "D_TYPE_TRAIT_HAS_METHOD: value_type but no method -> false");
D_STATIC_ASSERT(has_push_back<DBareClass>::value == false,
                "D_TYPE_TRAIT_HAS_METHOD: nothing -> false");
D_STATIC_ASSERT(has_push_back<int>::value == false,
                "D_TYPE_TRAIT_HAS_METHOD: builtin int -> false");

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    D_STATIC_ASSERT(has_push_back_v<DContainerLike>      == true,
                    "D_TYPE_TRAIT_HAS_METHOD _v alias (true case)");
    D_STATIC_ASSERT(has_push_back_v<DBareClass>          == false,
                    "D_TYPE_TRAIT_HAS_METHOD _v alias (false case)");
#endif


//==============================================================================
// 2.  D_TYPE_TRAIT_HAS_METHOD_ARGS  (compile-time, single-arg form only)
//==============================================================================
//   Detects a method callable with the supplied argument type list,
// independent of a `value_type` typedef.  This macro is broken in the
// multi-arg form (see file header); only single-arg cases are exercised
// here.

D_TYPE_TRAIT_HAS_METHOD_ARGS(has_erase_int,
                             erase,
                             int)

D_STATIC_ASSERT(has_erase_int<DContainerLike>::value == true,
                "D_TYPE_TRAIT_HAS_METHOD_ARGS: erase(int) found");
D_STATIC_ASSERT(has_erase_int<DBareClass>::value == false,
                "D_TYPE_TRAIT_HAS_METHOD_ARGS: not present -> false");
D_STATIC_ASSERT(has_erase_int<int>::value == false,
                "D_TYPE_TRAIT_HAS_METHOD_ARGS: builtin int -> false");

// genuinely-incompatible arg type - no implicit conversion path
D_TYPE_TRAIT_HAS_METHOD_ARGS(has_erase_unrelated,
                             erase,
                             unrelated_t)

D_STATIC_ASSERT(has_erase_unrelated<DContainerLike>::value == false,
                "D_TYPE_TRAIT_HAS_METHOD_ARGS: incompatible arg type -> false");

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    D_STATIC_ASSERT(has_erase_int_v<DContainerLike>      == true,
                    "D_TYPE_TRAIT_HAS_METHOD_ARGS _v alias (true)");
    D_STATIC_ASSERT(has_erase_int_v<DBareClass>          == false,
                    "D_TYPE_TRAIT_HAS_METHOD_ARGS _v alias (false)");
#endif


//==============================================================================
// 3.  D_TYPE_TRAIT_HAS_TYPE  (compile-time)
//==============================================================================

D_TYPE_TRAIT_HAS_TYPE(has_value_type_alias,
                      value_type)

D_STATIC_ASSERT(has_value_type_alias<DContainerLike>::value == true,
                "D_TYPE_TRAIT_HAS_TYPE: value_type present -> true");
D_STATIC_ASSERT(has_value_type_alias<has_value_type_no_methods>::value == true,
                "D_TYPE_TRAIT_HAS_TYPE: value_type alone -> true");
D_STATIC_ASSERT(has_value_type_alias<DBareClass>::value == false,
                "D_TYPE_TRAIT_HAS_TYPE: no nested type -> false");
D_STATIC_ASSERT(has_value_type_alias<int>::value == false,
                "D_TYPE_TRAIT_HAS_TYPE: builtin -> false");

D_TYPE_TRAIT_HAS_TYPE(has_size_type_alias,
                      size_type)

D_STATIC_ASSERT(has_size_type_alias<DContainerLike>::value == true,
                "D_TYPE_TRAIT_HAS_TYPE: size_type present -> true");
D_STATIC_ASSERT(has_size_type_alias<has_value_type_no_methods>::value == false,
                "D_TYPE_TRAIT_HAS_TYPE: size_type absent (other typedefs "
                "present) -> false");

// alternate-name probe - catches a typedef whose name differs from value_type
D_TYPE_TRAIT_HAS_TYPE(has_element_t_alias,
                      element_t)

D_STATIC_ASSERT(has_element_t_alias<DContainerLike>::value == true,
                "D_TYPE_TRAIT_HAS_TYPE: element_t alias present");
D_STATIC_ASSERT(has_element_t_alias<has_value_type_no_methods>::value == false,
                "D_TYPE_TRAIT_HAS_TYPE: element_t missing -> false");

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    D_STATIC_ASSERT(has_value_type_alias_v<DContainerLike>             == true,
                    "D_TYPE_TRAIT_HAS_TYPE _v alias (true)");
    D_STATIC_ASSERT(has_value_type_alias_v<DBareClass>                 == false,
                    "D_TYPE_TRAIT_HAS_TYPE _v alias (false)");
#endif


//==============================================================================
// 4.  D_TYPE_TRAIT_HAS_STATIC_MEMBER  (compile-time)
//==============================================================================
//   Detection by the member's address, or by an enumerator's value. Per the
// macro comments, a field and a member function are refused, and the member's
// type is not constrained.

D_TYPE_TRAIT_HAS_STATIC_MEMBER(has_magic_static,
                               magic)

D_STATIC_ASSERT(has_magic_static<DContainerLike>::value == true,
                "D_TYPE_TRAIT_HAS_STATIC_MEMBER: static const present -> true");
D_STATIC_ASSERT(has_magic_static<DBareClass>::value == false,
                "D_TYPE_TRAIT_HAS_STATIC_MEMBER: no static -> false");
D_STATIC_ASSERT(has_magic_static<int>::value == false,
                "D_TYPE_TRAIT_HAS_STATIC_MEMBER: builtin int -> false");
D_STATIC_ASSERT(has_magic_static<has_magic_field>::value == false,
                "D_TYPE_TRAIT_HAS_STATIC_MEMBER: a field -> false");
D_STATIC_ASSERT(has_magic_static<has_magic_method>::value == false,
                "D_TYPE_TRAIT_HAS_STATIC_MEMBER: a member function -> false");
D_STATIC_ASSERT(has_magic_static<has_magic_enumerator>::value == true,
                "D_TYPE_TRAIT_HAS_STATIC_MEMBER: an enumerator -> true");

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    D_STATIC_ASSERT(has_magic_static_v<DContainerLike>  == true,
                    "D_TYPE_TRAIT_HAS_STATIC_MEMBER _v alias (true)");
    D_STATIC_ASSERT(has_magic_static_v<DBareClass>      == false,
                    "D_TYPE_TRAIT_HAS_STATIC_MEMBER _v alias (false)");
#endif


//==============================================================================
// 5.  D_TYPE_TRAIT_MEMBER_TYPE_OR  (compile-time)
//==============================================================================
//   NEW COVERAGE.  This macro is a distinct shape from the boolean HAS_*
// family: instead of a true/false trait it emits a TYPE-producing trait
// `TRAIT<_Type>` whose `::type` is `clean_t<_Type>::MEMBER` when that
// nested typedef exists and FALLBACK otherwise, plus the `TRAIT##_t`
// alias.  Two things it must get right:
//   1. the fall-back is the CALLER's type, not a hardcoded void, and
//   2. the probe strips cv / reference first (via clean_t), so
//      MEMBER_TYPE_OR on `const T&` agrees with the same on `T`.
//
//   The macro opens an `internal` namespace for its helper.  We invoke it
// inside an anonymous namespace so that nested `internal` (and the
// generated traits) stay translation-unit-local and cannot collide with
// any other file that instantiates the same macro elsewhere in the suite.

namespace
{
    // value_type_or_void<_Type>::type == _Type::value_type, else void.
    D_TYPE_TRAIT_MEMBER_TYPE_OR(value_type_or_void,
                                value_type,
                                void)

    // value_type_or_long<_Type>::type == _Type::value_type, else long.
    //   A DIFFERENT fall-back, to prove FALLBACK is honored (not void-locked).
    D_TYPE_TRAIT_MEMBER_TYPE_OR(value_type_or_long,
                                value_type,
                                long)
}  // namespace

// present -> extracts the nested typedef
D_STATIC_ASSERT((std::is_same<typename value_type_or_void<DContainerLike>::type,
                              int>::value),
                "MEMBER_TYPE_OR: value_type present -> extracted (int)");

// absent -> the supplied fall-back
D_STATIC_ASSERT((std::is_same<typename value_type_or_void<DBareClass>::type,
                              void>::value),
                "MEMBER_TYPE_OR: value_type absent -> fall-back (void)");
D_STATIC_ASSERT(
    (std::is_same<typename value_type_or_void<int>::type, void>::value),
    "MEMBER_TYPE_OR: builtin int has no ::value_type -> fall-back (void)");

// cv / ref are stripped before the probe (clean_t)
D_STATIC_ASSERT(
    (std::is_same<typename value_type_or_void<const DContainerLike&>::type,
                  int>::value),
    "MEMBER_TYPE_OR: const-ref probe strips cv/ref -> agrees with bare (int)");

// the _t alias mirrors ::type
D_STATIC_ASSERT((std::is_same<value_type_or_void_t<DContainerLike>,
                              int>::value),
                "MEMBER_TYPE_OR: _t alias yields the extracted type");
D_STATIC_ASSERT((std::is_same<value_type_or_void_t<DBareClass>, void>::value),
                "MEMBER_TYPE_OR: _t alias yields the fall-back on absence");

// the fall-back is the caller's type, not a hardcoded void
D_STATIC_ASSERT((std::is_same<typename value_type_or_long<DBareClass>::type,
                              long>::value),
                "MEMBER_TYPE_OR: distinct fall-back honored (long, not void)");
D_STATIC_ASSERT((std::is_same<typename value_type_or_long<DContainerLike>::type,
                              int>::value),
                "MEMBER_TYPE_OR: present typedef wins over fall-back");


//==============================================================================
// 6.  RUNTIME DRIVER
//==============================================================================

/*
type_traits_tests_macros_member
  What the static assertions above say, again at run time, each under a label
of its own.
*/
bool
type_traits_tests_macros_member()
{
    bool verdict = true;

    // ---- HAS_METHOD ----
    record_assertion(verdict,
                     has_push_back<DContainerLike>::value == true,
                     "D_TYPE_TRAIT_HAS_METHOD: positive case");
    record_assertion(
        verdict,
        has_push_back<has_value_type_no_methods>::value == false,
        "D_TYPE_TRAIT_HAS_METHOD: value_type but no method -> false");
    record_assertion(verdict,
                     has_push_back<DBareClass>::value == false,
                     "D_TYPE_TRAIT_HAS_METHOD: bare class -> false");

    // ---- HAS_METHOD_ARGS (single arg) ----
    record_assertion(verdict,
                     has_erase_int<DContainerLike>::value == true,
                     "D_TYPE_TRAIT_HAS_METHOD_ARGS: erase(int) present");
    record_assertion(verdict,
                     has_erase_int<DBareClass>::value == false,
                     "D_TYPE_TRAIT_HAS_METHOD_ARGS: bare class -> false");
    record_assertion(
        verdict,
        has_erase_unrelated<DContainerLike>::value == false,
        "D_TYPE_TRAIT_HAS_METHOD_ARGS: incompatible arg type -> false");

    // ---- HAS_TYPE ----
    record_assertion(verdict,
                     has_value_type_alias<DContainerLike>::value == true,
                     "D_TYPE_TRAIT_HAS_TYPE: value_type present");
    record_assertion(verdict,
                     has_value_type_alias<DBareClass>::value == false,
                     "D_TYPE_TRAIT_HAS_TYPE: nothing -> false");
    record_assertion(verdict,
                     has_size_type_alias<DContainerLike>::value == true,
                     "D_TYPE_TRAIT_HAS_TYPE: size_type present");
    record_assertion(
        verdict,
        has_size_type_alias<has_value_type_no_methods>::value == false,
        "D_TYPE_TRAIT_HAS_TYPE: size_type absent (only value_type) -> false");
    record_assertion(verdict,
                     has_element_t_alias<DContainerLike>::value == true,
                     "D_TYPE_TRAIT_HAS_TYPE: element_t alternate name present");

    // ---- HAS_STATIC_MEMBER ----
    record_assertion(verdict,
                     has_magic_static<DContainerLike>::value == true,
                     "D_TYPE_TRAIT_HAS_STATIC_MEMBER: present");
    record_assertion(verdict,
                     has_magic_static<DBareClass>::value == false,
                     "D_TYPE_TRAIT_HAS_STATIC_MEMBER: absent");
    record_assertion(verdict,
                     has_magic_static<has_magic_field>::value == false,
                     "D_TYPE_TRAIT_HAS_STATIC_MEMBER: a field is not static");
    record_assertion(
        verdict,
        has_magic_static<has_magic_method>::value == false,
        "D_TYPE_TRAIT_HAS_STATIC_MEMBER: a member function is not static");
    record_assertion(verdict,
                     has_magic_static<has_magic_enumerator>::value == true,
                     "D_TYPE_TRAIT_HAS_STATIC_MEMBER: an enumerator counts");

    // ---- MEMBER_TYPE_OR ----
    record_assertion(
        verdict,
        std::is_same<typename value_type_or_void<DContainerLike>::type,
                     int>::value,
        "D_TYPE_TRAIT_MEMBER_TYPE_OR: value_type present -> extracted");
    record_assertion(
        verdict,
        std::is_same<typename value_type_or_void<DBareClass>::type,
                     void>::value,
        "D_TYPE_TRAIT_MEMBER_TYPE_OR: value_type absent -> fall-back (void)");
    record_assertion(
        verdict,
        std::is_same<typename value_type_or_void<const DContainerLike&>::type,
                     int>::value,
        "D_TYPE_TRAIT_MEMBER_TYPE_OR: const-ref probe strips cv/ref");
    record_assertion(
        verdict,
        std::is_same<value_type_or_void_t<DContainerLike>, int>::value,
        "D_TYPE_TRAIT_MEMBER_TYPE_OR: _t alias yields extracted type");
    record_assertion(
        verdict,
        std::is_same<typename value_type_or_long<DBareClass>::type,
                     long>::value,
        "D_TYPE_TRAIT_MEMBER_TYPE_OR: distinct fall-back honored (long)");

    return verdict;
}

NS_END  // testing
NS_END  // djinterp
