# =============================================================================
# djinterp [test] -
# build/cmake/config/testing/djinterp/modules/dynload/c/CMakeLists.txt
#
#   Test leaf for dynload (modules/dynload/c), in DTest's C face, two CTest
# tests with one runner in this directory:
#     - c_dynload_tests: the suite against djinterp_c_dynload as configured
#       (on Linux, modules staged through a sealed memory file).
#     - c_dynload_path_tests: the same suite with dynload's sources built in
#       under D_CFG_DYNLOAD_STAGE_PATH, so that the path method, and its
#       checks of owners and permissions, are tested on a machine that also
#       has the memory method.
#   The suite loads the fixture module (tests/.../dynload/c/fixture), built
# here once per variant; it signs them as it runs, in a private directory
# under this directory's build tree. POSIX only.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.04
# =============================================================================

if (NOT UNIX)
    message(STATUS "djinterp dynload tests: POSIX only; none made here")
    return()
endif()

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/modules/dynload/c")
set(_dynload   "${DJINTERP_SRC_ROOT}/djinterp/modules/dynload/c")
set(_dtest     "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/test_suite.c")
set(_fixture   "${_tests_dir}/fixture/dynload_fixture.c")
set(_out       "${CMAKE_CURRENT_BINARY_DIR}/fixtures")

find_package(Threads REQUIRED)

# the fixture's variants: each a module file of its own name
set(_fixtures "")

function(_djinterp_dynload_fixture _file)
    set(_target "dynload_tests_fixture_${_file}")
    djinterp_add_dynload_module(${_target}
        SOURCES "${_fixture}"
        DEFINES ${ARGN})
    set_target_properties(${_target} PROPERTIES
        OUTPUT_NAME              "${_file}"
        LIBRARY_OUTPUT_DIRECTORY "${_out}")
    set(_fixtures ${_fixtures} ${_target} PARENT_SCOPE)
endfunction()

_djinterp_dynload_fixture(fixture)
_djinterp_dynload_fixture(fixture_old  D_TESTS_FIXTURE_VERSION="1.0.0")
_djinterp_dynload_fixture(alpha        D_TESTS_FIXTURE_NAME="alpha")
_djinterp_dynload_fixture(beta         D_TESTS_FIXTURE_NAME="beta")
_djinterp_dynload_fixture(resident     D_TESTS_FIXTURE_NAME="resident"
                                       D_TESTS_FIXTURE_FLAGS=1u)
_djinterp_dynload_fixture(initfails    D_TESTS_FIXTURE_NAME="initfails"
                                       D_TESTS_FIXTURE_INIT_RESULT=7)
_djinterp_dynload_fixture(badlayout    D_TESTS_FIXTURE_NAME="badlayout"
                                       D_TESTS_FIXTURE_LAYOUT_XOR=0x10u)
_djinterp_dynload_fixture(badabi       D_TESTS_FIXTURE_NAME="badabi"
                                       D_TESTS_FIXTURE_ABI=2u)
_djinterp_dynload_fixture(duplicate    D_TESTS_FIXTURE_NAME="duplicate"
                                       D_TESTS_FIXTURE_DUPLICATE)
_djinterp_dynload_fixture(noentry      D_TESTS_FIXTURE_NAME="noentry"
                                       D_TESTS_FIXTURE_NO_ENTRY)
_djinterp_dynload_fixture(norecord     D_TESTS_FIXTURE_NAME="norecord"
                                       D_TESTS_FIXTURE_NO_RECORD)
_djinterp_dynload_fixture(wrongname    D_TESTS_FIXTURE_NAME="other")
_djinterp_dynload_fixture(wrongversion D_TESTS_FIXTURE_NAME="wrongversion"
                                       D_TESTS_FIXTURE_VERSION="9.9.9")

# a module the system's loader keeps after it is unloaded, where the linker
# can mark one so
set(_nodelete "")
if ( (NOT APPLE) AND
     (CMAKE_C_COMPILER_ID MATCHES "GNU|Clang") )
    _djinterp_dynload_fixture(sticky D_TESTS_FIXTURE_NAME="sticky")
    target_link_options(dynload_tests_fixture_sticky PRIVATE
                        "LINKER:-z,nodelete")
    set(_nodelete D_TESTS_DYNLOAD_HAS_NODELETE)
endif()

file(GLOB _tests CONFIGURE_DEPENDS "${_tests_dir}/dynload_tests*.c")

# glibc and musl hide POSIX in a strict ISO mode, so the build asks for it;
# Apple's headers show it unasked, and asked, hide mkdtemp and O_NOFOLLOW
set(_posix _XOPEN_SOURCE=700)
if (APPLE)
    set(_posix "")
endif()

set(_defines
    ${_posix}
    "D_TESTS_DYNLOAD_WORK=\"${CMAKE_CURRENT_BINARY_DIR}\""
    "D_TESTS_DYNLOAD_MODULES=\"$<TARGET_FILE_DIR:dynload_tests_fixture_fixture>\""
    "D_TESTS_DYNLOAD_BUILT_SUFFIX=\"${CMAKE_SHARED_MODULE_SUFFIX}\""
    ${_nodelete})

# against the library as configured
djinterp_add_test_executable(c_dynload_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/dynload_tests_runner.c"
        ${_tests} "${_dtest}"
    DEFINES   ${_defines}
    INCLUDES  "${_tests_dir}"
    LIBRARIES djinterp_c_dynload djinterp_c_crypto djinterp_c_sync
              Threads::Threads)
add_dependencies(c_dynload_tests ${_fixtures})

# dynload's sources built in, under the path method
djinterp_add_test_executable(c_dynload_path_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/dynload_tests_runner.c"
        ${_tests} "${_dtest}"
        "${_dynload}/dynload.c"
        "${_dynload}/dynload_file.c"
        "${_dynload}/dynload_sig.c"
    DEFINES   ${_defines}
              D_CFG_DYNLOAD_STAGE=D_CFG_DYNLOAD_STAGE_PATH
    INCLUDES  "${_tests_dir}"
    LIBRARIES djinterp_c_crypto djinterp_c_sync Threads::Threads
              ${CMAKE_DL_LIBS})
add_dependencies(c_dynload_path_tests ${_fixtures})
