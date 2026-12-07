# =============================================================================
# djinterp - build/cmake/djinterp/modules/parse/syntax.cmake
#
#   parse.syntax: declarations, statements and their grouping, recognized
# over parse.lex's tokens.
# =============================================================================
djinterp_module(parse.syntax
    PARENT   parse
    TIER     preview
    DEPENDS  parse.lex)
