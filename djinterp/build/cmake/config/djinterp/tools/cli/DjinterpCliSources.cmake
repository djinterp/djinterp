#*******************************************************************************
# djinterp [tools]                                      DjinterpCliSources.cmake
#
# The sources of djinterp's command-line kit and of the argument parser it
# is built on, for whatever compiles them:
#
#     DJINTERP_ARG_PARSER_SOURCES       the parser's C sources, the sinks it
#                                       writes through, and re_std's one C
#                                       source
#     DJINTERP_CLI_SOURCES              the kit's C sources, and the option
#                                       core, which keeps its settings
#     DJINTERP_C_FILESYS_SOURCES        filesys, which reads and writes the
#                                       kit's files: its one list, which
#                                       filesys_sources.cmake keeps
#     DJINTERP_C_RUNTIME_FORMS_SOURCES  the runtime's portable forms of the
#                                       C runtime's calls: its one list,
#                                       which runtime_forms_sources.cmake
#                                       keeps
#
# and the function
#
#     djinterp_cli_support(<prefix> <filesys> <forms> <made>)
#
# which names the two libraries the kit links beside its own, filesys's and
# the forms' (ruled 2026.12.02): the tree's djinterp_c_filesys and
# djinterp_c_runtime where the build has made them, and otherwise
# <prefix>_filesys and <prefix>_forms, made once from the two lists, which
# the caller builds at its own floor and in its own mode and <made> names.
# The cache option DJINTERP_CLI_OWN_LIBRARIES, off by default, has the two
# made from the lists even where the tree's build has its own.
#
# DjinterpCli.cmake makes the libraries a program links from them; the
# kit's tests make their own, in testing mode. DJINTERP_ROOT, the repository
# root, defaults to the tree this file is in.
#
# path:      /build/cmake/config/djinterp/tools/cli/DjinterpCliSources.cmake
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.23
#                                                            revised: 2026.12.23
#*******************************************************************************
include_guard(GLOBAL)

if(NOT DJINTERP_ROOT)
    get_filename_component(DJINTERP_ROOT
                           "${CMAKE_CURRENT_LIST_DIR}/../../../../../.."
                           ABSOLUTE)
endif()

set(_djinterp_cli_src "${DJINTERP_ROOT}/src/djinterp")
set(_djinterp_cli_parser "${_djinterp_cli_src}/modules/parse/c/cli/arg_parser")

# DJINTERP_C_FILESYS_SOURCES / DJINTERP_C_RUNTIME_FORMS_SOURCES
#   filesys's units and the runtime's portable forms, each from the list its
# own library keeps beside it.
include("${DJINTERP_ROOT}/build/cmake/djinterp/filesys_sources.cmake")
include("${DJINTERP_ROOT}/build/cmake/djinterp/runtime_forms_sources.cmake")

# DJINTERP_ARG_PARSER_SOURCES / DJINTERP_CLI_SOURCES
#   the argument parser's sources, with what it writes through; the kit's,
# with the option core.
set(DJINTERP_ARG_PARSER_SOURCES
    "${_djinterp_cli_parser}/arg_argv.c"
    "${_djinterp_cli_parser}/arg_argv_source.c"
    "${_djinterp_cli_parser}/arg_command.c"
    "${_djinterp_cli_parser}/arg_command_option.c"
    "${_djinterp_cli_parser}/arg_command_query.c"
    "${_djinterp_cli_parser}/arg_command_set.c"
    "${_djinterp_cli_parser}/arg_command_tree.c"
    "${_djinterp_cli_parser}/arg_command_util.c"
    "${_djinterp_cli_parser}/arg_common.c"
    "${_djinterp_cli_parser}/arg_completion.c"
    "${_djinterp_cli_parser}/arg_completion_fish.c"
    "${_djinterp_cli_parser}/arg_completion_pwsh.c"
    "${_djinterp_cli_parser}/arg_completion_sh.c"
    "${_djinterp_cli_parser}/arg_config.c"
    "${_djinterp_cli_parser}/arg_config_read.c"
    "${_djinterp_cli_parser}/arg_config_write.c"
    "${_djinterp_cli_parser}/arg_escape.c"
    "${_djinterp_cli_parser}/arg_formatter.c"
    "${_djinterp_cli_parser}/arg_formatter_command.c"
    "${_djinterp_cli_parser}/arg_formatter_option.c"
    "${_djinterp_cli_parser}/arg_internal.c"
    "${_djinterp_cli_parser}/arg_list.c"
    "${_djinterp_cli_parser}/arg_option.c"
    "${_djinterp_cli_parser}/arg_option_link.c"
    "${_djinterp_cli_parser}/arg_option_result.c"
    "${_djinterp_cli_parser}/arg_option_set.c"
    "${_djinterp_cli_parser}/arg_option_value.c"
    "${_djinterp_cli_parser}/arg_parse.c"
    "${_djinterp_cli_parser}/arg_parse_option.c"
    "${_djinterp_cli_parser}/arg_parse_positional.c"
    "${_djinterp_cli_parser}/arg_parse_text.c"
    "${_djinterp_cli_parser}/arg_parser.c"
    "${_djinterp_cli_parser}/arg_process.c"
    "${_djinterp_cli_parser}/arg_process_config.c"
    "${_djinterp_cli_parser}/arg_suggest.c"
    "${_djinterp_cli_parser}/arg_system.c"
    "${_djinterp_cli_parser}/arg_type.c"
    "${_djinterp_cli_parser}/arg_validator.c"
    "${_djinterp_cli_parser}/arg_validator_extra.c"
    "${_djinterp_cli_parser}/arg_validator_member.c"
    "${_djinterp_cli_parser}/arg_validator_path.c"
    "${_djinterp_cli_parser}/arg_validator_unit.c"
    "${_djinterp_cli_src}/c/dio.c"
    "${_djinterp_cli_src}/c/dstdlib.c"
    # the terminal's width (file_desc.c), with the native handles its
    # Windows side converts errors through (file_common.c)
    "${_djinterp_cli_src}/c/filesys/file_common.c"
    "${_djinterp_cli_src}/c/filesys/file_desc.c"
    "${_djinterp_cli_src}/c/text/command_line.c"
    "${_djinterp_cli_src}/c/text/float_text.c"
    "${_djinterp_cli_src}/c/text/symbol/ascii.c"
    "${_djinterp_cli_src}/c/text/text_distance.c"
    "${_djinterp_cli_src}/c/text/text_wrap.c"
    "${_djinterp_cli_src}/c/text/unicode/utf.c"
    "${_djinterp_cli_src}/c/util/sink_common.c"
    "${DJINTERP_ROOT}/src/re_std/c/cstdint/dstdint.c")

