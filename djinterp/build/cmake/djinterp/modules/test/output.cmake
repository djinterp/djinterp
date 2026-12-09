# =============================================================================
# djinterp - build/cmake/djinterp/modules/test/output.cmake
#
#   test.output: DTest's reports: the report's model, its runner, its
# packaging, and its rendering as documents, layouts and PDF. The layout
# suites read their specs with parse.
# =============================================================================
djinterp_module(test.output
    PARENT   test
    TIER     stable
    DEPENDS  parse)
