/*******************************************************************************
* djinterp [functional]                              functional_common_tests.hpp
*
*   Unit-test declarations for core/functional/functional_traits.hpp - the
* shared callable vocabulary (and, since the merge, its C++20 concept faces).
* One declaration group per section of the module under test:
*
*     functional_traits_tests_callable.cpp   - 1.   is_callable,
*                                                     callable_result_t
*     functional_traits_tests_predicate.cpp  - 2.  is_predicate
*     functional_traits_tests_aliases.cpp    - 3. is_callable_v,
*                                                     is_predicate_v  (C++14+)
*     functional_traits_tests_concepts.cpp   - 4.  Callable, Predicate (C++20)
*
*   FIXTURES.  The traits probe an EXPRESSION - "can a const-lvalue F be called
* on Args?" - so the fixtures are chosen to pin exactly that contract from both
* sides.  const_fn is callable; nonconst_fn (a non-const operator()) and
* rvalue_fn (an &&-qualified one) are NOT, because neither can be invoked on a
* const lvalue.  generic_fn / generic_pred have TEMPLATED operator()s, the shape
* the header promises to accept and the one std::function-style probes reject.
* On the predicate side the sharp edge is convertibility: DPredImplicit returns
* a type with an implicit operator bool (a predicate), pred_explicit returns one
* with an EXPLICIT operator bool (not a predicate - not implicitly convertible),
* and pred_int / DPredPtr return types that convert to bool by the ordinary
* standard conversions.
*
*   Fixtures are named functors rather than generic lambdas so the suite builds
* on every floor the module supports: C++11 (traits), C++14 (the _v shorthands),
* and C++20 (the concept faces).  The concept-facing helpers are gated with the
* module's own D_ENV_CPP_FEATURE_LANG_CONCEPTS.
*   All tests are flat in djinterp::testing.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/functional_common_tests.hpp
*                functional_traits_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.11
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
0.  FIXTURES  (callables, non-callables, predicates, bool-conversion probes)
    ------------------------------------------------------------------------
1.  CALL TRAITS        (is_callable, callable_result_t)
    ---------------------------------------------------
2.  PREDICATE TRAIT    (is_predicate)
    ---------------------------------
3.  CONVENIENCE ALIASES(is_callable_v, is_predicate_v)
    --------------------------------------------------
4.  CONCEPT FACES      (Callable, Predicate)
    ----------------------------------------
*/

#ifndef DJINTERP_TEST_FUNCTIONAL_TRAITS_TESTS_
#define DJINTERP_TEST_FUNCTIONAL_TRAITS_TESTS_ 1

// std
#include <string>  // std::string
#include <vector>  // std::vector
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#ifndef DTEST_SPEC_MODE
#include "../../../../inc/djinterp/cpp/functional/functional_common.hpp"  // the header under test
#endif
#ifdef DTEST_SPEC_MODE
#include "../../../../inc/djinterp/modules/test/cpp/test_defaults.hpp"  // DModuleSpec, run_module
#endif


// the name ::djinterp::test exists in both faces for the dt alias below
// (test_defaults.hpp declares it in the spec face; this reopens it)
namespace djinterp { namespace test {} }

NS_DJINTERP
NS_TESTING

// dt names DTest; unconditional, the spec provider needs it
namespace dt = ::djinterp::test;

#ifndef DTEST_SPEC_MODE  // fixtures - normal mode only

///////////////////////////////////////////////////////////////////////////////
///             0.    FIXTURES                                              ///
///////////////////////////////////////////////////////////////////////////////

// - callables ------------------------------------------------------------

// const_fn: the ordinary shape - a const operator(), callable on a const
// lvalue.
struct const_fn
{
    int operator()(
        int _x
    ) const
    {
        return _x * 2;
    }
};

// nonconst_fn: operator() is NOT const, so a const-lvalue call is ill-formed -
// the trait must reject it.
struct nonconst_fn
{
    int operator()(
        int _x
    )
    {
        return _x * 2;
    }
};

// rvalue_fn: an &&-qualified operator(), callable only on an rvalue - also
// rejected by a const-lvalue probe.
struct rvalue_fn
{
    int operator()(
        int _x
    ) const &&
    {
        return _x;
    }
};

