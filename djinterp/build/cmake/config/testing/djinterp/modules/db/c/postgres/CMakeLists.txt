# =============================================================================
# djinterp [test] -
# build/cmake/config/testing/djinterp/modules/db/c/postgres/CMakeLists.txt
#
#   Test leaf for modules/db/c/postgres's suites, in DTest's C face
# (modules/test/c/test_suite.h), each a CTest test with its runner in this
# directory:
#     - c_postgres_stubs_tests: the layer built without libpq
#       (D_CFG_POSTGRES=0), every call D_DB_UNSUPPORTED; it links nothing
#       else.
#     - c_postgres_tests: the layer against a PostgreSQL server, made where
#       CMake's PostgreSQL package (libpq) is found. The server is read from
#       the environment (DJINTERP_TEST_POSTGRES_HOST, _PORT, _USER, _PASSWORD,
#       _DATABASE); without one to reach, its first test fails and says how to
#       name one. It carries the label needs-server: CI's build job leaves it
#       out, and its servers job runs it against PostgreSQL.
#     - c_postgres_sizes_tests: the sizes postgres_connection.c computes for
#       its allocations, each given a count too large, made beside
#       c_postgres_tests. It includes the unit, which no other source here
#       then compiles, and needs no server.
# The C layer is C99. core/db's harnesses over it stay in
# modules/db/cpp/postgres.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.11.10
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/modules/db/c/postgres")
set(_c_dir     "${DJINTERP_SRC_ROOT}/djinterp/modules/db/c")
set(_dtest     "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/test_suite.c")

file(GLOB _layer CONFIGURE_DEPENDS "${_c_dir}/postgres/postgres_*.c")
set(_common "${_c_dir}/db_common.c" "${_c_dir}/db_internal.c"
            "${DJINTERP_SRC_ROOT}/djinterp/c/text/float_text.c")

# the stub build: the layer without its client
djinterp_add_test_executable(c_postgres_stubs_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/postgres_stubs_tests_runner.c"
        "${_tests_dir}/postgres_stubs_tests.c"
        ${_layer} ${_common} "${_dtest}"
    INCLUDES  "${_tests_dir}"
    DEFINES   D_CFG_POSTGRES=0)

find_package(PostgreSQL QUIET)

if (NOT PostgreSQL_FOUND)
    message(STATUS "djinterp modules/db/c: libpq not found; the stub build only")
    return()
endif()

# the layer over its client
djinterp_add_test_executable(c_postgres_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/postgres_tests_runner.c"
        "${_tests_dir}/postgres_tests.c"
        ${_layer} ${_common} "${_dtest}"
    INCLUDES  "${_tests_dir}"
    LIBRARIES PostgreSQL::PostgreSQL djinterp_c_filesys)

# a server to test against: CI's run on a push leaves the suite out
if (TEST c_postgres_tests)
    set_property(TEST c_postgres_tests APPEND PROPERTY LABELS needs-server)
endif()

# the checked sizes, over the unit the suite includes
set(_rest ${_layer})
list(FILTER _rest EXCLUDE REGEX "/postgres_connection\\.c$")

djinterp_add_test_executable(c_postgres_sizes_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/postgres_sizes_tests_runner.c"
        "${_tests_dir}/postgres_sizes_tests.c"
        ${_rest} ${_common} "${_dtest}"
    INCLUDES  "${_tests_dir}"
    LIBRARIES PostgreSQL::PostgreSQL)
