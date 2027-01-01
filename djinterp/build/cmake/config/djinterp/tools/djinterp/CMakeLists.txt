#*******************************************************************************
# djinterp [tools]                                              CMakeLists.txt
#
# The djinterp program's leaf: its preview, on the command-line kit, the
# runs that test it (docs/djinterp/modules/interp/cpp/DESIGN.html, 6.4), and
# its man page.
#   The program is its C sources under src/djinterp/tools/djinterp/, the
# djin records (modules/interp/c/djin.c) and the djins it is built with -
# desc's, with its word form and the session the form reads through, and
# awk's where dawk's interpreter can be built - linked to the kit as
# DjinterpCli.cmake makes it: the argument parser, the kit, filesys and the
# option core the run's settings are kept in. Where a C++ compiler is found,
# it has scripts too: the interpreter's C++11 units (modules/interp/cpp)
# and the program's face on them (djinterp_script.cpp), so that a run with
# no command runs one. Each test runs the program as a user would, through
# d_cli_add_test, with a home of its own, so that no user's settings file
# is read or written: the `set` runs write theirs and the runs after them
# read it.
#   djinterp(1) is the program's own description and its prose
# (res/djinterp/tools/djinterp/djinterp.prose.txt), by djman, which the
# leaf builds as djinterp_djman: the target djinterp_man writes it, and a
# run checks the prose against the description.
#   Configure it on its own, or add it from a project that has C enabled,
# and C++ for scripts:
#
#     cmake -S build/cmake/config/djinterp/tools/djinterp -B build/djinterp
#     cmake --build build/djinterp && ctest --test-dir build/djinterp
#
# path:      /build/cmake/config/djinterp/tools/djinterp/CMakeLists.txt
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.13
#                                                            revised: 2026.12.30
#*******************************************************************************
cmake_minimum_required(VERSION 3.16)

project(djinterp_program
    VERSION     1.0.0
    DESCRIPTION "The djinterp language's command line: its djins and their settings"
    LANGUAGES   C)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    enable_testing()
endif()

option(DJINTERP_PROGRAM_BUILD_TESTS "Build the djinterp program's tests" ON)

if(NOT DJINTERP_ROOT)
    get_filename_component(DJINTERP_ROOT
                           "${CMAKE_CURRENT_LIST_DIR}/../../../../../.."
                           ABSOLUTE)
endif()

# CMake 3.31 and later: cmake_parse_arguments keeps a keyword given an empty
# value as an empty value (CMP0174), and warns, once for each, where the
# policy is not set. The runs below pass MATCHES, OUTPUT_FILE and INPUT_FILE
# empty, and the kit reads an empty value as it reads one not given; set
# before the kit, whose functions keep the setting they are defined under.
if(POLICY CMP0174)
    cmake_policy(SET CMP0174 NEW)
endif()

# the kit, and the argument parser it is made on
include("${DJINTERP_ROOT}/build/cmake/config/djinterp/tools/cli/DjinterpCli.cmake")
# desc's generator, a host tool, and the step that makes desc's data with it
# before the program's desc units compile (DS52 A)
include("${DJINTERP_ROOT}/build/cmake/djinterp/desc_gen.cmake")
# the units of the tables below the log, compiled with the log
include("${DJINTERP_ROOT}/build/cmake/djinterp/log_codes.cmake")


#-------------------------------------------------------------------------------
# the program
#-------------------------------------------------------------------------------
set(_djinterp_sources "${DJINTERP_ROOT}/src/djinterp")

# the Sheet's parts are DEFLATE'd: zlib where the build finds it; the codecs
# a workbook never meets are off, so nothing else is linked, in the program
# and the tests made on its sources
find_package(ZLIB)
add_compile_definitions(D_CFG_COMPRESS_CODEC_BZIP2=0
                        D_CFG_COMPRESS_CODEC_LZMA=0
                        D_CFG_COMPRESS_CODEC_ZSTD=0
                        D_CFG_COMPRESS_CODEC_LZ4=0
                        D_CFG_COMPRESS_CODEC_BROTLI=0)
if(NOT ZLIB_FOUND)
    add_compile_definitions(D_CFG_COMPRESS_CODEC_DEFLATE=0
                            D_ENV_COMPRESSION_HAVE_ZLIB=0)
    message(STATUS "djinterp: no zlib: the program's desc form reads no "
                   "Sheet, and desc's workbook tests and the Sheet's runs "
                   "are left out")
endif()

# MSVC's auto-link requests off, as the runtime has them (runtime.cmake): the
# build links zlib itself, and a request names a file by the build type,
# such as zlibd.lib, which a vcpkg install need not have
if(MSVC)
    add_compile_definitions(D_CFG_ENV_AUTOLINK=0)
endif()

add_executable(djinterp
    "${_djinterp_sources}/tools/djinterp/djinterp_main.c"
    "${_djinterp_sources}/tools/djinterp/djinterp_commands.c"
    "${_djinterp_sources}/modules/interp/c/djin.c"
    "${_djinterp_sources}/modules/interp/c/djin_desc.c"
    # every core djin, by path, until each is a library of its own: parse's,
    # parsegen's (its settings.c below, beside its other units), desc's, the
    # environment printer's, event's and the log's, and awk's frame, the
    # frame alone, not the interpreter; and what they write through - the
    # option core's describer, desc's machines, the streams
    "${_djinterp_sources}/modules/parse/c/settings.c"
    "${_djinterp_sources}/tools/dawk/dframe.c"
    "${_djinterp_sources}/c/desc/desc_machines.c"
    "${_djinterp_sources}/c/desc/desc_options.c"
    "${_djinterp_sources}/c/desc/desc_options_give.c"
    "${_djinterp_sources}/c/desc/desc_units.c"
    "${_djinterp_sources}/env/env_printer.c"
    "${_djinterp_sources}/c/event/event_options.c"
    "${_djinterp_sources}/c/log/log.c"
    "${_djinterp_sources}/c/log/log_writers.c"
    ${DJINTERP_LOG_CODES_SOURCES}
    "${_djinterp_sources}/c/option/option_env_desc.c"
    "${_djinterp_sources}/c/util/ostream/ostream.c"
    "${_djinterp_sources}/c/util/ostream/ostream_console.c"
    "${_djinterp_sources}/c/util/ostream/ostream_file.c"
    "${_djinterp_sources}/c/text/ostream_format.c"
    "${_djinterp_sources}/c/text/ostream_template.c"
    "${_djinterp_sources}/c/sync/dmutex.c"
    # parse's djin configures the expression core, which it hooks, and the
    # core's diagnostics and storage
    "${_djinterp_sources}/modules/parse/c/diagnostic.c"
    "${_djinterp_sources}/modules/parse/c/storage.c"
    "${_djinterp_sources}/c/memory/mem_source.c"
    "${_djinterp_sources}/c/memory/mem_common.c"
    "${_djinterp_sources}/modules/parse/c/expr/fold.c"
    "${_djinterp_sources}/modules/parse/c/expr/parse.c"
    "${_djinterp_sources}/modules/parse/c/expr/render.c"
    "${_djinterp_sources}/modules/parse/c/expr/scan.c"
    "${_djinterp_sources}/modules/parse/c/expr/signature.c"
    "${_djinterp_sources}/modules/parse/c/expr/term.c"
    # desc's djin record and its word form (DS38 B), the call's value, and
    # what the form reads through: desc's session and English, the text and
    # memory under them, and parsegen, which makes desc's parsers
    "${_djinterp_sources}/c/util/dvalue.c"
    # the review Sheet the form's batch run reads and writes (DS40 A), and
    # the archive and compress modules it goes through
    "${_djinterp_sources}/c/desc/desc_book.c"
    "${_djinterp_sources}/c/util/archive/archive_common.c"
    "${_djinterp_sources}/c/util/compress/compress_common.c"
    "${_djinterp_sources}/env/util/archive/env_archive.c"
    "${_djinterp_sources}/env/util/compress/env_compress.c"
    "${_djinterp_sources}/c/desc/desc_djin.c"
    "${_djinterp_sources}/c/desc/desc_elicit.c"
    "${_djinterp_sources}/c/desc/desc_en_elicit_data.c"
    "${_djinterp_sources}/c/desc/desc_fr_elicit_data.c"
    "${_djinterp_sources}/c/desc/desc_session.c"
    "${_djinterp_sources}/c/desc/desc_clarify.c"
    "${_djinterp_sources}/c/desc/desc_en.c"
    "${_djinterp_sources}/c/desc/desc_en_data.c"
    "${_djinterp_sources}/c/desc/desc_fr.c"
    "${_djinterp_sources}/c/desc/desc_fr_data.c"
    "${_djinterp_sources}/c/desc/desc_grammar.c"
    "${_djinterp_sources}/c/desc/desc_lexicon.c"
    "${_djinterp_sources}/c/desc/desc_read.c"
    "${_djinterp_sources}/c/desc/desc_rules.c"
    "${_djinterp_sources}/c/desc/desc_say.c"
    "${_djinterp_sources}/c/desc/desc_term.c"
    "${_djinterp_sources}/c/desc/desc_text.c"
    "${_djinterp_sources}/c/desc/desc_ties.c"
    "${_djinterp_sources}/c/desc/desc_glr.c"
    "${_djinterp_sources}/c/desc/desc_lr.c"
    "${_djinterp_sources}/c/desc/desc_calc.c"
    "${_djinterp_sources}/c/desc/desc_pack.c"
    "${_djinterp_sources}/c/desc/desc_logic.c"
    "${_djinterp_sources}/c/desc/desc_logic_form.c"
    "${_djinterp_sources}/c/desc/desc_logic_say.c"
    "${_djinterp_sources}/c/desc/desc_specs_data.c"
    "${_djinterp_sources}/c/desc/desc_frames.c"
    "${_djinterp_sources}/c/desc/desc_object.c"
    "${_djinterp_sources}/c/text/text_intern.c"
    "${_djinterp_sources}/c/memory/arena.c"
    "${_djinterp_sources}/c/text/symbol/emoji/emoji.c"
    "${_djinterp_sources}/modules/parse/c/source/source_reader.c"
    "${_djinterp_sources}/modules/parse/c/charset.c"
    "${_djinterp_sources}/modules/parse/c/pool.c"
    "${_djinterp_sources}/modules/parsegen/c/compose.c"
    "${_djinterp_sources}/modules/parsegen/c/grammar.c"
    "${_djinterp_sources}/modules/parsegen/c/identity.c"
    "${_djinterp_sources}/modules/parsegen/c/lower.c"
    "${_djinterp_sources}/modules/parsegen/c/lr_automaton.c"
    "${_djinterp_sources}/modules/parsegen/c/lr_example.c"
    "${_djinterp_sources}/modules/parsegen/c/lr_grammar.c"
    "${_djinterp_sources}/modules/parsegen/c/lr_ielr.c"
    "${_djinterp_sources}/modules/parsegen/c/lr_io.c"
    "${_djinterp_sources}/modules/parsegen/c/lr_tables.c"
    "${_djinterp_sources}/modules/parsegen/c/settings.c"
    "${_djinterp_sources}/modules/parsegen/c/termset.c"
    "${_djinterp_sources}/modules/parsegen/c/glr.c"
    "${_djinterp_sources}/modules/parsegen/c/forest.c"
    "${_djinterp_sources}/modules/parsegen/c/kbest.c"
    "${_djinterp_sources}/modules/parsegen/c/abnf.c"
    "${_djinterp_sources}/modules/parsegen/c/abnf_check.c"
    "${_djinterp_sources}/modules/parsegen/c/abnf_reader.c"
    "${_djinterp_sources}/modules/parsegen/c/abnf_utf8.c"
    "${_djinterp_sources}/modules/parsegen/c/analysis.c")
