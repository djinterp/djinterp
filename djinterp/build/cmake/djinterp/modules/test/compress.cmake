# =============================================================================
# djinterp - build/cmake/djinterp/modules/test/compress.cmake
#
#   test.compress: DTest's checks of compressed output, for any suite: the
# payloads, the framing a codec must write, the round trip and its verdicts,
# a C face over the compress kernel and a C++ face over the C. Header-only.
# =============================================================================
djinterp_module(test.compress
    PARENT  test
    TIER    stable)
