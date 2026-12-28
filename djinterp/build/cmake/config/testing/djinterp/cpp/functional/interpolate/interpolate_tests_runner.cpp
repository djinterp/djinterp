/*******************************************************************************
* djinterp [functional]                             interpolate_tests_runner.cpp
*
*   Entry point for the interpolate.hpp unit suite.  Assembles the thirteen
* section blocks - each contributed by its own translation unit through the
* block-provider declared in interpolate_tests.hpp - into a single DModuleSpec
* and hands it to the framework runner.
*
*   Sections:
*     1.  scan-event vocabulary       (interpolate_tests_piece.cpp)
*     2.1  DBraceScanner               (interpolate_tests_brace.cpp)
*     2.2  DSigilScanner               (interpolate_tests_sigil.cpp)
*     2.3  DReplayScanner             (interpolate_tests_replay.cpp)
*     3.1  resolution + or_else        (interpolate_tests_resolution.cpp)
*     3.  leaf resolvers              (interpolate_tests_resolvers.cpp)
*     3.  chain / when composition    (interpolate_tests_composition.cpp)
*     4.  DInterpStringSink          (interpolate_tests_sink.cpp)
*     5.  the fold engine             (interpolate_tests_engine.cpp)
*     6.  recursive expansion         (interpolate_tests_recursive.cpp)
*     7.  the lazy interpolation      (interpolate_tests_builder.cpp)
*     8.  DPreparedInterpolation      (interpolate_tests_prepared.cpp)
*     9.  concepts (C++20)            (interpolate_tests_concepts.cpp)
*
*   interpolate.hpp requires C++17 (std::string_view backs the piece views) and
* self-suppresses below it; its concepts are C++20-only.  Below a given tier the
* corresponding blocks are emitted empty, so this runner links and reports a
* clean run at any standard level rather than failing to build.  run_module
* returns 0 iff every executed test passed, which becomes the process exit
* status for CI.
*
*   run_module also accepts an optional trailing options argument (the shared
* module-report options surface, e.g. to emit a PDF report); it is omitted here
* so the suite depends only on the default console reporter.
*
*
* requires:  C++20
* path:      /build/cmake/config/testing/djinterp/cpp/functional/interpolate/interpolate_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.07
*                                                            revised: 2026.12.27
*******************************************************************************/
// djinterp
#include "../../../../../../../../tests/djinterp/cpp/functional/interpolate_tests.hpp"  // the suite


/*
main
  The runner: the suite's blocks as a module, handed to run_module.
*/
int
main()
{
    namespace dt = ::djinterp::test;
    namespace tt = ::djinterp::testing;

    dt::DModuleSpec mod;
    mod.name       = "interpolate.hpp";
    mod.descriptor =
        "scan-event vocabulary, the brace / sigil / replay scanners, "
        "resolution and the empty / map / lookup / chain / when resolvers, the "
        "string sink, the interpolate_into fold, recursive expansion, the lazy "
        "interpolation builder, prepared templates, and the C++20 concepts";

    mod.blocks.push_back(tt::piece_block());        // 1.
    mod.blocks.push_back(tt::brace_block());        // 2.1
    mod.blocks.push_back(tt::sigil_block());        // 2.2
    mod.blocks.push_back(tt::replay_block());       // 2.3
    mod.blocks.push_back(tt::resolution_block());   // 3.1
    mod.blocks.push_back(tt::resolvers_block());    // 3.
    mod.blocks.push_back(tt::composition_block());  // 3.
    mod.blocks.push_back(tt::sink_block());         // 4.
    mod.blocks.push_back(tt::engine_block());       // 5.
    mod.blocks.push_back(tt::recursive_block());    // 6.
    mod.blocks.push_back(tt::builder_block());      // 7.
    mod.blocks.push_back(tt::prepared_block());     // 8.
    mod.blocks.push_back(tt::concepts_block());     // 9.
    mod.blocks.push_back(tt::parity_block());       // 10.

    return dt::run_module(
        mod,
        "djinterp interpolate.hpp unit tests",
        "scanners + resolvers + sink + fold + recursion + builder + prepared + concepts");
}
