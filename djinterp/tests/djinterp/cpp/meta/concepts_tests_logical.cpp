/*******************************************************************************
* djinterp [meta]                                     concepts_tests_logical.cpp
*
*   Tests for concepts.hpp section 3.8: logical concepts.
* Covers: all_of, any_of, none_of, exactly_one_of, xor_of.
*
*   These concepts take type predicates - types that expose a `::value`
* member - and fold them.  The fixture aliases `tT` and `tF`
* (true_type / false_type) keep the call sites compact while still
* exercising the full truth table for each fold.
*
*   exactly_one_of vs xor_of:
*     The two concepts disagree on inputs whose Boolean structure
*   diverges between one-hot and cumulative pairwise XOR.  This file
*   exercises both the cases where they agree and the cases where they
*   diverge.  Example divergences (T = true_type, F = false_type):
*       <T, F, F, F>        exactly_one_of: TRUE   xor_of: FALSE
*       <T, F, T, F>        exactly_one_of: FALSE  xor_of: TRUE
*     The shared cases:
*       <T>                 both TRUE
*       <F>                 both FALSE
*       <T, F>              both TRUE  (one true, one false)
*       <T, T>              both FALSE
*       <F, F>              both FALSE
*       <T, F, F>           both TRUE
*       <T, T, T>           both FALSE
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/meta/concepts_tests_logical.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.22
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <type_traits>  // std::true_type, std::false_type
// djinterp
#include "concepts_tests.hpp"  // the suite's declarations


namespace
{

    using DTT = std::true_type;
    using DTF = std::false_type;

}  // unnamed namespace

NS_DJINTERP
NS_TESTING

/*
concepts_tests_logical
  Each concept of the group, met by the fixtures that should meet it and
refused by the others.
*/
bool
concepts_tests_logical()
{
    bool verdict = true;

    // -------------------------------------------------------------------
    // all_of - conjunction
    // -------------------------------------------------------------------
    //   Empty pack folds to true (the identity element of &&).

    D_CHECK_IS    ((AllOf<>));                              // empty -> true
    D_CHECK_IS    ((AllOf<DTT>));
    D_CHECK_IS    ((AllOf<DTT, DTT>));
    D_CHECK_IS    ((AllOf<DTT, DTT, DTT>));
    D_CHECK_IS_NOT((AllOf<DTF>));
    D_CHECK_IS_NOT((AllOf<DTT, DTF>));
    D_CHECK_IS_NOT((AllOf<DTF, DTT>));
    D_CHECK_IS_NOT((AllOf<DTF, DTF>));
    D_CHECK_IS_NOT((AllOf<DTT, DTT, DTF>));

    // -------------------------------------------------------------------
    // any_of - disjunction
    // -------------------------------------------------------------------
    //   Empty pack folds to false (the identity element of ||).

    D_CHECK_IS_NOT((AnyOf<>));                              // empty -> false
    D_CHECK_IS    ((AnyOf<DTT>));
    D_CHECK_IS    ((AnyOf<DTT, DTF>));
    D_CHECK_IS    ((AnyOf<DTF, DTT>));
    D_CHECK_IS    ((AnyOf<DTF, DTF, DTT>));
    D_CHECK_IS_NOT((AnyOf<DTF>));
    D_CHECK_IS_NOT((AnyOf<DTF, DTF>));
    D_CHECK_IS_NOT((AnyOf<DTF, DTF, DTF>));

    // -------------------------------------------------------------------
    // none_of - negation of any_of
    // -------------------------------------------------------------------

    D_CHECK_IS    ((NoneOf<>));                             // empty -> true
    D_CHECK_IS    ((NoneOf<DTF>));
    D_CHECK_IS    ((NoneOf<DTF, DTF>));
    D_CHECK_IS    ((NoneOf<DTF, DTF, DTF>));
    D_CHECK_IS_NOT((NoneOf<DTT>));
    D_CHECK_IS_NOT((NoneOf<DTT, DTF>));
    D_CHECK_IS_NOT((NoneOf<DTF, DTT>));

    //   structural invariant: any_of and none_of are negations.
    // The outer parens shield the inner template-arg commas from the
    // preprocessor (same pattern as the multi-arg D_CHECK_IS calls
    // above).
    D_CHECK_IS    ((AnyOf<DTT, DTF>  != NoneOf<DTT, DTF>));
    D_CHECK_IS    ((AnyOf<DTF, DTF>  != NoneOf<DTF, DTF>));

    // -------------------------------------------------------------------
    // exactly_one_of - "one-hot": exactly one predicate true
    // -------------------------------------------------------------------

    D_CHECK_IS_NOT((exactly_one_of<>));                      // zero true ones
    D_CHECK_IS    ((exactly_one_of<DTT>));
    D_CHECK_IS_NOT((exactly_one_of<DTF>));
    D_CHECK_IS    ((exactly_one_of<DTT, DTF>));
    D_CHECK_IS    ((exactly_one_of<DTF, DTT>));
    D_CHECK_IS_NOT((exactly_one_of<DTT, DTT>));                // two true ones
    D_CHECK_IS_NOT((exactly_one_of<DTF, DTF>));
    D_CHECK_IS    ((exactly_one_of<DTT, DTF, DTF>));
    D_CHECK_IS    ((exactly_one_of<DTF, DTT, DTF>));
    D_CHECK_IS    ((exactly_one_of<DTF, DTF, DTT>));
    D_CHECK_IS_NOT((exactly_one_of<DTT, DTT, DTF>));
    D_CHECK_IS_NOT((exactly_one_of<DTT, DTT, DTT>));

    //   the critical divergence vs xor_of
    D_CHECK_IS    ((exactly_one_of<DTT, DTF, DTF, DTF>));  // one-hot TRUE
    D_CHECK_IS_NOT((exactly_one_of<DTT, DTF, DTT, DTF>));  // one-hot FALSE

    // -------------------------------------------------------------------
    // xor_of - cumulative pairwise XOR (new concept; parallels
    //           djinterp::exclusive_disjunction)
    // -------------------------------------------------------------------
    //   Recurrence in concepts.hpp internal::xor_of_impl:
    //     0 args         -> false_type
    //     1 arg          -> the predicate itself
    //     2 args         -> _B1::value != _B2::value
    //     3+ args        -> (_B1 != _B2) AND xor_of<_Bs...>
    //   Walk through every shape up to four args.

    //   0 args - documented false
    D_CHECK_IS_NOT((xor_of<>));

    //   1 arg - takes the predicate's own value
    D_CHECK_IS    ((xor_of<DTT>));
    D_CHECK_IS_NOT((xor_of<DTF>));

    //   2 args - pure XOR
    D_CHECK_IS    ((xor_of<DTT, DTF>));                        //  T XOR F  = T
    D_CHECK_IS    ((xor_of<DTF, DTT>));                        //  F XOR T  = T
    D_CHECK_IS_NOT((xor_of<DTT, DTT>));                        //  T XOR T  = F
    D_CHECK_IS_NOT((xor_of<DTF, DTF>));                        //  F XOR F  = F

    //   3 args - (B1 XOR B2) AND xor_of<[B3]> = (B1 XOR B2) AND B3
    D_CHECK_IS    ((xor_of<DTT, DTF, DTT>));  // (T!=F) && T  = T
    D_CHECK_IS    ((xor_of<DTF, DTT, DTT>));  // (F!=T) && T  = T
    D_CHECK_IS_NOT((xor_of<DTT, DTF, DTF>));  // (T!=F) && F  = F
    D_CHECK_IS_NOT((xor_of<DTF, DTT, DTF>));  // (F!=T) && F  = F
    D_CHECK_IS_NOT((xor_of<DTT, DTT, DTT>));  // (T!=T) && T  = F
    D_CHECK_IS_NOT((xor_of<DTF, DTF, DTT>));  // (F!=F) && T  = F
    D_CHECK_IS_NOT((xor_of<DTT, DTT, DTF>));  // (T!=T) && F  = F
    D_CHECK_IS_NOT((xor_of<DTF, DTF, DTF>));  // (F!=F) && F  = F

    //   4 args - (B1 XOR B2) AND xor_of<[B3, B4]> = (B1!=B2) && (B3!=B4)
    D_CHECK_IS    ((xor_of<DTT, DTF, DTT, DTF>));                // T && T  = T
    D_CHECK_IS    ((xor_of<DTF, DTT, DTF, DTT>));                // T && T  = T
    D_CHECK_IS    ((xor_of<DTT, DTF, DTF, DTT>));                // T && T  = T
    D_CHECK_IS_NOT((xor_of<DTT, DTT, DTT, DTF>));                // F && T  = F
    D_CHECK_IS_NOT((xor_of<DTT, DTF, DTT, DTT>));                // T && F  = F
    D_CHECK_IS_NOT((xor_of<DTT, DTT, DTF, DTF>));                // F && F  = F
    D_CHECK_IS_NOT((xor_of<DTF, DTF, DTF, DTF>));                // F && F  = F

    //   the critical divergence vs exactly_one_of, completing the
    // commentary at the top of the file
    // exactly_one_of: TRUE; xor_of: FALSE
    D_CHECK_IS_NOT((xor_of<DTT, DTF, DTF, DTF>));
    // exactly_one_of: FALSE; xor_of: TRUE
    D_CHECK_IS    ((xor_of<DTT, DTF, DTT, DTF>));

    //   shared cases where both agree.  Multi-arg template
    // instantiations need the outer parens; single-arg ones don't.
    D_CHECK_IS    ((exactly_one_of<DTT, DTF>      == xor_of<DTT, DTF>));
    D_CHECK_IS    (exactly_one_of<DTT>          == xor_of<DTT>);
    D_CHECK_IS    (exactly_one_of<DTF>          == xor_of<DTF>);
    D_CHECK_IS    ((exactly_one_of<DTT, DTT>      == xor_of<DTT, DTT>));
    D_CHECK_IS    ((exactly_one_of<DTF, DTF>      == xor_of<DTF, DTF>));

    return verdict;
}

NS_END  // testing
NS_END  // djinterp
