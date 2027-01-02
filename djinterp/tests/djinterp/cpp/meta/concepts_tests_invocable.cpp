/*******************************************************************************
* djinterp [meta]                                   concepts_tests_invocable.cpp
*
*   Tests for concepts.hpp section 3.9: invocable concepts.
* Covers: invocable_r, nothrow_invocable, nothrow_invocable_r.
*
*   Key semantic notes:
*     - invocable_r short-circuits on void: if `_Ret` is void, the
*       return-type convertibility check is skipped (so any invocable
*       expression qualifies regardless of its return type).  This is
*       documented behaviour - see concepts.hpp section 3.9.
*     - nothrow_invocable / nothrow_invocable_r distinguish callables
*       declared `noexcept` from those that may throw.  The returns_int
*       fixture is NOT noexcept; returns_int_noexcept is.  These two
*       fixtures together let us exercise both branches.
*     - convertibility, not exact match: invocable_r<long, F, int> is
*       satisfied if F(int) returns something convertible to long, not
*       only if it returns long exactly.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/meta/concepts_tests_invocable.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.22
*                                                            revised: 2026.12.29
*******************************************************************************/

// djinterp
#include "concepts_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

/*
concepts_tests_invocable
  Each concept of the group, met by the fixtures that should meet it and
refused by the others.
*/
bool
concepts_tests_invocable()
{
    bool verdict = true;

    using fixtures::returns_int;
    using fixtures::returns_int_noexcept;
    using fixtures::returns_void;

    // -------------------------------------------------------------------
    // invocable_r
    // -------------------------------------------------------------------
    //   invocable_r<Ret, Fn, Args...> requires:
    //   (a) std::invocable<Fn, Args...>, AND
    //   (b) std::is_void_v<Ret>  ||  convertible_to<invoke_result, Ret>

    // - positive: matching return type ----------------------------------
    D_CHECK_IS    ((invocable_r<int,    returns_int,         int>));
    D_CHECK_IS    ((invocable_r<int,    returns_int_noexcept, int>));
    D_CHECK_IS    ((invocable_r<void,   returns_void>));

    // - positive: convertible return type -------------------------------
    D_CHECK_IS    ((invocable_r<long,    returns_int, int>));   // int -> long
    D_CHECK_IS    ((invocable_r<double,  returns_int, int>));   // int -> double
    D_CHECK_IS    ((invocable_r<bool,    returns_int, int>));   // int -> bool

    // - positive: void return is unconstrained --------------------------
    //   Documented: void on the left short-circuits the convertibility
    // check.  A non-void-returning callable still satisfies the void
    // form.
    D_CHECK_IS    ((invocable_r<void,    returns_int, int>));

    // - negative: not invocable at all ----------------------------------
    D_CHECK_IS_NOT((invocable_r<int, returns_int>));  // missing arg
    D_CHECK_IS_NOT((invocable_r<int, int, int>));     // int isn't callable

    // - negative: invocable, but return not convertible -----------------
    //   returns_void's invoke_result is void, NOT convertible to int
    D_CHECK_IS_NOT((invocable_r<int,  returns_void>));

    // -------------------------------------------------------------------
    // nothrow_invocable
    // -------------------------------------------------------------------

    D_CHECK_IS    ((nothrow_invocable<returns_int_noexcept, int>));
    // potentially throws
    D_CHECK_IS_NOT((nothrow_invocable<returns_int,          int>));
    // not invocable
    D_CHECK_IS_NOT((nothrow_invocable<returns_int>));
    // int not callable
    D_CHECK_IS_NOT((nothrow_invocable<int>));

    // -------------------------------------------------------------------
    // nothrow_invocable_r
    // -------------------------------------------------------------------
    //   The combination: nothrow + return-type convertibility.

    D_CHECK_IS    ((nothrow_invocable_r<int,    returns_int_noexcept, int>));
    // convertible
    D_CHECK_IS    ((nothrow_invocable_r<long,   returns_int_noexcept, int>));
    // void short-circuit
    D_CHECK_IS    ((nothrow_invocable_r<void,   returns_int_noexcept, int>));

    //   throwing version fails the nothrow predicate even if the
    // return type matches
    D_CHECK_IS_NOT((nothrow_invocable_r<int,    returns_int, int>));

    //   missing arg
    D_CHECK_IS_NOT((nothrow_invocable_r<int,    returns_int_noexcept>));

    //   non-callable
    D_CHECK_IS_NOT((nothrow_invocable_r<int,    int, int>));

    // -------------------------------------------------------------------
    // Structural invariants
    // -------------------------------------------------------------------
    //   nothrow_invocable_r<Ret, Fn, Args...> ==>
    //       invocable_r<Ret, Fn, Args...>  AND  nothrow_invocable<Fn, Args...>
    //   The outer double-parens shield the inner template-argument
    // commas from the preprocessor.  Without them the macro would see
    // multiple comma-separated args rather than one boolean expression.
    D_CHECK_IS(( (!(nothrow_invocable_r<int, returns_int_noexcept, int>)) ||
                 (invocable_r<int, returns_int_noexcept, int>) ));
    D_CHECK_IS(( (!(nothrow_invocable_r<int, returns_int_noexcept, int>)) ||
                 (nothrow_invocable<returns_int_noexcept, int>) ));

    return verdict;
}

NS_END  // testing
NS_END  // djinterp
