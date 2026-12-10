# =============================================================================
# djinterp [test] -
# build/cmake/config/testing/djinterp/modules/net/c/lmtp/CMakeLists.txt
#
#   Test leaf for LMTP (modules/net/c/lmtp), in DTest's C face: two CTest
# tests, each with its runner in this directory.
#     - c_net_lmtp_tests: the client and the server, each over a scripted
#       peer, and both together over loopback TCP and a unix-domain socket.
#       It needs no server, and runs everywhere.
#     - c_net_lmtp_live_tests: the client against a real LMTP server, the
#       one the environment names (lmtp_tests_live.c says how;
#       scripts/ci/lmtp_up.sh starts Dovecot so). It fails without one, so
#       it carries the label needs-server: a run without servers leaves it
#       out (ctest -LE needs-server), and CI's server job runs it.
#   LMTP is the SMTP kernel's dialect, so the kernel's sources build in both.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.11.27
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/modules/net/c")
set(_net       "${DJINTERP_SRC_ROOT}/djinterp/modules/net/c")
set(_dtest     "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/test_suite.c")

# net's core, which every protocol links
file(GLOB _url CONFIGURE_DEPENDS "${_net}/net_url*.c")
set(_core "${_net}/net_common.c" "${_net}/net_memory.c" ${_url})

find_package(Threads REQUIRED)
find_package(OpenSSL QUIET)

file(GLOB _tests CONFIGURE_DEPENDS "${_tests_dir}/lmtp/lmtp_tests*.c")
list(REMOVE_ITEM _tests "${_tests_dir}/lmtp/lmtp_tests_live.c"
                        "${_tests_dir}/lmtp/lmtp_tests_support.c")
file(GLOB _lmtp  CONFIGURE_DEPENDS "${_net}/lmtp/lmtp_*.c")
file(GLOB _smtp  CONFIGURE_DEPENDS "${_net}/smtp/smtp_*.c")
file(GLOB _codec CONFIGURE_DEPENDS "${_net}/codec/codec_*.c")

# what both programs build over: the shared test code, LMTP, the SMTP
# kernel, TLS, TCP and net's core
set(_common
    "${_tests_dir}/lmtp/lmtp_tests_support.c"
    "${_tests_dir}/net_tests_assert.c"
    "${_tests_dir}/net_tests_peer.c"
    ${_lmtp}
    ${_smtp}
    "${_net}/tls/tls.c"
    "${_net}/tls/tls_openssl.c"
    "${_net}/tcp/tcp.c"
    ${_codec}
    "${DJINTERP_SRC_ROOT}/djinterp/c/util/sink_common.c"
    ${_core} "${_dtest}")

djinterp_add_test_executable(c_net_lmtp_tests
    SOURCES   "${CMAKE_CURRENT_SOURCE_DIR}/lmtp_tests_runner.c" ${_tests}
              ${_common}
    INCLUDES  "${_tests_dir}/lmtp")
djinterp_add_test_executable(c_net_lmtp_live_tests
    SOURCES   "${CMAKE_CURRENT_SOURCE_DIR}/lmtp_live_tests_runner.c"
              "${_tests_dir}/lmtp/lmtp_tests_live.c"
              ${_common}
    INCLUDES  "${_tests_dir}/lmtp")
# label the test only where it exists: with BUILD_TESTING off there is none
if (TEST c_net_lmtp_live_tests)
    set_property(TEST c_net_lmtp_live_tests
                 APPEND PROPERTY LABELS needs-server)
endif()

# the loopback's unix-domain socket path, through c/filesys
target_link_libraries(c_net_lmtp_tests PRIVATE djinterp_c_filesys)

foreach(_t c_net_lmtp_tests c_net_lmtp_live_tests)
    target_link_libraries(${_t} PRIVATE djinterp_c_sync Threads::Threads)
    if (OpenSSL_FOUND)
        target_link_libraries(${_t} PRIVATE OpenSSL::SSL OpenSSL::Crypto)
        # the engine reads Windows' certificate store (CertOpenSystemStoreW)
        if (WIN32)
            target_link_libraries(${_t} PRIVATE crypt32)
        endif()
    else()
        # headers CMake didn't find aren't used either, so nothing goes
        # unlinked
        target_compile_definitions(${_t} PRIVATE
                                   D_CFG_TLS_OPENSSL=0 D_ENV_TLS_HAS_OPENSSL=0)
    endif()
    if (WIN32)
        target_link_libraries(${_t} PRIVATE ws2_32)
    endif()
endforeach()
