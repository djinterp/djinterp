# =============================================================================
# djinterp/modules/db/cpp/neo4j
#
#   The Neo4j layer's C++ face, neo4j_face.hpp, in two suites, DTest's C face
# compiled as C++:
#     - neo4j_face_tests: the face over scripted servers in memory, each member
#       held to its C function; it needs no server
#     - neo4j_face_live_tests: the face against a Neo4j server, read from the
#       environment (DJINTERP_TEST_NEO4J_URI, _USER, _PASSWORD); without one its
#       first test fails, so the suite is labelled needs-server
#   And core/db's connection and table over it, neo4j.hpp and neo4j_table.hpp,
# in three, DTest's C++ face:
#     - neo4j_connection_tests and neo4j_table_tests, over scripted servers
#     - neo4j_core_live_tests: both against a server, labelled as the face's is
#   The layer is a client of djinterp's own, so what it stands on, net's sockets
# and TLS, is compiled in with it, as modules/db/c/neo4j's leaf does. The face
# is C++98 and core/db C++17; the build compiles them at its own standard, and
# scripts/ci/check_db_neo4j.sh at every one. neo4j_face_misuse.cpp, which must
# not compile, isn't part of the leaf.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.25
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/modules/db/cpp/neo4j")
set(_wire_dir  "${DJINTERP_TESTS_ROOT}/djinterp/modules/db/c/neo4j")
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

# the face over scripted servers
file(GLOB _face CONFIGURE_DEPENDS "${_tests_dir}/neo4j_face_tests_*.cpp")

djinterp_add_test_executable(neo4j_face_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/neo4j_face_tests_runner.cpp"
        ${_face}
        "${_wire_dir}/neo4j_wire_tests_support.c"
        ${_layer} ${_common} ${_client} "${_dtest}")

# the face against a server
djinterp_add_test_executable(neo4j_face_live_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/neo4j_face_live_tests_runner.cpp"
        "${_tests_dir}/neo4j_face_live_tests.cpp"
        ${_layer} ${_common} ${_client} "${_dtest}")

# core/db: its connections and statements, and Neo4j's over the layer
set(_cpp_dir "${DJINTERP_SRC_ROOT}/djinterp/modules/db/cpp")
set(_core    "${_cpp_dir}/database.cpp" "${_cpp_dir}/database_statement.cpp"
             "${_cpp_dir}/neo4j/neo4j.cpp")

# the connection, and the table, over scripted servers
foreach (_suite neo4j_connection_tests neo4j_table_tests)
    file(GLOB _sections CONFIGURE_DEPENDS "${_tests_dir}/${_suite}_*.cpp")

    djinterp_add_test_executable(${_suite}
        SOURCES
            "${CMAKE_CURRENT_SOURCE_DIR}/${_suite}_runner.cpp"
            ${_sections}
            "${_wire_dir}/neo4j_wire_tests_support.c"
            ${_core} ${_layer} ${_common} ${_client} "${_dtest}")
endforeach()

# both against a server; the checks they share are the scripted server's too
djinterp_add_test_executable(neo4j_core_live_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/neo4j_core_live_tests_runner.cpp"
        "${_tests_dir}/neo4j_core_live_tests.cpp"
        "${_wire_dir}/neo4j_wire_tests_support.c"
        ${_core} ${_layer} ${_common} ${_client} "${_dtest}")

# sockets, threads, DTest's files, and the library TLS runs on
foreach (_suite neo4j_face_tests neo4j_face_live_tests neo4j_connection_tests
                neo4j_table_tests neo4j_core_live_tests)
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

# a server to test against: CI's run on a push leaves the suite out
foreach (_suite neo4j_face_live_tests neo4j_core_live_tests)
    if (TEST ${_suite})
        set_property(TEST ${_suite} APPEND PROPERTY LABELS needs-server)
    endif()
endforeach()
