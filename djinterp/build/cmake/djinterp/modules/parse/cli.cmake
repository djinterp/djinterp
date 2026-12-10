# =============================================================================
# djinterp - build/cmake/djinterp/modules/parse/cli.cmake
#
#   parse.cli: the command-line argument parser, its C core and its C++
# face, with a configuration header of its own. Stable: the cli kit, stable
# since 0.8.0, stands on it.
# =============================================================================
djinterp_module(parse.cli
    PARENT  parse
    TIER    stable
    KNOBS   D_CFG_ARG_PARSER_
    CONFIG
        inc/djinterp/modules/parse/config/c/cli/arg_parser/cfg_arg_parser.h)
