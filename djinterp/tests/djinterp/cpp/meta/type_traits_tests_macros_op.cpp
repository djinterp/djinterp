/*******************************************************************************
* djinterp [meta]                                type_traits_tests_macros_op.cpp
*
*   Unit tests for the operator-detection macros (now in trait_detect.hpp)
* and the legacy D_HAS_METHOD_OF_TYPE family (still in type_traits.hpp's
* Section 0.3, the one SFINAE shape that was NOT moved out because it
* yields enable_if expressions rather than trait definitions):
*     - D_TYPE_TRAIT_EXPR_BINARY_OP   (covered indirectly via HAS_BINARY_OP)
*     - D_TYPE_TRAIT_HAS_BINARY_OP    (was D_TRAIT_HAS_BINARY_OP)
*     - D_TYPE_TRAIT_EXPR_UNARY_OP    (covered indirectly via HAS_UNARY_OP)
*     - D_TYPE_TRAIT_HAS_UNARY_OP     (was D_TRAIT_HAS_UNARY_OP)
*     - D_HAS_METHOD_OF_TYPE         (legacy enable_if-expression family)
*     - D_HAS_METHOD_OF_TYPE_ARGS
*     - D_HAS_METHOD_OF_TYPE_V
*     - D_HAS_METHOD_OF_TYPE_ARGS_V
*
*   D_TYPE_TRAIT_HAS_BINARY_OP / D_TYPE_TRAIT_HAS_UNARY_OP rely on operator
* overload resolution: the trait should fire for built-in arithmetic types AND
* for user-defined types that overload the operator, and should NOT fire for a
* class that doesn't.  Specific tested operators:
*     - binary +, ==, <
*     - unary  -, !, *  (dereference)
*
*   The D_HAS_METHOD_OF_TYPE family is a separate set of macros that expand
* to `std::enable_if_t<std::is_same_v<...>>` expressions rather than to
* trait definitions.  They're tested via SFINAE-overload tag-dispatch
* helpers defined in an anonymous namespace.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/meta/type_traits_tests_macros_op.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.20
*                                                            revised: 2026.12.29
*******************************************************************************/
// std
#include <cstddef>      // std::size_t
#include <type_traits>  // std::declval, std::is_same
#include <utility>      // std::declval
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "./type_traits_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

namespace
{

// addable_t
//   subject: overloads binary `+` and unary `-`, accepts equality and
// dereference (operator*). Drives the positive case for every operator
// trait below.
struct addable_t
{
    int data;

    // addable_t
    //   method: a zero.
    addable_t()
        : data(0)
    {
        return;
    }

    // addable_t
    //   method: from an int.
    explicit
    addable_t(
        int _v
    )
        : data(_v)
    {
        return;
    }

    // operator+
    //   method: the fixture's sum.
    friend
    addable_t operator+(
        const addable_t& _a,
        const addable_t& _b
    )
    {
        return addable_t(_a.data + _b.data);
    }

    // operator==
    //   method: the fixture's equality.
    friend
    bool operator==(
        const addable_t& _a,
        const addable_t& _b
    )
    {
        return _a.data == _b.data;
    }

    // operator<
    //   method: the fixture's order.
    friend
    bool operator<(
        const addable_t& _a,
        const addable_t& _b
    )
    {
        return _a.data < _b.data;
    }

    // operator-
    //   method: the fixture's unary minus.
    addable_t operator-() const
    {
        return addable_t(-data);
    }

    // operator!
    //   method: the fixture's not.
    bool operator!() const
    {
        return data == 0;
    }

    // operator*
    //   method: the fixture's unary star.
    int operator*() const
    {
        return data;
    }
};

// inert_t
//   subject: defines nothing operator-related. Negative case for every
// operator trait below.
struct inert_t
{
    int data;
};

// DSizedBox
//   subject: has a `count()` method returning std::size_t.  Drives the
// D_HAS_METHOD_OF_TYPE family — checks both the positive and negative
// branches of strict return-type matching.
struct DSizedBox
{
    // count
    //   method: there to be found, by its std::size_t.
    std::size_t count() const
    {
        return 0;
    }

    // width
    //   method: there to be found, by its argument and its int.
    int width(
        int _x
    ) const
    {
        (void)_x;

        return _x * 2;
    }
};

// DBareBox
//   subject: no methods at all.  Negative case for D_HAS_METHOD_OF_TYPE
// family.
struct DBareBox
{};

}  // namespace


//==============================================================================
// 1.  D_TYPE_TRAIT_HAS_BINARY_OP  (compile-time)
//==============================================================================

