#define DTEST_SPEC_MODE            // suite exposes its spec provider, not fixtures

// std
#include <string>
// djinterp
#include "passthrough_tests.hpp"       // relative to the tests dir via INCLUDES


int main()
{
    namespace dt = ::djinterp::test;
    namespace tt = ::djinterp::testing;

    dt::DTestOptionSet opts = dt::default_test_options();
    opts.set<dt::DTestOption::document>(dt::test_doc_type::pdf);
    opts.set<dt::DTestOption::output_file>(std::string("passthrough_tests.pdf"));

    return dt::run_module(
        tt::passthrough_spec(),
        "passthrough.hpp unit tests",
        "The passthrough_marker opt-in, the is_passthrough trait, and the "
        "C++20 Passthrough concept.",
        opts);
}
