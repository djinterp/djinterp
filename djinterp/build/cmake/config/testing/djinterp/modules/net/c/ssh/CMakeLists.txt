# =============================================================================
# djinterp [test] -
# build/cmake/config/testing/djinterp/modules/net/c/ssh/CMakeLists.txt
#
#   Test leaf for net's SSH client (modules/net/c/ssh), in DTest's C face: two
# CTest tests, each with its runner in this directory.
#     - c_net_ssh_tests: sessions and channels over the toy server's scripted
#       peer, and the known_hosts files that judge a host's key. It needs no
#       SSH library; libssh2 is linked where it is found, and its engine is
#       left out where it isn't.
#     - c_net_ssh_live_tests: the client over libssh2 against a real server,
#       the one the environment names (ssh_tests_live.c says how;
#       scripts/ci/sshd_up.sh starts OpenSSH's sshd so). It fails without one,
#       so it carries the label needs-server: a run without servers leaves it
#       out (ctest -LE needs-server), and CI's server job runs it. Without
#       libssh2 there is no client to test, and it isn't built.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.11.20
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/modules/net/c")
set(_net       "${DJINTERP_SRC_ROOT}/djinterp/modules/net/c")
set(_dtest     "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/test_suite.c")

# net's core, which every protocol links
file(GLOB _url CONFIGURE_DEPENDS "${_net}/net_url*.c")
set(_core "${_net}/net_common.c" "${_net}/net_memory.c" ${_url})

find_path(DJINTERP_LIBSSH2_INCLUDE NAMES libssh2.h)
find_library(DJINTERP_LIBSSH2_LIBRARY NAMES ssh2 libssh2)

file(GLOB _tests CONFIGURE_DEPENDS "${_tests_dir}/ssh/ssh_tests*.c")
list(REMOVE_ITEM _tests "${_tests_dir}/ssh/ssh_tests_live.c")
file(GLOB _ssh   CONFIGURE_DEPENDS "${_net}/ssh/ssh_*.c")
file(GLOB _codec CONFIGURE_DEPENDS "${_net}/codec/codec_*.c")

djinterp_add_test_executable(c_net_ssh_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/ssh_tests_runner.c"
        ${_tests}
        "${_tests_dir}/net_tests_assert.c"
        "${_tests_dir}/net_tests_ssh_toy.c"
        ${_ssh}
        ${_codec}
        ${_core} "${_dtest}"
    INCLUDES  "${_tests_dir}/ssh")
if (DJINTERP_LIBSSH2_INCLUDE AND DJINTERP_LIBSSH2_LIBRARY)
    target_include_directories(c_net_ssh_tests PRIVATE
                               "${DJINTERP_LIBSSH2_INCLUDE}")
    target_link_libraries(c_net_ssh_tests PRIVATE
                          "${DJINTERP_LIBSSH2_LIBRARY}")
else()
    # headers CMake didn't find aren't used either, so nothing goes unlinked
    target_compile_definitions(c_net_ssh_tests PRIVATE D_CFG_SSH_LIBSSH2=0)
endif()
# the known_hosts files the tests write, through c/filesys
target_link_libraries(c_net_ssh_tests PRIVATE djinterp_c_filesys)
# Windows: the toy server's sockets are Winsock's, and ssh_key.c's random
# bytes BCryptGenRandom's
if (WIN32)
    target_link_libraries(c_net_ssh_tests PRIVATE ws2_32 bcrypt)
endif()

# the client against a real server
if (DJINTERP_LIBSSH2_INCLUDE AND DJINTERP_LIBSSH2_LIBRARY)
    find_package(Threads REQUIRED)

    djinterp_add_test_executable(c_net_ssh_live_tests
        SOURCES
            "${CMAKE_CURRENT_SOURCE_DIR}/ssh_live_tests_runner.c"
            "${_tests_dir}/ssh/ssh_tests_live.c"
            "${_tests_dir}/net_tests_assert.c"
            ${_ssh}
            "${_net}/tcp/tcp.c"
            ${_codec}
            ${_core} "${_dtest}"
        INCLUDES  "${_tests_dir}/ssh")
    # label the test only where it exists: with BUILD_TESTING off there is none
    if (TEST c_net_ssh_live_tests)
        set_property(TEST c_net_ssh_live_tests
                     APPEND PROPERTY LABELS needs-server)
    endif()

    target_include_directories(c_net_ssh_live_tests PRIVATE
                               "${DJINTERP_LIBSSH2_INCLUDE}")
    target_link_libraries(c_net_ssh_live_tests PRIVATE
                          "${DJINTERP_LIBSSH2_LIBRARY}" djinterp_c_filesys
                          djinterp_c_sync Threads::Threads)
    if (WIN32)
        target_link_libraries(c_net_ssh_live_tests PRIVATE ws2_32 bcrypt)
    endif()
endif()
