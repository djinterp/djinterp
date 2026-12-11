# =============================================================================
# djinterp [test] -
# build/cmake/config/testing/djinterp/modules/net/cpp/api/CMakeLists.txt
#
#  Leaf for net's Claude API client (modules/net/cpp/api), at C++98 and
# C++20 (cpp_net_tests.cmake):
#    - cpp_net_claude_tests: requests and replies over a loopback HTTP
#      server, through libcurl; without libcurl the run is one test,
#      skipped, saying why.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.11.20
# =============================================================================

include("${CMAKE_CURRENT_LIST_DIR}/../cpp_net_tests.cmake")

set(_tests   "${DJINTERP_TESTS_ROOT}/djinterp/modules/net/cpp")
set(_c_tests "${DJINTERP_TESTS_ROOT}/djinterp/modules/net/c")
set(_net     "${DJINTERP_SRC_ROOT}/djinterp/modules/net/c")

djinterp_cpp_net_program(NAME claude CURL
    SOURCES
        "${_tests}/api/claude_tests.cpp"
        "${_tests}/api/claude_tests_main.cpp"
    C
        "${_net}/curl/curl.c"
        "${_net}/http/http.c"
        "${_net}/tcp/tcp.c"
    CXX
        # DCaughtException's members, which throw
        "${DJINTERP_SRC_ROOT}/djinterp/modules/net/cpp/curl/curl.cpp")
