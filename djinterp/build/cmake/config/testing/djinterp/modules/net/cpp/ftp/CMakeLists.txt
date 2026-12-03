# =============================================================================
# djinterp [test] -
# build/cmake/config/testing/djinterp/modules/net/cpp/ftp/CMakeLists.txt
#
#  Leaf for the FTP and FTPS clients' C++ faces (modules/net/cpp/ftp and
# ftps), at C++98 and C++20 (cpp_net_tests.cmake):
#    - cpp_net_ftp_tests: ftp::client and ftps::client against the
#      threaded server of ftps_tests_support.c, the toy engine securing
#      both ends.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.11.20
# =============================================================================

include("${CMAKE_CURRENT_LIST_DIR}/../cpp_net_tests.cmake")

set(_tests   "${DJINTERP_TESTS_ROOT}/djinterp/modules/net/cpp")
set(_c_tests "${DJINTERP_TESTS_ROOT}/djinterp/modules/net/c")
set(_net     "${DJINTERP_SRC_ROOT}/djinterp/modules/net/c")

file(GLOB _ftp  CONFIGURE_DEPENDS "${_net}/ftp/ftp_*.c")

djinterp_cpp_net_program(NAME ftp OPENSSL
    SOURCES
        "${_tests}/ftp/ftp_client_tests.cpp"
    C
        ${_ftp}
        "${_net}/ftps/ftps.c"
        "${_net}/tls/tls.c"
        "${_net}/tls/tls_openssl.c"
        "${_net}/tcp/tcp.c"
        "${_c_tests}/ftps/ftps_tests_support.c")
