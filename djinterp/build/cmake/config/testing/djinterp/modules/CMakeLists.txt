# =============================================================================
# djinterp [test] -
# build/cmake/config/testing/djinterp/modules/CMakeLists.txt
#
#   Aggregate for the modules' suites: recurses into each module's folder,
# which holds its C suites (c/) and its C++ suites (cpp/), so that a module's
# leaves are one folder, as its sources are under inc/ and src/ (the module
# move, 2026.12.03). It takes the place of the two aggregates of the C and
# the C++ trees' modules/ folders.
#
#     - all_djinterp_modules : the subtree group target.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.02
# =============================================================================
djinterp_add_test_subtree(all_djinterp_modules)