set(DJINTERP_CLI_SOURCES
    "${_djinterp_cli_src}/tools/cli/c/cli_edit.c"
    "${_djinterp_cli_src}/tools/cli/c/cli_format.c"
    "${_djinterp_cli_src}/tools/cli/c/cli_help.c"
    "${_djinterp_cli_src}/tools/cli/c/cli_io.c"
    "${_djinterp_cli_src}/tools/cli/c/cli_operand.c"
    "${_djinterp_cli_src}/tools/cli/c/cli_plugin.c"
    "${_djinterp_cli_src}/tools/cli/c/cli_program.c"
    "${_djinterp_cli_src}/tools/cli/c/cli_settings.c"
    "${_djinterp_cli_src}/tools/cli/c/cli_system.c"
    # the option core the settings are kept in (cli_settings.h): option_env
    # and its registry, and the option sets beneath them; option_env reads
    # the environment through the runtime's dstdlib
    "${_djinterp_cli_src}/c/option/option_common.c"
    "${_djinterp_cli_src}/c/option/option_env.c"
    "${_djinterp_cli_src}/c/option/option_env_registry.c"
    "${_djinterp_cli_src}/c/option/option_set.c"
    "${_djinterp_cli_src}/c/option/option_set_common.c")


# DJINTERP_CLI_OWN_LIBRARIES
#   cache: filesys and the runtime's forms made from their lists even where
# the tree's build has made its own libraries of them.
option(DJINTERP_CLI_OWN_LIBRARIES
       "Make filesys and the runtime's forms for djinterp's kit from their \
lists, even where the tree's build has made its own libraries of them"
       OFF)

# djinterp_cli_support
#   function: names in <filesys> and <forms> the two libraries the kit links
# beside its own. The tree's djinterp_c_filesys and djinterp_c_runtime,
# where the build has made both and DJINTERP_CLI_OWN_LIBRARIES is off: one
# copy of each in every program the tree's build makes. Otherwise
# <prefix>_filesys and <prefix>_forms, static, made once from the two lists
# - filesys's linking the forms', as the tree's links the runtime - and
# named in <made>, for the caller to build at its own floor and in its own
# mode; <made> is empty when nothing was made.
function(djinterp_cli_support _prefix _filesys _forms _made)
    if( (TARGET djinterp_c_filesys)       AND
        (TARGET djinterp_c_runtime)       AND
        (NOT DJINTERP_CLI_OWN_LIBRARIES) )
        set(${_filesys} djinterp_c_filesys PARENT_SCOPE)
        set(${_forms}   djinterp_c_runtime PARENT_SCOPE)
        set(${_made}    ""                 PARENT_SCOPE)

        return()
    endif()

    set(_made_now "")

    if(NOT TARGET ${_prefix}_forms)
        add_library(${_prefix}_forms STATIC
            ${DJINTERP_C_RUNTIME_FORMS_SOURCES})
        list(APPEND _made_now ${_prefix}_forms)
    endif()

    if(NOT TARGET ${_prefix}_filesys)
        add_library(${_prefix}_filesys STATIC ${DJINTERP_C_FILESYS_SOURCES})
        target_link_libraries(${_prefix}_filesys PUBLIC ${_prefix}_forms)
        list(APPEND _made_now ${_prefix}_filesys)
    endif()

    set(${_filesys} ${_prefix}_filesys PARENT_SCOPE)
    set(${_forms}   ${_prefix}_forms   PARENT_SCOPE)
    set(${_made}    "${_made_now}"     PARENT_SCOPE)
endfunction()
