/*******************************************************************************
* djinterp [utility]                                      timer_tests_runner.cpp
*
*   The runner for timer.hpp's suite: registers each test with DReportBuilder
* in one module, and writes the console report and timer_tests.pdf.
*
*
* requires:  C++20
* path:      /build/cmake/config/testing/djinterp/cpp/util/timer/timer/timer_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.15
*                                                            revised: 2026.12.22
*******************************************************************************/
// djinterp
#include "timer_tests.hpp"
#include "djinterp/modules/test/cpp/output/test_report_runner.hpp"


// D_TM_RUN
//   macro: runs ::djinterp::testing::<fn> as a unit test named for the
// function - recorded in the report and echoed to the live console.
#define D_TM_RUN(_fn)   rb.run(#_fn, &::djinterp::testing::_fn)

int main()
{
    ::djinterp::test::DReportBuilder rb;

    rb.set_title("timer.hpp unit tests");

    // write a PDF beside the live console output; omit this line for a
    // console-only run (see test_options.hpp for layout / naming knobs).
    rb.use_pdf("timer_tests.pdf");

    rb.module("timer",
              "Wall-clock execution timer");

    // constructors
    D_TM_RUN(tests_timer_default_ctor);
    D_TM_RUN(tests_timer_max_ctor);
    D_TM_RUN(tests_timer_zero_max_ctor);
    D_TM_RUN(tests_timer_ctor_custom_duration);
    D_TM_RUN(tests_timer_ns_lifecycle);
    D_TM_RUN(tests_timer_us_lifecycle);

    // operations
    D_TM_RUN(tests_timer_start);
    D_TM_RUN(tests_timer_start_while_running);
    D_TM_RUN(tests_timer_start_when_expired);
    D_TM_RUN(tests_timer_start_when_born_expired);
    D_TM_RUN(tests_timer_stop);
    D_TM_RUN(tests_timer_stop_when_not_running);
    D_TM_RUN(tests_timer_accumulate_cycles);
    D_TM_RUN(tests_timer_exclude_stopped_intervals);
    D_TM_RUN(tests_timer_reset_while_running);
    D_TM_RUN(tests_timer_reset_while_stopped);
    D_TM_RUN(tests_timer_reset_preserves_children);
    D_TM_RUN(tests_timer_reset_all_recurses);
    D_TM_RUN(tests_timer_reset_all_leaf);
    D_TM_RUN(tests_timer_reset_all_preserves_observed);

    // accessors
    D_TM_RUN(tests_timer_elapsed_running);
    D_TM_RUN(tests_timer_elapsed_stopped);
    D_TM_RUN(tests_timer_elapsed_running_with_accumulation);
    D_TM_RUN(tests_timer_max_value);
    D_TM_RUN(tests_timer_has_max_flag);
    D_TM_RUN(tests_timer_running_flag);
    D_TM_RUN(tests_timer_expired_without_max);
    D_TM_RUN(tests_timer_expired_below_limit);
    D_TM_RUN(tests_timer_expired_at_limit);
    D_TM_RUN(tests_timer_expired_above_limit);
    D_TM_RUN(tests_timer_expired_live);
    D_TM_RUN(tests_timer_remaining_without_max);
    D_TM_RUN(tests_timer_remaining_before_start);
    D_TM_RUN(tests_timer_remaining_partial);
    D_TM_RUN(tests_timer_remaining_at_limit);
    D_TM_RUN(tests_timer_remaining_past_limit);
    D_TM_RUN(tests_timer_const_accessors);
    D_TM_RUN(tests_timer_offset_independence);

    // children (owning)
    D_TM_RUN(tests_timer_add_child);
    D_TM_RUN(tests_timer_add_child_with_max);
    D_TM_RUN(tests_timer_multiple_children);
    D_TM_RUN(tests_timer_child_access);
    D_TM_RUN(tests_timer_child_access_const);
    D_TM_RUN(tests_timer_child_count);
    D_TM_RUN(tests_timer_children_independent);
    D_TM_RUN(tests_timer_copy_deep_copies_children);
    D_TM_RUN(tests_mutex_timer_children);

    // children (non-owning / observed)
    D_TM_RUN(tests_timer_observe);
    D_TM_RUN(tests_timer_observe_multiple);
    D_TM_RUN(tests_timer_observed_out_of_range);
    D_TM_RUN(tests_timer_observed_live_view);
    D_TM_RUN(tests_timer_observed_count);
    D_TM_RUN(tests_timer_observe_non_owning);

    // increment, decrement, compare and merge
    D_TM_RUN(tests_timer_increment);
    D_TM_RUN(tests_timer_decrement);
    D_TM_RUN(tests_timer_held_in_range);
    D_TM_RUN(tests_timer_compare);
    D_TM_RUN(tests_timer_merge);
    D_TM_RUN(tests_mutex_timer_operations);
    D_TM_RUN(tests_atomic_timer_operations);
    D_TM_RUN(tests_atomic_timer_clock_order);
    // parity with the C timer
    D_TM_RUN(tests_timer_parity_scripts);

    // event bindings
    D_TM_RUN(tests_timer_event_span);
    D_TM_RUN(tests_timer_event_operations);
    D_TM_RUN(tests_timer_event_mutex_timer);

    return rb.finish();
}

#undef D_TM_RUN
