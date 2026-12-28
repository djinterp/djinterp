# =============================================================================
# djinterp - build/cmake/djinterp/dtest_discover.cmake
#
#   dtest_discover_tests: a DTest program's tests, each a CTest test of its
# own, as CMake's gtest_discover_tests makes GoogleTest's. Once the program
# is built, it is run with --list=json (c/test_suite.h, 3.18), and each test
# it lists becomes a CTest test that runs the program with
# --filter=path:PATH, so it runs that test alone: named its path, after
# PREFIX; labelled with its tags; skipped where DTest skips it; and placed,
# where the list knows its file and line, by the property DEF_SOURCE_LINE,
# FILE:LINE, which CMake's gtest_discover_tests sets for an IDE to go to a
# test's source. The program reads DTest's flags, as D_TEST_MAIN's and
# D_TEST_CPP_MAIN's do.
#
#   dtest_discover_tests(TARGET
#       [PREFIX prefix]              before each test's path; none by default
#       [EXTRA_ARGS arg ...]         to every run of the program, the list's
#                                    too
#       [WORKING_DIRECTORY dir]      where the program runs; by default the
#                                    directory being built
#       [PROPERTIES name value ...]  set on every test
#       [DISCOVERY_TIMEOUT seconds]  how long the list may take; 30 by
#                                    default)
#
#   The tests are written to a file beside the program's own build files,
# one for each configuration where the generator builds several, which
# CTest reads as the directory's TEST_INCLUDE_FILES. Before the program is
# first built, CTest has one test, <TARGET>_NOT_BUILT, that fails. Run with
# cmake -P, the file lists a program and writes its tests: what the
# function's build step does.
# =============================================================================

if(NOT CMAKE_SCRIPT_MODE_FILE)

set(_DTEST_DISCOVER_SCRIPT "${CMAKE_CURRENT_LIST_FILE}")

