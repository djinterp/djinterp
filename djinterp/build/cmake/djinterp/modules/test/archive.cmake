# =============================================================================
# djinterp - build/cmake/djinterp/modules/test/archive.cmake
#
#   test.archive: DTest's checks of archives, for any suite: making entries,
# finding them, the payload kept, the containers' shapes and the round trip,
# a C face over the archive kernel and a C++ face over the facade.
# Header-only.
# =============================================================================
djinterp_module(test.archive
    PARENT  test
    TIER    stable)