// generic_fn: a TEMPLATED operator() - the generic-lambda shape the header
// promises to accept.
struct generic_fn
{
    template<typename _Type>
    _Type operator()(
        _Type _x
    ) const
    {
        return _x;
    }
};

// DOverloadedFn: an overload set - the trait must resolve per _Args.
struct DOverloadedFn
{
    int operator()(
        int
    ) const
    {
        return 1;
    }

    std::string operator()(
        const std::string& _s
    ) const
    {
        return _s;
    }
};

// void_fn: callable, but yields void (so callable, never a predicate).
struct void_fn
{
    void operator()(
        int
    ) const
    {}
};

// ref_fn: takes and returns a reference - pins argument-category exactness and
// reference preservation in the result type.
struct ref_fn
{
    int& operator()(
        int& _r
    ) const
    {
        return _r;
    }
};

// DNiladicFn / DTwoArgFn / DThreeArgFn: the arity spread.
struct DNiladicFn
{
    int operator()() const
    {
        return 7;
    }
};

struct DTwoArgFn
{
    int operator()(
        int    _a,
        double _b
    ) const
    {
        return _a + static_cast<int>(_b);
    }
};

struct DThreeArgFn
{
    int operator()(
        int _a,
        int _b,
        int _c
    ) const
    {
        return _a + _b + _c;
    }
};

// not_callable: no operator() at all.
struct not_callable
{
    int m_x;
};

// free functions (function pointers / references are callables too).
inline int
free_fn(
    int _x
)
{
    return _x + 1;
}

inline bool
free_pred(
    int _x
)
{
    return _x > 0;
}

// - bool-conversion probes (the predicate edge) --------------------------

// DImplicitBool: implicitly convertible to bool.
struct DImplicitBool
{
    operator bool() const
    {
        return true;
    }
};

// DExplicitBool: EXPLICITLY convertible only - NOT implicitly convertible, so
// a function returning it is not a predicate.
struct DExplicitBool
{
    explicit operator bool() const
    {
        return true;
    }
};

// - predicates -----------------------------------------------------------

// pred_bool / pred_int / DPredPtr: results that are bool or convert to it.
struct pred_bool
{
    bool operator()(
        const int& _x
    ) const
    {
        return _x > 0;
    }
};

struct pred_int
{
    int operator()(
        int _x
    ) const
    {
        return _x;
    }
};

struct DPredPtr
{
    const char* operator()(
        int _x
    ) const
    {
        return _x > 0 ? "y" : 0;
    }
};

// DPredImplicit / pred_explicit: the convertibility edge.
struct DPredImplicit
{
    DImplicitBool operator()(
        int
    ) const
    {
        return DImplicitBool();
    }
};

struct pred_explicit
{
    DExplicitBool operator()(
        int
    ) const
    {
        return DExplicitBool();
    }
};

// pred_str: callable, but the result does not convert to bool.
struct pred_str
{
    std::string operator()(
        int
    ) const
    {
        return "no";
    }
};

// generic_pred: a TEMPLATED predicate - a predicate for many _Arg at once.
struct generic_pred
{
    template<typename _Type>
    bool operator()(
        const _Type& _x
    ) const
    {
        return static_cast<bool>(_x);
    }
};

// DStrPred: a predicate over std::string, not over int.
struct DStrPred
{
    bool operator()(
        const std::string& _s
    ) const
    {
        return !_s.empty();
    }
};

///////////////////////////////////////////////////////////////////////////////
///             CONCEPT-FACING HELPERS  (C++20)                             ///
///////////////////////////////////////////////////////////////////////////////
//   The header's own USAGE forms, compiled: a constrained template parameter
// (partial application of Predicate) and a requires-clause. Plus an overload
// pair that proves the concepts actually GATE resolution rather than merely
// evaluating to a bool.

#if D_ENV_CPP_FEATURE_LANG_CONCEPTS

