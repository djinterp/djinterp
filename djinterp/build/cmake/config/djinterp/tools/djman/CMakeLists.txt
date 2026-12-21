#*******************************************************************************
# djinterp [tools]                                              CMakeLists.txt
#
# djman's leaf: the man-page renderer's program, on the command-line kit,
# and the runs that test it (src/djinterp/tools/djman/djman.h).
#   The program is its two sources under src/djinterp/tools/djman/ and
# parse.man with the readers it stands on - JSON, CommonMark and mdoc -
# linked to the kit as DjinterpCli.cmake makes it. Each test runs the
# program as a user would, through d_cli_add_test, over the renderer's own
# test pages (tests/djinterp/modules/parse/c/man/data) and djman's
# (tests/djinterp/tools/djman/data), each page dated, so that a run says
# the same on any day.
#   Configure it on its own, or add it from a project that has C enabled:
#
#     cmake -S build/cmake/config/djinterp/tools/djman -B build/djman
#     cmake --build build/djman && ctest --test-dir build/djman
#
# path:      /build/cmake/config/djinterp/tools/djman/CMakeLists.txt
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.20
#                                                            revised: 2026.12.20
#*******************************************************************************
cmake_minimum_required(VERSION 3.16)

project(djman
    VERSION     0.9.0
    DESCRIPTION "A program's manual page from its help description and prose"
    LANGUAGES   C)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    enable_testing()
endif()

option(DJMAN_BUILD_TESTS "Build djman's runs" ON)

if(NOT DJINTERP_ROOT)
    get_filename_component(DJINTERP_ROOT
                           "${CMAKE_CURRENT_LIST_DIR}/../../../../../.."
                           ABSOLUTE)
endif()

# the kit, and the argument parser it is made on
include("${DJINTERP_ROOT}/build/cmake/config/djinterp/tools/cli/DjinterpCli.cmake")


#-------------------------------------------------------------------------------
# the program
#-------------------------------------------------------------------------------
set(_djman_parse "${DJINTERP_ROOT}/src/djinterp/modules/parse/c")

file(GLOB _djman_readers
     "${_djman_parse}/man/*.c"
     "${_djman_parse}/json/*.c"
     "${_djman_parse}/commonmark/*.c"
     "${_djman_parse}/mdoc/*.c")

add_executable(djman
    "${DJINTERP_ROOT}/src/djinterp/tools/djman/djman_main.c"
    "${DJINTERP_ROOT}/src/djinterp/tools/djman/djman.c"
    ${_djman_readers}
    "${_djman_parse}/source/source_reader.c"
    "${_djman_parse}/diagnostic.c"
    "${_djman_parse}/storage.c")
target_link_libraries(djman PRIVATE djinterp::cli)
set_target_properties(djman PROPERTIES
    C_STANDARD          99
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS        OFF
    FOLDER              "djinterp")

if(MSVC)
    target_compile_options(djman PRIVATE /utf-8)
    target_compile_definitions(djman PRIVATE _CRT_SECURE_NO_WARNINGS)
else()
    target_compile_options(djman PRIVATE -Wall -Wextra -pedantic)

    if(UNIX AND NOT APPLE)
        target_compile_definitions(djman PRIVATE _XOPEN_SOURCE=700)
    endif()
endif()


#-------------------------------------------------------------------------------
# the runs
#-------------------------------------------------------------------------------

# djman_test
#   function: a run of the program, in its own folder under the build's, so
# that what one writes another can read.
function(djman_test _name)
    cmake_parse_arguments(PARSE_ARGV 1 _arg "" "STATUS;MATCHES" "COMMAND")

    set(_folder "${CMAKE_CURRENT_BINARY_DIR}/runs")
    file(MAKE_DIRECTORY "${_folder}")
    d_cli_add_test(${_name}
                   COMMAND           djman ${_arg_COMMAND}
                   STATUS            ${_arg_STATUS}
                   MATCHES           "${_arg_MATCHES}"
                   WORKING_DIRECTORY "${_folder}")
    set_tests_properties(${_name} PROPERTIES
        ENVIRONMENT "SOURCE_DATE_EPOCH=1797724800")
endfunction()

