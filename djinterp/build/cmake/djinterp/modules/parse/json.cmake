# =============================================================================
# djinterp - build/cmake/djinterp/modules/parse/json.cmake
#
#   parse.json: the JSON reader and its tree (decision 24 of 2026.12.01).
# Its knobs are cfg_parse.h's D_CFG_PARSE_JSON_.
# =============================================================================
djinterp_module(parse.json
    PARENT  parse
    TIER    preview)
