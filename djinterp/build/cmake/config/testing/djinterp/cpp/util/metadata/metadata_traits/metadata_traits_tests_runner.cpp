/*******************************************************************************
* djinterp [utility]                            metadata_traits_tests_runner.cpp
*
*   The thin runner for the metadata protocol traits.  It defines
* DTEST_SPEC_MODE so the suite header presents its spec provider rather than
* its fixtures, chooses the output options, and hands the spec to
* run_module.  No per-test logic and no formatting live here: change the
* document option to alter the output face, and test_defaults.hpp to alter
* the format itself.
*
*
* requires:  C++20
* path:      /build/cmake/config/testing/djinterp/cpp/util/metadata/metadata_traits/metadata_traits_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.29
*                                                            revised: 2026.12.23
*******************************************************************************/

#define DTEST_SPEC_MODE

// std
#include <string>  // std::string
// djinterp
#include "metadata_traits_tests.hpp"  // the suite's spec


/*
main
  The runner: the suite's spec, run with its report's options.
*/
int
main()
{
    namespace dt = ::djinterp::test;
    namespace tt = ::djinterp::testing;

    dt::DTestOptionSet opts = dt::default_test_options();

    opts.set<dt::DTestOption::document>(dt::test_doc_type::pdf);
    opts.set<dt::DTestOption::output_file>(
        std::string("metadata_traits_tests.pdf"));

    return dt::run_module(
        tt::metadata_traits_spec(),
        "metadata_traits.hpp unit tests",
        "Structural detection of three canonical metadata names across "
        "three member shapes, and the aliases that extract them.",
        opts);
}