D_TYPE_TRAIT_HAS_BINARY_OP(has_op_plus,      +)
D_TYPE_TRAIT_HAS_BINARY_OP(has_op_equal,    ==)
D_TYPE_TRAIT_HAS_BINARY_OP(has_op_less,      <)

// addable_t supports +, ==, <
D_STATIC_ASSERT(has_op_plus<addable_t>::value  == true,
                "D_TYPE_TRAIT_HAS_BINARY_OP: addable_t + addable_t -> true");
D_STATIC_ASSERT(has_op_equal<addable_t>::value == true,
                "D_TYPE_TRAIT_HAS_BINARY_OP: addable_t == addable_t -> true");
D_STATIC_ASSERT(has_op_less<addable_t>::value  == true,
                "D_TYPE_TRAIT_HAS_BINARY_OP: addable_t < addable_t -> true");

// builtin int supports all three
D_STATIC_ASSERT(has_op_plus<int>::value  == true,
                "D_TYPE_TRAIT_HAS_BINARY_OP: int + int -> true (builtin)");
D_STATIC_ASSERT(has_op_equal<int>::value == true,
                "D_TYPE_TRAIT_HAS_BINARY_OP: int == int -> true (builtin)");
D_STATIC_ASSERT(has_op_less<int>::value  == true,
                "D_TYPE_TRAIT_HAS_BINARY_OP: int < int -> true (builtin)");

// inert_t supports none
D_STATIC_ASSERT(has_op_plus<inert_t>::value  == false,
                "D_TYPE_TRAIT_HAS_BINARY_OP: inert_t + inert_t -> false");
D_STATIC_ASSERT(has_op_equal<inert_t>::value == false,
                "D_TYPE_TRAIT_HAS_BINARY_OP: inert_t == inert_t -> false");
D_STATIC_ASSERT(has_op_less<inert_t>::value  == false,
                "D_TYPE_TRAIT_HAS_BINARY_OP: inert_t < inert_t -> false");

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    D_STATIC_ASSERT(has_op_plus_v<addable_t>  == true,
                    "D_TYPE_TRAIT_HAS_BINARY_OP _v alias (true case)");
    D_STATIC_ASSERT(has_op_plus_v<inert_t>    == false,
                    "D_TYPE_TRAIT_HAS_BINARY_OP _v alias (false case)");
#endif


//==============================================================================
// 2.  D_TYPE_TRAIT_HAS_UNARY_OP  (compile-time)
//==============================================================================

D_TYPE_TRAIT_HAS_UNARY_OP(has_op_neg,    -)
D_TYPE_TRAIT_HAS_UNARY_OP(has_op_not,    !)
D_TYPE_TRAIT_HAS_UNARY_OP(has_op_deref,  *)

// addable_t supports -, !, and *
D_STATIC_ASSERT(has_op_neg<addable_t>::value   == true,
                "D_TYPE_TRAIT_HAS_UNARY_OP: -addable_t -> true");
D_STATIC_ASSERT(has_op_not<addable_t>::value   == true,
                "D_TYPE_TRAIT_HAS_UNARY_OP: !addable_t -> true");
D_STATIC_ASSERT(has_op_deref<addable_t>::value == true,
                "D_TYPE_TRAIT_HAS_UNARY_OP: *addable_t -> true");

// builtin int supports - and !; pointer types support *
D_STATIC_ASSERT(has_op_neg<int>::value == true,
                "D_TYPE_TRAIT_HAS_UNARY_OP: -int -> true (builtin)");
D_STATIC_ASSERT(has_op_not<int>::value == true,
                "D_TYPE_TRAIT_HAS_UNARY_OP: !int -> true (builtin)");
D_STATIC_ASSERT(has_op_deref<int*>::value == true,
                "D_TYPE_TRAIT_HAS_UNARY_OP: *int* -> true (builtin)");

// negative cases
D_STATIC_ASSERT(has_op_neg<inert_t>::value   == false,
                "D_TYPE_TRAIT_HAS_UNARY_OP: -inert_t -> false");
D_STATIC_ASSERT(
    has_op_deref<int>::value     == false,
    "D_TYPE_TRAIT_HAS_UNARY_OP: *int -> false (cannot deref non-pointer)");

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    D_STATIC_ASSERT(has_op_neg_v<addable_t> == true,
                    "D_TYPE_TRAIT_HAS_UNARY_OP _v alias (true case)");
    D_STATIC_ASSERT(has_op_neg_v<inert_t>   == false,
                    "D_TYPE_TRAIT_HAS_UNARY_OP _v alias (false case)");
#endif


