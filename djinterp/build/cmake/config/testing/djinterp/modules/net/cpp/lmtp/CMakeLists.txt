# =============================================================================
# djinterp [test] -
# build/cmake/config/testing/djinterp/modules/net/cpp/lmtp/CMakeLists.txt
#
#  Leaf for LMTP's C++ facade (modules/net/cpp/lmtp), at C++98 and C++20
# (cpp_net_tests.cmake):
#    - cpp_net_lmtp_tests: the facade's client and server over loopback TCP
#      and a unix-domain socket, and a scripted server that hangs up. It
#      needs no server, and runs everywhere.
#    - cpp_net_lmtp_live_tests: the facade against a real LMTP server, the
#      one the environment names (scripts/ci/lmtp_up.sh starts Dovecot so).
#      It fails without one, so it carries the label needs-server: a run
#      without servers leaves it out, and CI's server job runs it.
#  The facade holds the SMTP face to LMTP's dialect, so smtp.cpp and the
# kernel build in both.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.11.27
# =============================================================================

include("${CMAKE_CURRENT_LIST_DIR}/../cpp_net_tests.cmake")

set(_tests "${DJINTERP_TESTS_ROOT}/djinterp/modules/net/cpp")
set(_net   "${DJINTERP_SRC_ROOT}/djinterp/modules/net/c")
set(_cpp   "${DJINTERP_SRC_ROOT}/djinterp/modules/net/cpp")

file(GLOB _smtp CONFIGURE_DEPENDS "${_net}/smtp/smtp_*.c")

set(_c   ${_smtp} "${_net}/tls/tls.c" "${_net}/tls/tls_openssl.c"
          "${_net}/tcp/tcp.c")
set(_cxx "${_cpp}/smtp/smtp.cpp" "${_cpp}/lmtp/lmtp.cpp")

djinterp_cpp_net_program(NAME lmtp OPENSSL
    SOURCES
        "${_tests}/lmtp/lmtp_tests.cpp"
        "${_tests}/lmtp/lmtp_tests_main.cpp"
    C   ${_c}
    CXX ${_cxx}
    # the unix-domain socket's path, and its check, through c/filesys
    LIBRARIES djinterp_c_filesys)
djinterp_cpp_net_program(NAME lmtp_live OPENSSL
    SOURCES
        "${_tests}/lmtp/lmtp_live_tests.cpp"
        "${_tests}/lmtp/lmtp_live_tests_main.cpp"
    C   ${_c}
    CXX ${_cxx})
# label each test only where it exists: on Windows the programs are not
# built, and with BUILD_TESTING off no test is made
foreach(_level 98 20)
    if (TEST cpp_net_lmtp_live_tests_cxx${_level})
        set_property(TEST cpp_net_lmtp_live_tests_cxx${_level}
                     APPEND PROPERTY LABELS needs-server)
    endif()
endforeach()
