#*******************************************************************************
# djinterp [tools]                                                CMakeLists.txt
#
# Test leaf for tools/dawk: dcheck, the checker, which the style gates run,
# and dawk itself, with the programs that test them.
#   The CMake twin of tools/build.sh. Builds the checker's units as C, at
# C11, into one static library, links dcheck and the test programs against
# it, and gives CTest the suites: the unit tests, every rule fixture against
# its golden, the fixer against the files it should leave, the fixer's two
# safety checks against their pairs, the renumbering of headings against the
# files it should leave, the tables of contents held to their headings
# against the files they should come out as, the gate that proves the
# fixer's repair audit is load-bearing, the driver's resolution of a sheet's claims, the
# driver over the fixtures against the harness's goldens, and, where Clang is
# found, parse's lexer against Clang's over the tree. Those that are scripts
# in tests/dawk are CMake scripts here, beside this file, so that a suite
# needs CMake and the compiler and nothing else: no shell, on any system.
#   The checker reads CMake files too, with dawk's CMake reader, so the leaf
# also tests the reader: alone, over every CMake file under build/cmake, and
# against the CMake running the tests, on every form an argument takes. The
# Visual Studio reader and the documents over it, which dawk's msvs extension
# reads and writes with, are tested here the same way: alone, over every
# Visual Studio file under build/cmake, and with random changes to some. So
# is the wiki's reader, which dawk's wiki extension reads and writes pages
# with: in a library of its own, as it uses no other extension's units, and
# tested alone, over every page the repository holds, and with random
# changes to each - and, where a MediaWiki is named, against MediaWiki. And
# so are git's units, which dawk's git extension reads git's files and
# repositories with: a library of their own, tested alone, over every file
# of git's and every repository under the tree, with random changes to the
# files - and, where git and a shell are found, against git.
#   And the C sheet said in sentences (DS100 A of desc's decisions): dsheet,
# which makes a sheet of a file of them with desc, whose units are a library
# of their own here; the sheet kept beside the sentences, held to what they
# make; and that sheet held to the one written by hand, a rule by a rule, over
# the fixtures.
#   Every unit reaches its headers by a path relative to itself, so no target
# here has an include directory at all.
#   dawk itself, the interpreter with its extensions, is built where the C
# library has POSIX's popen, which it opens a pipe with. On a Unix its suites
# are the scripts check.sh runs, which need a shell and run dawk as a user
# does. The units it stands on, its values, its parser and its explainer
# among them, are tested wherever this leaf is built.
#
#   PLAIN CMAKE, ON PURPOSE, as the parsegen leaves are: the framework's own
# CMake is being rewritten, and a leaf that guessed its helper's signature
# would fail on first configure. The leaf works both ways as it stands:
#     cmake -S <this directory> -B <out> && cmake --build <out> && \
#         ctest --test-dir <out>
#     add_subdirectory(<this directory> <binary directory>)
# Under a generator with several configurations (Visual Studio), the build
# and the tests name one: cmake --build <out> --config Release, and
# ctest --test-dir <out> -C Release.
#   Standing alone, the leaf also installs: cmake --install <out> --prefix
# <root>/build puts dcheck where ci/check_style.sh looks for it.
#
#   cache:  DJINTERP_DAWK_WARNINGS  the warnings tools/build.sh builds with,
#                                   where the compiler has them
#
# path:      /build/cmake/config/testing/djinterp/tools/dawk/CMakeLists.txt
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.10
#                                                            revised: 2026.12.30
#*******************************************************************************
cmake_minimum_required(VERSION 3.16)

# standing alone, this leaf is the project; added from another, it is not
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(djinterp_dawk_tests LANGUAGES C)
    enable_testing()

    set(_standalone TRUE)
else()
    set(_standalone FALSE)
endif()

# a second add_subdirectory() of this leaf would define every target twice
if(TARGET djinterp_dawk_checker)
    return()
endif()

# every unit here is C: an enclosing project that enabled only C++ would
# otherwise fail far from the cause
get_property(_languages GLOBAL PROPERTY ENABLED_LANGUAGES)

if(NOT "C" IN_LIST _languages)
    message(FATAL_ERROR
            "the tools/dawk leaf needs C: the enclosing project() must "
            "enable it (LANGUAGES C)")
endif()

# the repository root, seven levels above this leaf
get_filename_component(DJINTERP_DAWK_ROOT
                       "${CMAKE_CURRENT_LIST_DIR}/../../../../../../.."
                       ABSOLUTE)

option(DJINTERP_DAWK_WARNINGS
       "Build with the warnings tools/build.sh builds with, where there are any"
       ON)

# where the sources, the suites and the sheets are
set(_tool  "${DJINTERP_DAWK_ROOT}/src/djinterp/tools/dawk")
set(_ext   "${_tool}/ext")
set(_parse "${DJINTERP_DAWK_ROOT}/src/djinterp/modules/parse/c")
set(_text  "${DJINTERP_DAWK_ROOT}/src/djinterp/c/text")
set(_util  "${DJINTERP_DAWK_ROOT}/src/djinterp/c/util")
set(_mine  "${DJINTERP_DAWK_ROOT}/tests/dawk")
set(_unit  "${DJINTERP_DAWK_ROOT}/tests/djinterp/tools/dawk")
set(_desc  "${DJINTERP_DAWK_ROOT}/src/djinterp/c/desc")
set(_gen   "${DJINTERP_DAWK_ROOT}/src/djinterp/modules/parsegen/c")
set(_mem   "${DJINTERP_DAWK_ROOT}/src/djinterp/c/memory")

# c/filesys, whole, from its one list, so that a unit it gains is here too; dio,
# whose fault hook its units ask, and dstdlib, whose environment they read
include("${DJINTERP_DAWK_ROOT}/build/cmake/djinterp/filesys_sources.cmake")

set(_files ${DJINTERP_C_FILESYS_SOURCES}
           "${DJINTERP_DAWK_ROOT}/src/djinterp/c/dio.c"
           "${DJINTERP_DAWK_ROOT}/src/djinterp/c/dstdlib.c")


