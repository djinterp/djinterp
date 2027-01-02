# =============================================================================
# djinterp [test] -
# build/cmake/config/testing/djinterp/modules/net/cpp/fuzz/CMakeLists.txt
#
#  Leaf for net's fuzz harnesses in C++, each at C++98 and C++20
# (cpp_net_tests.cmake), run as tests by net_fuzz_replay.c, as those in C are
# (modules/net/c/fuzz):
#    - cpp_net_fuzz_server_tests: server.hpp's reading of requests;
#    - cpp_net_fuzz_claude_tests: the Claude API client's reading of answers.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2027.01.01
# =============================================================================

include("${CMAKE_CURRENT_LIST_DIR}/../cpp_net_tests.cmake")

set(_tests   "${DJINTERP_TESTS_ROOT}/djinterp/modules/net/cpp")
set(_c_tests "${DJINTERP_TESTS_ROOT}/djinterp/modules/net/c")
set(_net     "${DJINTERP_SRC_ROOT}/djinterp/modules/net/c")
set(_replay  "${_c_tests}/net_fuzz.c" "${_c_tests}/net_fuzz_replay.c")

djinterp_cpp_net_program(NAME fuzz_server
    SOURCES
        "${_tests}/server_fuzz.cpp"
    C
        ${_replay}
        "${_net}/http/http.c"
        "${_net}/tcp/tcp.c")

djinterp_cpp_net_program(NAME fuzz_claude CURL
    SOURCES
        "${_tests}/api/claude_fuzz.cpp"
    C
        ${_replay}
        "${_net}/curl/curl.c"
        "${_net}/http/http.c"
        "${_net}/tcp/tcp.c"
    CXX
        # DCaughtException's members, which throw
        "${DJINTERP_SRC_ROOT}/djinterp/modules/net/cpp/curl/curl.cpp")
