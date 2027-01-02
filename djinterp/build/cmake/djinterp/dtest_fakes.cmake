# =============================================================================
# djinterp - build/cmake/djinterp/dtest_fakes.cmake
#
#   dtest_fakes: fakes (DTest's c/test_fake.h) of the functions a C header
# declares, for a test program: scripts/dtest/dtest_fakes.py writes them as
# the program builds, NAME_fakes.h, which the program's sources include for
# each fake's record, name_fake, and NAME_fakes.c, compiled into it. A test
# sets a fake's results and reads its record, or tells it which calls to
# expect (c/test_mock.h), as for a fake written by hand.
#   The fakes replace the unit that defines the functions, which the program
# then leaves out: REPLACES takes its sources out of the target. That works
# on every system. With WRAP, they stand in front of it instead, the unit
# linked still for its other functions: the link wraps each name (GNU ld's
# and lld's --wrap, from NAME_fakes.wrap), so the calls the program's other
# units make reach the fake, and D_TEST_FAKE_REAL(name) the real function;
# D_TEST_WRAPPED_FAKES is 1 for the program's sources (c/test_wrap.h). Only
# on an ELF system: elsewhere the helper says so, compiles the fakes in and
# wraps nothing, the calls the real functions', and D_TEST_WRAPPED_FAKES is
# 0, for the tests that need the wrap to skip.
#   The header is read through the C compiler's preprocessor with the
# target's include directories and definitions, so its declarations are
# the ones its sources see.
#
#   dtest_fakes(TARGET
#       HEADER header        the header whose functions are faked
#       [NAME name]          the files' stem; by default the header's
#       [FUNCTIONS name...]  the functions; by default every one the header
#                            declares that can be faked
#       [EXCEPT name...]     functions left out
#       [REPLACES source...] the real unit's sources, taken out of TARGET
#       [WRAP]               the link wraps the calls instead
#       [INCLUDE text])      how the files include the header ("uart.h" or
#                            <uart.h>); by default by its path
#
#   A wrap reaches the calls other units make: the real unit's calls among
# its own functions are the compiler's, and stay its own.
# =============================================================================

# _DTEST_FAKES_SCRIPT: the script that writes the fakes
get_filename_component(_DTEST_FAKES_SCRIPT
    "${CMAKE_CURRENT_LIST_DIR}/../../../scripts/dtest/dtest_fakes.py"
    ABSOLUTE)

