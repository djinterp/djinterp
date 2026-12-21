/*******************************************************************************
* djinterp [sync]                                           rcu_tests_runner.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/sync/rcu_tests_runner.cpp
* link(s):   TBA
* author(s): TBA                                                    created: TBA
*                                                            revised: 2026.12.21
*******************************************************************************/
// djinterp [test]  rcu_tests_runner.cpp
//   Entry point for the rcu.hpp suite: registers every section's tests with
//   DReportBuilder, one module per section.

// djinterp
#include "rcu_tests.hpp"
#include "../../../../inc/djinterp/modules/test/cpp/output/test_report_runner.hpp"


int main()
{
    using namespace djinterp::testing;
    djinterp::test::DReportBuilder rb;

    rb.set_title("djinterp -- rcu.hpp Test Suite");
    rb.set_subtitle("sync : epoch-based reclamation -- an epoch counter, an RAII "
                    "reader guard, a slot registry, a deferred reclaimer, and a "
                    "complete rcu_protected value");
    rb.set_author("teer");
    rb.set_description(
        "rcu.hpp provides Read-Copy-Update primitives: the building blocks for "
        "lock-free containers that use read-side critical sections and DEFERRED "
        "memory reclamation. Readers mark a critical section by recording the "
        "current epoch; writers copy-modify-swap the data pointer and retire the "
        "old copy, which is reclaimed only once every reader from the retiring "
        "epoch has exited. The suite tests the pieces in isolation and the "
        "reclamation PROTOCOL they combine into, across eight sections: the "
        "header contract, the DEpochCounter, the DEpochGuard, the DEpochRegistry, "
        "the deferred_reclaimer, the rcu_protected value, a concurrency section "
        "that puts real threads on the safety and liveness invariants, and the "
        "per-thread slots rcu_protected's readers hold. The reclamation-safety "
        "tests are DETERMINISTIC: a reader pinned in an epoch holds a node back, "
        "and releasing it lets the next scan collect it - no threads needed to "
        "show the rule - while the concurrency and per-thread sections add "
        "genuine contention. The counter, the epoch guard, the registry, the "
        "reclaimer and the value are non-copyable AND non-movable: others hold "
        "pointers into them. The read guard moves and never copies, so "
        "read_lock() returns it at every level from C++11. Each thread that reads "
        "holds a slot of its own from its first read until it exits, its reads "
        "nest, the registry grows by chunks past its first, and a thread that can "
        "get no slot because memory has run out reads under the registry's "
        "overflow count, which the last two tests inject. advance() and retire() "
        "return / record the PREVIOUS epoch (fetch_add semantics), and the "
        "reclamation boundary is 'retire_epoch < min_active_epoch' - strictly "
        "less - so a reader in epoch E holds back everything retired at epoch "
        ">= E, while force_reclaim() bypasses the rule entirely. "
        "ThreadSanitizer- and AddressSanitizer-clean.");

    rb.use_pdf("rcu_tests_report.pdf");

    // - 0. the header contract --------------------------------------------
    rb.module("0. the header contract",
              "guard, env-first #error, dependencies, gating, and two version notes");
    rb.run("the include guard is defined, and is 1",       &tests_header_include_guard);
    rb.run("including it twice is a no-op",                &tests_header_is_idempotent);
    rb.run("it requires the environment first (not first)", &tests_header_requires_environment_first);
    rb.run("it pulls in its dependencies (strategy tags)", &tests_header_pulls_in_dependencies);
    rb.run("the entities live flat in djinterp",           &tests_entities_live_in_the_djinterp_namespace);
    rb.run("no stray macros (D_HAS_STD_RCU aside)",        &tests_header_defines_no_stray_macros);
    rb.run("the types are gated to C++11",                 &tests_header_is_gated_to_cpp11);
    rb.run("std::rcu delegation is off on this build",     &tests_std_rcu_delegation_is_off_on_this_build);
    rb.run("read_lock is available from C++11",            &tests_read_lock_is_available_from_cpp11);

    // - II. the epoch counter ---------------------------------------------
    rb.module("II. DEpochCounter",
              "the monotonic global epoch; advance() returns the PREVIOUS value");
    rb.run("a fresh counter starts at epoch 0",            &tests_epoch_counter_starts_at_zero);
    rb.run("advance() returns the previous epoch",         &tests_epoch_counter_advance_returns_previous);
    rb.run("advance() increments the current epoch",       &tests_epoch_counter_advance_increments);
    rb.run("inactive is UINT64_MAX",                       &tests_epoch_counter_inactive_is_uint64_max);
    rb.run("inactive is a constexpr",                      &tests_epoch_counter_inactive_is_constexpr);
    rb.run("the counter is not copyable",                  &tests_epoch_counter_is_not_copyable);
    rb.run("the counter is not movable",                   &tests_epoch_counter_is_not_movable);
    rb.run("its operations are noexcept",                  &tests_epoch_counter_operations_are_noexcept);

    // - III. the epoch guard ----------------------------------------------
    rb.module("III. DEpochGuard",
              "the RAII reader marker; records on entry, resets to inactive on exit");
    rb.run("it records the epoch on construction",         &tests_epoch_guard_records_epoch_on_construction);
    rb.run("it resets to inactive on destruction",         &tests_epoch_guard_resets_to_inactive_on_destruction);
    rb.run("it captures the epoch as of construction",     &tests_epoch_guard_captures_current_epoch);
    rb.run("the guard is not copyable",                    &tests_epoch_guard_is_not_copyable);
    rb.run("the guard is NOT movable (root of C++17 note)", &tests_epoch_guard_is_not_movable);
    rb.run("construction is noexcept",                     &tests_epoch_guard_construction_is_noexcept);
    rb.run("two slots are independent",                    &tests_epoch_guard_two_slots_are_independent);

    // - IV. the epoch registry --------------------------------------------
    rb.module("IV. DEpochRegistry",
              "the per-thread slot pool; lock-free claim, min-active-epoch scan");
    rb.run("the default capacity is 64",                   &tests_registry_default_capacity_is_64);
    rb.run("a custom capacity is honored",                 &tests_registry_custom_capacity);
    rb.run("register_thread returns a slot",               &tests_registry_register_returns_a_slot);
    rb.run("a fresh slot is inactive",                     &tests_registry_fresh_slot_is_inactive);
    rb.run("a full registry grows by a chunk",             &tests_registry_grows_when_full);
    rb.run("unregister frees the slot for reuse",          &tests_registry_unregister_frees_the_slot);
    rb.run("unregister(nullptr) is safe",                  &tests_registry_unregister_null_is_safe);
    rb.run("min_active_epoch is inactive with no readers", &tests_registry_min_active_epoch_with_no_readers);
    rb.run("min_active_epoch is the minimum",              &tests_registry_min_active_epoch_is_the_minimum);
    rb.run("an idle slot does not lower the minimum",      &tests_registry_idle_slot_does_not_lower_the_minimum);
    rb.run("capacity zero is handled",                     &tests_registry_capacity_zero_is_handled);
    rb.run("the registry is not copyable or movable",      &tests_registry_is_not_copyable_or_movable);

    // - V. the deferred reclaimer -----------------------------------------
    rb.module("V. deferred_reclaimer",
              "the reclamation engine; retire / scan / force_reclaim, boundary logic");
    rb.run("a fresh reclaimer is empty at epoch 0",        &tests_reclaimer_starts_empty);
    rb.run("retire advances the epoch",                    &tests_reclaimer_retire_advances_the_epoch);
    rb.run("retire adds to the pending list",              &tests_reclaimer_retire_adds_to_pending);
    rb.run("scan reclaims with no readers",                &tests_reclaimer_scan_reclaims_with_no_readers);
    rb.run("an active reader blocks reclamation",          &tests_reclaimer_active_reader_blocks_reclamation);
    rb.run("it reclaims after the reader exits",           &tests_reclaimer_reclaims_after_reader_exits);
    rb.run("a custom deleter is used",                     &tests_reclaimer_custom_deleter_is_used);
    rb.run("the default deleter destroys the object",      &tests_reclaimer_default_deleter_destroys_the_object);
    rb.run("force_reclaim ignores active readers",         &tests_reclaimer_force_reclaim_ignores_readers);
    rb.run("a scan fires automatically at the threshold",  &tests_reclaimer_auto_scan_fires_at_threshold);
    rb.run("scan returns the reclaimed count",             &tests_reclaimer_scan_returns_the_count);
    rb.run("scan compacts and keeps survivors in order",   &tests_reclaimer_scan_compacts_and_keeps_survivors);
    rb.run("the reclaimer is not copyable or movable",     &tests_reclaimer_is_not_copyable_or_movable);

    // - VI. the DRcuProtected value ---------------------------------------
    rb.module("VI. rcu_protected",
              "the complete value; read / update / modify");
    rb.run("it constructs from an lvalue",                 &tests_protected_constructs_from_an_lvalue);
    rb.run("it constructs from an rvalue",                 &tests_protected_constructs_from_an_rvalue);
    rb.run("update advances the epoch",                    &tests_protected_update_advances_the_epoch);
    rb.run("update retires the old value",                 &tests_protected_update_retires_the_old_value);
    rb.run("modify advances the epoch and retires",        &tests_protected_modify_advances_and_retires);
    rb.run("successive updates accumulate pending",        &tests_protected_updates_accumulate_pending);
    rb.run("rcu_protected is not copyable",                &tests_protected_is_not_copyable);
    rb.run("its type aliases identify the strategy",       &tests_protected_type_aliases_identify_the_strategy);
    rb.run("the read guard moves, and never copies",       &tests_protected_read_guard_moves_but_does_not_copy);
    rb.run("read returns the current value [C++17+]",      &tests_protected_read_returns_the_current_value);
    rb.run("updates are visible to readers [C++17+]",      &tests_protected_updates_are_visible_to_readers);
    rb.run("a modify is visible to readers [C++17+]",      &tests_protected_modify_is_visible_to_readers);

    // - Concurrency -------------------------------------------------------
    rb.module("Concurrency",
              "the protocol under threads: distinct slots, no UAF, and progress");
    rb.run("concurrent registration hands out distinct slots", &tests_registry_concurrent_registration_is_distinct);
    rb.run("concurrent registration grows to fit",         &tests_registry_concurrent_registration_grows_to_fit);
    rb.run("readers never observe reclaimed data",         &tests_concurrent_readers_never_observe_reclaimed_data);
    rb.run("retire and scan make progress under readers",  &tests_concurrent_retire_and_scan_make_progress);

    // - VII. per-thread slots -----------------------------------------------
    rb.module("VII. per-thread slots",
              "a slot per reading thread, nested reads, growth, and overflow");
    rb.run("two readers and a writer run clean",           &tests_threads_two_readers_and_a_writer_run_clean);
    rb.run("a nested read holds the outer value",          &tests_threads_nested_reads_hold_the_outer_value);
    rb.run("more readers than the first chunk",            &tests_threads_more_readers_than_the_first_chunk);
    rb.run("a slot is released when its thread exits",     &tests_threads_a_slot_is_released_when_its_thread_exits);
    rb.run("an overflow read holds back reclamation",      &tests_threads_overflow_reads_hold_back_reclamation);
    rb.run("a read after overflow takes a slot again",     &tests_threads_a_read_after_overflow_takes_a_slot_again);

    return rb.finish();
}
