# =============================================================================
# djinterp [test] -
# build/cmake/config/testing/djinterp/modules/net/cpp/tcp/CMakeLists.txt
#
#  Leaf for TCP's C++ face (modules/net/cpp/tcp), at C++98 and C++20
# (cpp_net_tests.cmake):
#    - cpp_net_tcp_tests: connections and listeners over loopback.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.11.20
# =============================================================================

include("${CMAKE_CURRENT_LIST_DIR}/../cpp_net_tests.cmake")

set(_tests   "${DJINTERP_TESTS_ROOT}/djinterp/modules/net/cpp")
set(_c_tests "${DJINTERP_TESTS_ROOT}/djinterp/modules/net/c")
set(_net     "${DJINTERP_SRC_ROOT}/djinterp/modules/net/c")

djinterp_cpp_net_program(NAME tcp
    SOURCES
        "${_tests}/tcp/tcp_tests.cpp"
        "${_tests}/tcp/tcp_tests_main.cpp"
    C
        "${_net}/tcp/tcp.c")