find_package(Threads)
target_link_libraries(djinterp PRIVATE djinterp::cli)
djinterp_desc_gen_first(djinterp)

if(ZLIB_FOUND)
    target_link_libraries(djinterp PRIVATE ZLIB::ZLIB)
endif()

if(Threads_FOUND)
    target_link_libraries(djinterp PRIVATE Threads::Threads)
endif()
set_target_properties(djinterp PROPERTIES
    C_STANDARD          99
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS        OFF
    FOLDER              "djinterp")

if(MSVC)
    target_compile_options(djinterp PRIVATE /utf-8)
    target_compile_definitions(djinterp PRIVATE _CRT_SECURE_NO_WARNINGS)
else()
    target_compile_options(djinterp PRIVATE -Wall -Wextra -pedantic)

    if(UNIX AND NOT APPLE)
        target_compile_definitions(djinterp PRIVATE _XOPEN_SOURCE=700)
    endif()
endif()

# awk's djin (modules/interp/c/awk_djin.c), its command run among the
# program's (D_CFG_DJINTERP_AWK), where dawk's interpreter is built under
# it: where the C library declares popen in a strict ISO mode with
# _XOPEN_SOURCE=700, which the interpreter opens pipes with, its units and
# the regular expressions it matches with (c/util/dregex.c) compiled so, as
# dawk's host leaf builds them. Elsewhere - MSVC, and
# MinGW's strict mode, which name it _popen - awk's frame alone
include(CheckSymbolExists)
set(CMAKE_REQUIRED_DEFINITIONS -D_XOPEN_SOURCE=700)
check_symbol_exists(popen "stdio.h" DJINTERP_PROGRAM_HAS_POPEN)
unset(CMAKE_REQUIRED_DEFINITIONS)

set(_djinterp_awk_sources "")

if(DJINTERP_PROGRAM_HAS_POPEN)
    set(_dawk "${_djinterp_sources}/tools/dawk")
    set(_djinterp_awk_sources
        "${_djinterp_sources}/modules/interp/c/awk_djin.c"
        "${_dawk}/dframe_apply.c"
        "${_dawk}/dscan.c"
        "${_dawk}/dinterp.c"
        "${_dawk}/dparse.c"
        "${_dawk}/dlex.c"
        "${_dawk}/dvalue.c"
        "${_djinterp_sources}/c/util/dregex.c")

    target_sources(djinterp PRIVATE ${_djinterp_awk_sources})
    set_source_files_properties(${_djinterp_awk_sources} PROPERTIES
        COMPILE_DEFINITIONS _XOPEN_SOURCE=700)
    target_compile_definitions(djinterp PRIVATE D_CFG_DJINTERP_AWK=1)

    # dawk's units use the C library's mathematics, its own library where
    # it has one
    if(UNIX)
        target_link_libraries(djinterp PRIVATE m)
    endif()
else()
    message(STATUS "djinterp: awk's frame alone, and no awk run - the C "
                   "library declares no popen, which dawk's interpreter "
                   "opens pipes with")
endif()

# scripts (D_CFG_DJINTERP_SCRIPTS): a run with no command runs one - -c
# LINE, a FILE, or standard input, at the prompt where it is a terminal -
# with the interpreter (modules/interp/cpp), a C++11 preview, and the
# program's face on it (tools/djinterp/djinterp_script.cpp); and the regular
# expressions =~ matches with (c/util/dregex.c), where awk's units have not
# brought them. Built where a C++ compiler is found, unless
# DJINTERP_PROGRAM_SCRIPTS is off; elsewhere the 0.8 program, whose run
# needs a command
option(DJINTERP_PROGRAM_SCRIPTS
       "Build the djinterp program with the interpreter, where a C++ compiler is found"
       ON)
include(CheckLanguage)
check_language(CXX)

set(_djinterp_script_sources "")

if( (DJINTERP_PROGRAM_SCRIPTS) AND
    (CMAKE_CXX_COMPILER) )
    enable_language(CXX)
    set(_interp "${_djinterp_sources}/modules/interp/cpp")
    set(_djinterp_script_sources
        "${_djinterp_sources}/tools/djinterp/djinterp_script.cpp"
        "${_interp}/language.cpp"
        "${_interp}/evaluate.cpp"
        "${_interp}/djins.cpp")

    if(NOT DJINTERP_PROGRAM_HAS_POPEN)
        list(APPEND _djinterp_script_sources
             "${_djinterp_sources}/c/util/dregex.c")
    endif()

    target_sources(djinterp PRIVATE ${_djinterp_script_sources})
    target_compile_definitions(djinterp PRIVATE D_CFG_DJINTERP_SCRIPTS=1)
    set_target_properties(djinterp PROPERTIES
        CXX_STANDARD          11
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS        OFF)
elseif(DJINTERP_PROGRAM_SCRIPTS)
    message(STATUS "djinterp: no scripts - no C++ compiler, which the "
                   "interpreter is built with; a run needs a command")
endif()


#-------------------------------------------------------------------------------
# the runs
#-------------------------------------------------------------------------------

# djinterp_program_test
#   function: a run of the program, given a home of its own, `_home`: the
# runs of one home share the user's settings file, in the order ctest runs
# them, which FIXTURES keeps. With INPUT_FILE the run reads that file as its
# standard input: the answers a djin's command asks for.
function(djinterp_program_test _name _home)
    cmake_parse_arguments(PARSE_ARGV 2 _arg ""
        "STATUS;MATCHES;SETUP;NEEDS;OUTPUT_FILE;INPUT_FILE" "COMMAND")

    d_cli_add_test(${_name}
                   COMMAND     djinterp ${_arg_COMMAND}
                   STATUS      ${_arg_STATUS}
                   MATCHES     "${_arg_MATCHES}"
                   OUTPUT_FILE "${_arg_OUTPUT_FILE}"
                   INPUT_FILE  "${_arg_INPUT_FILE}")

    set(_folder "${CMAKE_CURRENT_BINARY_DIR}/homes/${_home}")

    set_tests_properties(${_name} PROPERTIES
        ENVIRONMENT "XDG_CONFIG_HOME=${_folder};APPDATA=${_folder};HOME=${_folder};DJINTERP_CLI_PLUGIN_STRICT_VERSION=;DJINTERP_PLUGIN_PATH=")

    if(_arg_SETUP)
        set_tests_properties(${_name} PROPERTIES
            FIXTURES_SETUP "${_arg_SETUP}")
    endif()

    if(_arg_NEEDS)
        set_tests_properties(${_name} PROPERTIES
            FIXTURES_REQUIRED "${_arg_NEEDS}")
    endif()
endfunction()

