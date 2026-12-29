# =============================================================================
# djinterp - build/cmake/djinterp/dtest_mocks.cmake
#
#   dtest_mocks: mock classes (DTest's cpp/test_mock.hpp) of the interfaces a
# C++ header declares, for a test program: scripts/dtest/dtest_mocks.py
# writes them as the program builds, reading the header by libclang, into
# NAME_mocks.hpp, which the program's sources include: for each class, MockX
# of the prefix and its name, a D_TEST_MOCK_METHOD of each virtual method.
#   libclang is the clang package's Python bindings and the library they
# load (DTEST_LIBCLANG names one). Where the configure step finds none, the
# helper says so and writes no mocks, and D_TEST_WRITTEN_MOCKS is 0 for the
# program's sources, for the tests that need the mocks to skip; where it
# finds them, it is 1. Mocks written by hand, D_TEST_MOCK_METHOD's, need
# neither.
#
#   dtest_mocks(TARGET
#       HEADER header        the header whose interfaces are mocked
#       [NAME name]          the file's stem; by default the header's
#       [CLASSES name...]    the classes, by their names or qualified names;
#                            by default each with a virtual method
#       [PREFIX text]        the mock classes' names before their classes';
#                            Mock by default
#       [INCLUDE text]       how the file includes the header; by default
#                            by its path
#       [STD std])           the language libclang reads; c++17 by default
# =============================================================================

# _DTEST_MOCKS_SCRIPT: the script that writes the mocks
get_filename_component(_DTEST_MOCKS_SCRIPT
    "${CMAKE_CURRENT_LIST_DIR}/../../../scripts/dtest/dtest_mocks.py"
    ABSOLUTE)

function(dtest_mocks TARGET)
    cmake_parse_arguments(PARSE_ARGV 1 arg
        "" "HEADER;NAME;PREFIX;INCLUDE;STD" "CLASSES")

    if(NOT TARGET ${TARGET})
        message(FATAL_ERROR "dtest_mocks(${TARGET}): no such target")
    endif()

    if(NOT arg_HEADER)
        message(FATAL_ERROR "dtest_mocks(${TARGET}): no HEADER given")
    endif()

    if(arg_UNPARSED_ARGUMENTS)
        message(FATAL_ERROR
            "dtest_mocks(${TARGET}): unknown arguments "
            "${arg_UNPARSED_ARGUMENTS}")
    endif()

    get_filename_component(header "${arg_HEADER}" ABSOLUTE)

    if(NOT EXISTS "${header}")
        message(FATAL_ERROR "dtest_mocks(${TARGET}): no header ${header}")
    endif()

    find_package(Python3 COMPONENTS Interpreter QUIET)

    # libclang, asked once of the script
    if( (Python3_Interpreter_FOUND) AND
        (NOT DEFINED CACHE{DTEST_MOCKS_LIBCLANG_FOUND}) )
        set(check "${Python3_EXECUTABLE}" -I "${_DTEST_MOCKS_SCRIPT}" --check)

        if(DTEST_LIBCLANG)
            list(APPEND check "--libclang=${DTEST_LIBCLANG}")
        endif()

        execute_process(COMMAND ${check}
                        RESULT_VARIABLE checked
                        OUTPUT_QUIET
                        ERROR_VARIABLE why)

        if(checked EQUAL 0)
            set(found TRUE)
        else()
            set(found FALSE)
            string(STRIP "${why}" why)
            message(STATUS "dtest_mocks: ${why}")
        endif()

        set(DTEST_MOCKS_LIBCLANG_FOUND ${found} CACHE BOOL
            "whether dtest_mocks found libclang")
    endif()

    if( (NOT Python3_Interpreter_FOUND) OR
        (NOT DTEST_MOCKS_LIBCLANG_FOUND) )
        message(STATUS
            "dtest_mocks(${TARGET}): libclang writes the mocks, and none was "
            "found; ${TARGET} has none of them")
        target_compile_definitions(${TARGET} PRIVATE D_TEST_WRITTEN_MOCKS=0)

        return()
    endif()

    if(arg_NAME)
        set(name "${arg_NAME}")
    else()
        get_filename_component(name "${header}" NAME_WE)
    endif()

    set(dir "${CMAKE_CURRENT_BINARY_DIR}/dtest_mocks/${TARGET}")
    set(output "${dir}/${name}_mocks.hpp")
    set(command
        "${Python3_EXECUTABLE}" -I "${_DTEST_MOCKS_SCRIPT}"
        "--out-dir=${dir}" "--name=${name}")

    foreach(class IN LISTS arg_CLASSES)
        list(APPEND command "--class=${class}")
    endforeach()

    if(arg_PREFIX)
        list(APPEND command "--prefix=${arg_PREFIX}")
    endif()

    if(arg_INCLUDE)
        list(APPEND command "--include=${arg_INCLUDE}")
    endif()

    if(arg_STD)
        list(APPEND command "--std=${arg_STD}")
    endif()

    if(DTEST_LIBCLANG)
        list(APPEND command "--libclang=${DTEST_LIBCLANG}")
    endif()

    set(includes "$<TARGET_PROPERTY:${TARGET},INCLUDE_DIRECTORIES>")
    set(defines "$<TARGET_PROPERTY:${TARGET},COMPILE_DEFINITIONS>")
    list(APPEND command
        "$<$<BOOL:${includes}>:-I$<JOIN:${includes},$<SEMICOLON>-I>>"
        "$<$<BOOL:${defines}>:-D$<JOIN:${defines},$<SEMICOLON>-D>>"
        "${header}")

    add_custom_command(
        OUTPUT "${output}"
        COMMAND ${command}
        DEPENDS "${header}" "${_DTEST_MOCKS_SCRIPT}"
        COMMENT "dtest_mocks: the mocks of ${name} for ${TARGET}"
        COMMAND_EXPAND_LISTS
        VERBATIM)

    target_sources(${TARGET} PRIVATE "${output}")
    target_include_directories(${TARGET} PRIVATE "${dir}")
    target_compile_definitions(${TARGET} PRIVATE D_TEST_WRITTEN_MOCKS=1)
endfunction()
