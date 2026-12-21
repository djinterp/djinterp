/*******************************************************************************
* djinterp [event]                              event_registry_tests_compile.cpp
*
*   Section III (compile) - the staging operation that evaluates a registry's
* static effective word for one event into a single DFusedStep.  Covers an
* empty registry (a zero-size step that folds to pass); a populated registry
* (the step's size equals the number of enabled handlers and folding it
* reproduces the dispatch order and outcome); the compile-time mask (disabled
* handlers are excluded from the snapshot); and snapshot independence - a
* DFusedStep captured by compile() is unaffected by later registry edits, since
* its binding time is compile, not delivery.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/event/event_registry_tests_compile.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.29
*                                                            revised: 2026.12.21
*******************************************************************************/

// djinterp
#include "event_registry_tests.hpp"  // corresponding header


NS_DJINTERP
NS_TESTING

// tests_compile_empty
bool tests_compile_empty()
{
    bool ok = true;

    // compiling an event with no handlers yields a zero-size step that passes.
    DEventRegistry reg;
    DFusedStep<DEvInt> fs = reg.compile<DEvInt>();

    ok = D_ER_CHECK(fs.size() == 0u) && ok;
    ok = D_ER_CHECK(fs(0) == DVerdict::pass) && ok;

    return ok;
}

// tests_compile_size_and_fold
bool tests_compile_size_and_fold()
{
    bool ok = true;

    // three enabled handlers compile into a size-three step that folds them in
    // order; with all passing the outcome is pass.
    DEventRegistry reg;
    std::vector<int> log;
    reg.bind<DEvInt>(DUnaryRec{&log, 1, DVerdict::pass});
    reg.bind<DEvInt>(DUnaryRec{&log, 2, DVerdict::pass});
    reg.bind<DEvInt>(DUnaryRec{&log, 3, DVerdict::pass});

    DFusedStep<DEvInt> fs = reg.compile<DEvInt>();
    ok = D_ER_CHECK(fs.size() == 3u) && ok;

    log.clear();
    DVerdict v = fs(0);
    ok = D_ER_CHECK(v == DVerdict::pass) && ok;
    ok = D_ER_CHECK(log.size() == 3u) && ok;
    // the order, only where all three ran, so the log is not read past its end.
    if (log.size() == 3u)
    {
        ok = D_ER_CHECK(log[0] == 1 && log[1] == 2 && log[2] == 3) && ok;
    }

    // a consuming letter short-circuits the fused fold too.
    DEventRegistry reg2;
    std::vector<int> log2;
    reg2.bind<DEvInt>(DUnaryRec{&log2, 1, DVerdict::consume});
    reg2.bind<DEvInt>(DUnaryRec{&log2, 2, DVerdict::pass});
    DFusedStep<DEvInt> fs2 = reg2.compile<DEvInt>();
    DVerdict v2 = fs2(0);
    ok = D_ER_CHECK(v2 == DVerdict::consume) && ok;
    ok = D_ER_CHECK(log2.size() == 1u && log2[0] == 1) && ok;

    return ok;
}

// tests_compile_masks_disabled
bool tests_compile_masks_disabled()
{
    bool ok = true;

    // the compile-time mask drops disabled handlers from the snapshot: only
    // the two enabled letters (1 and 3) are fused.
    DEventRegistry reg;
    std::vector<int> log;
    reg.bind<DEvInt>(DUnaryRec{&log, 1, DVerdict::pass});
    DHandlerId b = reg.bind<DEvInt>(DUnaryRec{&log, 2, DVerdict::pass});
    reg.bind<DEvInt>(DUnaryRec{&log, 3, DVerdict::pass});
    reg.disable(b);

    DFusedStep<DEvInt> fs = reg.compile<DEvInt>();
    ok = D_ER_CHECK(fs.size() == 2u) && ok;

    log.clear();
    fs(0);
    ok = D_ER_CHECK(log.size() == 2u) && ok;
    // the order, only where both ran, so the log is not read past its end.
    if (log.size() == 2u)
    {
        ok = D_ER_CHECK(log[0] == 1 && log[1] == 3) && ok;
    }

    return ok;
}

// tests_compile_snapshot_independent
bool tests_compile_snapshot_independent()
{
    bool ok = true;

    // a DFusedStep holds its own snapshot of the word; edits to the registry
    // after compile() do not change it.
    DEventRegistry reg;
    std::vector<int> log;
    reg.bind<DEvInt>(DUnaryRec{&log, 1, DVerdict::pass});
    reg.bind<DEvInt>(DUnaryRec{&log, 2, DVerdict::pass});

    DFusedStep<DEvInt> fs = reg.compile<DEvInt>();
    ok = D_ER_CHECK(fs.size() == 2u) && ok;

    // wipe the registry entirely after compiling.
    reg.clear();
    ok = D_ER_CHECK(reg.handler_count() == 0u) && ok;

    // the fused step is unaffected: same size, still folds the original word.
    ok = D_ER_CHECK(fs.size() == 2u) && ok;
    log.clear();
    DVerdict v = fs(0);
    ok = D_ER_CHECK(v == DVerdict::pass) && ok;
    ok = D_ER_CHECK(log.size() == 2u && log[0] == 1 && log[1] == 2) && ok;

    return ok;
}

NS_END  // testing
NS_END  // djinterp
