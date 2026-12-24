/*******************************************************************************
* djinterp [event]                                    event_tests_all_runner.cpp
*
*   Aggregate runner for the entire event subsystem.  Each suite header now
* carries its own DModuleSpec provider (spec mode); this file includes all
* five with DTEST_SPEC_MODE defined - which drops every suite's fixtures, so
* the otherwise-colliding fixture names (DEvPlain, summing) never meet -
* collects the five specs, and hands them to run_suite.  run_suite lowers all
* five into one six-kind test_suite tree and drives a single console report;
* the document side is configured by the DTestOptionSet below.
*
*   OUTPUT VIA TEST_OPTIONS - PER-MODULE PDFs, BUNDLED INTO A .zip:
*   Every knob rides one option set (test_options.hpp):
*     document       -> pdf                 emit PDF (not the txt default)
*     split          -> per_module          one PDF per suite (5 documents)
*     pack           -> archive             bundle those documents...
*     archive_format -> zip                 ...into a single .zip container
*     output_file    -> "event_tests.zip"   the container's path
*   With split == per_module, the five report modules (event_common,
* event_handler, DEventTable, DEventRegistry, DEventDispatcher) each render to
* their own PDF; pack == archive then collects all five - named
* event_common.pdf ... DEventDispatcher.pdf inside the archive - into
* event_tests.zip.  (For five LOOSE PDFs instead, drop the pack / archive_format
* lines; for one combined PDF, drop the split line too.)
*
*   WHY zip AND NOT 7z:
*   A .7z can only be written through a 7z-capable library (libarchive, the LZMA
* SDK, or bit7z); with none present, format_is_writable<sevenzip> is false and
* NOTHING is written - the run stays console-only and reports "(report document
* was not written)".  The `zip` format, by contrast, has a self-contained
* STORED (uncompressed) fallback writer (test_zip_store.hpp) that needs no
* third-party library, so the bundle is always produced.  The result is a fully
* standard .zip - it opens by double-click in Windows Explorer and with 7-Zip.
* To emit an actual .7z, make a 7z-capable library visible to the build (so
* env_archive.h's D_ENV_ARCHIVE_CAN_WRITE_7Z becomes true) and switch
* archive_format back to sevenzip / output_file to "event_tests.7z" - no other
* change is needed.
*
*   PACKAGING IS OPT-IN in the report builder, so this runner defines
* D_TEST_REPORT_ENABLE_ARCHIVE (below, before the includes) to compile the
* archive path in.  That confines the archive-facade dependency (and the stored
* fallback) to this aggregate runner; the per-suite runners, which emit a
* single PDF each, do not define it and pay nothing for it.
*
*   FINDING THE FILE:
*   output_file is a RELATIVE name, so the .zip lands in the process's current
* working directory - under Visual Studio that is the Debugging "Working
* Directory" ($(ProjectDir) by default), NOT the folder holding the .exe.  Set
* output_file to an absolute path (e.g. "D:\\testing\\event_tests.zip") to pin
* it, or watch the console for the "wrote report: ..." line, which names what
* was written.
*
*   All of the machinery lives in the headers: each suite's spec beside its
* tests, the tree + report projection in test_defaults.hpp, the archive
* bundling in test_report_runner.hpp, the stored fallback in test_zip_store.hpp.
* This file is only the union and the entry point.  To run one suite alone, use
* that suite's own runner.
*
*
* requires:  C++20
* path:      /build/cmake/config/testing/djinterp/cpp/event/event_tests_all/event_tests_all_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.01
*                                                            revised: 2026.12.22
*******************************************************************************/

#define DTEST_SPEC_MODE               // the suite headers' provider faces
#define D_TEST_REPORT_ENABLE_ARCHIVE  // the report builder's archive path

// std
#include <string>  // std::string
#include <vector>  // std::vector
// djinterp
#include "event_common_tests.hpp"      // event_common_spec
#include "event_handler_tests.hpp"     // event_handler_spec
#include "event_table_tests.hpp"       // event_table_spec
#include "event_registry_tests.hpp"    // event_registry_spec
#include "event_dispatcher_tests.hpp"  // event_dispatcher_spec


int main()
{
    namespace dt = ::djinterp::test;
    namespace tt = ::djinterp::testing;

    std::vector<dt::DModuleSpec> specs;
    specs.push_back(tt::event_common_spec());
    specs.push_back(tt::event_handler_spec());
    specs.push_back(tt::event_table_spec());
    specs.push_back(tt::event_registry_spec());
    specs.push_back(tt::event_dispatcher_spec());

    // configure the report through the option set: one PDF per suite, all five
    // bundled into a single .zip (stored fallback needs no external library).
    dt::DTestOptionSet opts = dt::default_test_options();
    opts.set<dt::DTestOption::document>(dt::test_doc_type::pdf);
    opts.set<dt::DTestOption::split>(dt::DTestOutputSplit::per_module);
    opts.set<dt::DTestOption::pack>(dt::DTestOutputPack::archive);
    opts.set<dt::DTestOption::archive_format>(dt::DTestArchiveFormat::zip);
    opts.set<dt::DTestOption::output_file>(std::string("event_tests.zip"));

    return dt::run_suite(
        "djinterp event subsystem",
        "Unit tests across event_common, event_handler, event_table, "
        "event_registry, and event_dispatcher.",
        specs,
        "djinterp event subsystem unit tests",  // the report's title
        opts);                                  // 5 PDFs, in event_tests.zip
}