if(DJINTERP_PROGRAM_BUILD_TESTS)
    # the djin describers, on the program's own sources but its main and
    # commands, run by DTest. DTest's C face and what it calls beyond the
    # runtime's portable forms and filesys, which the kit links, are the
    # lists DTest keeps beside its library, less the units the program
    # compiles already (the stream), each compiled once
    get_target_property(_program_sources djinterp SOURCES)
    list(FILTER _program_sources EXCLUDE REGEX "tools/djinterp/djinterp_")

    # awk's djin and dawk's interpreter, and the interpreter of scripts, are
    # the program's alone
    if(_djinterp_awk_sources)
        list(REMOVE_ITEM _program_sources ${_djinterp_awk_sources})
    endif()

    if(_djinterp_script_sources)
        list(REMOVE_ITEM _program_sources ${_djinterp_script_sources})
    endif()
    include("${DJINTERP_ROOT}/build/cmake/djinterp/test_sources.cmake")
    set(_program_units "")
    foreach(_unit IN LISTS _program_sources)
        get_filename_component(_unit "${_unit}" ABSOLUTE)
        list(APPEND _program_units "${_unit}")
    endforeach()
    set(_dtest "")
    foreach(_unit IN LISTS DJINTERP_C_TEST_SOURCES
                           DJINTERP_C_TEST_REACHED_SOURCES)
        get_filename_component(_unit "${_unit}" ABSOLUTE)
        if(NOT _unit IN_LIST _program_units)
            list(APPEND _dtest "${_unit}")
        endif()
    endforeach()
    add_executable(djinterp_djin_desc_tests
        ${_program_sources}
        "${DJINTERP_ROOT}/tests/djinterp/modules/interp/c/djin_desc_tests.c"
        ${_dtest})
    target_link_libraries(djinterp_djin_desc_tests PRIVATE djinterp::cli)
    if(ZLIB_FOUND)
        target_link_libraries(djinterp_djin_desc_tests PRIVATE ZLIB::ZLIB)
    endif()
    if(Threads_FOUND)
        target_link_libraries(djinterp_djin_desc_tests PRIVATE Threads::Threads)
    endif()
    set_target_properties(djinterp_djin_desc_tests PROPERTIES
        C_STANDARD          99
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS        OFF)
    if(NOT MSVC)
        target_compile_options(djinterp_djin_desc_tests PRIVATE
                               -Wall -Wextra -pedantic)
        if(UNIX AND NOT APPLE)
            target_compile_definitions(djinterp_djin_desc_tests PRIVATE
                                       _XOPEN_SOURCE=700)
        endif()
    endif()
    add_test(NAME djinterp_djin_desc COMMAND djinterp_djin_desc_tests)
    djinterp_desc_gen_first(djinterp_djin_desc_tests)

    # desc's djin given to a session (DS159 A), on the program's sources,
    # which hold the djin and the sessions both
    add_executable(djinterp_desc_options_give_tests
        ${_program_sources}
        "${DJINTERP_ROOT}/tests/djinterp/c/desc/desc_options_give_tests.c"
        ${_dtest})
    target_link_libraries(djinterp_desc_options_give_tests PRIVATE
                          djinterp::cli)
    if(ZLIB_FOUND)
        target_link_libraries(djinterp_desc_options_give_tests PRIVATE
                              ZLIB::ZLIB)
    endif()
    if(Threads_FOUND)
        target_link_libraries(djinterp_desc_options_give_tests PRIVATE
                              Threads::Threads)
    endif()
    set_target_properties(djinterp_desc_options_give_tests PROPERTIES
        C_STANDARD          99
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS        OFF)
    if(NOT MSVC)
        target_compile_options(djinterp_desc_options_give_tests PRIVATE
                               -Wall -Wextra -pedantic)
        if(UNIX AND NOT APPLE)
            target_compile_definitions(djinterp_desc_options_give_tests
                                       PRIVATE _XOPEN_SOURCE=700)
        endif()
    endif()
    add_test(NAME djinterp_desc_options_give
             COMMAND djinterp_desc_options_give_tests)
    djinterp_desc_gen_first(djinterp_desc_options_give_tests)

    # desc's workbook (DS40 A, DS42 B), on the program's sources, which
    # hold the archive and compress modules; with zlib alone, since its
    # packages are DEFLATE'd
    if(ZLIB_FOUND)
        add_executable(djinterp_desc_book_tests
            ${_program_sources}
            "${DJINTERP_ROOT}/tests/djinterp/c/desc/desc_book_tests.c"
            ${_dtest})
        target_link_libraries(djinterp_desc_book_tests PRIVATE djinterp::cli)
        target_link_libraries(djinterp_desc_book_tests PRIVATE ZLIB::ZLIB)
        if(Threads_FOUND)
            target_link_libraries(djinterp_desc_book_tests PRIVATE
                                  Threads::Threads)
        endif()
        set_target_properties(djinterp_desc_book_tests PROPERTIES
            C_STANDARD          99
            C_STANDARD_REQUIRED ON
            C_EXTENSIONS        OFF)
        if(NOT MSVC)
            target_compile_options(djinterp_desc_book_tests PRIVATE
                                   -Wall -Wextra -pedantic)
            if(UNIX AND NOT APPLE)
                target_compile_definitions(djinterp_desc_book_tests PRIVATE
                                           _XOPEN_SOURCE=700)
            endif()
        endif()
        add_test(NAME djinterp_desc_book COMMAND djinterp_desc_book_tests)
        djinterp_desc_gen_first(djinterp_desc_book_tests)
    endif()

    # each test's home starts empty
    file(REMOVE_RECURSE "${CMAKE_CURRENT_BINARY_DIR}/homes")

    djinterp_program_test(djinterp_version plain
        COMMAND --version STATUS 0
        MATCHES "^djinterp [0-9]")
    djinterp_program_test(djinterp_list plain
        COMMAND list STATUS 0
        MATCHES "cli +- +settings only")
    djinterp_program_test(djinterp_describe plain
        COMMAND describe cli STATUS 0
        MATCHES "cli[.]plugin_strict_version +bool +true +D_CFG_CLI_PLUGIN_STRICT_VERSION")
    djinterp_program_test(djinterp_describe_none plain
        COMMAND describe nosuch STATUS 2
        MATCHES "describe: no djin is named 'nosuch'")
    # every core djin is registered, its settings read as the kit's are,
    # and awk's frame after them, named by awk's djin where the program has
    # it, after desc's; parse's six rows, in their order: the expression
    # core's three and its diagnostics' three; the first three each read
    # from every source, and a value each refuses said as the kit says one;
    # parsegen's six, in theirs: the slider, its names and its range, the
    # four caps, and their warnings; and event's one, whether two codes' keys
    # are compared, true only where the build compares them, so its runs take
    # a debug build's answer or a release build's
    if(DJINTERP_PROGRAM_HAS_POPEN)
        djinterp_program_test(djinterp_list_core plain
            COMMAND list STATUS 0
            MATCHES "^desc +[0-9][^ ]* +desc's natural language: its settings, and its word form\nawk +0[.]9[.]0 +awk programs, run by dawk\nparse +- +settings only\nparsegen +- +settings only\nenv_printer +- +settings only\nevent +- +settings only\nlog +- +settings only\n")
    else()
        djinterp_program_test(djinterp_list_core plain
            COMMAND list STATUS 0
            MATCHES "^desc +[0-9][^ ]* +desc's natural language: its settings, and its word form\nparse +- +settings only\nparsegen +- +settings only\nenv_printer +- +settings only\nevent +- +settings only\nlog +- +settings only\nawk +- +settings only\n")
    endif()
    # awk's frame: its four rows and their defaults, a line break written as
    # a settings file's escape; a row set from the command line, and read
    # with where it came from and the default under it
    djinterp_program_test(djinterp_describe_awk plain
        COMMAND describe awk STATUS 0
        MATCHES "\nsettings\n  awk[.]fs +text +\" \" +- +FS, the field separator: a space splits at runs of blanks\n  awk[.]ofs +text +\" \" +- +OFS, the output field separator\n  awk[.]rs +text +\"\\\\n\" +- +RS, the record separator: empty for paragraphs, longer for a regular expression\n  awk[.]ors +text +\"\\\\n\" +- +ORS, the output record separator\n$")
    djinterp_program_test(djinterp_get_awk plain
        COMMAND --awk.fs=: get awk.fs --show-origin
        STATUS 0
        MATCHES "^awk[.]fs = :  [(]command line[)]\n    default    \" \"   [(]default[)]\n$")
    # a default under the value in force, its line break written as the
    # file's escape, so that it keeps its line
    djinterp_program_test(djinterp_get_awk_under plain
        COMMAND --awk.rs=x get awk.rs --show-origin
        STATUS 0
        MATCHES "^awk[.]rs = x  [(]command line[)]\n    default    \"\\\\n\"   [(]default[)]\n$")
    # awk's run, where the program has awk's djin: over a file operand, and
    # over standard input where none is named; -F, -v, and the frame's rows
    # from the command line; the program's exit as the status; no program,
    # and one that does not parse, said. The records file is a text file,
    # CRLF in a Windows checkout, so a line may end in a carriage return
    if(DJINTERP_PROGRAM_HAS_POPEN)
        set(_records
            "${DJINTERP_ROOT}/tests/djinterp/tools/djinterp/awk_records.txt")

        djinterp_program_test(djinterp_describe_awk_run plain
            COMMAND describe awk STATUS 0
            MATCHES "\ncommands\n  run +run an awk program over the input or the files [[]raw block[]]\n")
        djinterp_program_test(djinterp_awk_run_file plain
            COMMAND awk run "{ print $2 }" "${_records}"
            STATUS 0
            MATCHES "^b\r?\nd\r?\n$")
        djinterp_program_test(djinterp_awk_run_stdin plain
            COMMAND awk run -F b "{ print $1 }"
            STATUS 0
            INPUT_FILE "${_records}"
            MATCHES "^a \r?\nc d\r?\n$")
        djinterp_program_test(djinterp_awk_run_assign plain
            COMMAND awk run -v x=7 "BEGIN { print x }"
            STATUS 0
            MATCHES "^7\n$")
        djinterp_program_test(djinterp_awk_run_rows plain
            COMMAND --awk.ofs=- awk run "{ print $1, $2 }" "${_records}"
            STATUS 0
            MATCHES "^a-b\r?\nc-d\r?\n$")
        djinterp_program_test(djinterp_awk_run_exit plain
            COMMAND awk run "BEGIN { exit 1 }"
            STATUS 1
            MATCHES "^$")
        djinterp_program_test(djinterp_awk_run_none plain
            COMMAND awk run
            STATUS 2
            MATCHES "awk run: no program: give one as a block, a text or -f FILE")
        djinterp_program_test(djinterp_awk_run_broken plain
            COMMAND awk run "{ print ( }"
            STATUS 2
            MATCHES "^awk run: ")
    endif()

    # scripts, where the program has the interpreter: a line, its yes and
    # its no; one that does not read and one naming no command, said at
    # their places; a file, the trouble of its second statement said at its
    # line and the third run; standard input, named and not; the prompt,
    # joining a line that does not end its script to the next, a comment
    # and a blank line running nothing, and a place counted from the line a
    # script of two lines began on; an input that ends inside a script,
    # what it lacks said; what chooses a script refused with a command, and
    # with each other; a file not there. The program's own commands in a
    # script: list and get as on the command line; describe's usage error
    # said at its place; set binding for the session, as get --show-origin
    # says, a set that is not NAME=VALUE said at its line, --section not
    # one of its options, and the user's file untouched, as a run after it
    # shows. With awk's djin, a raw block,
    # over a file and over standard input, named `-`; trouble said and the
    # next statement run; and its run under a set of the session's
    if(_djinterp_script_sources)
        set(_tests "${DJINTERP_ROOT}/tests/djinterp/tools/djinterp")

        djinterp_program_test(djinterp_script_line plain
            COMMAND -c "'a' < 'b'"
            STATUS 0
            MATCHES "^true\r?\n$")
        djinterp_program_test(djinterp_script_line_no plain
            COMMAND -c "'b' < 'a'"
            STATUS 1
            MATCHES "^false\r?\n$")
        djinterp_program_test(djinterp_script_unread plain
            COMMAND -c "1 <"
            STATUS 2
            MATCHES "^-c:1:4: error: an operand is missing before the end of the input\r?\n$")
        djinterp_program_test(djinterp_script_unknown plain
            COMMAND -c "nosuch x"
            STATUS 2
            MATCHES "^-c:1:1: error: no command is named 'nosuch'\r?\n$")
        djinterp_program_test(djinterp_script_file plain
            COMMAND "${_tests}/script_lines.txt"
            STATUS 1
            MATCHES "^true\r?\nfalse\r?\n[^\n]*script_lines[.]txt:5:1: error: no command is named 'nosuch'\r?\n$")
        djinterp_program_test(djinterp_script_input plain
            COMMAND -
            STATUS 1
            INPUT_FILE "${_tests}/script_lines.txt"
            MATCHES "^true\r?\nfalse\r?\n-:5:1: error: no command is named 'nosuch'\r?\n$")
        djinterp_program_test(djinterp_script_stdin plain
            COMMAND --quiet
            STATUS 1
            INPUT_FILE "${_tests}/script_lines.txt"
            MATCHES "^true\r?\nfalse\r?\n-:5:1: error: no command is named 'nosuch'\r?\n$")
        djinterp_program_test(djinterp_script_prompt plain
            COMMAND -i
            STATUS 1
            INPUT_FILE "${_tests}/script_prompt.txt"
            MATCHES "^true\r?\nfalse\r?\ndjinterp>      [.][.][.]> djinterp> djinterp> djinterp>      [.][.][.]> -:6:1: error: no command is named 'nosuch'\r?\ndjinterp> djinterp> \r?\n$")
        djinterp_program_test(djinterp_script_prompt_open plain
            COMMAND -i
            STATUS 2
            INPUT_FILE "${_tests}/script_open.txt"
            MATCHES "^djinterp> djinterp>      [.][.][.]> \r?\n-:2:14: error: an operand is missing before the end of the input\r?\n$")
        djinterp_program_test(djinterp_script_with_command plain
            COMMAND -c "'a' < 'b'" list
            STATUS 2
            MATCHES "list: -c is for a run with no command")
        djinterp_program_test(djinterp_script_excludes plain
            COMMAND -i "${_tests}/script_lines.txt"
            STATUS 2
            MATCHES "--interactive excludes SCRIPT")
        djinterp_program_test(djinterp_script_missing plain
            COMMAND "${_tests}/script_none.txt"
            STATUS 2
            MATCHES "error: cannot read '[^']*script_none[.]txt'")
        djinterp_program_test(djinterp_script_list plain
            COMMAND -c list
            STATUS 0
            MATCHES "^desc +[^ ]+ +desc's natural language")
        djinterp_program_test(djinterp_script_get plain
            COMMAND -c "get awk.fs"
            STATUS 0
            MATCHES "^awk[.]fs = \" \"\r?\n$")
        djinterp_program_test(djinterp_script_describe_none plain
            COMMAND -c "describe nosuch"
            STATUS 2
            MATCHES "^-c:1:1: error: describe: no djin is named 'nosuch'\r?\nTry 'djinterp describe --help' for more information[.]\r?\n$")
        djinterp_program_test(djinterp_script_set session
            COMMAND "${_tests}/script_set.txt"
            STATUS 2
            SETUP djinterp_session
            MATCHES "^awk[.]ofs = -  [(]command line[)]\r?\n    default    \" \"   [(]default[)]\r?\n[^\n]*script_set[.]txt:6:1: error: 'awk[.]ofs' is not NAME=VALUE\r?\n$")
        djinterp_program_test(djinterp_script_set_section plain
            COMMAND -c "set --section=x awk.ofs=-"
            STATUS 2
            MATCHES "^-c:1:1: error: djinterp set: The following argument was not expected: --section=x")
        djinterp_program_test(djinterp_script_set_file session
            COMMAND get --show-origin awk.ofs
            STATUS 0
            NEEDS djinterp_session
            MATCHES "^awk[.]ofs = \" \"  [(]default[)]\r?\n$")

        if(DJINTERP_PROGRAM_HAS_POPEN)
            djinterp_program_test(djinterp_script_awk plain
                COMMAND -c "awk run { print $2 } ${_records}"
                STATUS 0
                MATCHES "^b\r?\nd\r?\n$")
            djinterp_program_test(djinterp_script_awk_stdin plain
                COMMAND -c "awk run { print $1 } -"
                STATUS 0
                INPUT_FILE "${_records}"
                MATCHES "^a\r?\nc\r?\n$")
            djinterp_program_test(djinterp_script_awk_trouble plain
                COMMAND "${_tests}/script_awk.txt"
                STATUS 0
                MATCHES "^true\r?\n[^\n]*script_awk[.]txt:4:1: error: awk run: the program exited with 3\r?\n$")
            djinterp_program_test(djinterp_script_set_awk plain
                COMMAND "${_tests}/script_set_awk.txt"
                STATUS 0
                INPUT_FILE "${_records}"
                MATCHES "^a-b\r?\nc-d\r?\n$")
        endif()
    endif()
    djinterp_program_test(djinterp_describe_parse plain
        COMMAND describe parse STATUS 0
        MATCHES "\nsettings\n  parse[.]expr_max_depth +int +1000 +D_CFG_PARSE_EXPR_MAX_DEPTH +the depth guard: 1 to 65535, or unbounded\n  parse[.]expr_max_errors +int +16 +D_CFG_PARSE_EXPR_MAX_ERRORS +errors before a parse stops: 1 to 65535\n  parse[.]expr_error_order +choice +leftmost +D_CFG_PARSE_EXPR_ERROR_ORDER +which error is the error: leftmost or structure_first\n  parse[.]diag_text +bool +true +D_CFG_PARSE_DIAG_TEXT +whether diagnostics carry their text; on only where the build has it [(]D_CFG_PARSE_DIAG_TEXT[)]\n  parse[.]diag_facts +bool +true +D_CFG_PARSE_DIAG_FACTS +whether diagnostics carry their facts; on only where the build has them [(]D_CFG_PARSE_DIAG_FACTS[)]\n  parse[.]log +bool +true +D_CFG_PARSE_LOG +whether parse's diagnostics are written to the log; on only where the build has parse's log unit [(]D_CFG_PARSE_LOG[)]\n$")
    djinterp_program_test(djinterp_get_parse plain
        COMMAND --parse.expr_error_order=structure_first get
                parse.expr_max_errors parse.expr_error_order
        STATUS 0
        MATCHES "^parse[.]expr_max_errors = 16\nparse[.]expr_error_order = structure_first\n$")
    djinterp_program_test(djinterp_parse_named plain
        COMMAND --parse.expr_max_depth=unbounded get --show-origin
                parse.expr_max_depth
        STATUS 0
        MATCHES "^parse[.]expr_max_depth = unbounded  [(]command line[)]\n")
    djinterp_program_test(djinterp_parse_range plain
        COMMAND --parse.expr_max_errors=0 list STATUS 2
        MATCHES "^djinterp: error: --parse[.]expr_max_errors: '0' is not a value 'parse[.]expr_max_errors' takes\n")
    djinterp_program_test(djinterp_parse_choice plain
        COMMAND --parse.expr_error_order=first list STATUS 2
        MATCHES "^djinterp: error: --parse[.]expr_error_order: 'first' is not a value 'parse[.]expr_error_order' takes\n")
    djinterp_program_test(djinterp_get_core plain
        COMMAND --parse.expr_max_depth=7 get --show-origin
                parse.expr_max_depth
        STATUS 0
        MATCHES "^parse[.]expr_max_depth = 7  [(]command line[)]\n")
    djinterp_program_test(djinterp_describe_parsegen plain
        COMMAND describe parsegen STATUS 0
        MATCHES "\nsettings\n  parsegen[.]glr_binarize_from +int +never +D_CFG_PARSEGEN_GLR_BINARIZE_FROM +the shortest production a GLR parse binarizes: 1 to 4294967295, or all, auto or never\n  parsegen[.]glr_max_stack_nodes +int +4000000 +D_PARSEGEN_PARSE_DEFAULT_NODES +the most stack nodes a GLR parse makes: 1 to 4294967295\n  parsegen[.]glr_max_forest +int +8000000 +D_PARSEGEN_PARSE_DEFAULT_FOREST +the most forest nodes and families a GLR parse makes: 1 to 4294967295\n  parsegen[.]glr_max_empty_values +int +64 +D_PARSEGEN_PARSE_DEFAULT_EMPTY_VALUES +the most values one symbol's empty derivation takes: 1 to 4294967295\n  parsegen[.]glr_max_partials +int +4000000 +D_PARSEGEN_PARSE_DEFAULT_PARTIALS +the most partial reductions one position of a binarized parse holds: 1 to 4294967295\n  parsegen[.]glr_warnings +bool +true +- +whether a GLR parse warns of a cap far from its stock value\n$")
    djinterp_program_test(djinterp_get_parsegen plain
        COMMAND --parsegen.glr_binarize_from=5 --no-parsegen.glr_warnings get
                parsegen.glr_binarize_from parsegen.glr_max_forest
                parsegen.glr_warnings
        STATUS 0
        MATCHES "^parsegen[.]glr_binarize_from = 5\nparsegen[.]glr_max_forest = 8000000\nparsegen[.]glr_warnings = false\n$")
    djinterp_program_test(djinterp_parsegen_named plain
        COMMAND --parsegen.glr_binarize_from=auto get --show-origin
                parsegen.glr_binarize_from
        STATUS 0
        MATCHES "^parsegen[.]glr_binarize_from = auto  [(]command line[)]\n    default    never   [(]D_CFG_PARSEGEN_GLR_BINARIZE_FROM[)]\n$")
    djinterp_program_test(djinterp_parsegen_range plain
        COMMAND --parsegen.glr_max_partials=0 list STATUS 2
        MATCHES "^djinterp: error: --parsegen[.]glr_max_partials: '0' is not a value 'parsegen[.]glr_max_partials' takes\n")
    djinterp_program_test(djinterp_parsegen_choice plain
        COMMAND --parsegen.glr_binarize_from=some list STATUS 2
        MATCHES "^djinterp: error: --parsegen[.]glr_binarize_from: 'some' is not a value 'parsegen[.]glr_binarize_from' takes\n")
    djinterp_program_test(djinterp_describe_event plain
        COMMAND describe event STATUS 0
        MATCHES "\nsettings\n  event[.]key_check +bool +(true|false) +D_CFG_EVENT_KEY_CHECK +compare a code's key with the others' as it registers, where built\n$")
    djinterp_program_test(djinterp_get_event plain
        COMMAND --no-event.key_check get --show-origin event.key_check
        STATUS 0
        MATCHES "^event[.]key_check = false  [(]command line[)]\n    default    (true|false) +[(]D_CFG_EVENT_KEY_CHECK[)]\n$")
    djinterp_program_test(djinterp_event_kind plain
        COMMAND --event.key_check=some list STATUS 2
        MATCHES "^djinterp: error: --event[.]key_check: 'some' is not a value 'event[.]key_check' takes\n")

    # describe as JSON, of the shape it names first; a format it does not
    # write, and a command a djin does not have, refused
    djinterp_program_test(djinterp_describe_json plain
        COMMAND describe cli --format=json STATUS 0
        MATCHES "^[{]\n  \"format\": \"djinterp[.]describe/1[.]0\",\n  \"name\": \"cli\",\n  \"settings\": [{]\n.*\"plugin_strict_version\": [{]\n +\"value\": true,\n +\"source\": \"default\",.*\n[}]\n$")
    djinterp_program_test(djinterp_describe_format plain
        COMMAND describe cli --format=yaml STATUS 2
        MATCHES "describe: 'yaml' is not a format: text or json")
    djinterp_program_test(djinterp_describe_command plain
        COMMAND describe parse run STATUS 2
        MATCHES "describe: 'parse' has no command 'run'")

    # the description, as JSON, for the man pages and the wiki: the kit's
    # members, a core djin's setting among them, then the program's own
    djinterp_program_test(djinterp_help_json plain
        COMMAND help --format=json STATUS 0
        MATCHES "^[{]\n  \"format\": \"djinterp[.]help/1[.]0\",\n  \"program\": \"djinterp\",\n.*\"name\": \"parse[.]expr_max_depth\",\n.*  \"djins\": [[]\n.*\"name\": \"cli\",\n      \"settings_only\": true\n.*  \"reserved\": [[]\n    \"list\",\n.*\n  []]\n[}]\n$")
    djinterp_program_test(djinterp_help_json_command plain
        COMMAND help set --format=json STATUS 0
        MATCHES "  \"command\": [{]\n    \"name\": \"set\",\n    \"path\": \"djinterp set\",\n")

    djinterp_program_test(djinterp_get plain
        COMMAND get cli.plugin_strict_version STATUS 0
        MATCHES "^cli[.]plugin_strict_version = true\n$")
    djinterp_program_test(djinterp_get_every plain
        COMMAND get STATUS 0
        MATCHES "cli[.]plugin_strict_version = true")
    djinterp_program_test(djinterp_get_origin plain
        COMMAND --cli.plugin_strict_version=false get --show-origin
                cli.plugin_strict_version
        STATUS 0
        MATCHES "= false  [(]command line[)]\n    default    true   [(]D_CFG_CLI_PLUGIN_STRICT_VERSION[)]")
    djinterp_program_test(djinterp_get_none plain
        COMMAND get cli.nosuch STATUS 2
        MATCHES "error: no setting is named 'cli.nosuch'")
    djinterp_program_test(djinterp_set_refused plain
        COMMAND set cli.plugin_strict_version=maybe STATUS 2
        MATCHES "'maybe' is not a value 'cli.plugin_strict_version' takes")
    djinterp_program_test(djinterp_set_shape plain
        COMMAND set nothing STATUS 2
        MATCHES "set: 'nothing' is not NAME=VALUE")

    # a name whose first part names no djin, said so, by set and by the
    # command line, the latter through the argument parser's setting hook
    djinterp_program_test(djinterp_set_djin plain
        COMMAND set nosuch.depth=1 STATUS 2
        MATCHES "error: no djin is named 'nosuch'")
    djinterp_program_test(djinterp_setting_djin plain
        COMMAND --nosuch.depth=1 list STATUS 2
        MATCHES "^djinterp: error: --nosuch[.]depth: no djin is named 'nosuch'\n")
    djinterp_program_test(djinterp_setting_after plain
        COMMAND list --parse.expr_max_depth=7 STATUS 0
        MATCHES "parse +- +settings only")

    # set, then read back from the file; then set again over it
    djinterp_program_test(djinterp_set written
        COMMAND set cli.plugin_strict_version=false STATUS 0
        SETUP djinterp_written)
    djinterp_program_test(djinterp_set_read written
        COMMAND get --show-origin cli.plugin_strict_version STATUS 0
        MATCHES "^cli[.]plugin_strict_version = false  [(]file[)]"
        NEEDS djinterp_written SETUP djinterp_read)
    djinterp_program_test(djinterp_set_again written
        COMMAND set cli.plugin_strict_version=true STATUS 0
        NEEDS djinterp_read SETUP djinterp_again)
    djinterp_program_test(djinterp_set_replaced written
        COMMAND get --show-origin cli.plugin_strict_version STATUS 0
        MATCHES "^cli[.]plugin_strict_version = true  [(]file[)]\n    default"
        NEEDS djinterp_again)

    # the user's file under the command line
    djinterp_program_test(djinterp_set_under written
        COMMAND --no-cli.plugin_strict_version get --show-origin
                cli.plugin_strict_version
        STATUS 0
        MATCHES "= false  [(]command line[)]\n    under it   true   [(]file[)]"
        NEEDS djinterp_again)

    # the file's sections: another program's passed over, the program's
    # own read; every program's lines written before the first header, and
    # the program's section after them said; the file read without
    # sections, its headers said so, and still written in its sections.
    # The home starts empty at each run of the suite, not at configuring
    # alone.
    add_test(NAME djinterp_section_fresh
             COMMAND "${CMAKE_COMMAND}" -E remove_directory
                     "${CMAKE_CURRENT_BINARY_DIR}/homes/sections")
    set_tests_properties(djinterp_section_fresh PROPERTIES
        FIXTURES_SETUP djinterp_section_fresh)
    djinterp_program_test(djinterp_section_other sections
        COMMAND set --section=vparse cli.plugin_strict_version=false
        STATUS 0
        NEEDS djinterp_section_fresh SETUP djinterp_section_a)
    djinterp_program_test(djinterp_section_passed sections
        COMMAND get --show-origin cli.plugin_strict_version STATUS 0
        MATCHES "^cli[.]plugin_strict_version = true  [(]D_CFG_"
        NEEDS djinterp_section_a SETUP djinterp_section_b)
    djinterp_program_test(djinterp_section_own sections
        COMMAND set --section=djinterp cli.plugin_strict_version=false
        STATUS 0
        NEEDS djinterp_section_b SETUP djinterp_section_c)
    djinterp_program_test(djinterp_section_read sections
        COMMAND get --show-origin cli.plugin_strict_version STATUS 0
        MATCHES "^cli[.]plugin_strict_version = false  [(]file[)]"
        NEEDS djinterp_section_c SETUP djinterp_section_d)
    djinterp_program_test(djinterp_section_shared sections
        COMMAND set cli.plugin_strict_version=true STATUS 0
        MATCHES "settings:3: warning: this line sets 'cli[.]plugin_strict_version' too, and [[]vparse[]] reads it after the new one\n.*settings:6: warning: this line sets 'cli[.]plugin_strict_version' too, and [[]djinterp[]] reads it after the new one"
        NEEDS djinterp_section_d SETUP djinterp_section_e)
    djinterp_program_test(djinterp_section_flat sections
        COMMAND get cli.plugin_strict_version STATUS 0
        MATCHES "settings:2: warning: '[[]vparse[]]' is a section's header, and this run reads the file without sections"
        NEEDS djinterp_section_e SETUP djinterp_section_f)
    set_property(TEST djinterp_section_flat APPEND PROPERTY
        ENVIRONMENT "DJINTERP_CLI_SETTINGS_SECTIONS=false")
    # a run that reads the file as one part still writes in its sections:
    # [vparse]'s line replaced, and every program's lines left alone
    djinterp_program_test(djinterp_section_flat_set sections
        COMMAND set --section=vparse cli.plugin_strict_version=true STATUS 0
        NEEDS djinterp_section_f SETUP djinterp_section_g)
    set_property(TEST djinterp_section_flat_set APPEND PROPERTY
        ENVIRONMENT "DJINTERP_CLI_SETTINGS_SECTIONS=false")
    djinterp_program_test(djinterp_section_flat_kept sections
        COMMAND get --show-origin cli.plugin_strict_version STATUS 0
        MATCHES "^cli[.]plugin_strict_version = false  [(]file[)]\n"
        NEEDS djinterp_section_g)
    djinterp_program_test(djinterp_section_name plain
        COMMAND set --section=a/b cli.plugin_strict_version=true STATUS 2
        MATCHES "set: --section: 'a/b' is not a program's name")

    # another program's settings: refused, with a note, unless --unchecked,
    # which writes them as given, each said, a value quoted where it must
    # be, and replaces a line of its own as any setting's; a djin this
    # program has, or a name out of shape, is refused even so
    add_test(NAME djinterp_unchecked_fresh
             COMMAND "${CMAKE_COMMAND}" -E remove_directory
                     "${CMAKE_CURRENT_BINARY_DIR}/homes/unchecked")
    set_tests_properties(djinterp_unchecked_fresh PROPERTIES
        FIXTURES_SETUP djinterp_unchecked_fresh)
    djinterp_program_test(djinterp_unchecked_refused unchecked
        COMMAND set bitwisedom.keys=paths STATUS 2
        MATCHES "error: no djin is named 'bitwisedom'\n.*note: --unchecked writes another program's setting as given"
        NEEDS djinterp_unchecked_fresh SETUP djinterp_unchecked_a)
    djinterp_program_test(djinterp_unchecked_written unchecked
        COMMAND set --unchecked --section=bitwisedom bitwisedom.keys=paths
                "bitwisedom.note=a #b"
        STATUS 0
        MATCHES "warning: 'bitwisedom[.]keys' is written unchecked: no djin of this program's has it, and the program that reads it judges it when it runs\ndjinterp: warning: 'bitwisedom[.]note' is written unchecked"
        NEEDS djinterp_unchecked_a SETUP djinterp_unchecked_b)
    add_test(NAME djinterp_unchecked_file
             COMMAND "${CMAKE_COMMAND}" -E cat
                     "${CMAKE_CURRENT_BINARY_DIR}/homes/unchecked/djinterp/settings")
    set_tests_properties(djinterp_unchecked_file PROPERTIES
        PASS_REGULAR_EXPRESSION "^[[]bitwisedom[]]\nbitwisedom[.]keys = paths\nbitwisedom[.]note = \"a #b\"\n$"
        FIXTURES_REQUIRED djinterp_unchecked_b
        FIXTURES_SETUP    djinterp_unchecked_c)
    djinterp_program_test(djinterp_unchecked_replaced unchecked
        COMMAND set --unchecked --section=bitwisedom bitwisedom.keys=names
        STATUS 0
        NEEDS djinterp_unchecked_c SETUP djinterp_unchecked_d)
    add_test(NAME djinterp_unchecked_file_again
             COMMAND "${CMAKE_COMMAND}" -E cat
                     "${CMAKE_CURRENT_BINARY_DIR}/homes/unchecked/djinterp/settings")
    set_tests_properties(djinterp_unchecked_file_again PROPERTIES
        PASS_REGULAR_EXPRESSION "^[[]bitwisedom[]]\nbitwisedom[.]note = \"a #b\"\nbitwisedom[.]keys = names\n$"
        FIXTURES_REQUIRED djinterp_unchecked_d)
    djinterp_program_test(djinterp_unchecked_known plain
        COMMAND set --unchecked cli.nosuch=1 STATUS 2
        MATCHES "error: no setting is named 'cli[.]nosuch'")
    djinterp_program_test(djinterp_unchecked_shape plain
        COMMAND set --unchecked bitwisedom.ke-ys=1 STATUS 2
        MATCHES "error: 'bitwisedom[.]ke-ys' is not a setting's full name")

    # desc's djin, a command group of the program's (DS39 A): its command
    # described; its word form (DS38 B) asked about a noun and a verb, the
    # answers a file each, and what it settled; the noun's check, its
    # constructions read with a cost where their lines have one, and what
    # desc reads that was not said (DS102 A, DS104 A); an answer it does not
    # take, asked again; answers that end first; a category it does not
    # know, and no word
    set(_answers "${DJINTERP_ROOT}/tests/djinterp/tools/djinterp")

    djinterp_program_test(djinterp_describe_desc plain
        COMMAND describe desc form STATUS 0
        MATCHES "^desc form\n  ask about a word, and settle its lexicon line\n$")
    djinterp_program_test(djinterp_desc_form_help plain
        COMMAND desc form --help STATUS 0
        MATCHES "^Usage: djinterp desc form [[]OPTION[]][.][.][.] [[]WORD[]]\n.*--category=CATEGORY.*--sheet=FILE")
    djinterp_program_test(djinterp_desc_form_noun plain
        COMMAND desc form box --category=noun STATUS 0
        INPUT_FILE "${_answers}/desc_form_box.txt"
        MATCHES "\n# lexicon\nnoun box gloss=\"a thing to keep things in\"\n# corpus\na box is here\ntwo boxes are here\nthe box is here\n.*\nyou see it with the box\n.*\nthe box box is here\n.*\nx how much box is here[?]\n# review\n.*\nfound\tdesc reads: much box is here; desc reads: box is here [(]cost 1[)]; desc reads: some box is here; not said: how much box is here[?]; \n")
    djinterp_program_test(djinterp_desc_form_verb plain
        COMMAND desc form lift --category=verb STATUS 0
        INPUT_FILE "${_answers}/desc_form_lift.txt"
        MATCHES "\n# lexicon\nverb lift frame=obj[?] gloss=\"make go up\"\n# corpus\nyou lift\nyou lift it\nx you lift that it is empty\n")
    # parsegen's rows, read by the parses the form's check makes: a cap of
    # one forest node, from the environment, under which desc reads none of
    # the noun's sentences, and the check says so of each
    djinterp_program_test(djinterp_desc_form_capped plain
        COMMAND desc form box --category=noun STATUS 0
        INPUT_FILE "${_answers}/desc_form_box.txt"
        MATCHES "\n# review\n.*\nfound\tdesc does not read: a box is here; desc does not read: two boxes are here; ")
    set_property(TEST djinterp_desc_form_capped APPEND PROPERTY
        ENVIRONMENT "DJINTERP_PARSEGEN_GLR_MAX_FOREST=1")
    djinterp_program_test(djinterp_desc_form_taken plain
        COMMAND desc form box --category=noun STATUS 0
        INPUT_FILE "${_answers}/desc_form_taken.txt"
        MATCHES "\nnot taken: pick choices by name or number, or none\n\n\\[noun[.]type\\] ")
    djinterp_program_test(djinterp_desc_form_unsettled plain
        COMMAND desc form box --category=noun STATUS 1
        INPUT_FILE "${_answers}/desc_form_none.txt"
        MATCHES "djinterp: error: desc form: the answers ended before the word was settled\n")
    djinterp_program_test(djinterp_desc_form_category plain
        COMMAND desc form box --category=thing STATUS 2
        MATCHES "^djinterp: error: desc form: 'thing' is not a category: verb, noun, adjective or adverb\n$")
    djinterp_program_test(djinterp_desc_form_word plain
        COMMAND desc form --category=noun STATUS 2
        MATCHES "^djinterp: error: desc form: a word and its category, each shorter than 64 bytes, or --sheet\n$")

    # a word in French (DS127 A), by --language and by desc.language: its
    # gender asked first, what it means, its line; and a language desc is not
    # built with, refused
    djinterp_program_test(djinterp_desc_form_french plain
        COMMAND desc form lune --category=noun --language=fr STATUS 0
        INPUT_FILE "${_answers}/desc_form_lune.txt"
        MATCHES "^\n\\[noun[.]gender\\] Lequel se dit [?]\n.*\n# lexicon\nnoun lune f sense=moon gloss=\"une chose\"\n# corpus\nil y a une lune\n")
    djinterp_program_test(djinterp_desc_form_french_setting plain
        COMMAND desc form lune --category=noun STATUS 0
        INPUT_FILE "${_answers}/desc_form_lune.txt"
        MATCHES "\n# lexicon\nnoun lune f sense=moon gloss=\"une chose\"\n")
    set_property(TEST djinterp_desc_form_french_setting APPEND PROPERTY
        ENVIRONMENT "DJINTERP_DESC_LANGUAGE=fr")
    djinterp_program_test(djinterp_desc_form_language plain
        COMMAND desc form box --category=noun --language=de STATUS 2
        MATCHES "^djinterp: error: desc form: --language takes the tag of a language desc is built with: en or fr\n$")

    # its batch run over a review Sheet (DS34 A, DS42 B), with zlib alone,
    # since a Sheet's parts are DEFLATE'd
    if(ZLIB_FOUND)
        # each Sheet made
        # from text parts: one with no Verbs tab, which the run makes and sets
        # up, every verb waiting at its first question, and a Nouns tab for its
        # noun (DS102 A); the same with --category=noun, the Nouns tab alone;
        # one with a Verbs tab, a verb settled and its review row written back
        # to the Words tab, one waiting at an answer not taken; the settled verb
        # refuses one phrase, written unquoted, which the run counts (DS72 A);
        # that Sheet run again, and its strings read; one with a Nouns tab
        # too, its noun settled, its line and what its check found written
        # back; and what --sheet refuses
        set(_sheets "${CMAKE_CURRENT_BINARY_DIR}/sheets")
        set(_make_sheet "${_answers}/sheet/make_sheet.cmake")

        add_test(NAME djinterp_desc_sheet_make
                 COMMAND "${CMAKE_COMMAND}" "-DOUT=${_sheets}/new.xlsx"
                         -P "${_make_sheet}")
        add_test(NAME djinterp_desc_sheet_make_verbs
                 COMMAND "${CMAKE_COMMAND}" "-DOUT=${_sheets}/verbs.xlsx"
                         -DVERBS=ON -P "${_make_sheet}")
        add_test(NAME djinterp_desc_sheet_make_nouns
                 COMMAND "${CMAKE_COMMAND}" "-DOUT=${_sheets}/nouns.xlsx"
                         -DVERBS=ON -DNOUNS=ON -P "${_make_sheet}")
        add_test(NAME djinterp_desc_sheet_make_one
                 COMMAND "${CMAKE_COMMAND}" "-DOUT=${_sheets}/one.xlsx"
                         -P "${_make_sheet}")
        set_tests_properties(djinterp_desc_sheet_make
                             djinterp_desc_sheet_make_verbs
                             djinterp_desc_sheet_make_nouns
                             djinterp_desc_sheet_make_one PROPERTIES
            FIXTURES_SETUP djinterp_desc_sheets)
        djinterp_program_test(djinterp_desc_sheet_setup plain
            COMMAND desc form "--sheet=${_sheets}/new.xlsx" STATUS 1
            NEEDS djinterp_desc_sheets
            MATCHES "^verbs: 2, 0 settled, 2 waiting for answers [(]their Next[)]\nnouns: 1, 0 settled, 1 waiting for answers [(]their Next[)]\n$")
        djinterp_program_test(djinterp_desc_sheet_class plain
            COMMAND desc form "--sheet=${_sheets}/one.xlsx" --category=noun
                    STATUS 1
            NEEDS djinterp_desc_sheets
            MATCHES "^nouns: 1, 0 settled, 1 waiting for answers [(]their Next[)]\n$")
        djinterp_program_test(djinterp_desc_sheet_run plain
            COMMAND desc form "--sheet=${_sheets}/verbs.xlsx" STATUS 1
            NEEDS djinterp_desc_sheets SETUP djinterp_desc_sheet_ran
            MATCHES "^verbs: 2, 1 settled, 1 waiting for answers [(]their Next[)]\nnouns: 1, 0 settled, 1 waiting for answers [(]their Next[)]\nrefused, by the settled verbs: since 1\n$")
        djinterp_program_test(djinterp_desc_sheet_nouns plain
            COMMAND desc form "--sheet=${_sheets}/nouns.xlsx" STATUS 1
            NEEDS djinterp_desc_sheets SETUP djinterp_desc_sheet_nouned
            MATCHES "^verbs: 2, 1 settled, 1 waiting for answers [(]their Next[)]\nnouns: 1, 1 settled, 0 waiting for answers [(]their Next[)]\nrefused, by the settled verbs: since 1\n$")
        add_test(NAME djinterp_desc_sheet_nouns_open
                 COMMAND "${CMAKE_COMMAND}" -E make_directory
                         "${_sheets}/nouns")
        add_test(NAME djinterp_desc_sheet_nouns_unzip
                 COMMAND "${CMAKE_COMMAND}" -E chdir "${_sheets}/nouns"
                         "${CMAKE_COMMAND}" -E tar xf ../nouns.xlsx)
        set_tests_properties(djinterp_desc_sheet_nouns_open PROPERTIES
            FIXTURES_REQUIRED djinterp_desc_sheet_nouned
            FIXTURES_SETUP    djinterp_desc_sheet_nouns_dir)
        set_tests_properties(djinterp_desc_sheet_nouns_unzip PROPERTIES
            FIXTURES_REQUIRED djinterp_desc_sheet_nouns_dir
            FIXTURES_SETUP    djinterp_desc_sheet_nouns_opened)
        add_test(NAME djinterp_desc_sheet_nouns_strings
                 COMMAND "${CMAKE_COMMAND}" -E cat
                         "${_sheets}/nouns/xl/sharedStrings.xml")
        set_tests_properties(djinterp_desc_sheet_nouns_strings PROPERTIES
            FIXTURES_REQUIRED djinterp_desc_sheet_nouns_opened
            PASS_REGULAR_EXPRESSION "<si><t xml:space=\"preserve\">noun box gloss=&quot;a thing to keep things in&quot;</t></si>.*<si><t xml:space=\"preserve\">desc reads: much box is here; desc reads: box is here [(]cost 1[)]; desc reads: some box is here; not said: how much box is here[?];</t></si>")
        djinterp_program_test(djinterp_desc_sheet_again plain
            COMMAND desc form "--sheet=${_sheets}/verbs.xlsx" STATUS 1
            NEEDS djinterp_desc_sheet_ran SETUP djinterp_desc_sheet_again
            MATCHES "^verbs: 2, 1 settled, 1 waiting")
        add_test(NAME djinterp_desc_sheet_open
                 COMMAND "${CMAKE_COMMAND}" -E chdir "${_sheets}"
                         "${CMAKE_COMMAND}" -E tar xf verbs.xlsx)
        set_tests_properties(djinterp_desc_sheet_open PROPERTIES
            FIXTURES_REQUIRED djinterp_desc_sheet_again
            FIXTURES_SETUP    djinterp_desc_sheet_opened)
        add_test(NAME djinterp_desc_sheet_strings
                 COMMAND "${CMAKE_COMMAND}" -E cat
                         "${_sheets}/xl/sharedStrings.xml")
        set_tests_properties(djinterp_desc_sheet_strings PROPERTIES
            FIXTURES_REQUIRED djinterp_desc_sheet_opened
            PASS_REGULAR_EXPRESSION "<si><t xml:space=\"preserve\">Form line</t></si>.*<si><t xml:space=\"preserve\">verb carry frame=obj[?] refuses=since gloss=&quot;hold while moving&quot;</t></si>")
        djinterp_program_test(djinterp_desc_sheet_word plain
            COMMAND desc form carry --sheet=any.xlsx STATUS 2
            MATCHES "^djinterp: error: desc form: --sheet asks about the Sheet's words: no word with it, and a category, if one, of verb, noun, adjective or adverb\n$")
        djinterp_program_test(djinterp_desc_sheet_category plain
            COMMAND desc form --sheet=any.xlsx --category=thing STATUS 2
            MATCHES "^djinterp: error: desc form: --sheet asks about the Sheet's words: no word with it, and a category, if one, of verb, noun, adjective or adverb\n$")
        djinterp_program_test(djinterp_desc_sheet_missing plain
            COMMAND desc form "--sheet=${_sheets}/nosuch.xlsx" STATUS 2
            MATCHES "^djinterp: error: desc form: .*nosuch[.]xlsx: No such file or directory\n$")
        djinterp_program_test(djinterp_desc_sheet_not_zip plain
            COMMAND desc form "--sheet=${_answers}/desc_form_box.txt" STATUS 2
            MATCHES "^djinterp: error: desc form: .*desc_form_box[.]txt: not a zip archive this build reads")

        # a Sheet's settled lines into a tree (DS74 A): a Sheet whose third
        # verb, stash, no core has; a tree whose core.lex has carry with
        # another line, left as it was without --replace, then each line put
        # in its place with it, carry's frames made by hand and its to=bare
        # kept (DS116 B, DS207 A), and the file read; the run again, every
        # line the same; and a tree whose domain's file has stash, left to it
        set(_sheet_trees "${CMAKE_CURRENT_BINARY_DIR}/sheet_trees")
        set(_make_tree "${_answers}/tree/make_tree.cmake")

        add_test(NAME djinterp_desc_sheet_tree_make
                 COMMAND "${CMAKE_COMMAND}" "-DOUT=${_sheets}/tree.xlsx"
                         -DVERBS=TREE -P "${_make_sheet}")
        add_test(NAME djinterp_desc_sheet_tree_one
                 COMMAND "${CMAKE_COMMAND}" "-DOUT=${_sheet_trees}/one"
                         -P "${_make_tree}")
        add_test(NAME djinterp_desc_sheet_tree_stacked
                 COMMAND "${CMAKE_COMMAND}" "-DOUT=${_sheet_trees}/stacked"
                         -DSTASH=stack -P "${_make_tree}")
        set_tests_properties(djinterp_desc_sheet_tree_make
                             djinterp_desc_sheet_tree_one
                             djinterp_desc_sheet_tree_stacked PROPERTIES
            FIXTURES_SETUP djinterp_desc_sheet_trees)
        djinterp_program_test(djinterp_desc_sheet_tree_kept plain
            COMMAND desc form "--sheet=${_sheets}/tree.xlsx"
                    "--tree=${_sheet_trees}/one" STATUS 2
            NEEDS djinterp_desc_sheet_trees SETUP djinterp_desc_sheet_tree_k
            MATCHES "^verbs: 3, 2 settled, 1 waiting for answers [(]their Next[)]\nnouns: 1, 0 settled, 1 waiting for answers [(]their Next[)]\nrefused, by the settled verbs: since 2\ndjinterp: error: desc form: [^\n]*core[.]lex has 1 of the settled words with another line, so it is left as it was; --replace puts each settled line in its place: carry\n$")
        djinterp_program_test(djinterp_desc_sheet_tree_replace plain
            COMMAND desc form "--sheet=${_sheets}/tree.xlsx"
                    "--tree=${_sheet_trees}/one" --replace STATUS 1
            NEEDS djinterp_desc_sheet_tree_k SETUP djinterp_desc_sheet_tree_r
            MATCHES "\n# tree\n[^\n]*core[.]lex: 1 written, 1 replaced, 0 the same\n$")
        add_test(NAME djinterp_desc_sheet_tree_file
                 COMMAND "${CMAKE_COMMAND}" -E cat
                         "${_sheet_trees}/one/res/desc/en/core.lex")
        set_tests_properties(djinterp_desc_sheet_tree_file PROPERTIES
            FIXTURES_REQUIRED djinterp_desc_sheet_tree_r
            FIXTURES_SETUP    djinterp_desc_sheet_tree_f
            PASS_REGULAR_EXPRESSION "\r?\n# ---- doings\r?\nverb carry frame=obj[?] frame=\"obj to>to[+]\" frame=\"obj to\" frame=\"obj comp\" to=bare refuses=since gloss=\"hold while moving\"\r?\nverb stash frame=obj[?] refuses=since gloss=\"put away to keep\"\r?\n\r?\n# ==== djinterp")
        djinterp_program_test(djinterp_desc_sheet_tree_same plain
            COMMAND desc form "--sheet=${_sheets}/tree.xlsx"
                    "--tree=${_sheet_trees}/one" STATUS 1
            NEEDS djinterp_desc_sheet_tree_f SETUP djinterp_desc_sheet_tree_s
            MATCHES "\n# tree\n[^\n]*core[.]lex: 0 written, 0 replaced, 2 the same\n$")
        djinterp_program_test(djinterp_desc_sheet_tree_left plain
            COMMAND desc form "--sheet=${_sheets}/tree.xlsx"
                    "--tree=${_sheet_trees}/stacked" --replace STATUS 1
            NEEDS djinterp_desc_sheet_tree_s
            MATCHES "\n# tree\n[^\n]*core[.]lex: 0 written, 1 replaced, 0 the same\nleft, another of the tree's [.]lex files has them: stash\n$")
    endif()

    # its word added to a tree at run time (DS51 B): a tree made from the
    # lexicons beside its script; a noun added to its core.lex, in its place
    # in the common core, and the file read; the same word refused, then
    # replaced with --replace; a word whose gloss needs the first, refused
    # without the tree, read with desc.tree naming it, and added to a
    # domain's file with --tree; and what --tree, --domain and --replace
    # refuse; the files read take a checkout's "\r\n" too
    set(_trees "${CMAKE_CURRENT_BINARY_DIR}/trees")
    set(_tree_lex "${_trees}/one/res/desc/en")

    add_test(NAME djinterp_desc_tree_make
             COMMAND "${CMAKE_COMMAND}" "-DOUT=${_trees}/one"
                     -P "${_answers}/tree/make_tree.cmake")
    set_tests_properties(djinterp_desc_tree_make PROPERTIES
        FIXTURES_SETUP djinterp_desc_tree_made)
    djinterp_program_test(djinterp_desc_tree_add plain
        COMMAND desc form blicket --category=noun "--tree=${_trees}/one"
        STATUS 0 INPUT_FILE "${_answers}/desc_form_blicket.txt"
        NEEDS djinterp_desc_tree_made SETUP djinterp_desc_tree_added
        MATCHES "\n# lexicon\nnoun blicket gloss=\"a small thing\"\n.*\n# written\n[^\n]*core[.]lex, line 13\n$")
    add_test(NAME djinterp_desc_tree_file
             COMMAND "${CMAKE_COMMAND}" -E cat "${_tree_lex}/core.lex")
    set_tests_properties(djinterp_desc_tree_file PROPERTIES
        FIXTURES_REQUIRED djinterp_desc_tree_added
        FIXTURES_SETUP    djinterp_desc_tree_read
        PASS_REGULAR_EXPRESSION "\r?\n# ---- things\r?\nnoun apple gloss=\"a round fruit\"\r?\nnoun blicket gloss=\"a small thing\"\r?\nnoun cherry gloss=\"a small round fruit\"\r?\n\r?\n# ---- doings\r?\n")
    djinterp_program_test(djinterp_desc_tree_has plain
        COMMAND desc form blicket --category=noun "--tree=${_trees}/one"
        STATUS 2 INPUT_FILE "${_answers}/desc_form_blicket_again.txt"
        NEEDS djinterp_desc_tree_read SETUP djinterp_desc_tree_had
        MATCHES "djinterp: error: desc form: [^\n]*core[.]lex, line 13, has the word already; --replace puts the new line in its place\n$")
    djinterp_program_test(djinterp_desc_tree_replace plain
        COMMAND desc form blicket --category=noun "--tree=${_trees}/one"
                --replace
        STATUS 0 INPUT_FILE "${_answers}/desc_form_blicket_again.txt"
        NEEDS djinterp_desc_tree_had SETUP djinterp_desc_tree_replaced
        MATCHES "\n# replaced\n[^\n]*core[.]lex, line 13\n$")
    add_test(NAME djinterp_desc_tree_file_replaced
             COMMAND "${CMAKE_COMMAND}" -E cat "${_tree_lex}/core.lex")
    set_tests_properties(djinterp_desc_tree_file_replaced PROPERTIES
        FIXTURES_REQUIRED djinterp_desc_tree_replaced
        FIXTURES_SETUP    djinterp_desc_tree_reread
        PASS_REGULAR_EXPRESSION "\r?\nnoun apple gloss=\"a round fruit\"\r?\nnoun blicket gloss=\"a small box\"\r?\nnoun cherry ")
    djinterp_program_test(djinterp_desc_tree_unknown plain
        COMMAND desc form glorp --category=noun
        STATUS 1 INPUT_FILE "${_answers}/desc_form_glorp.txt"
        MATCHES "\nnot taken: say it in words the lexicon has; it lacks: 'blicket'\n")
    djinterp_program_test(djinterp_desc_tree_setting plain
        COMMAND desc form glorp --category=noun
        STATUS 0 INPUT_FILE "${_answers}/desc_form_glorp.txt"
        NEEDS djinterp_desc_tree_reread SETUP djinterp_desc_tree_set
        MATCHES "\n# lexicon\nnoun glorp gloss=\"something like a blicket\"\n# corpus\n")
    set_property(TEST djinterp_desc_tree_setting APPEND PROPERTY
        ENVIRONMENT "DJINTERP_DESC_TREE=${_trees}/one")
    djinterp_program_test(djinterp_desc_tree_domain plain
        COMMAND desc form glorp --category=noun "--tree=${_trees}/one"
                --domain=container.stack
        STATUS 0 INPUT_FILE "${_answers}/desc_form_glorp.txt"
        NEEDS djinterp_desc_tree_set SETUP djinterp_desc_tree_domained
        MATCHES "\n# written\n[^\n]*container[.]stack[.]lex, line 5\n$")
    add_test(NAME djinterp_desc_tree_file_domain
             COMMAND "${CMAKE_COMMAND}" -E cat
                     "${_tree_lex}/container.stack.lex")
    set_tests_properties(djinterp_desc_tree_file_domain PROPERTIES
        FIXTURES_REQUIRED djinterp_desc_tree_domained
        PASS_REGULAR_EXPRESSION "\r?\n@domain container[.]stack\r?\n\r?\nnoun glorp gloss=\"something like a blicket\"\r?\nnoun stack\r?\nverb push ")
    djinterp_program_test(djinterp_desc_tree_missing plain
        COMMAND desc form blicket --category=noun "--tree=${_trees}/nosuch"
        STATUS 2 INPUT_FILE "${_answers}/desc_form_blicket.txt"
        MATCHES "^djinterp: error: desc form: [^\n]*nosuch[^\n]*core[.]lex: No such file or directory\n$")
    djinterp_program_test(djinterp_desc_tree_alone plain
        COMMAND desc form blicket --category=noun --domain=container.stack
        STATUS 2
        MATCHES "^djinterp: error: desc form: --domain and --replace say where settled lines go: with --tree\n$")
    djinterp_program_test(djinterp_desc_tree_domain_name plain
        COMMAND desc form blicket --category=noun "--tree=${_trees}/one"
                --domain=../core
        STATUS 2
        MATCHES "^djinterp: error: desc form: --domain takes a domain's name, as a [.]lex file's @domain has it: container[.]stack\n$")

    # an output that refuses what a command writes, said with its reason
    if(EXISTS "/dev/full")
        foreach(_command IN ITEMS list describe get json help form)
            set(_arguments ${_command})
            set(_input "")

            if(_command STREQUAL "describe")
                set(_arguments describe cli)
            elseif(_command STREQUAL "json")
                set(_arguments describe cli --format=json)
            elseif(_command STREQUAL "help")
                set(_arguments help --format=json)
            elseif(_command STREQUAL "form")
                set(_arguments desc form box --category=noun)
                set(_input "${_answers}/desc_form_box.txt")
            endif()

            djinterp_program_test(djinterp_${_command}_full plain
                COMMAND ${_arguments} STATUS 2 OUTPUT_FILE "/dev/full"
                INPUT_FILE "${_input}"
                MATCHES "^djinterp: error: cannot write standard output: No space left on device\n$")
        endforeach()
    endif()