//==============================================================================
// 3.  D_HAS_METHOD_OF_TYPE family  (compile-time + runtime)
//==============================================================================
//   These macros expand to SFINAE expressions, not to trait definitions,
// so we exercise them through overload sets in an anonymous namespace.
// A SFINAE-positive call selects the constrained overload (-> int);
// a SFINAE-negative call falls through to the variadic catch-all
// (-> long).

namespace
{

// probe_returns_size_t
//   constrained overload selectable only if `Type::count()` returns
// exactly `std::size_t`. Implements the D_HAS_METHOD_OF_TYPE macro.
template<typename Type,
         typename = D_HAS_METHOD_OF_TYPE(count,
                                         std::size_t)>
int
probe_returns_size_t(
    int
)
{
    return 0;
}

/*
probe_returns_size_t
  What is left where the constrained overload does not apply.
*/
template<typename>
long
probe_returns_size_t(
    ...
)
{
    return 0;
}

// probe_returns_int_with_args
//   constrained overload selectable only if `Type::width(int)` returns
// exactly `int`. Implements the D_HAS_METHOD_OF_TYPE_ARGS macro.
template<typename Type,
         typename = D_HAS_METHOD_OF_TYPE_ARGS(width,
                                              int,
                                              std::declval<int>())>
int
probe_returns_int_with_args(
    int
)
{
    return 0;
}

/*
probe_returns_int_with_args
  What is left where the constrained overload does not apply.
*/
template<typename>
long
probe_returns_int_with_args(
    ...
)
{
    return 0;
}

}  // namespace

// D_HAS_METHOD_OF_TYPE - DSizedBox::count returns std::size_t (positive)
D_STATIC_ASSERT((std::is_same<decltype(probe_returns_size_t<DSizedBox>(0)),
                              int>::value),
                "D_HAS_METHOD_OF_TYPE: sized_box::count() returns std::size_t "
                "-> selects constrained");

// D_HAS_METHOD_OF_TYPE - DBareBox has no count() (negative)
D_STATIC_ASSERT(
    (std::is_same<decltype(probe_returns_size_t<DBareBox>(0)), long>::value),
    "D_HAS_METHOD_OF_TYPE: bare_box has no count() -> falls to variadic");

// D_HAS_METHOD_OF_TYPE - builtin int has no count() (negative)
D_STATIC_ASSERT((std::is_same<decltype(probe_returns_size_t<int>(0)),
                              long>::value),
                "D_HAS_METHOD_OF_TYPE: int has no count() -> falls to "
                "variadic");

// D_HAS_METHOD_OF_TYPE_ARGS - DSizedBox::width(int) returns int (positive)
D_STATIC_ASSERT(
    (std::is_same<decltype(probe_returns_int_with_args<DSizedBox>(0)),
                  int>::value),
    "D_HAS_METHOD_OF_TYPE_ARGS: sized_box::width(int) returns int -> selects "
    "constrained");

// D_HAS_METHOD_OF_TYPE_ARGS - DBareBox has no width (negative)
D_STATIC_ASSERT(
    (std::is_same<decltype(probe_returns_int_with_args<DBareBox>(0)),
                  long>::value),
    "D_HAS_METHOD_OF_TYPE_ARGS: bare_box has no width() -> falls to variadic");

// D_HAS_METHOD_OF_TYPE_V - bool-valued variant
D_STATIC_ASSERT(
    D_HAS_METHOD_OF_TYPE_V(DSizedBox,
                           count,
                           std::size_t) == true,
    "D_HAS_METHOD_OF_TYPE_V: sized_box::count() returns size_t -> true");
D_STATIC_ASSERT(
    D_HAS_METHOD_OF_TYPE_V(DSizedBox,
                           count,
                           int) == false,
    "D_HAS_METHOD_OF_TYPE_V: sized_box::count() does NOT return int -> false");

// D_HAS_METHOD_OF_TYPE_ARGS_V - bool-valued variant for argful methods
D_STATIC_ASSERT(D_HAS_METHOD_OF_TYPE_ARGS_V(DSizedBox,
                                            width,
                                            int,
                                            std::declval<int>()) == true,
                "D_HAS_METHOD_OF_TYPE_ARGS_V: width(int) returns int -> true");
D_STATIC_ASSERT(
    D_HAS_METHOD_OF_TYPE_ARGS_V(DSizedBox,
                                width,
                                long,
                                std::declval<int>()) == false,
    "D_HAS_METHOD_OF_TYPE_ARGS_V: width(int) does NOT return long -> false");


//==============================================================================
// 4.  RUNTIME DRIVER
//==============================================================================

