/*******************************************************************************
* djinterp [event]                                      event_registry_tests.hpp
*
*   Declarations for the unit-test suite covering event_registry.hpp.  Each
* free function exercises one entity of the typed subscription layer and
* returns true if every check inside it passed, false otherwise.  Tests are
* grouped into translation units by the section of event_registry.hpp they
* cover:
*
*   - event_registry_tests_results.cpp       -> I.   DDispatchResult/DRunResult
*   - event_registry_tests_fused_step.cpp    -> II.  DFusedStep (staging)
*   - event_registry_tests_bind_dispatch.cpp -> III. bind + dispatch (folds)
*   - event_registry_tests_run.cpp           -> III. run (the outer fold)
*   - event_registry_tests_compile.cpp       -> III. compile (the fused path)
*   - event_registry_tests_management.cpp    -> III. management/merge/queries
*   - event_registry_tests_reentrant.cpp     -> III. edits during a dispatch
*
*   The lone shared check helper, event_registry_check, reports a failing
* check (with its stringized expression and source location) and forwards the
* boolean so the calling test can fold it into a running result.  The
* D_ER_CHECK macro is the intended call site.
*
*   IMPORTANT (include order): event_registry.hpp enforces that the djinterp
* framework header is included first (it #errors otherwise), so this test
* header includes djinterp/core/djinterp.hpp before event_registry.hpp.  The
* section TUs include only this header and inherit that ordering.
*
*   Fixtures.  Three event tags model payloads of arity one (DEvInt), two
* (DEvTwo), and zero (DEvNone), declared with the D_EVENT macros.  The handler
* functors are deliberately C++11-clean (no generic lambdas) and - crucially
* - take their payload value domains by value or const-reference, the only
* shapes handler_traits accepts (a non-const lvalue-reference handler such as
* verdict(int&) is NOT a compatible handler and will not bind).  DUnaryRec /
* DBinaryRec / DNullaryRec record invocation order and return a configurable
* verdict; summing reads its payload to prove delivery; void_h returns void to
* exercise the always-pass normalization; DStepRec is a raw verdict(void*)
* closure used to drive DFusedStep directly.
*
*   NOTE: the entities under test live in djinterp (and djinterp::internal);
* the tests themselves live, flat, in djinterp::testing.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/event/event_registry_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.29
*                                                            revised: 2027.01.01
*******************************************************************************/

#ifndef DJINTERP_EVENT_REGISTRY_TESTS_
#define DJINTERP_EVENT_REGISTRY_TESTS_ 1

// std
#include <cstddef>     // std::size_t, for the sections
#include <cstdio>      // std::printf
#include <functional>  // std::function, for the sections
#include <vector>      // std::vector
// djinterp
// djinterp  - framework header FIRST (event_registry.hpp requires it), then
// the header under test.
#include <djinterp/cpp/djinterp.hpp>  // framework root
#ifndef DTEST_SPEC_MODE
#include <djinterp/cpp/event/event_registry.hpp>  // the header under test
#endif
#ifdef DTEST_SPEC_MODE
#include "djinterp/modules/test/cpp/test_defaults.hpp"  // spec mode: enriched authoring surface + run_module / run_suite
#endif

NS_DJINTERP
NS_TESTING

// fixtures + check helper: normal (section-file) mode only
#ifndef DTEST_SPEC_MODE

// =========================================================================
//  shared check helper
// =========================================================================

// event_registry_check
//   function: reports the result of a single check.  When _condition is
// false, prints the stringized expression with its source location to stdout;
// always returns _condition so the caller can fold it into a running result.
inline
bool event_registry_check(
    bool        _condition,
    const char* _expression,
    const char* _file,
    int         _line
)
{
    // a failed check names its file, line and expression
    if (!_condition)
    {
        std::printf("    [FAIL] %s:%d: %s\n", _file, _line, _expression);
    }

    return _condition;
}

// =========================================================================
//  shared fixtures - event tags (payload arities 1, 2, 0)
// =========================================================================

D_EVENT(DEvInt, "t.event.registry.int", int);  // std::tuple<int>
D_EVENT(DEvTwo, "t.event.registry.two", int, int);  // std::tuple<int, int>
D_EVENT_EMPTY(DEvNone, "t.event.registry.none");  // std::tuple<>