if(DJMAN_BUILD_TESTS)
    set(_man  "${DJINTERP_ROOT}/tests/djinterp/modules/parse/c/man/data")
    set(_data "${DJINTERP_ROOT}/tests/djinterp/tools/djman/data")

    djman_test(djman_version
        COMMAND --version STATUS 0
        MATCHES "^djman [0-9]")
    djman_test(djman_help
        COMMAND --help STATUS 0
        MATCHES "--spans=MODE")

    # djinterp's page in each form, its date SOURCE_DATE_EPOCH's day
    djman_test(djman_mdoc
        COMMAND --spans=forms,markup "${_man}/djinterp.help.json"
                "${_man}/djinterp.prose.txt"
        STATUS 0
        MATCHES "^[.]Dd December 20, 2026\n[.]Dt DJINTERP 1\n[.]Os djinterp ")
    djman_test(djman_man
        COMMAND --format=man --date=today --spans=forms,markup
                "${_man}/djinterp.help.json" "${_man}/djinterp.prose.txt"
        STATUS 0
        MATCHES "^[.]TH DJINTERP 1 \"today\" ")
    djman_test(djman_wiki
        COMMAND --format=wiki "${_man}/djinterp-set.help.json"
        STATUS 0
        MATCHES "^# djinterp-set[(]1[)]\n")
    djman_test(djman_file
        COMMAND -o djinterp.1 "${_man}/djinterp.help.json"
        STATUS 0
        MATCHES "^$")

    # a hand-written page, as man(7); its own head kept
    djman_test(djman_hand
        COMMAND --format=man "${_data}/hand.1.txt"
        STATUS 0
        MATCHES "^[.]TH TOOLBOX 1 \"December 20, 2026\"")

    # what mdoc cannot hold, said at its line; no page, and trouble, or no
    # at --check
    djman_test(djman_refused
        COMMAND "${_man}/djinterp.help.json" "${_man}/refused/01_thematic_break.txt"
        STATUS 2
        MATCHES "01_thematic_break[.]txt:5:1: error: a man page cannot hold a thematic break")
    djman_test(djman_check
        COMMAND --check "${_man}/djinterp.help.json"
                "${_man}/refused/01_thematic_break.txt"
        STATUS 1
        MATCHES "thematic break")
    djman_test(djman_check_clean
        COMMAND --check --spans=forms,markup "${_man}/djinterp.help.json"
                "${_man}/djinterp.prose.txt"
        STATUS 0
        MATCHES "^$")
    # the prose's marks unread, its span of two hyphens is read as an
    # option, which the program does not have
    djman_test(djman_check_forms
        COMMAND --check "${_man}/djinterp.help.json"
                "${_man}/djinterp.prose.txt"
        STATUS 1
        MATCHES "djinterp[.]prose[.]txt:66:34: error: -- is no option the program has")

    # a manifest's pages, in its order, each written where it says
    djman_test(djman_manifest
        COMMAND "${_data}/pages.json"
        STATUS 0
        MATCHES "^[.]Dd December 20, 2026\n.*\n# toolbox[(]1[)]\n")
    djman_test(djman_manifest_output
        COMMAND -o x "${_data}/pages.json"
        STATUS 2
        MATCHES "a manifest names its pages' prose, forms and files itself")

    # the run's own values refused
    djman_test(djman_spans
        COMMAND --spans=forms,options "${_man}/djinterp.help.json"
        STATUS 2
        MATCHES "--spans is off, forms, markup, forms,markup or options")
    djman_test(djman_section
        COMMAND --section=10 "${_man}/djinterp.help.json"
        STATUS 2
        MATCHES "--section is a number from 1 to 9")
    djman_test(djman_format
        COMMAND --format=html "${_man}/djinterp.help.json"
        STATUS 2
        MATCHES "--format is mdoc, man or wiki")
    djman_test(djman_missing
        COMMAND nosuch.json
        STATUS 2
        MATCHES "nosuch[.]json")
    djman_test(djman_mdoc_prose
        COMMAND "${_data}/hand.1.txt" "${_man}/djinterp.prose.txt"
        STATUS 2
        MATCHES "is an mdoc page, which takes no prose")
endif()
