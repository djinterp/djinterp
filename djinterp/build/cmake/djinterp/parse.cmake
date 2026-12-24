# =============================================================================
# djinterp - build/cmake/djinterp/parse.cmake
#
#   The C libraries of the modules that read text, each its module's folder
# less what another library claimed first, so this file is included after
# document.cmake, whose layouts hold two of parse's sources and its
# diagnostics.
#     djinterp_c_parse      modules/parse/c: the lexers, expressions, JSON,
#                           the command line's arguments, man and mdoc,
#                           CommonMark
#     djinterp_c_parsegen   modules/parsegen/c: grammars and the tables made
#                           from them
#     djinterp_c_desc       c/desc, over both, and the one container whose
#                           describer is written in it
#   desc_djin.c is not in djinterp_c_desc: it is the djinterp program's desc
# command, on the command-line kit (tools/cli), which is no library here.
# =============================================================================

file(GLOB_RECURSE _djinterp_parse CONFIGURE_DEPENDS
    "${DJINTERP_SRC_ROOT}/djinterp/modules/parse/c/*.c")
djinterp_unclaimed_sources(_djinterp_parse ${_djinterp_parse})

djinterp_add_library(djinterp_c_parse
    SOURCES
        ${_djinterp_parse}
    LINKS
        djinterp_c_document
        djinterp_c_core)

file(GLOB _djinterp_parsegen CONFIGURE_DEPENDS
    "${DJINTERP_SRC_ROOT}/djinterp/modules/parsegen/c/*.c")

djinterp_add_library(djinterp_c_parsegen
    SOURCES
        ${_djinterp_parsegen}
    LINKS
        djinterp_c_parse)

file(GLOB _djinterp_desc CONFIGURE_DEPENDS
    "${DJINTERP_SRC_ROOT}/djinterp/c/desc/*.c")
list(FILTER _djinterp_desc EXCLUDE REGEX "/desc_djin\\.c$")
list(APPEND _djinterp_desc
    "${DJINTERP_SRC_ROOT}/djinterp/c/container/stack/min_stack_desc.c")
djinterp_unclaimed_sources(_djinterp_desc ${_djinterp_desc})

djinterp_add_library(djinterp_c_desc
    SOURCES
        ${_djinterp_desc}
    LINKS
        djinterp_c_parsegen
        djinterp_c_parse
        djinterp_c_core)
