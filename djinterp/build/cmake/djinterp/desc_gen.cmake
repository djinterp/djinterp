# =============================================================================
# djinterp - build/cmake/djinterp/desc_gen.cmake
#
#   desc_gen, desc's generator (DS52 A): a host tool, in C99, that makes
# desc's language data under res/desc/ into the C tables and C++ types
# desc compiles. A build that includes this file makes it first:
#     - djinterp_desc_gen, the tool, from its units and filesys's (with the
#       runtime's forms filesys links), at C99 without extensions;
#     - djinterp_desc_data, a step each build runs: desc_gen --update, which
#       writes the made files that differ from what res/desc/ makes now, and
#       nothing else, so a build after a change to the data compiles the
#       tables made from it; with DJINTERP_DESC_GEN_UPDATE off, --check,
#       which fails the build on a made file that differs;
#     - two CTest tests, djinterp_desc_gen_check (--check) and
#       djinterp_desc_gen_selftest (--selftest, the fixture's layout).
#   djinterp_desc_gen_first(<target>...) has each target built after the
# step. A cross build makes none of it - the tool runs where it is built -
# and says so; a host build of the tree makes and checks the data.
#   DJINTERP_SRC_ROOT, the tree's src/, is the tree's build's; standing
# alone, the tree is the one this file is in.
# =============================================================================
include_guard(GLOBAL)

if(DJINTERP_SRC_ROOT)
    get_filename_component(_djinterp_desc_gen_root "${DJINTERP_SRC_ROOT}/.."
                           ABSOLUTE)
else()
    get_filename_component(_djinterp_desc_gen_root
                           "${CMAKE_CURRENT_LIST_DIR}/../../.."
                           ABSOLUTE)
endif()

# filesys's units, and the runtime's forms they link
include("${CMAKE_CURRENT_LIST_DIR}/filesys_sources.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/runtime_forms_sources.cmake")

set(_djinterp_desc_gen_src
    "${_djinterp_desc_gen_root}/src/djinterp/tools/desc_gen")

# DJINTERP_DESC_GEN_SOURCES
#   desc_gen's units.
set(DJINTERP_DESC_GEN_SOURCES
    "${_djinterp_desc_gen_src}/desc_gen_c.c"
    "${_djinterp_desc_gen_src}/desc_gen_concepts.c"
    "${_djinterp_desc_gen_src}/desc_gen_cpp.c"
    "${_djinterp_desc_gen_src}/desc_gen_layout.c"
    "${_djinterp_desc_gen_src}/desc_gen_main.c"
    "${_djinterp_desc_gen_src}/desc_gen_module.c"
    "${_djinterp_desc_gen_src}/desc_gen_pack.c"
    "${_djinterp_desc_gen_src}/desc_gen_read.c"
    "${_djinterp_desc_gen_src}/desc_gen_rules.c"
    "${_djinterp_desc_gen_src}/desc_gen_text.c"
    "${_djinterp_desc_gen_src}/desc_gen_write.c"
    # text's UTF-8 codec, which desc_gen_text.c checks a source with, and
    # the sinks it writes through
    "${_djinterp_desc_gen_root}/src/djinterp/c/text/unicode/utf.c"
    "${_djinterp_desc_gen_root}/src/djinterp/c/util/sink_common.c")

# DJINTERP_DESC_GEN_UPDATE
#   cache: the build's step writes the made files that differ (ON), or
# fails the build on one (OFF).
option(DJINTERP_DESC_GEN_UPDATE
       "Have each build write desc's made files that differ from what \
res/desc/ makes now (OFF: fail the build on one)"
       ON)

if(CMAKE_CROSSCOMPILING)
    message(STATUS "djinterp: desc_gen is a host tool, and a cross build "
                   "makes none: desc's made files are used as they are")
elseif(NOT TARGET djinterp_desc_gen)
    add_executable(djinterp_desc_gen
        ${DJINTERP_DESC_GEN_SOURCES}
        ${DJINTERP_C_FILESYS_SOURCES}
        ${DJINTERP_C_RUNTIME_FORMS_SOURCES})
    set_target_properties(djinterp_desc_gen PROPERTIES
        OUTPUT_NAME         desc_gen
        C_STANDARD          99
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS        OFF
        FOLDER              "djinterp/tools")
    target_include_directories(djinterp_desc_gen PRIVATE
        "${_djinterp_desc_gen_root}/inc")

    if(MSVC)
        target_compile_options(djinterp_desc_gen PRIVATE /utf-8
                                                         /Zc:preprocessor)
        target_compile_definitions(djinterp_desc_gen PRIVATE
                                   _CRT_SECURE_NO_WARNINGS)
    else()
        target_compile_options(djinterp_desc_gen PRIVATE
                               -Wall -Wextra -pedantic)

        if(UNIX AND NOT APPLE)
            target_compile_definitions(djinterp_desc_gen PRIVATE
                                       _XOPEN_SOURCE=700)
        endif()
    endif()

    if(DJINTERP_DESC_GEN_UPDATE)
        set(_djinterp_desc_gen_mode "--update")
    else()
        set(_djinterp_desc_gen_mode "--check")
    endif()

    add_custom_target(djinterp_desc_data
        COMMAND djinterp_desc_gen --root "${_djinterp_desc_gen_root}"
                ${_djinterp_desc_gen_mode}
        COMMENT "desc's data: res/desc/ made into C and C++ (desc_gen)"
        VERBATIM)
    set_target_properties(djinterp_desc_data PROPERTIES
        FOLDER "djinterp/tools")

    add_test(NAME    djinterp_desc_gen_check
             COMMAND djinterp_desc_gen --root "${_djinterp_desc_gen_root}"
                     --check)
    add_test(NAME    djinterp_desc_gen_selftest
             COMMAND djinterp_desc_gen --root "${_djinterp_desc_gen_root}"
                     --selftest)
    set_tests_properties(djinterp_desc_gen_check
                         djinterp_desc_gen_selftest
                         PROPERTIES LABELS "desc")
endif()

# djinterp_desc_gen_first
#   function: each target named built after desc's data is made, where the
# build makes desc_gen.
function(djinterp_desc_gen_first)
    if(TARGET djinterp_desc_data)
        foreach(_target IN LISTS ARGN)
            add_dependencies(${_target} djinterp_desc_data)
        endforeach()
    endif()
endfunction()