// =========================================================================
//  shared fixtures - handlers (compatible: by value / const-ref only)
// =========================================================================

// DUnaryRec
//   fixture: a handler for DEvInt that records its id into a shared log (to
// witness invocation order and masking) and returns a configurable verdict.
struct DUnaryRec
{
    std::vector<int>* log;
    int               id;
    DVerdict          result;

    DVerdict operator()(
        int
    ) const
    {
        // the call's id is logged, where there is a log
        if (log)
        {
            log->push_back(id);
        }

        return result;
    }
};

// summing
//   fixture: a handler for DEvInt that adds its delivered payload value into a
// shared sink, proving the dispatched arguments reach the handler.
struct DSumming
{
    int* sink;

    DVerdict operator()(
        int _x
    ) const
    {
        // add the argument, where there is a sink
        if (sink)
        {
            *sink += _x;
        }

        return DVerdict::pass;
    }
};

// DBinaryRec
//   fixture: a handler for DEvTwo that records both delivered payload values.
struct DBinaryRec
{
    int* a;
    int* b;

    DVerdict operator()(
        int _x,
        int _y
    ) const
    {
        // keep the first argument, where there is a slot for it
        if (a)
        {
            *a = _x;
        }

        // and the second, where there is a slot for it
        if (b)
        {
            *b = _y;
        }

        return DVerdict::pass;
    }
};

// DNullaryRec
//   fixture: a handler for DEvNone (empty payload); counts its invocations.
struct DNullaryRec
{
    int* n;

    DVerdict operator()() const
    {
        // count the call, where there is a counter
        if (n)
        {
            ++*n;
        }

        return DVerdict::pass;
    }
};

// void_h
//   fixture: a void-returning handler for DEvInt, exercising the always-pass
// normalization (void is treated as DVerdict::pass).
struct void_h
{
    int* n;

    void operator()(
        int
    ) const
    {
        // count the call, where there is a counter
        if (n)
        {
            ++*n;
        }
    }
};

// =========================================================================
//  shared fixtures - raw erased step for direct DFusedStep construction
// =========================================================================

// DStepRec
//   fixture: a verdict(void*) closure (the erased letter type a DFusedStep
// folds).  Records its id and returns a configurable verdict; ignores the
// payload pointer so direct DFusedStep tests need not populate the payload.
struct DStepRec
{
    std::vector<int>* log;
    int               id;
    DVerdict          result;

    DVerdict operator()(
        void*
    ) const
    {
        // the call's id is logged, where there is a log
        if (log)
        {
            log->push_back(id);
        }

        return result;
    }
};

// =========================================================================
//  test declarations
// =========================================================================

#endif  // !DTEST_SPEC_MODE (fixtures + check helper)

// I.   DDispatchResult + DRunResult
bool tests_dispatch_result_fields_and_consumed();
bool tests_run_result_aggregate();

// II.  DFusedStep (the staging proposition)
bool tests_fused_step_empty();
bool tests_fused_step_fold_order_and_size();
bool tests_fused_step_short_circuit();
bool tests_fused_step_operator_and_run_one();

// III. bind + dispatch (the inner fold)
bool tests_bind_returns_valid_id_and_registers();
bool tests_bind_distinct_ids();
bool tests_dispatch_no_handlers();
bool tests_dispatch_single_pass();
bool tests_dispatch_single_consume();
bool tests_dispatch_order_and_count();
bool tests_dispatch_consume_short_circuit();
bool tests_dispatch_disabled_masked();
bool tests_dispatch_payload_delivery();
bool tests_dispatch_void_handler_and_nullary();
bool tests_dispatch_multi_event_isolation_and_cvref();

// III. run (the outer fold)
bool tests_run_empty_trace();
bool tests_run_counts_pass();
bool tests_run_consumed_count();
bool tests_run_no_handlers();
bool tests_run_short_circuit_accumulation();
bool tests_run_payload_by_reference();

// III. compile (the fused path)
bool tests_compile_empty();
bool tests_compile_size_and_fold();
bool tests_compile_masks_disabled();
bool tests_compile_snapshot_independent();

