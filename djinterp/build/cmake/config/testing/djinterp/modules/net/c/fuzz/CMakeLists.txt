# =============================================================================
# djinterp [test] -
# build/cmake/config/testing/djinterp/modules/net/c/fuzz/CMakeLists.txt
#
#   Leaf for net's fuzz harnesses in C (tests/djinterp/modules/net/c's
# *_fuzz*.c), each a CTest test, c_net_fuzz_NAME: the harness with
# net_fuzz_replay.c, which runs its seeds and the same changed copies of them
# every time. A test aborts at the first input that a reader goes wrong over.
#   Configured with -DDJINTERP_NET_FUZZERS=ON and Clang, the leaf also builds
# c_net_fuzz_NAME_fuzzer of each, with libFuzzer and the sanitizers, and adds
# no test for it: a fuzzer runs for as long as it is given.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2027.01.01
# =============================================================================

option(DJINTERP_NET_FUZZERS
       "Build net's fuzz harnesses as libFuzzer's programs too" OFF)

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/modules/net/c")
set(_net       "${DJINTERP_SRC_ROOT}/djinterp/modules/net/c")

# net's core, which every protocol links
file(GLOB _url   CONFIGURE_DEPENDS "${_net}/net_url*.c")
file(GLOB _codec CONFIGURE_DEPENDS "${_net}/codec/codec_*.c")
set(_core "${_net}/net_common.c" "${_net}/net_memory.c" ${_url} ${_codec}
          "${DJINTERP_SRC_ROOT}/djinterp/c/util/sink_common.c")

# djinterp_net_fuzz(NAME <name> HARNESS <file> [C <sources...>])
function(djinterp_net_fuzz)
    cmake_parse_arguments(_p "" "NAME;HARNESS" "C" ${ARGN})

    set(_common "${_tests_dir}/${_p_HARNESS}" "${_tests_dir}/net_fuzz.c"
                ${_p_C} ${_core})
    set(_targets c_net_fuzz_${_p_NAME})
    djinterp_add_test_executable(c_net_fuzz_${_p_NAME}
        SOURCES "${_tests_dir}/net_fuzz_replay.c" ${_common})

    if (DJINTERP_NET_FUZZERS AND CMAKE_C_COMPILER_ID MATCHES "Clang")
        list(APPEND _targets c_net_fuzz_${_p_NAME}_fuzzer)
        djinterp_add_executable(c_net_fuzz_${_p_NAME}_fuzzer
            SOURCES ${_common})
        target_compile_options(c_net_fuzz_${_p_NAME}_fuzzer PRIVATE
                               -fsanitize=fuzzer,address,undefined)
        target_link_options(c_net_fuzz_${_p_NAME}_fuzzer PRIVATE
                            -fsanitize=fuzzer,address,undefined)
    endif()

    # the harnesses open no socket, whatever they link
    foreach(_target IN LISTS _targets)
        target_compile_definitions(${_target} PRIVATE D_CFG_SSH_LIBSSH2=0)
        target_link_libraries(${_target} PRIVATE djinterp_c_filesys)
        if (WIN32)
            target_link_libraries(${_target} PRIVATE ws2_32 bcrypt)
        endif()
    endforeach()
endfunction()

file(GLOB _ftp  CONFIGURE_DEPENDS "${_net}/ftp/ftp_*.c")
file(GLOB _ssh  CONFIGURE_DEPENDS "${_net}/ssh/ssh_*.c")
file(GLOB _sftp CONFIGURE_DEPENDS "${_net}/sftp/sftp_*.c")
file(GLOB _smtp CONFIGURE_DEPENDS "${_net}/smtp/smtp_*.c")
file(GLOB _lmtp CONFIGURE_DEPENDS "${_net}/lmtp/lmtp_*.c")
set(_mail ${_smtp} ${_lmtp} "${_net}/tls/tls.c" "${_net}/tcp/tcp.c")

# what a protocol says in words
djinterp_net_fuzz(NAME url   HARNESS "net_fuzz_url.c")
djinterp_net_fuzz(NAME codec HARNESS "codec/codec_fuzz.c")
djinterp_net_fuzz(NAME http1 HARNESS "http/http_fuzz_http1.c"
    C "${_net}/http/http.c" "${_net}/http/http1.c")
djinterp_net_fuzz(NAME ftp   HARNESS "ftp/ftp_fuzz_text.c"
    C ${_ftp} "${_net}/tcp/tcp.c")
djinterp_net_fuzz(NAME imap  HARNESS "imap/imap_fuzz_text.c"
    C "${_net}/imap/imap.c")
djinterp_net_fuzz(NAME pop   HARNESS "pop/pop_fuzz_read.c"
    C "${_net}/pop/pop.c")
djinterp_net_fuzz(NAME smtp  HARNESS "smtp/smtp_fuzz_text.c" C ${_mail})
djinterp_net_fuzz(NAME ssh   HARNESS "ssh/ssh_fuzz_wire.c" C ${_ssh})
djinterp_net_fuzz(NAME sftp  HARNESS "sftp/sftp_fuzz_packet.c"
    C ${_sftp} ${_ssh})
djinterp_net_fuzz(NAME tls   HARNESS "tls/tls_fuzz_text.c"
    C "${_net}/tls/tls.c")

# a whole client or server, over what its other end says; the FTP client's
# harness stands in for TCP, so tcp.c is not linked there
djinterp_net_fuzz(NAME ftp_client  HARNESS "ftp/ftp_fuzz_client.c" C ${_ftp})
djinterp_net_fuzz(NAME sftp_client HARNESS "sftp/sftp_fuzz_client.c"
    C ${_sftp} ${_ssh})
djinterp_net_fuzz(NAME smtp_client HARNESS "smtp/smtp_fuzz_client.c"
    C ${_mail})
djinterp_net_fuzz(NAME smtp_server HARNESS "smtp/smtp_fuzz_server.c"
    C ${_mail})