// keep_if: the USAGE example - Predicate<const int&> as a constrained template
// parameter (the concept partially applied to its second argument).
template<Predicate<const int&> _Pred>
int
keep_if(
    const std::vector<int>& _v,
    _Pred                   _p
)
{
    int n = 0;
    for (std::vector<int>::const_iterator it = _v.begin(); it != _v.end(); ++it)
    {
        if (_p(*it))
        {
            ++n;
        }
    }

    return n;
}

// apply_to: the USAGE example - Callable in a requires-clause.
template<typename _Fn,
         typename _Type>
    requires Callable<_Fn, const _Type&>
auto
apply_to(
    const _Type& _t,
    _Fn          _f
)
-> decltype(_f(_t))
{
    return _f(_t);
}

// which_pred / which_callable: constrained overload + unconstrained fallback.
// The constrained one must WIN for a matching argument and be excluded
// otherwise.
template<typename _Pred>
    requires Predicate<_Pred, int>
int
which_pred(
    _Pred
)
{
    return 1;
}

template<typename _Type>
int
which_pred(
    _Type
)
{
    return 0;
}

template<typename _Fn>
    requires Callable<_Fn, int>
int
which_callable(
    _Fn
)
{
    return 1;
}

template<typename _Type>
int
which_callable(
    _Type
)
{
    return 0;
}

#endif  // D_ENV_CPP_FEATURE_LANG_CONCEPTS
#endif  // !DTEST_SPEC_MODE  (fixtures)

///////////////////////////////////////////////////////////////////////////////
///             1.    CALL TRAITS                                           ///
///////////////////////////////////////////////////////////////////////////////

bool
tests_is_callable_positive();

bool
tests_is_callable_negative();

bool
tests_is_callable_const_lvalue();

bool
tests_is_callable_templated_operator();

bool
tests_is_callable_overload_set();

bool
tests_is_callable_arg_categories();

bool
tests_is_callable_arity_spread();

bool
tests_is_callable_integral_constant();

bool
tests_is_callable_reuses_invocable_with();

bool
tests_callable_result_basic();

bool
tests_callable_result_absent();

bool
tests_callable_result_preserves_reference();

bool
tests_callable_result_agrees();

bool
tests_reexports_function_traits();

///////////////////////////////////////////////////////////////////////////////
///             2.    PREDICATE TRAIT                                       ///
///////////////////////////////////////////////////////////////////////////////

bool
tests_is_predicate_positive();

bool
tests_is_predicate_negative();

bool
tests_is_predicate_convertible_results();

bool
tests_is_predicate_explicit_operator_bool();

bool
tests_is_predicate_const_lvalue();

bool
tests_is_predicate_arg_type();

bool
tests_is_predicate_templated_operator();

bool
tests_is_predicate_single_argument();

bool
tests_is_predicate_reuses_invocable_r_with();

bool
tests_is_predicate_integral_constant();

///////////////////////////////////////////////////////////////////////////////
///             3.    CONVENIENCE ALIASES                                   ///
///////////////////////////////////////////////////////////////////////////////

bool
tests_is_callable_v_agrees();

bool
tests_is_predicate_v_agrees();

bool
tests_aliases_are_constant_expressions();

bool
tests_is_callable_v_variadic();

bool
tests_aliases_gating();

///////////////////////////////////////////////////////////////////////////////
///             4.    CONCEPT FACES                                         ///
///////////////////////////////////////////////////////////////////////////////

bool
tests_concept_callable_mirrors_trait();

bool
tests_concept_predicate_mirrors_trait();

bool
tests_concept_constrained_parameter();

bool
tests_concept_requires_clause();

bool
tests_concept_overload_gating();

bool
tests_concept_callable_but_not_predicate();

bool
tests_concepts_gating();

bool
tests_parity_c_kernel();