function(dtest_fakes TARGET)
    cmake_parse_arguments(PARSE_ARGV 1 arg
        "WRAP" "HEADER;NAME;INCLUDE" "FUNCTIONS;EXCEPT;REPLACES")

    if(NOT TARGET ${TARGET})
        message(FATAL_ERROR "dtest_fakes(${TARGET}): no such target")
    endif()

    if(NOT arg_HEADER)
        message(FATAL_ERROR "dtest_fakes(${TARGET}): no HEADER given")
    endif()

    if(arg_UNPARSED_ARGUMENTS)
        message(FATAL_ERROR
            "dtest_fakes(${TARGET}): unknown arguments "
            "${arg_UNPARSED_ARGUMENTS}")
    endif()

    find_package(Python3 COMPONENTS Interpreter QUIET)

    if(NOT Python3_Interpreter_FOUND)
        message(FATAL_ERROR
            "dtest_fakes(${TARGET}): Python 3 writes the fakes, and none "
            "was found")
    endif()

    get_filename_component(header "${arg_HEADER}" ABSOLUTE)

    if(NOT EXISTS "${header}")
        message(FATAL_ERROR "dtest_fakes(${TARGET}): no header ${header}")
    endif()

    if(arg_NAME)
        set(name "${arg_NAME}")
    else()
        get_filename_component(name "${header}" NAME_WE)
    endif()

    set(dir "${CMAKE_CURRENT_BINARY_DIR}/dtest_fakes/${TARGET}")
    set(outputs "${dir}/${name}_fakes.h" "${dir}/${name}_fakes.c")
    set(command
        "${Python3_EXECUTABLE}" -I "${_DTEST_FAKES_SCRIPT}"
        "--out-dir=${dir}" "--name=${name}")

    foreach(function IN LISTS arg_FUNCTIONS)
        list(APPEND command "--function=${function}")
    endforeach()

    foreach(function IN LISTS arg_EXCEPT)
        list(APPEND command "--except=${function}")
    endforeach()

    if(arg_INCLUDE)
        list(APPEND command "--include=${arg_INCLUDE}")
    endif()

    if(arg_WRAP)
        list(APPEND command --wrap)
        list(APPEND outputs "${dir}/${name}_fakes.wrap")
    endif()

    # the preprocessor: the C compiler, as the target's sources see the
    # header
    list(APPEND command "--cc=${CMAKE_C_COMPILER}")

    if( (CMAKE_C_COMPILER_ID STREQUAL "MSVC") OR
        (CMAKE_C_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC") )
        list(APPEND command --cc-style=msvc)
    endif()

    set(includes "$<TARGET_PROPERTY:${TARGET},INCLUDE_DIRECTORIES>")
    set(defines "$<TARGET_PROPERTY:${TARGET},COMPILE_DEFINITIONS>")
    list(APPEND command
        "$<$<BOOL:${includes}>:-I$<JOIN:${includes},$<SEMICOLON>-I>>"
        "$<$<BOOL:${defines}>:-D$<JOIN:${defines},$<SEMICOLON>-D>>"
        "${header}")

    add_custom_command(
        OUTPUT ${outputs}
        COMMAND ${command}
        DEPENDS "${header}" "${_DTEST_FAKES_SCRIPT}"
        COMMENT "dtest_fakes: the fakes of ${name} for ${TARGET}"
        COMMAND_EXPAND_LISTS
        VERBATIM)

    target_sources(${TARGET} PRIVATE
        "${dir}/${name}_fakes.c" "${dir}/${name}_fakes.h")
    target_include_directories(${TARGET} PRIVATE "${dir}")

    # the real unit's sources, which the fakes replace
    if(arg_REPLACES)
        get_target_property(sources ${TARGET} SOURCES)
        get_target_property(source_dir ${TARGET} SOURCE_DIR)

        foreach(replaced IN LISTS arg_REPLACES)
            get_filename_component(gone "${replaced}" ABSOLUTE)
            set(kept "")
            set(found FALSE)

            foreach(source IN LISTS sources)
                if(source MATCHES "^\\$<")
                    list(APPEND kept "${source}")
                    continue()
                endif()

                get_filename_component(path "${source}" ABSOLUTE
                    BASE_DIR "${source_dir}")

                if(path STREQUAL gone)
                    set(found TRUE)
                else()
                    list(APPEND kept "${source}")
                endif()
            endforeach()

            if(NOT found)
                message(FATAL_ERROR
                    "dtest_fakes(${TARGET}): REPLACES ${replaced}, which is "
                    "not one of its sources")
            endif()

            set(sources ${kept})
        endforeach()

        set_property(TARGET ${TARGET} PROPERTY SOURCES ${sources})
    endif()

    # the calls wrapped: an ELF system's linkers only
    if(arg_WRAP)
        if(CMAKE_EXECUTABLE_FORMAT STREQUAL "ELF")
            # -Wl, and not LINKER:, which is -Xlinker for Clang, whose driver
            # would then read the file as options of its own
            target_link_options(${TARGET} PRIVATE
                "-Wl,@${dir}/${name}_fakes.wrap")
            set_property(TARGET ${TARGET} APPEND PROPERTY
                LINK_DEPENDS "${dir}/${name}_fakes.wrap")
            target_compile_definitions(${TARGET} PRIVATE
                D_TEST_WRAPPED_FAKES=1)
        else()
            message(STATUS
                "dtest_fakes(${TARGET}): the link wraps calls only on an ELF "
                "system; ${TARGET}'s calls of ${name}'s functions stay the "
                "real ones")
        endif()
    endif()
endfunction()
