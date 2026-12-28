# =============================================================================
# djinterp [test] -
# build/cmake/config/testing/djinterp/modules/db/c/neo4j/CMakeLists.txt
#
#   Test leaf for modules/db/c/neo4j's suites, in DTest's C spec form
# (modules/test/c/test_suite.h), each a CTest test with its runner in this
# directory:
#     - c_neo4j_stubs_tests: the layer built without its client
#       (D_CFG_NEO4J=0), every call D_DB_UNSUPPORTED; it links nothing
#       else.
#     - c_neo4j_wire_tests: the layer over scripted servers, in memory and on
#       sockets of this machine. Its limit on a message is lowered, so that a
#       test can pass it. TLS is tested where OpenSSL is found.
#     - c_neo4j_tests: the layer against a Neo4j server, read from the
#       environment (DJINTERP_TEST_NEO4J_URI, _USER and _PASSWORD); without
#       one to reach, its first test fails and says how to name one. It
#       carries the label needs-server: CI's build job leaves it out, and its
#       servers job runs it against Neo4j.
# The layer is its own client, over net's sockets and TLS, and needs no
# driver of Neo4j's. It is C99. neo4j_fuzz_wire.c, a fuzzer's harness, isn't
# part of the leaf.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.24
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/modules/db/c/neo4j")
set(_net_tests "${DJINTERP_TESTS_ROOT}/djinterp/modules/net/c")
set(_c_dir     "${DJINTERP_SRC_ROOT}/djinterp/modules/db/c")
set(_net       "${DJINTERP_SRC_ROOT}/djinterp/modules/net/c")
set(_dtest     "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/test_suite.c")

file(GLOB _layer CONFIGURE_DEPENDS "${_c_dir}/neo4j/neo4j_*.c")
set(_common "${_c_dir}/db_common.c" "${_c_dir}/db_internal.c"
            "${DJINTERP_SRC_ROOT}/djinterp/c/text/float_text.c")

# what the client stands on: net's core, its sockets, and TLS
file(GLOB _url   CONFIGURE_DEPENDS "${_net}/net_url*.c")
file(GLOB _codec CONFIGURE_DEPENDS "${_net}/codec/codec_*.c")
set(_client "${_net}/net_common.c" "${_net}/net_memory.c" ${_url} ${_codec}
            "${_net}/tcp/tcp.c" "${_net}/tls/tls.c" "${_net}/tls/tls_openssl.c")

# the stub build: the layer without its client
djinterp_add_test_executable(c_neo4j_stubs_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/neo4j_stubs_tests_runner.c"
        "${_tests_dir}/neo4j_stubs_tests.c"
        ${_layer} ${_common} "${_dtest}"
    INCLUDES  "${_tests_dir}"
    DEFINES   D_CFG_NEO4J=0)

# the layer over scripted servers
file(GLOB _wire CONFIGURE_DEPENDS "${_tests_dir}/neo4j_wire_tests*.c")

djinterp_add_test_executable(c_neo4j_wire_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/neo4j_wire_tests_runner.c"
        ${_wire}
        "${_net_tests}/net_tests_pki.c"
        ${_layer} ${_common} ${_client} "${_dtest}"
    INCLUDES  "${_tests_dir}"
    DEFINES   D_CFG_NEO4J_MESSAGE_MAX=1048576)

# the layer against a server
djinterp_add_test_executable(c_neo4j_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/neo4j_tests_runner.c"
        "${_tests_dir}/neo4j_tests.c"
        ${_layer} ${_common} ${_client} "${_dtest}"
    INCLUDES  "${_tests_dir}")

# sockets, threads for the wire suite's servers, its certificates' directory,
# and the library TLS runs on
foreach (_suite c_neo4j_wire_tests c_neo4j_tests)
    target_link_libraries(${_suite} PRIVATE djinterp_c_sync djinterp_c_filesys
                                            Threads::Threads)

    if (WIN32)
        target_link_libraries(${_suite} PRIVATE ws2_32)
    endif()

    if (TARGET djinterp::openssl)
        target_link_libraries(${_suite} PRIVATE djinterp::openssl)

        # the engine reads Windows' certificate store (CertOpenSystemStoreW)
        if (WIN32)
            target_link_libraries(${_suite} PRIVATE crypt32)
        endif()
    else()
        # headers CMake didn't find aren't used either, so nothing goes unlinked
        target_compile_definitions(${_suite} PRIVATE
                                   D_CFG_TLS_OPENSSL=0 D_ENV_TLS_HAS_OPENSSL=0)
    endif()
endforeach()

if (NOT TARGET djinterp::openssl)
    message(STATUS "djinterp modules/db/c/neo4j: OpenSSL not found; the layer "
                   "is built without TLS")
endif()

# a server to test against: CI's run on a push leaves the suite out
if (TEST c_neo4j_tests)
    set_property(TEST c_neo4j_tests APPEND PROPERTY LABELS needs-server)
endif()
