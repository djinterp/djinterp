/*******************************************************************************
* djinterp [parse]                                        parse_tests_runner.cpp
*
*   Entry point for the parse.hpp unit suite. The suite header, in its spec
* face, gives the module's tree through parse_spec(); run_module runs it and
* writes the run's one PDF report.
*
*
* requires:  C++20
* path:      /build/cmake/config/testing/djinterp/modules/parse/cpp/parse/parse_tests_runner.cpp
* link(s):   ch-parsing.tex
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.23
*                                                            revised: 2026.12.30
*******************************************************************************/

// the suite's spec face: its tree, and not its fixtures
#define DTEST_SPEC_MODE

// std
#include <string>  // std::string
// djinterp
#include "parse_tests.hpp"  // parse_spec, DTest's options and run_module


int main()
{
    namespace dt = ::djinterp::test;
    namespace tt = ::djinterp::testing;

    dt::DTestOptionSet opts = dt::default_test_options();
    opts.set<dt::DTestOption::document>(dt::test_doc_type::pdf);
    opts.set<dt::DTestOption::output_file>(std::string("parse_tests.pdf"));

    return dt::run_module(
        tt::parse_spec(),
        "parse.hpp unit tests",
        "Parsing subframework primitives: the parseable / parse_traits "
        "minor-major mapping, the parse_status code space, the value-"
        "semantic parse_error, the parse_result<T> refinement of "
        "result<T, parse_error>, and the parse_state<E> surface stream.",
        opts);
}
