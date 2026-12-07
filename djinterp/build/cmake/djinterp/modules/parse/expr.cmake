# =============================================================================
# djinterp - build/cmake/djinterp/modules/parse/expr.cmake
#
#   parse.expr: expression core v2, its C core and its C++ face. Its knobs
# are cfg_parse.h's D_CFG_PARSE_EXPR_.
# =============================================================================
djinterp_module(parse.expr
    PARENT  parse
    TIER    stable
    DOC     docs/djinterp/modules/parse/c/expr/expression_core_v2.html)