/*
type_traits_tests_macros_op
  What the static assertions above say, again at run time, each under a label
of its own.
*/
bool
type_traits_tests_macros_op()
{
    bool verdict = true;

    // ---- HAS_BINARY_OP ----
    record_assertion(verdict,
                     has_op_plus<addable_t>::value  == true,
                     "D_TYPE_TRAIT_HAS_BINARY_OP: addable_t + addable_t");
    record_assertion(verdict,
                     has_op_equal<addable_t>::value == true,
                     "D_TYPE_TRAIT_HAS_BINARY_OP: addable_t == addable_t");
    record_assertion(verdict,
                     has_op_less<addable_t>::value  == true,
                     "D_TYPE_TRAIT_HAS_BINARY_OP: addable_t < addable_t");
    record_assertion(
        verdict,
        ( (has_op_plus<int>::value  == true)  &&
          (has_op_equal<int>::value == true)  &&
          (has_op_less<int>::value  == true) ),
        "D_TYPE_TRAIT_HAS_BINARY_OP: builtin int supports +, ==, <");
    record_assertion(verdict,
                     has_op_plus<inert_t>::value == false,
                     "D_TYPE_TRAIT_HAS_BINARY_OP: inert_t -> false for +");
    record_assertion(verdict,
                     has_op_equal<inert_t>::value == false,
                     "D_TYPE_TRAIT_HAS_BINARY_OP: inert_t -> false for ==");

    // ---- HAS_UNARY_OP ----
    record_assertion(verdict,
                     has_op_neg<addable_t>::value == true,
                     "D_TYPE_TRAIT_HAS_UNARY_OP: -addable_t");
    record_assertion(verdict,
                     has_op_not<addable_t>::value == true,
                     "D_TYPE_TRAIT_HAS_UNARY_OP: !addable_t");
    record_assertion(verdict,
                     has_op_deref<addable_t>::value == true,
                     "D_TYPE_TRAIT_HAS_UNARY_OP: *addable_t");
    record_assertion(verdict,
                     ( (has_op_neg<int>::value == true) &&
                       (has_op_not<int>::value == true) ),
                     "D_TYPE_TRAIT_HAS_UNARY_OP: -int and !int (builtin)");
    record_assertion(verdict,
                     has_op_deref<int*>::value == true,
                     "D_TYPE_TRAIT_HAS_UNARY_OP: *int*");
    record_assertion(verdict,
                     has_op_neg<inert_t>::value == false,
                     "D_TYPE_TRAIT_HAS_UNARY_OP: -inert_t -> false");
    record_assertion(
        verdict,
        has_op_deref<int>::value == false,
        "D_TYPE_TRAIT_HAS_UNARY_OP: *int -> false (cannot deref non-pointer)");

    // ---- D_HAS_METHOD_OF_TYPE ----
    record_assertion(
        verdict,
        std::is_same<decltype(probe_returns_size_t<DSizedBox>(0)), int>::value,
        "D_HAS_METHOD_OF_TYPE: positive case selects constrained overload");
    record_assertion(
        verdict,
        std::is_same<decltype(probe_returns_size_t<DBareBox>(0)), long>::value,
        "D_HAS_METHOD_OF_TYPE: negative case falls to variadic");
    record_assertion(
        verdict,
        D_HAS_METHOD_OF_TYPE_V(DSizedBox,
                               count,
                               std::size_t) == true,
        "D_HAS_METHOD_OF_TYPE_V: returns true for matching return type");
    record_assertion(
        verdict,
        D_HAS_METHOD_OF_TYPE_V(DSizedBox,
                               count,
                               int) == false,
        "D_HAS_METHOD_OF_TYPE_V: returns false for non-matching return type");

    // ---- D_HAS_METHOD_OF_TYPE_ARGS ----
    record_assertion(
        verdict,
        std::is_same<decltype(probe_returns_int_with_args<DSizedBox>(0)),
                     int>::value,
        "D_HAS_METHOD_OF_TYPE_ARGS: positive case selects constrained "
        "overload");
    record_assertion(
        verdict,
        std::is_same<decltype(probe_returns_int_with_args<DBareBox>(0)),
                     long>::value,
        "D_HAS_METHOD_OF_TYPE_ARGS: negative case falls to variadic");
    record_assertion(verdict,
                     D_HAS_METHOD_OF_TYPE_ARGS_V(DSizedBox,
                                                 width,
                                                 int,
                                                 std::declval<int>()) == true,
                     "D_HAS_METHOD_OF_TYPE_ARGS_V: matching return type -> "
                     "true");
    record_assertion(
        verdict,
        D_HAS_METHOD_OF_TYPE_ARGS_V(DSizedBox,
                                    width,
                                    long,
                                    std::declval<int>()) == false,
        "D_HAS_METHOD_OF_TYPE_ARGS_V: non-matching return type -> false");

    return verdict;
}

NS_END  // testing
NS_END  // djinterp
