# =============================================================================
# djinterp - build/cmake/djinterp/modules/parse/mdoc.cmake
#
#   parse.mdoc: the mdoc(7) reader and its tree (decision 39 of 2026.12.14).
# Its knobs are cfg_parse.h's D_CFG_PARSE_MDOC_.
# =============================================================================
djinterp_module(parse.mdoc
    PARENT  parse
    TIER    preview)
