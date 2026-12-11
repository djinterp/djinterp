# =============================================================================
# djinterp [test] -
# build/cmake/config/testing/djinterp/modules/net/cpp/curl/CMakeLists.txt
#
#  Leaf for the libcurl binding's C++ face (modules/net/cpp/curl), at
# C++98 and C++20 (cpp_net_tests.cmake):
#    - cpp_net_curl_tests: transfers over a loopback HTTP server, and
#      the errors' names and mapping; without libcurl the run is one
#      test, skipped, saying why.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.11.20
# =============================================================================

include("${CMAKE_CURRENT_LIST_DIR}/../cpp_net_tests.cmake")

set(_tests   "${DJINTERP_TESTS_ROOT}/djinterp/modules/net/cpp")
set(_c_tests "${DJINTERP_TESTS_ROOT}/djinterp/modules/net/c")
set(_net     "${DJINTERP_SRC_ROOT}/djinterp/modules/net/c")

djinterp_cpp_net_program(NAME curl CURL
    SOURCES
        "${_tests}/curl/curl_tests.cpp"
        "${_tests}/curl/curl_tests_main.cpp"
    C
        "${_net}/curl/curl.c"
        "${_net}/http/http.c"
        "${_net}/tcp/tcp.c"
    CXX
        # DCaughtException's members, which throw
        "${DJINTERP_SRC_ROOT}/djinterp/modules/net/cpp/curl/curl.cpp")