#------------------------------------------------------------------------------
# helpers
#------------------------------------------------------------------------------

# djinterp_dawk_flags
#   function: gives a target the level its units are written at, and what
# they need of a compiler.
#   The level is C11 with no extensions, as tools/build.sh has it. Under a
# cl-style driver (MSVC, clang-cl) the rest is /utf-8 - the sources are
# UTF-8 with no byte-order mark, which cl reads in the system code page
# unless told - and _CRT_SECURE_NO_WARNINGS, without which every fopen and
# getenv is a C4996 and the warnings worth reading are lost among them.
# Under GCC and Clang it is the script's warnings, unless
# DJINTERP_DAWK_WARNINGS is off. On a POSIX system whose C library hides
# POSIX in a strict ISO mode it is _XOPEN_SOURCE=700 as well, as the style
# guide has every build define it: dfs.c reads directories.
function(djinterp_dawk_flags _target)
    set_target_properties(${_target} PROPERTIES
        C_STANDARD          11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS        OFF)

    if(MSVC)
        target_compile_options(${_target} PRIVATE /utf-8)
        target_compile_definitions(${_target}
            PRIVATE _CRT_SECURE_NO_WARNINGS)

        return()
    endif()

    if(UNIX AND NOT APPLE)
        target_compile_definitions(${_target} PRIVATE _XOPEN_SOURCE=700)
    endif()

    if(NOT DJINTERP_DAWK_WARNINGS)
        return()
    endif()

    if( (NOT CMAKE_C_COMPILER_ID MATCHES "^(GNU|Clang|AppleClang)$")  OR
        (CMAKE_C_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC") )
        return()
    endif()

    target_compile_options(${_target} PRIVATE
        -Wall -Wextra -Wshadow -pedantic)
endfunction()

# djinterp_dawk_program
#   function: one executable of the leaf: its own source, any units after it
# that the checker's library does not hold, that library, and the flags. The
# target is named for the leaf, so that it cannot meet another project's, and
# the file for the program.
function(djinterp_dawk_program _name _source)
    add_executable(djinterp_dawk_${_name} "${_source}" ${ARGN})

    set_target_properties(djinterp_dawk_${_name} PROPERTIES
        OUTPUT_NAME ${_name})

    target_link_libraries(djinterp_dawk_${_name}
        PRIVATE djinterp_dawk_checker)
    djinterp_dawk_flags(djinterp_dawk_${_name})
endfunction()

# djinterp_dawk_script
#   function: one suite that is a CMake script beside this file. It is run
# from the repository root, where a fixture's path is what its golden names
# it by. The script fails with FATAL_ERROR, which CTest reads as its status;
# the fail expression beside it catches one that printed FAIL and went on.
#   CTest runs a target built for another system through the emulator CMake
# was given; a script runs its program itself, so it is told the emulator.
# One program, with no arguments of its own, is what is passed on.
function(djinterp_dawk_script _test _script)
    set(_launcher "")

    if( (CMAKE_CROSSCOMPILING)  AND
        (CMAKE_CROSSCOMPILING_EMULATOR) )
        list(GET CMAKE_CROSSCOMPILING_EMULATOR 0 _launcher)
    endif()

    add_test(NAME ${_test}
             COMMAND "${CMAKE_COMMAND}"
                     "-DROOT=${DJINTERP_DAWK_ROOT}"
                     "-DLAUNCHER=${_launcher}"
                     ${ARGN}
                     -P "${CMAKE_CURRENT_LIST_DIR}/${_script}"
             WORKING_DIRECTORY "${DJINTERP_DAWK_ROOT}")

    set_tests_properties(${_test} PROPERTIES
        FAIL_REGULAR_EXPRESSION "FAIL ")
endfunction()

# djinterp_dawk_suite
#   function: one suite of dawk's own, a shell script that runs dawk over
# cases it makes, some with a test program of the leaf's. It is run from the
# repository root, which it names dawk's scripts from.
function(djinterp_dawk_suite _test _script _helper)
    add_test(NAME ${_test}
             COMMAND "${DJINTERP_DAWK_SH}"
                     "${_unit}/${_script}"
                     "${_dawk}"
                     "$<TARGET_FILE:djinterp_dawk_${_helper}>"
             WORKING_DIRECTORY "${DJINTERP_DAWK_ROOT}")

    set_tests_properties(${_test} PROPERTIES
        PASS_REGULAR_EXPRESSION "[1-9][0-9]* passed, 0 failed"
        FAIL_REGULAR_EXPRESSION "FAIL ")
endfunction()


#------------------------------------------------------------------------------
# the checker's units - C, at C11, in one library
#------------------------------------------------------------------------------

# the extensions and the lexer they read with, as tools/build.sh takes them:
# whatever those directories hold
file(GLOB _extensions CONFIGURE_DEPENDS
     "${_tool}/ext/check/*.c")
file(GLOB _lexer CONFIGURE_DEPENDS
     "${_parse}/source/*.c"
     "${_parse}/lex/*.c"
     "${_parse}/lang/c/*.c"
     "${_parse}/lang/cpp/*.c"
     "${_parse}/syntax/*.c")

add_library(djinterp_dawk_checker STATIC
    "${_tool}/daudit.c"
    "${_tool}/dbanner.c"
    "${_tool}/dcascade.c"
    # the CMake reader dext_cmake reads with, as dext_c reads with the lexer,
    # and the documents over it, tested here
    "${_ext}/cmake/dcmake.c"
    "${_ext}/cmake/dcmake_doc.c"
    "${_tool}/dedit.c"
    # what the walk asks of the file system: the one unit that is not ISO C
    "${_tool}/dfs.c"
    "${_tool}/dgit.c"
    "${_tool}/dguard.c"
    "${_tool}/dinclude.c"
    "${_tool}/dlayout.c"
    "${_tool}/dline.c"
    "${_tool}/dmatch.c"
    # the Visual Studio reader and the documents over it, with c/text's edit
    # and source and dxml below: no checker's yet, and tested here as dcmake
    # is
    "${_ext}/msvs/dmsvs.c"
    "${_ext}/msvs/dmsvs_doc.c"
    "${_tool}/dnode.c"
    "${_tool}/dproperty.c"
    # headings made decimal (dawk's decision 45)
    "${_tool}/drenumber.c"
    "${_tool}/drepair.c"
    "${_tool}/dschema.c"
    "${_tool}/dsection.c"
    "${_tool}/dsettings.c"
    "${_tool}/dss.c"
    # tables of contents held to their headings
    "${_tool}/dtoc.c"
    # the fixer's two safety checks, over parse's lexer (dawk's decision 45)
    "${_tool}/dtokens.c"
    "${_tool}/dtree.c"
    "${_tool}/dxml.c"
    # c/filesys, whose streams drenumber reads and writes through, and which
    # text_source reads and replaces whole files with
    ${_files}
    # the library's text: interning, edits, and the text as read
    "${_text}/text_edit.c"
    "${_text}/text_intern.c"
    "${_text}/text_source.c"
    # text's UTF-8 codec, which dxml writes a character reference with and
    # filesys converts names with, and the sinks it writes through
    "${_text}/unicode/utf.c"
    "${_util}/sink_common.c"
    ${_extensions}
    ${_lexer}
    "${_parse}/diagnostic.c"
    "${_parse}/storage.c")

djinterp_dawk_flags(djinterp_dawk_checker)


#------------------------------------------------------------------------------
# the wiki's units - C, at C11, in a library of their own
#------------------------------------------------------------------------------

# the reader, its two dialects, and the documents over it, with c/text's
# regions, whose markers it reads and writes: no unit of the checker's or of
# another extension's is among them, nor needed by them
add_library(djinterp_dawk_wiki STATIC
    "${_ext}/wiki/dwiki.c"
    "${_ext}/wiki/dwiki_markdown.c"
    "${_ext}/wiki/dwiki_mediawiki.c"
    "${_ext}/wiki/dwiki_doc.c"
    "${_text}/text_region.c"
    # text's UTF-8 codec, which the reader reads and writes characters with,
    # and the sinks it writes through
    "${_text}/unicode/utf.c"
    "${_util}/sink_common.c")

djinterp_dawk_flags(djinterp_dawk_wiki)


#------------------------------------------------------------------------------
# Ninja's units - C, at C11, in a library of their own
#------------------------------------------------------------------------------

# the reader, the loader that makes a build of a manifest as ninja does, and
# the documents over the reader, with c/text's edit and source and the walk
# they save with; no unit of the checker's or of another extension's is
# among them
add_library(djinterp_dawk_ninja STATIC
    "${_ext}/ninja/dninja.c"
    "${_ext}/ninja/dninja_eval.c"
    "${_ext}/ninja/dninja_doc.c"
    # c/filesys, which text_source reads and replaces whole files with
    ${_files}
    "${_text}/text_edit.c"
    "${_text}/text_source.c"
    "${_tool}/dfs.c"
    # text's codec, which filesys converts names with, and the sinks it
    # writes through
    "${_text}/unicode/utf.c"
    "${_util}/sink_common.c")

djinterp_dawk_flags(djinterp_dawk_ninja)


#------------------------------------------------------------------------------
# git's units - C, at C11, in a library of their own
#------------------------------------------------------------------------------

# git's files read and changed, and a repository read: its own file access,
# hash, inflate, objects, refs, history and index; no unit of the checker's
# or of another extension's is among them, but the walk dfs.c gives
add_library(djinterp_dawk_git STATIC
    "${_ext}/git/dgit_text.c"
    "${_ext}/git/dgit_doc.c"
    "${_ext}/git/dgit_file.c"
    "${_ext}/git/dgit_hash.c"
    "${_ext}/git/dgit_inflate.c"
    "${_ext}/git/dgit_object.c"
    "${_ext}/git/dgit_repo.c"
    "${_ext}/git/dgit_index.c"
    "${_tool}/dfs.c")

djinterp_dawk_flags(djinterp_dawk_git)


#------------------------------------------------------------------------------
# desc's units - C, at C11, in a library of their own
#------------------------------------------------------------------------------

# what reads a sheet's sentences and says them as rules: desc's session and
# English, the sheet's words (dss_desc.c), and the units of parse, parsegen
# and c that desc reads with, as desc's own leaf lists them
# (tests/djinterp/c/desc/probe/units.sh); no unit of the checker's is among
# them, nor needed by them
add_library(djinterp_dawk_desc STATIC
    "${_tool}/dss_desc.c"
    "${_tool}/dss_desc_data.c"
    "${_desc}/desc_calc.c"
    "${_desc}/desc_clarify.c"
    "${_desc}/desc_en.c"
    "${_desc}/desc_en_data.c"
    "${_desc}/desc_fr.c"
    "${_desc}/desc_fr_data.c"
    "${_desc}/desc_frames.c"
    "${_desc}/desc_glr.c"
    "${_desc}/desc_grammar.c"
    "${_desc}/desc_lexicon.c"
    "${_desc}/desc_logic.c"
    "${_desc}/desc_logic_form.c"
    "${_desc}/desc_logic_say.c"
    "${_desc}/desc_lr.c"
    "${_desc}/desc_object.c"
    "${_desc}/desc_pack.c"
    "${_desc}/desc_read.c"
    "${_desc}/desc_rules.c"
    "${_desc}/desc_say.c"
    "${_desc}/desc_session.c"
    "${_desc}/desc_specs_data.c"
    "${_desc}/desc_term.c"
    "${_desc}/desc_text.c"
    "${_desc}/desc_ties.c"
    "${_gen}/abnf.c"
    "${_gen}/abnf_check.c"
    "${_gen}/abnf_reader.c"
    "${_gen}/abnf_utf8.c"
    "${_gen}/analysis.c"
    "${_gen}/compose.c"
    "${_gen}/forest.c"
    "${_gen}/glr.c"
    "${_gen}/grammar.c"
    "${_gen}/identity.c"
    "${_gen}/kbest.c"
    "${_gen}/lower.c"
    "${_gen}/lr_automaton.c"
    "${_gen}/lr_example.c"
    "${_gen}/lr_grammar.c"
    "${_gen}/lr_ielr.c"
    "${_gen}/lr_io.c"
    "${_gen}/lr_tables.c"
    "${_gen}/termset.c"
    "${_parse}/charset.c"
    "${_parse}/diagnostic.c"
    "${_parse}/expr/parse.c"
    "${_parse}/expr/signature.c"
    "${_parse}/expr/term.c"
    "${_parse}/pool.c"
    "${_parse}/source/source_reader.c"
    "${_parse}/storage.c"
    # c/filesys, whose streams dsheet reads and writes through
    ${_files}
    "${_mem}/arena.c"
    "${_mem}/mem_common.c"
    "${_mem}/mem_source.c"
    "${_text}/symbol/emoji/emoji.c"
    "${_text}/text_intern.c"
    "${_text}/unicode/utf.c"
    "${_util}/sink_common.c")

djinterp_dawk_flags(djinterp_dawk_desc)


#------------------------------------------------------------------------------
# the programs
#------------------------------------------------------------------------------

# the checker
djinterp_dawk_program(dcheck "${_tool}/dcheck.c")

# the harnesses: a sheet over one file, with and without the cascade
djinterp_dawk_program(rules "${_mine}/rules.c")
djinterp_dawk_program(lint  "${_mine}/lint.c")

# two sheets held to each other, a rule by a rule
djinterp_dawk_program(sheets_same "${_mine}/sheets_same.c")

# a sheet made of a file of sentences, with desc's library
add_executable(djinterp_dawk_dsheet "${_tool}/dsheet.c")

set_target_properties(djinterp_dawk_dsheet PROPERTIES
    OUTPUT_NAME dsheet)

target_link_libraries(djinterp_dawk_dsheet PRIVATE djinterp_dawk_desc)
djinterp_dawk_flags(djinterp_dawk_dsheet)

# the unit tests
djinterp_dawk_program(test_dext      "${_mine}/test_dext.c")
djinterp_dawk_program(test_dfs       "${_mine}/test_dfs.c")
djinterp_dawk_program(test_daudit    "${_unit}/test_daudit.c")
djinterp_dawk_program(test_dedit     "${_unit}/test_dedit.c")
djinterp_dawk_program(test_dselect   "${_unit}/test_dselect.c")
djinterp_dawk_program(test_dsettings "${_unit}/test_dsettings.c")
djinterp_dawk_program(test_dtoc      "${_unit}/test_dtoc.c")
djinterp_dawk_program(test_dss       "${_unit}/test_dss.c")
djinterp_dawk_program(test_dxml      "${_unit}/test_dxml.c")
djinterp_dawk_program(test_dcmake    "${_unit}/ext/cmake/test_dcmake.c")
djinterp_dawk_program(test_dcmake_doc "${_unit}/ext/cmake/test_dcmake_doc.c")
djinterp_dawk_program(test_dext_cmake "${_unit}/ext/check/test_dext_cmake.c")
djinterp_dawk_program(test_dmsvs     "${_unit}/ext/msvs/test_dmsvs.c")
djinterp_dawk_program(test_dmsvs_doc "${_unit}/ext/msvs/test_dmsvs_doc.c")

# those of units the checker does without: the interpreter's values, parser
# and explainer, the story extension's archives, and make's reader, its
# dialects and the documents over it, which no extension reads with yet
file(GLOB _make CONFIGURE_DEPENDS "${_ext}/make/*.c")
djinterp_dawk_program(test_dvalue "${_unit}/test_dvalue.c"
    "${_tool}/dvalue.c")
djinterp_dawk_program(test_dparse "${_unit}/test_dparse.c"
    "${_tool}/dparse.c"
    "${_tool}/dlex.c"
    "${_util}/dregex.c")
djinterp_dawk_program(test_dexplain "${_unit}/test_dexplain.c"
    "${_tool}/dexplain.c"
    "${_tool}/dparse.c"
    "${_tool}/dlex.c"
    "${_util}/dregex.c")
djinterp_dawk_program(test_dzip "${_unit}/test_dzip.c"
    "${_tool}/dzip.c")
djinterp_dawk_program(test_dmake "${_unit}/ext/make/test_dmake.c"
    ${_make})

# the C library's mathematics, a library of its own where there is one
if(UNIX)
    target_link_libraries(djinterp_dawk_test_dvalue   PRIVATE m)
    target_link_libraries(djinterp_dawk_test_dexplain PRIVATE m)
endif()

# the wiki's test, with the wiki's library and the walk dfs.c gives it
add_executable(djinterp_dawk_test_dwiki
    "${_unit}/ext/wiki/test_dwiki.c"
    "${_tool}/dfs.c")

set_target_properties(djinterp_dawk_test_dwiki PROPERTIES
    OUTPUT_NAME test_dwiki)

target_link_libraries(djinterp_dawk_test_dwiki PRIVATE djinterp_dawk_wiki)
djinterp_dawk_flags(djinterp_dawk_test_dwiki)

# Ninja's test, with Ninja's library
add_executable(djinterp_dawk_test_dninja "${_unit}/ext/ninja/test_dninja.c")

set_target_properties(djinterp_dawk_test_dninja PROPERTIES
    OUTPUT_NAME test_dninja)

target_link_libraries(djinterp_dawk_test_dninja PRIVATE djinterp_dawk_ninja)
djinterp_dawk_flags(djinterp_dawk_test_dninja)

# git's test, with git's library
add_executable(djinterp_dawk_test_dgit "${_unit}/ext/git/test_dgit.c")

set_target_properties(djinterp_dawk_test_dgit PROPERTIES
    OUTPUT_NAME test_dgit)

target_link_libraries(djinterp_dawk_test_dgit PRIVATE djinterp_dawk_git)
djinterp_dawk_flags(djinterp_dawk_test_dgit)

# dawk itself, where the C library declares popen as the units are compiled,
# with _XOPEN_SOURCE=700; MSVC names it _popen
include(CheckSymbolExists)
set(CMAKE_REQUIRED_DEFINITIONS -D_XOPEN_SOURCE=700)
check_symbol_exists(popen "stdio.h" DJINTERP_DAWK_HAS_POPEN)
unset(CMAKE_REQUIRED_DEFINITIONS)

if(DJINTERP_DAWK_HAS_POPEN)
    # the extensions, each whole in a folder of its own
    file(GLOB _hosts CONFIGURE_DEPENDS
         "${_ext}/cmake/*.c"
         "${_ext}/git/*.c"
         "${_ext}/msvs/*.c"
         "${_ext}/ninja/*.c"
         "${_ext}/story/*.c"
         "${_ext}/wiki/*.c")

    # the interpreter and its extensions, with the units they share and the
    # library's they stand on: once, for dawk and for the story extension's
    # test, which makes the stories the scripts read
    add_library(djinterp_dawk_interpreter STATIC
        "${_tool}/dexplain.c"
        "${_tool}/dfs.c"
        "${_tool}/dinterp.c"
        "${_tool}/dlex.c"
        "${_tool}/dparse.c"
        "${_tool}/dsettings.c"
        "${_tool}/dtree.c"
        "${_tool}/dvalue.c"
        "${_tool}/dxml.c"
        "${_tool}/dzip.c"
        ${_hosts}
        # c/filesys, which text_source reads and replaces whole files with
        ${_files}
        "${_text}/text_edit.c"
        "${_text}/text_region.c"
        "${_text}/text_source.c"
        "${_text}/unicode/utf.c"
        "${_util}/dregex.c"
        "${_util}/sink_common.c")

    djinterp_dawk_flags(djinterp_dawk_interpreter)

    # the C library's mathematics, a library of its own where there is one
    if(UNIX)
        target_link_libraries(djinterp_dawk_interpreter PUBLIC m)
    endif()

    add_executable(djinterp_dawk_awk "${_tool}/main.c")
    add_executable(djinterp_dawk_test_dhost_story
        "${_unit}/ext/story/test_dhost_story.c")

    set_target_properties(djinterp_dawk_awk PROPERTIES
        OUTPUT_NAME dawk)
    set_target_properties(djinterp_dawk_test_dhost_story PROPERTIES
        OUTPUT_NAME test_dhost_story)

    foreach(_target IN ITEMS djinterp_dawk_awk djinterp_dawk_test_dhost_story)
        target_link_libraries(${_target} PRIVATE djinterp_dawk_interpreter)
        djinterp_dawk_flags(${_target})
    endforeach()
endif()


# the checker twice more, with a deliberately wrong repair compiled in: once
# with the repair audit and once without, for the gate that proves the audit
# is load-bearing (gate_fault.sh, run_gate_fault.cmake). Each is its own
# build of the checker's units, since the switches reach into them.
get_target_property(_checker_sources djinterp_dawk_checker SOURCES)

foreach(_variant IN ITEMS audited unaudited)
    add_library(djinterp_dawk_checker_fault_${_variant} STATIC
        ${_checker_sources})
    add_executable(djinterp_dawk_dcheck_fault_${_variant}
        "${_tool}/dcheck.c")

    set_target_properties(djinterp_dawk_dcheck_fault_${_variant} PROPERTIES
        OUTPUT_NAME dcheck_fault_${_variant})

    target_link_libraries(djinterp_dawk_dcheck_fault_${_variant}
        PRIVATE djinterp_dawk_checker_fault_${_variant})

    foreach(_target IN ITEMS djinterp_dawk_checker_fault_${_variant}
                             djinterp_dawk_dcheck_fault_${_variant})
        djinterp_dawk_flags(${_target})
        target_compile_definitions(${_target} PRIVATE D_AUDIT_FAULT_CORRUPT)

        if(_variant STREQUAL "unaudited")
            target_compile_definitions(${_target} PRIVATE D_AUDIT_DISABLED)
        endif()
    endforeach()
endforeach()


#------------------------------------------------------------------------------
# the suites
#------------------------------------------------------------------------------

# a test with a pass expression is judged by its output alone, so the fail
# expression beside it catches a failed check whatever the last line says
foreach(_name IN ITEMS test_dext test_dfs test_dselect)
    add_test(NAME djinterp_dawk_${_name}
             COMMAND djinterp_dawk_${_name}
             WORKING_DIRECTORY "${DJINTERP_DAWK_ROOT}")
    set_tests_properties(djinterp_dawk_${_name} PROPERTIES
        PASS_REGULAR_EXPRESSION "all checks passed"
        FAIL_REGULAR_EXPRESSION "FAIL ")
endforeach()

add_test(NAME djinterp_dawk_test_daudit
         COMMAND djinterp_dawk_test_daudit)
set_tests_properties(djinterp_dawk_test_daudit PROPERTIES
    PASS_REGULAR_EXPRESSION "(^|\n)0 case\\(s\\) reached the wrong verdict"
    FAIL_REGULAR_EXPRESSION "FAIL ")

add_test(NAME djinterp_dawk_test_dsettings
         COMMAND djinterp_dawk_test_dsettings)
set_tests_properties(djinterp_dawk_test_dsettings PROPERTIES
    PASS_REGULAR_EXPRESSION "[1-9][0-9]* checks, 0 failed"
    FAIL_REGULAR_EXPRESSION "FAIL ")

add_test(NAME djinterp_dawk_test_dtoc
         COMMAND djinterp_dawk_test_dtoc)
set_tests_properties(djinterp_dawk_test_dtoc PROPERTIES
    PASS_REGULAR_EXPRESSION "[1-9][0-9]* checks, 0 failed"
    FAIL_REGULAR_EXPRESSION "FAIL ")

# the interpreter's values, its parser and its explainer, and the reader of
# XML, all in memory
foreach(_name IN ITEMS test_dexplain test_dparse test_dvalue test_dxml)
    add_test(NAME djinterp_dawk_${_name}
             COMMAND djinterp_dawk_${_name})
    set_tests_properties(djinterp_dawk_${_name} PROPERTIES
        PASS_REGULAR_EXPRESSION "[1-9][0-9]* checks, 0 failed"
        FAIL_REGULAR_EXPRESSION "FAIL ")
endforeach()

# lines edited in a file, archives, and makefiles; each test writes the files
# it needs beneath the build directory
foreach(_name IN ITEMS test_dedit test_dmake test_dzip)
    add_test(NAME djinterp_dawk_${_name}
             COMMAND djinterp_dawk_${_name} "${CMAKE_CURRENT_BINARY_DIR}")
    set_tests_properties(djinterp_dawk_${_name} PROPERTIES
        PASS_REGULAR_EXPRESSION "[1-9][0-9]* checks, 0 failed"
        FAIL_REGULAR_EXPRESSION "FAIL ")
endforeach()

# the CMake reader and the extension over it; the extension's test writes
# a small tree of its own beneath the build directory
add_test(NAME djinterp_dawk_test_dcmake
         COMMAND djinterp_dawk_test_dcmake)
add_test(NAME djinterp_dawk_test_dext_cmake
         COMMAND djinterp_dawk_test_dext_cmake "${CMAKE_CURRENT_BINARY_DIR}")
set_tests_properties(djinterp_dawk_test_dcmake djinterp_dawk_test_dext_cmake
    PROPERTIES
    PASS_REGULAR_EXPRESSION "[1-9][0-9]* checks, 0 failed"
    FAIL_REGULAR_EXPRESSION "FAIL ")

# the documents over the reader; the test saves beneath the build directory
add_test(NAME djinterp_dawk_test_dcmake_doc
         COMMAND djinterp_dawk_test_dcmake_doc "${CMAKE_CURRENT_BINARY_DIR}")
set_tests_properties(djinterp_dawk_test_dcmake_doc PROPERTIES
    PASS_REGULAR_EXPRESSION "[1-9][0-9]* checks, 0 failed"
    FAIL_REGULAR_EXPRESSION "FAIL ")

# the reader over every CMake file the repository has under build/cmake, each
# read whole, and against CMake itself on every form an argument takes; and
# random changes to each, made in memory and each proved to touch only what
# it said
add_test(NAME djinterp_dawk_cmake_corpus
         COMMAND djinterp_dawk_test_dcmake --corpus
                 "${DJINTERP_DAWK_ROOT}/build/cmake")
add_test(NAME djinterp_dawk_cmake_fuzz
         COMMAND djinterp_dawk_test_dcmake_doc --fuzz
                 "${DJINTERP_DAWK_ROOT}/build/cmake" 1 40)
set_tests_properties(djinterp_dawk_cmake_corpus djinterp_dawk_cmake_fuzz
    PROPERTIES
    PASS_REGULAR_EXPRESSION " 0 failed"
    FAIL_REGULAR_EXPRESSION "FAIL ")

# the Visual Studio reader and its documents; the documents' test writes
# beneath the build directory
add_test(NAME djinterp_dawk_test_dmsvs
         COMMAND djinterp_dawk_test_dmsvs)
add_test(NAME djinterp_dawk_test_dmsvs_doc
         COMMAND djinterp_dawk_test_dmsvs_doc "${CMAKE_CURRENT_BINARY_DIR}")
set_tests_properties(djinterp_dawk_test_dmsvs djinterp_dawk_test_dmsvs_doc
    PROPERTIES
    PASS_REGULAR_EXPRESSION "[1-9][0-9]* checks, 0 failed"
    FAIL_REGULAR_EXPRESSION "FAIL ")

# the reader over every Visual Studio file under build/cmake, each read
# whole; and, where CMake has generated a Visual Studio build there, random
# changes to its tests' projects, each proved to touch only what it said
add_test(NAME djinterp_dawk_msvs_corpus
         COMMAND djinterp_dawk_test_dmsvs --corpus
                 "${DJINTERP_DAWK_ROOT}/build/cmake")
set_tests_properties(djinterp_dawk_msvs_corpus PROPERTIES
    PASS_REGULAR_EXPRESSION " 0 failed"
    FAIL_REGULAR_EXPRESSION "FAIL ")

if(IS_DIRECTORY "${DJINTERP_DAWK_ROOT}/build/cmake/msvs")
    add_test(NAME djinterp_dawk_msvs_fuzz
             COMMAND djinterp_dawk_test_dmsvs_doc --fuzz 1
                     "${DJINTERP_DAWK_ROOT}/build/cmake/msvs")
    set_tests_properties(djinterp_dawk_msvs_fuzz PROPERTIES
        PASS_REGULAR_EXPRESSION " 0 failed"
        FAIL_REGULAR_EXPRESSION "FAIL ")
endif()

# the wiki's reader and documents; the test saves beneath the build directory
add_test(NAME djinterp_dawk_test_dwiki
         COMMAND djinterp_dawk_test_dwiki "${CMAKE_CURRENT_BINARY_DIR}")
set_tests_properties(djinterp_dawk_test_dwiki PROPERTIES
    PASS_REGULAR_EXPRESSION "[1-9][0-9]* checks, 0 failed"
    FAIL_REGULAR_EXPRESSION "FAIL ")

# every page the repository holds, read whole and proved sound; and random
# changes to each, made in memory and each proved to touch only what it said
add_test(NAME djinterp_dawk_wiki_corpus
         COMMAND djinterp_dawk_test_dwiki --corpus "${DJINTERP_DAWK_ROOT}")
add_test(NAME djinterp_dawk_wiki_fuzz
         COMMAND djinterp_dawk_test_dwiki --fuzz 1 "${DJINTERP_DAWK_ROOT}")
set_tests_properties(djinterp_dawk_wiki_corpus djinterp_dawk_wiki_fuzz
    PROPERTIES
    PASS_REGULAR_EXPRESSION " 0 failed"
    FAIL_REGULAR_EXPRESSION "FAIL ")

# Ninja's units; the test loads builds and saves beneath the build directory
add_test(NAME djinterp_dawk_test_dninja
         COMMAND djinterp_dawk_test_dninja "${CMAKE_CURRENT_BINARY_DIR}")
set_tests_properties(djinterp_dawk_test_dninja PROPERTIES
    PASS_REGULAR_EXPRESSION "[1-9][0-9]* checks, 0 failed"
    FAIL_REGULAR_EXPRESSION "FAIL ")

# random changes to every manifest among ninja.sh's cases, made in memory
# and each proved to touch only what it said
add_test(NAME djinterp_dawk_ninja_fuzz
         COMMAND djinterp_dawk_test_dninja --fuzz
                 "${_unit}/ext/ninja/cases" 1 200)
set_tests_properties(djinterp_dawk_ninja_fuzz PROPERTIES
    PASS_REGULAR_EXPRESSION " 0 failed"
    FAIL_REGULAR_EXPRESSION "FAIL ")

# git's units; the test builds its repositories beneath the build directory
add_test(NAME djinterp_dawk_test_dgit
         COMMAND djinterp_dawk_test_dgit "${CMAKE_CURRENT_BINARY_DIR}")
set_tests_properties(djinterp_dawk_test_dgit PROPERTIES
    PASS_REGULAR_EXPRESSION "[1-9][0-9]* checks, 0 failed"
    FAIL_REGULAR_EXPRESSION "FAIL ")

# every file of git's the tree holds, and the repository it is, if it is
# one, read and proved sound; and random changes to the files, in memory
add_test(NAME djinterp_dawk_git_corpus
         COMMAND djinterp_dawk_test_dgit --corpus "${DJINTERP_DAWK_ROOT}")
add_test(NAME djinterp_dawk_git_fuzz
         COMMAND djinterp_dawk_test_dgit --fuzz 1 "${DJINTERP_DAWK_ROOT}")
set_tests_properties(djinterp_dawk_git_corpus djinterp_dawk_git_fuzz
    PROPERTIES
    PASS_REGULAR_EXPRESSION " 0 failed"
    FAIL_REGULAR_EXPRESSION "FAIL ")

# dawk as the shell scripts are told it: "none" where it is not built, where
# it is built for another system than the one it is tested on, and where that
# is no Unix
find_program(DJINTERP_DAWK_SH sh)
set(_dawk none)

if( (TARGET djinterp_dawk_awk)  AND
    (UNIX)                      AND
    (NOT CMAKE_CROSSCOMPILING) )
    set(_dawk "$<TARGET_FILE:djinterp_dawk_awk>")
endif()

# git's units against git itself, over repositories git makes: only where
# git and a shell to run git.sh are found, and never in a build for another
# system, whose test git.sh could not run; and dawk's git extension over the
# same repositories, where there is a dawk to run
find_program(DJINTERP_DAWK_GIT git)

if( (DJINTERP_DAWK_GIT)  AND
    (DJINTERP_DAWK_SH)   AND
    (NOT CMAKE_CROSSCOMPILING) )
    add_test(NAME djinterp_dawk_git_oracle
             COMMAND "${DJINTERP_DAWK_SH}"
                     "${_unit}/ext/git/git.sh"
                     "${_dawk}" "$<TARGET_FILE:djinterp_dawk_test_dgit>"
             WORKING_DIRECTORY "${DJINTERP_DAWK_ROOT}")
    set_tests_properties(djinterp_dawk_git_oracle PROPERTIES
        PASS_REGULAR_EXPRESSION "git: [0-9]+ passed, 0 failed"
        FAIL_REGULAR_EXPRESSION "FAIL ")
endif()

# the stories dawk's story extension reads and writes, which the test makes
# beneath the build directory
if(TARGET djinterp_dawk_awk)
    add_test(NAME djinterp_dawk_test_dhost_story
             COMMAND djinterp_dawk_test_dhost_story
                     "${CMAKE_CURRENT_BINARY_DIR}")
    set_tests_properties(djinterp_dawk_test_dhost_story PROPERTIES
        PASS_REGULAR_EXPRESSION "[1-9][0-9]* checks, 0 failed"
        FAIL_REGULAR_EXPRESSION "FAIL ")
endif()

# dawk itself, where there is one to run and a shell: the interpreter against
# outputs fixed in advance; then each extension, with the scripts res/ has
# for it, against its own, and against CMake, ninja and the readers of wiki
# pages that are installed
if( (NOT _dawk STREQUAL "none")  AND
    (DJINTERP_DAWK_SH) )
    djinterp_dawk_suite(djinterp_dawk_regress "regress.sh"
        test_dhost_story)
    djinterp_dawk_suite(djinterp_dawk_ext_cmake "ext/cmake/cmake.sh"
        test_dcmake)
    djinterp_dawk_suite(djinterp_dawk_ext_msvs "ext/msvs/msvs.sh"
        test_dmsvs)
    djinterp_dawk_suite(djinterp_dawk_ext_ninja "ext/ninja/ninja.sh"
        test_dninja)
    djinterp_dawk_suite(djinterp_dawk_ext_story "ext/story/story.sh"
        test_dhost_story)
    djinterp_dawk_suite(djinterp_dawk_ext_wiki "ext/wiki/wiki.sh"
        test_dwiki)
endif()

# the MediaWiki reader against MediaWiki itself, over MediaWiki's own parser
# tests: only where a MediaWiki 1.43 is named, set up as
# tests/.../wiki_mw_records.php says, with php and python3 to run it
set(DJINTERP_DAWK_MEDIAWIKI "$ENV{MW_INSTALL_PATH}" CACHE PATH
    "a MediaWiki 1.43 to read the wiki's MediaWiki pages against")
find_program(DJINTERP_DAWK_PHP php)
find_package(Python3 COMPONENTS Interpreter QUIET)

if(DJINTERP_DAWK_MEDIAWIKI AND DJINTERP_DAWK_PHP AND Python3_Interpreter_FOUND)
    add_test(NAME djinterp_dawk_wiki_mediawiki
             COMMAND "${Python3_EXECUTABLE}" -I
                     "${_unit}/ext/wiki/wiki_oracle.py"
                     mediawiki "$<TARGET_FILE:djinterp_dawk_test_dwiki>"
                     -parser-tests)
    set_tests_properties(djinterp_dawk_wiki_mediawiki PROPERTIES
        ENVIRONMENT "MW_INSTALL_PATH=${DJINTERP_DAWK_MEDIAWIKI}"
        FAIL_REGULAR_EXPRESSION "DIFFERENT |NOT READ ")
endif()

djinterp_dawk_script(djinterp_dawk_cmake_values run_cmake_values.cmake
    "-DTEST_DCMAKE=$<TARGET_FILE:djinterp_dawk_test_dcmake>"
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/djinterp_dawk_cmake_values")

# the sheet parser over every sheet the tree has: each must parse
file(GLOB _sheets CONFIGURE_DEPENDS
     "${DJINTERP_DAWK_ROOT}/res/sheets/*.dss")

foreach(_sheet IN LISTS _sheets)
    get_filename_component(_stem "${_sheet}" NAME_WE)

    add_test(NAME djinterp_dawk_test_dss_${_stem}
             COMMAND djinterp_dawk_test_dss "${_sheet}")
endforeach()

# the C sheet of sentences: what its sentences make, and each rule of it that
# is one of the sheet written by hand's held to that over its fixtures
djinterp_dawk_script(djinterp_dawk_sheet run_sheet.cmake
    "-DDSHEET=$<TARGET_FILE:djinterp_dawk_dsheet>")

file(GLOB_RECURSE _pages CONFIGURE_DEPENDS
     RELATIVE "${DJINTERP_DAWK_ROOT}"
     "${_mine}/fixtures/c_style/*.c"
     "${_mine}/fixtures/c_style/*.cpp"
     "${_mine}/fixtures/c_style/*.h"
     "${_mine}/fixtures/c_style/*.hpp")
add_test(NAME djinterp_dawk_sheets_same
         COMMAND djinterp_dawk_sheets_same
                 res/sheets/c_style.dss res/sheets/c_style_en.dss ${_pages}
         WORKING_DIRECTORY "${DJINTERP_DAWK_ROOT}")

# every rule fixture against its golden, and every rule against a fixture
djinterp_dawk_script(djinterp_dawk_rules run_rules.cmake
    "-DRULES=$<TARGET_FILE:djinterp_dawk_rules>")

# the fixer against the files it should leave
djinterp_dawk_script(djinterp_dawk_fix run_fix.cmake
    "-DDCHECK=$<TARGET_FILE:djinterp_dawk_dcheck>"
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/djinterp_dawk_fix")

# the fixer's two safety checks against their pairs (dawk's decision 45)
djinterp_dawk_script(djinterp_dawk_same_tokens run_same_tokens.cmake
    "-DDCHECK=$<TARGET_FILE:djinterp_dawk_dcheck>")
djinterp_dawk_script(djinterp_dawk_moved_lines run_moved_lines.cmake
    "-DDCHECK=$<TARGET_FILE:djinterp_dawk_dcheck>")

# headings made decimal, against the files it should leave (dawk's decision 45)
djinterp_dawk_script(djinterp_dawk_renumber run_renumber.cmake
    "-DDCHECK=$<TARGET_FILE:djinterp_dawk_dcheck>"
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/djinterp_dawk_renumber")

# tables of contents held to their headings, against the files they should
# come out as
djinterp_dawk_script(djinterp_dawk_toc run_toc.cmake
    "-DDCHECK=$<TARGET_FILE:djinterp_dawk_dcheck>"
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/djinterp_dawk_toc")

# parse's lexer against Clang's, over the tree, where Clang is found
# (dawk's decision 45a)
find_program(DJINTERP_DAWK_CLANG
             NAMES clang clang-19 clang-18 clang-17 clang-16 clang-15
             DOC   "the Clang parse's lexer is held to")

if(DJINTERP_DAWK_CLANG)
    djinterp_dawk_script(djinterp_dawk_clang_tokens run_clang_tokens.cmake
        "-DDCHECK=$<TARGET_FILE:djinterp_dawk_dcheck>"
        "-DCLANG=${DJINTERP_DAWK_CLANG}"
        "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/djinterp_dawk_clang_tokens")
    set_tests_properties(djinterp_dawk_clang_tokens PROPERTIES TIMEOUT 3600)
endif()

# the repair audit is load-bearing: the planted fault damages files without
# it, and none with it
djinterp_dawk_script(djinterp_dawk_gate_fault run_gate_fault.cmake
    "-DAUDITED=$<TARGET_FILE:djinterp_dawk_dcheck_fault_audited>"
    "-DUNAUDITED=$<TARGET_FILE:djinterp_dawk_dcheck_fault_unaudited>"
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/djinterp_dawk_gate_fault")

# the driver's resolution of a sheet's claims
djinterp_dawk_script(djinterp_dawk_claims run_claims.cmake
    "-DDCHECK=$<TARGET_FILE:djinterp_dawk_dcheck>")

# the driver over the fixtures, against the harness's goldens
djinterp_dawk_script(djinterp_dawk_agree run_agree.cmake
    "-DDCHECK=$<TARGET_FILE:djinterp_dawk_dcheck>")


#------------------------------------------------------------------------------
# installing, standing alone only: an enclosing project has its own rules
#------------------------------------------------------------------------------
if(_standalone)
    install(TARGETS djinterp_dawk_dcheck
                    djinterp_dawk_dsheet
                    djinterp_dawk_rules
                    djinterp_dawk_lint
            RUNTIME DESTINATION ".")
endif()