// III. delegated management + merge + typed/aggregate queries + table access
bool tests_unbind();
bool tests_enable_disable();
bool tests_is_enabled_contains();
bool tests_merge();
bool tests_typed_queries();
bool tests_aggregate_queries();
bool tests_table_access();

// III. edits during a dispatch
bool tests_dispatch_bind_during_waits();
bool tests_dispatch_unbind_self();
bool tests_dispatch_unbind_later_still_runs();
bool tests_dispatch_disable_later_masked();
bool tests_dispatch_disable_then_unbind_masked();
bool tests_dispatch_enable_then_unbind_runs();
bool tests_dispatch_clear_during();
bool tests_dispatch_nested_snapshots();
bool tests_run_bind_reaches_next_occurrence();

#ifdef DTEST_SPEC_MODE

// =========================================================================
//  suite spec provider (spec mode)
//    Mirrors this suite as data - each unit test paired with its name and a
//  one-line descriptor - so run_module / run_suite can lower it into the
//  six-kind tree and drive the report.  References only the DTestFnPtr
//  declarations above; no fixtures required, which is what lets the
//  aggregate runner include every suite header in one TU.
// =========================================================================

namespace dt = ::djinterp::test;

inline
dt::DModuleSpec event_registry_spec()
{
    return dt::DModuleSpec
    {
        "event_registry",
        "Typed subscription layer: bind, dispatch and run folds, the "
        "fused compile path, merge, management, and queries.",
        {
            dt::DBlockSpec{
                "results",
                "The dispatch_result and run_result records.",
                {
                    { "dispatch_result_fields_and_consumed",
                      "dispatch_result carries counts and a consumed flag",
                      &tests_dispatch_result_fields_and_consumed },
                    { "run_result_aggregate",
                      "run_result aggregates dispatch results over a trace",
                      &tests_run_result_aggregate },
                }
            },
            dt::DBlockSpec{
                "fused_step",
                "The compiled fused_step: fold, order, short-circuit.",
                {
                    { "fused_step_empty",
                      "an empty fused_step passes and dispatches nothing",
                      &tests_fused_step_empty },
                    { "fused_step_fold_order_and_size",
                      "fused_step folds handlers in order, tracking size",
                      &tests_fused_step_fold_order_and_size },
                    { "fused_step_short_circuit",
                      "fused_step short-circuits on a consuming handler",
                      &tests_fused_step_short_circuit },
                    { "fused_step_operator_and_run_one",
                      "fused_step's call operator runs a single step",
                      &tests_fused_step_operator_and_run_one },
                }
            },
            dt::DBlockSpec{
                "bind_dispatch",
                "Binding handlers and dispatching occurrences.",
                {
                    { "bind_returns_valid_id_and_registers",
                      "bind returns a valid id and registers the handler",
                      &tests_bind_returns_valid_id_and_registers },
                    { "bind_distinct_ids",
                      "successive binds yield distinct ids",
                      &tests_bind_distinct_ids },
                    { "dispatch_no_handlers",
                      "dispatch with no handlers passes",
                      &tests_dispatch_no_handlers },
                    { "dispatch_single_pass",
                      "dispatch runs a single passing handler",
                      &tests_dispatch_single_pass },
                    { "dispatch_single_consume",
                      "dispatch honours a single consuming handler",
                      &tests_dispatch_single_consume },
                    { "dispatch_order_and_count",
                      "dispatch runs handlers in order and counts them",
                      &tests_dispatch_order_and_count },
                    { "dispatch_consume_short_circuit",
                      "a consuming handler halts dispatch",
                      &tests_dispatch_consume_short_circuit },
                    { "dispatch_disabled_masked",
                      "disabled handlers are masked from dispatch",
                      &tests_dispatch_disabled_masked },
                    { "dispatch_payload_delivery",
                      "dispatch delivers the payload to each handler",
                      &tests_dispatch_payload_delivery },
                    { "dispatch_void_handler_and_nullary",
                      "dispatch handles void handlers and nullary events",
                      &tests_dispatch_void_handler_and_nullary },
                    { "dispatch_multi_event_isolation_and_cvref",
                      "dispatch isolates events and strips cv/ref",
                      &tests_dispatch_multi_event_isolation_and_cvref },
                }
            },
            dt::DBlockSpec{
                "run",
                "Folding dispatch over a trace of occurrences.",
                {
                    { "run_empty_trace",
                      "running an empty trace yields an empty result",
                      &tests_run_empty_trace },
                    { "run_counts_pass",
                      "run counts the passing dispatches over a trace",
                      &tests_run_counts_pass },
                    { "run_consumed_count",
                      "run counts the consumed occurrences",
                      &tests_run_consumed_count },
                    { "run_no_handlers",
                      "run over unhandled events passes each",
                      &tests_run_no_handlers },
                    { "run_short_circuit_accumulation",
                      "run accumulates results across short-circuits",
                      &tests_run_short_circuit_accumulation },
                    { "run_payload_by_reference",
                      "a handler's change to its payload reaches the next ones",
                      &tests_run_payload_by_reference },
                }
            },
            dt::DBlockSpec{
                "compile",
                "Compiling a registry into a static word.",
                {
                    { "compile_empty",
                      "compiling an empty registry yields an empty word",
                      &tests_compile_empty },
                    { "compile_size_and_fold",
                      "compile reports size and folds the handlers",
                      &tests_compile_size_and_fold },
                    { "compile_masks_disabled",
                      "compile omits disabled handlers",
                      &tests_compile_masks_disabled },
                    { "compile_snapshot_independent",
                      "a compiled word is independent of later edits",
                      &tests_compile_snapshot_independent },
                }
            },
            dt::DBlockSpec{
                "management",
                "Unbind, enable/disable, merge, and queries.",
                {
                    { "unbind",
                      "unbind removes a handler by id",
                      &tests_unbind },
                    { "enable_disable",
                      "enable/disable toggles a handler's participation",
                      &tests_enable_disable },
                    { "is_enabled_contains",
                      "is_enabled and contains reflect handler state",
                      &tests_is_enabled_contains },
                    { "merge",
                      "merge folds another registry's handlers in",
                      &tests_merge },
                    { "typed_queries",
                      "typed queries report per-event handler state",
                      &tests_typed_queries },
                    { "aggregate_queries",
                      "aggregate queries report totals across events",
                      &tests_aggregate_queries },
                    { "table_access",
                      "the registry exposes its underlying table",
                      &tests_table_access },
                }
            },
            dt::DBlockSpec{
                "edits during a dispatch",
                "A handler that edits its registry: the word in force when "
                "the occurrence began is folded.",
                {
                    { "bind_during_waits",
                      "a handler bound during an occurrence joins the next",
                      &tests_dispatch_bind_during_waits },
                    { "unbind_self",
                      "a handler may unbind itself; its state stays alive",
                      &tests_dispatch_unbind_self },
                    { "unbind_later_still_runs",
                      "a handler unbound before its turn still runs",
                      &tests_dispatch_unbind_later_still_runs },
                    { "disable_later_masked",
                      "the mask is read as each handler is reached",
                      &tests_dispatch_disable_later_masked },
                    { "disable_then_unbind_masked",
                      "one disabled, then unbound, before its turn is skipped",
                      &tests_dispatch_disable_then_unbind_masked },
                    { "enable_then_unbind_runs",
                      "one enabled, then unbound, before its turn runs",
                      &tests_dispatch_enable_then_unbind_runs },
                    { "clear_during",
                      "a clear leaves the running word whole",
                      &tests_dispatch_clear_during },
                    { "nested_snapshots",
                      "each nested dispatch folds its own word",
                      &tests_dispatch_nested_snapshots },
                    { "run_bind_reaches_next_occurrence",
                      "an edit in one occurrence reaches the next",
                      &tests_run_bind_reaches_next_occurrence },
                }
            },
        }
    };
}

#endif  // DTEST_SPEC_MODE

NS_END  // testing
NS_END  // djinterp

// D_ER_CHECK
//   macro: evaluates its expression exactly once and routes the result
// through event_registry_check, capturing the expression text and source
// location.  Variadic so expressions containing top-level commas (e.g. a
// dispatch<DEvTwo>(a, b) call, or a multi-argument template-id) need no
// defensive parentheses.
#define D_ER_CHECK(...)                                                       \
    ::djinterp::testing::event_registry_check(                                \
        (__VA_ARGS__), #__VA_ARGS__, __FILE__, __LINE__)


#endif  // DJINTERP_EVENT_REGISTRY_TESTS_