// - the spec provider: spec mode only ----------------------------------------
#ifdef DTEST_SPEC_MODE
// functional_common_spec
//   function: the suite as DTest's module spec, one block per section.
inline
dt::DModuleSpec
functional_common_spec()
{
    return dt::DModuleSpec{
        "functional_common",
        "is_callable, callable_result_t, and the const-lvalue contract",
        {
            dt::DBlockSpec{
                "callable",
                "Callable",
                {
                    { "tests_is_callable_positive",
                      "The ordinary callable shapes the combinators take are "
                      "all recognised",
                      &tests_is_callable_positive },
                    { "tests_is_callable_negative",
                      "Non-callables and wrong call shapes are rejected, "
                      "cleanly (SFINAE, not a hard error)",
                      &tests_is_callable_negative },
                    { "tests_is_callable_const_lvalue",
                      "The defining contract: the probe is a CONST-LVALUE "
                      "call, so a callable that cannot be invoked on a const "
                      "lvalue is not callable - however happily it would "
                      "answer a non-const call",
                      &tests_is_callable_const_lvalue },
                    { "tests_is_callable_templated_operator",
                      "The trait probes an expression, so it succeeds on "
                      "generic lambdas and other templated operator() "
                      "callables - the header's headline claim, and the "
                      "shape a declared-signature probe would miss",
                      &tests_is_callable_templated_operator },
                    { "tests_is_callable_overload_set",
                      "For an overload set the trait resolves against _Args, "
                      "accepting exactly the arguments some overload takes",
                      &tests_is_callable_overload_set },
                    { "tests_is_callable_arg_categories",
                      "_Args are probed exactly as written, so value category "
                      "and constness matter",
                      &tests_is_callable_arg_categories },
                    { "tests_is_callable_arity_spread",
                      "_Args is a pack, so the trait works at any arity",
                      &tests_is_callable_arity_spread },
                    { "tests_is_callable_integral_constant",
                      "is_callable is a std::integral_constant, so it carries "
                      "the whole bool-constant surface",
                      &tests_is_callable_integral_constant },
                    { "tests_is_callable_reuses_invocable_with",
                      "is_callable is the functional-facing NAME for "
                      "function_traits.hpp's is_invocable_with - a thin "
                      "reuse, not a reimplementation",
                      &tests_is_callable_reuses_invocable_with },
                    { "tests_callable_result_basic",
                      "callable_result_t is the type the call yields",
                      &tests_callable_result_basic },
                    { "tests_callable_result_absent",
                      "When the call is ill-formed callable_result has no "
                      "type, a soft failure as with std::invoke_result; the "
                      "call is made on an rvalue Function",
                      &tests_callable_result_absent },
                    { "tests_callable_result_preserves_reference",
                      "The alias reports the call's DECLARED result type - "
                      "references are preserved, not decayed away",
                      &tests_callable_result_preserves_reference },
                    { "tests_callable_result_agrees",
                      "callable_result_t names call_result_t's type on a "
                      "well-formed call; on an ill-formed one only "
                      "call_result_t names one (call_nonesuch)",
                      &tests_callable_result_agrees },
                    { "tests_reexports_function_traits",
                      "The header re-exports function_traits.hpp, so a single "
                      "include carries both the declared-shape introspection "
                      "and this can-I-call-it vocabulary",
                      &tests_reexports_function_traits },
                }
            },
            dt::DBlockSpec{
                "predicate",
                "Predicate",
                {
                    { "tests_is_predicate_positive",
                      "The predicate shapes the combinators accept (filter, "
                      "take_while, partition, ...) are recognised",
                      &tests_is_predicate_positive },
                    { "tests_is_predicate_negative",
                      "A predicate must be BOTH callable and "
                      "bool-convertible; failing either is not a predicate",
                      &tests_is_predicate_negative },
                    { "tests_is_predicate_convertible_results",
                      "The requirement is convertibility to bool, not a bool "
                      "result - so the ordinary standard conversions qualify",
                      &tests_is_predicate_convertible_results },
                    { "tests_is_predicate_explicit_operator_bool",
                      "The conversion must be IMPLICIT: a result whose "
                      "operator bool is explicit is not convertible in the "
                      "trait's sense, so such a callable is not a predicate "
                      "-- even though `if (p(x))` would compile via "
                      "contextual conversion",
                      &tests_is_predicate_explicit_operator_bool },
                    { "tests_is_predicate_const_lvalue",
                      "is_predicate inherits the const-lvalue call contract "
                      "from the call detection it is built on",
                      &tests_is_predicate_const_lvalue },
                    { "tests_is_predicate_arg_type",
                      "A predicate is a predicate OVER an argument type - "
                      "the same callable can be a predicate for one _Arg and "
                      "not for another",
                      &tests_is_predicate_arg_type },
                    { "tests_is_predicate_templated_operator",
                      "Like is_callable, is_predicate probes an expression, "
                      "so a templated operator() is a predicate at every "
                      "argument type it accepts with a bool-convertible result",
                      &tests_is_predicate_templated_operator },
                    { "tests_is_predicate_single_argument",
                      "is_predicate takes exactly one _Arg - it is the "
                      "one-argument, bool-convertible case, not a variadic "
                      "trait",
                      &tests_is_predicate_single_argument },
                    { "tests_is_predicate_reuses_invocable_r_with",
                      "is_predicate is defined as the bool case of "
                      "function_traits.hpp's is_invocable_r_with - a thin "
                      "reuse, not a reimplementation",
                      &tests_is_predicate_reuses_invocable_r_with },
                    { "tests_is_predicate_integral_constant",
                      "is_predicate carries the same bool-constant surface as "
                      "is_callable",
                      &tests_is_predicate_integral_constant },
                }
            },
            dt::DBlockSpec{
                "aliases",
                "Aliases",
                {
                    { "tests_is_callable_v_agrees",
                      "is_callable_v is exactly is_callable<...>::value",
                      &tests_is_callable_v_agrees },
                    { "tests_is_predicate_v_agrees",
                      "is_predicate_v is exactly is_predicate<...>::value",
                      &tests_is_predicate_v_agrees },
                    { "tests_aliases_are_constant_expressions",
                      "The shorthands are constexpr bools, usable wherever a "
                      "constant is required",
                      &tests_aliases_are_constant_expressions },
                    { "tests_is_callable_v_variadic",
                      "is_callable_v carries the same argument pack as the "
                      "trait",
                      &tests_is_callable_v_variadic },
                    { "tests_aliases_gating",
                      "The shorthands exist exactly where the standard allows "
                      "them: they are gated on variable templates (C++14+), "
                      "and below that callers use the ::value forms, which "
                      "are always present",
                      &tests_aliases_gating },
                }
            },
            dt::DBlockSpec{
                "concepts",
                "Concepts",
                {
                    { "tests_concept_callable_mirrors_trait",
                      "Callable is the concept face of is_callable - the "
                      "same answer, in concept syntax",
                      &tests_concept_callable_mirrors_trait },
                    { "tests_concept_predicate_mirrors_trait",
                      "Predicate is the concept face of is_predicate",
                      &tests_concept_predicate_mirrors_trait },
                    { "tests_concept_constrained_parameter",
                      "Predicate is usable as a CONSTRAINED TEMPLATE "
                      "PARAMETER - partially applied to its argument type, "
                      "as the header's usage shows: template<Predicate<const "
                      "int&> P>",
                      &tests_concept_constrained_parameter },
                    { "tests_concept_requires_clause",
                      "Callable is usable in a REQUIRES-CLAUSE, as the "
                      "header's usage shows: requires Callable<F, const T&>",
                      &tests_concept_requires_clause },
                    { "tests_concept_overload_gating",
                      "The concepts really GATE overload resolution - they "
                      "are constraints, not just bools that happen to be true",
                      &tests_concept_overload_gating },
                    { "tests_concept_callable_but_not_predicate",
                      "The two faces are distinct: every predicate is "
                      "callable, but not every callable is a predicate - "
                      "Predicate is the strictly stronger constraint",
                      &tests_concept_callable_but_not_predicate },
                    { "tests_concepts_gating",
                      "The concept faces exist exactly where the standard "
                      "allows them: gated on concepts (C++20), with the "
                      "traits as the always-present floor beneath",
                      &tests_concepts_gating },
                }
            },
            dt::DBlockSpec{
                "parity",
                "Parity with the C kernel (c/functional/functional_common.h)",
                {
                    { "tests_parity_c_kernel",
                      "the C callback types read as what they are through the C++ vocabulary",
                      &tests_parity_c_kernel },
                }
            },
        }
    };
}
#endif  // DTEST_SPEC_MODE

NS_END  // testing
NS_END  // djinterp


#endif  // DJINTERP_TEST_FUNCTIONAL_TRAITS_TESTS_
