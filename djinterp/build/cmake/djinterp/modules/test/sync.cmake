# =============================================================================
# djinterp - build/cmake/djinterp/modules/test/sync.cmake
#
#   test.sync: DTest's concurrency checks: threads under test, races,
# deadlocks, invariants under contention, stress and the thread-safe
# containers' contracts.
# =============================================================================
djinterp_module(test.sync
    PARENT  test
    TIER    stable)
