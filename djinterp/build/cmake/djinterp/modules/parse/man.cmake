# =============================================================================
# djinterp - build/cmake/djinterp/modules/parse/man.cmake
#
#   parse.man: the man-page renderer, its page model, its readers of a help
# description with its prose and of mdoc pages, and its writers of mdoc,
# man(7) and the wiki (the owner's rulings of 2026.12.20). It reads with the
# JSON, CommonMark and mdoc readers. Its knobs are cfg_parse.h's
# D_CFG_PARSE_MAN_.
# =============================================================================
djinterp_module(parse.man
    PARENT   parse
    TIER     preview
    DEPENDS  parse.json parse.commonmark parse.mdoc)