function(dtest_discover_tests TARGET)
    cmake_parse_arguments(PARSE_ARGV 1 arg
        ""
        "PREFIX;WORKING_DIRECTORY;DISCOVERY_TIMEOUT"
        "EXTRA_ARGS;PROPERTIES")

    if(NOT arg_WORKING_DIRECTORY)
        set(arg_WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")
    endif()

    if(NOT arg_DISCOVERY_TIMEOUT)
        set(arg_DISCOVERY_TIMEOUT 30)
    endif()

    # a file of tests for each configuration where there are several
    set(base "${CMAKE_CURRENT_BINARY_DIR}/${TARGET}")
    get_property(multi GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)

    if(multi)
        set(tests_file "${base}_tests-$<CONFIG>.cmake")
        set(read_file "${base}_tests-\${CTEST_CONFIGURATION_TYPE}.cmake")
    else()
        set(tests_file "${base}_tests.cmake")
        set(read_file "${tests_file}")
    endif()

    # the list, once the program is built
    add_custom_command(TARGET ${TARGET} POST_BUILD
        BYPRODUCTS "${tests_file}"
        COMMAND "${CMAKE_COMMAND}"
                -D "TEST_EXECUTABLE=$<TARGET_FILE:${TARGET}>"
                -D "TEST_EXECUTOR=${CMAKE_CROSSCOMPILING_EMULATOR}"
                -D "TEST_WORKING_DIR=${arg_WORKING_DIRECTORY}"
                -D "TEST_EXTRA_ARGS=${arg_EXTRA_ARGS}"
                -D "TEST_PROPERTIES=${arg_PROPERTIES}"
                -D "TEST_PREFIX=${arg_PREFIX}"
                -D "TEST_DISCOVERY_TIMEOUT=${arg_DISCOVERY_TIMEOUT}"
                -D "CTEST_FILE=${tests_file}"
                -P "${_DTEST_DISCOVER_SCRIPT}"
        VERBATIM)

    # what CTest reads: the tests, or that the program is not built
    file(WRITE "${base}_include.cmake"
        "if(EXISTS \"${read_file}\")\n"
        "    include(\"${read_file}\")\n"
        "else()\n"
        "    add_test([==[${TARGET}_NOT_BUILT]==] "
        "[==[${TARGET}_NOT_BUILT]==])\n"
        "endif()\n")
    set_property(DIRECTORY APPEND PROPERTY
        TEST_INCLUDE_FILES "${base}_include.cmake")
endfunction()

return()

endif()

# the script: run the program's list, and write a test for each it names
function(_dtest_discover_quote _out _value)
    set(${_out} "[==[${_value}]==]" PARENT_SCOPE)
endfunction()

function(_dtest_discover_line _out)
    set(line "")

    foreach(word IN LISTS ARGN)
        _dtest_discover_quote(quoted "${word}")
        string(APPEND line " ${quoted}")
    endforeach()

    set(${_out} "${line}" PARENT_SCOPE)
endfunction()

execute_process(
    COMMAND ${TEST_EXECUTOR} "${TEST_EXECUTABLE}" --list=json --no-shard-env
            ${TEST_EXTRA_ARGS}
    WORKING_DIRECTORY "${TEST_WORKING_DIR}"
    TIMEOUT ${TEST_DISCOVERY_TIMEOUT}
    OUTPUT_VARIABLE list
    ERROR_VARIABLE said
    RESULT_VARIABLE result)

if(NOT result EQUAL 0)
    message(FATAL_ERROR
        "dtest_discover_tests: ${TEST_EXECUTABLE} --list=json ended with "
        "${result}:\n${said}")
endif()

string(JSON format ERROR_VARIABLE bad GET "${list}" format)

if( (bad) OR (NOT format STREQUAL "djinterp-test-list") )
    message(FATAL_ERROR
        "dtest_discover_tests: ${TEST_EXECUTABLE} --list=json wrote no "
        "djinterp-test-list:\n${list}")
endif()

string(JSON count LENGTH "${list}" tests)
set(script "")

# a test DTest skips: its summary says so (the C face), or its results
# table's row does (both faces); a list in one argument
set(skips "\\(0 passed, 0 failed, 1 skipped[^,]" "\\| SKIP +\\| 1 \\|")
_dtest_discover_line(head ${TEST_EXECUTOR} "${TEST_EXECUTABLE}")
_dtest_discover_line(tail --no-shard-env ${TEST_EXTRA_ARGS})
_dtest_discover_line(more ${TEST_PROPERTIES})
_dtest_discover_quote(dir "${TEST_WORKING_DIR}")

if(count GREATER 0)
    math(EXPR last "${count} - 1")

    foreach(i RANGE 0 ${last})
        string(JSON path GET "${list}" tests ${i} path)
        string(JSON tag_count LENGTH "${list}" tests ${i} tags)
        string(JSON file_type TYPE "${list}" tests ${i} file)
        set(labels "")
        set(place "")
        _dtest_discover_quote(name "${TEST_PREFIX}${path}")
        _dtest_discover_quote(filter "--filter=path:${path}")

        # its tags, its labels
        if(tag_count GREATER 0)
            math(EXPR tag_last "${tag_count} - 1")

            foreach(t RANGE 0 ${tag_last})
                string(JSON tag GET "${list}" tests ${i} tags ${t})
                list(APPEND labels "${tag}")
            endforeach()
        endif()

        # its place, where the list knows it
        if(file_type STREQUAL "STRING")
            string(JSON file GET "${list}" tests ${i} file)
            string(JSON line GET "${list}" tests ${i} line)
            _dtest_discover_quote(where "${file}:${line}")
            set(place " DEF_SOURCE_LINE ${where}")
        endif()

        # the test, each value quoted whole; then when it is skipped, its
        # labels, and its properties, the caller's last, so they win
        string(APPEND script "add_test(${name}${head} ${filter}${tail})\n")
        string(APPEND script "set_tests_properties(${name} PROPERTIES "
                             "SKIP_REGULAR_EXPRESSION [==[${skips}]==])\n")

        if(labels)
            string(APPEND script "set_tests_properties(${name} PROPERTIES "
                                 "LABELS [==[${labels}]==])\n")
        endif()

        string(APPEND script "set_tests_properties(${name} PROPERTIES "
                             "WORKING_DIRECTORY ${dir}${place}${more})\n")
    endforeach()
endif()

file(WRITE "${CTEST_FILE}" "${script}")
