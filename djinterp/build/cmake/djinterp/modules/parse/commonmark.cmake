# =============================================================================
# djinterp - build/cmake/djinterp/modules/parse/commonmark.cmake
#
#   parse.commonmark: the CommonMark reader and its tree (decision 39 of
# 2026.12.14). Its knobs are cfg_parse.h's D_CFG_PARSE_COMMONMARK_.
# =============================================================================
djinterp_module(parse.commonmark
    PARENT  parse
    TIER    preview)
