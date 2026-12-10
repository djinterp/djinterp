# =============================================================================
# djinterp [test] -
# build/cmake/config/testing/djinterp/modules/net/cpp/tls/CMakeLists.txt
#
#  Leaf for TLS's C++ face (modules/net/cpp/tls), at C++98 and C++20
# (cpp_net_tests.cmake):
#    - cpp_net_tls_tests: contexts and sessions over loopback through
#      the OpenSSL engine; without it the run is one test, skipped,
#      saying why.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.11.20
# =============================================================================

include("${CMAKE_CURRENT_LIST_DIR}/../cpp_net_tests.cmake")

set(_tests   "${DJINTERP_TESTS_ROOT}/djinterp/modules/net/cpp")
set(_c_tests "${DJINTERP_TESTS_ROOT}/djinterp/modules/net/c")
set(_net     "${DJINTERP_SRC_ROOT}/djinterp/modules/net/c")

djinterp_cpp_net_program(NAME tls OPENSSL
    SOURCES
        "${_tests}/tls/tls_tests.cpp"
        "${_tests}/tls/tls_tests_main.cpp"
    C
        "${_net}/tls/tls.c"
        "${_net}/tls/tls_openssl.c"
        "${_net}/tcp/tcp.c")