endif()


#-------------------------------------------------------------------------------
# the man page
#-------------------------------------------------------------------------------

# djinterp(1): the program's own description (help --format=json) and its
# prose (res/djinterp/tools/djinterp/djinterp.prose.txt), by djman, built
# here from its sources as its own leaf builds it
# (build/cmake/config/djinterp/tools/djman), as djinterp_djman. The target
# djinterp_man writes djinterp.1, mdoc, in the build's folder; with the
# tests, a run checks the prose against the description, so that it names
# no command, option or setting the program does not have. djman checks
# the prose as it writes the page too, and the prose is a build's with
# awk's djin and scripts, naming `djinterp awk run`, -c and -i: the page is
# made only where the program has both
if( (NOT DJINTERP_PROGRAM_HAS_POPEN) OR
    (NOT _djinterp_script_sources) )
    message(STATUS "djinterp: no man page; it describes awk's djin and "
                   "scripts, which this build has not both of")

    return()
endif()

set(_djman_parse "${DJINTERP_ROOT}/src/djinterp/modules/parse/c")
file(GLOB _djman_readers
     "${_djman_parse}/man/*.c"
     "${_djman_parse}/json/*.c"
     "${_djman_parse}/commonmark/*.c"
     "${_djman_parse}/mdoc/*.c")

