/*******************************************************************************
* djinterp [functional]                                 comonad_tests_runner.cpp
*
*   Entry point for the comonad.hpp unit suite.  Assembles the five section
* blocks - each contributed by its own translation unit through the block-
* providers declared in comonad_tests.hpp - into a single DModuleSpec and hands
* it to the framework runner.
*
*   Sections:
*     0 + 1.  protocol & traits ......... comonad_tests_protocol.cpp
*     2.1  extract .................. comonad_tests_extract.cpp
*     2.2  extend ................... comonad_tests_extend.cpp
*     2.3  duplicate ................ comonad_tests_duplicate.cpp
*     3.  instances (Env comonad) .. comonad_tests_instances.cpp
*
*   The results are emitted as a single PDF alongside the live console report.
* Configuration rides the shared module-report option set: document = pdf,
* output_file = the report path, split = whole_run (one document for the run),
* pack = none (written loose, no container).  The option-set value face (set<>)
* is C++20 and PDF rendering rides the C++17 pdf gate; below either tier the run
* degrades to a clean console-only report rather than failing to build.
* run_module returns 0 iff every executed test passed, which becomes the process
* exit status for CI.
*
*
* requires:  C++20
* path:      /build/cmake/config/testing/djinterp/cpp/functional/comonad/comonad_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.07
*                                                            revised: 2026.12.28
*******************************************************************************/
// std
#include <string>  // std::string
// djinterp
#include "comonad_tests.hpp"  // the suite, via INCLUDES (tests dir)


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
    mod.name       = "comonad.hpp";
    mod.descriptor =
        "Comonad protocol + generic operations (extract / extend / duplicate)";

    mod.blocks.push_back(tt::comonad_protocol_block());    // 0 + 1.
    mod.blocks.push_back(tt::comonad_extract_block());     // 2.1
    mod.blocks.push_back(tt::comonad_extend_block());      // 2.2
    mod.blocks.push_back(tt::comonad_duplicate_block());   // 2.3
    mod.blocks.push_back(tt::comonad_instances_block());   // 3.

    // configure the report through the option set: one PDF for the whole run,
    // written loose (the stored path needs no external library).
    dt::DTestOptionSet opts = dt::default_test_options();
    opts.set<dt::DTestOption::document>(dt::test_doc_type::pdf);
    opts.set<dt::DTestOption::output_file>(
        std::string("comonad_tests_report.pdf"));
    opts.set<dt::DTestOption::split>(dt::DTestOutputSplit::whole_run);
    opts.set<dt::DTestOption::pack>(dt::DTestOutputPack::none);

    return dt::run_module(mod,
                          "djinterp comonad<> unit tests",
                          "protocol + extract + extend + duplicate + instances",
                          opts);
}
