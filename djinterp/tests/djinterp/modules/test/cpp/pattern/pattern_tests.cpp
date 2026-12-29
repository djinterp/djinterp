/*******************************************************************************
* djinterp [test]                                              pattern_tests.cpp
*
* The C++ face's patterns (test_pattern.hpp): matches_patterns met by a
* string and a C string, its patterns given and in a file, with options; a
* failure's description, its result, a file that cannot be read; and the
* check as a run records it, by a sink: the value beside the description.
* Registered tests, run by djinterp_c_test_main's main.
*
*
* requires:  C++17
* path:      /tests/djinterp/modules/test/cpp/pattern/pattern_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.28
*******************************************************************************/
#define D_TEST_MODULE pattern_cpp
// std
#include <cstring>  // std::memset
#include <fstream>  // std::ofstream
#include <string>   // std::string
// djinterp
#include "djinterp/modules/test/c/test_suite.h"       // D_TEST
#include "djinterp/modules/test/cpp/test_pattern.hpp"  // under test


namespace
{

// the router's report the tests match
const char* const dj_tests_pattern_out = "ports: 3\n"
                                         "eth0 up\n"
                                         "eth1 down\n"
                                         "eth2 up\n";

// DTestsPatternSeen
//   struct: what the sink was given of a check.
struct DTestsPatternSeen
{
    int         calls  = 0;
    bool        result = false;
    std::string text;
    std::string left;
    std::string right;
};

// a check, as the sink takes one with its values
void
d_internal_tests_pattern_values(
    void*                              _context,
    bool                               _result,
    const char*                        _text,
    const struct dj_test_check_values* _values,
    const char*                        _file,
    int                                _line
)
{
    DTestsPatternSeen* const seen = static_cast<DTestsPatternSeen*>(_context);

    (void)_file;
    (void)_line;
    seen->calls++;
    seen->result = _result;
    seen->text   = (_text != nullptr) ? _text : "";

    // the values, each side as shown
    if (_values != nullptr)
    {
        seen->left  = (_values->left != nullptr) ? _values->left : "";
        seen->right = (_values->right != nullptr) ? _values->right : "";
    }

    return;
}

}  // namespace

using ::djinterp::test::matches_patterns;
using ::djinterp::test::matches_patterns_in;

D_TEST(matcher, met, "a string meeting its patterns, given and in a file")
{
    const std::string out(dj_tests_pattern_out);

    D_TEST_EXPECT_MATCH(out,
                        matches_patterns("CHECK: ports: [[N:[0-9]+]]\n"
                                         "CHECK-NEXT: eth0 up\n"
                                         "CHECK-NOT: down\n"
                                         "CHECK: eth1"));
    D_TEST_EXPECT_MATCH(dj_tests_pattern_out,
                        matches_patterns("CHECK-DAG: eth2\n"
                                         "CHECK-DAG: eth0"));

    // the patterns in a file, read as the string is matched
    const char* const dir = d_test_temp_dir();

    D_TEST_REQUIRE(dir != nullptr);

    const std::string path = std::string(dir) + "/out.chk";

    {
        std::ofstream file(path.c_str(),
                           std::ios::out | std::ios::binary);

        file << "CHECK: eth1 down\nCHECK-NEXT: eth2 up\n";
    }

    D_TEST_EXPECT_MATCH(out,
                        matches_patterns_in(path));

    // a check's options: another prefix
    dj_test_pattern_options options;

    d_test_pattern_options_init(&options);
    options.prefix = "EXPECT";
    D_TEST_EXPECT_MATCH(out,
                        matches_patterns("CHECK: nothing\nEXPECT: eth0",
                                         options));

    return true;
}

D_TEST(matcher, failed, "a failure's description, its result, its record")
{
    const auto next = matches_patterns("CHECK: eth0\nCHECK-NEXT: eth2");

    D_TEST_EXPECT(!next.matches(std::string(dj_tests_pattern_out)));
    D_TEST_EXPECT(next.result().kind == D_TEST_PATTERN_NEXT);
    D_TEST_EXPECT(next.result().found_line == 4u);
    D_TEST_EXPECT(next.describe() ==
                  "meets its patterns (CHECK-NEXT, line 2 of the patterns, "
                  "matches line 4 of the text, not the next line, 3)");

    // a file that cannot be read
    const auto missing = matches_patterns_in("/nonexistent/none.chk");

    D_TEST_EXPECT(!missing.matches("eth0"));
    D_TEST_EXPECT(missing.result().outcome == D_TEST_PATTERN_NO_TEXT);
    D_TEST_EXPECT(missing.describe().find("could not be read") !=
                  std::string::npos);

    // the check as the run records it: the value beside the description
    DTestsPatternSeen         seen;
    struct dj_test_check_sink sink;

    std::memset(&sink,
                0,
                sizeof(sink));
    sink.check_values = &d_internal_tests_pattern_values;
    sink.context      = &seen;

    const struct dj_test_check_sink* const was =
        d_test_suite_set_check_sink(&sink);
    const std::string out("ports: 3\n");
    const bool        held = D_TEST_CHECK_MATCH(
                                 nullptr,
                                 out,
                                 matches_patterns("CHECK: ports: 4"));

    (void)d_test_suite_set_check_sink(was);
    D_TEST_EXPECT(!held);
    D_TEST_EXPECT(seen.calls == 1);
    D_TEST_EXPECT(!seen.result);
    D_TEST_EXPECT(seen.text.find("out meets its patterns (CHECK, line 1 of "
                                 "the patterns, matches nothing in the text "
                                 "from line 1 on)") == 0u);
    D_TEST_EXPECT(seen.left.find("ports: 3") != std::string::npos);

    return true;
}