add_executable(djinterp_djman
    "${DJINTERP_ROOT}/src/djinterp/tools/djman/djman_main.c"
    "${DJINTERP_ROOT}/src/djinterp/tools/djman/djman.c"
    ${_djman_readers}
    "${_djman_parse}/source/source_reader.c"
    "${_djman_parse}/diagnostic.c"
    "${_djman_parse}/storage.c")

# built with the program only where the tests, which run it, are
if(NOT DJINTERP_PROGRAM_BUILD_TESTS)
    set_target_properties(djinterp_djman PROPERTIES EXCLUDE_FROM_ALL TRUE)
endif()

target_link_libraries(djinterp_djman PRIVATE djinterp::cli)
set_target_properties(djinterp_djman PROPERTIES
    C_STANDARD          99
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS        OFF
    FOLDER              "djinterp")

if(MSVC)
    target_compile_options(djinterp_djman PRIVATE /utf-8)
    target_compile_definitions(djinterp_djman PRIVATE _CRT_SECURE_NO_WARNINGS)
elseif(UNIX AND NOT APPLE)
    target_compile_definitions(djinterp_djman PRIVATE _XOPEN_SOURCE=700)
endif()

set(_djinterp_man_run
    "${CMAKE_COMMAND}"
    "-DDJINTERP=$<TARGET_FILE:djinterp>"
    "-DDJMAN=$<TARGET_FILE:djinterp_djman>"
    "-DPROSE=${DJINTERP_ROOT}/res/djinterp/tools/djinterp/djinterp.prose.txt"
    "-DDESCRIPTION=${CMAKE_CURRENT_BINARY_DIR}/djinterp.help.json")

add_custom_target(djinterp_man
    COMMAND ${_djinterp_man_run}
            "-DPAGE=${CMAKE_CURRENT_BINARY_DIR}/djinterp.1"
            -P "${CMAKE_CURRENT_LIST_DIR}/djinterp_man.cmake"
    BYPRODUCTS "${CMAKE_CURRENT_BINARY_DIR}/djinterp.1"
               "${CMAKE_CURRENT_BINARY_DIR}/djinterp.help.json"
    DEPENDS    djinterp djinterp_djman
    COMMENT    "djinterp(1)"
    VERBATIM)

if(DJINTERP_PROGRAM_BUILD_TESTS)
    add_test(NAME djinterp_man_check
             COMMAND ${_djinterp_man_run}
                     -P "${CMAKE_CURRENT_LIST_DIR}/djinterp_man.cmake")
endif()
