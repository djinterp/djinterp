# =============================================================================
# testing/djinterp/c/util/
#   AGGREGATE only - recurses into the child directories that carry a
# CMakeLists (archive/, color/, counter/, dhash/, dregex/, dvalue/, nest/,
# ostream/, pdf/, sink_common/, swap/ and timer/) and publishes
# all_djinterp_c_util over every test exe at or below here. The parent aggregate
# recurses straight through this file.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.11.09
# =============================================================================

djinterp_add_test_subtree(all_djinterp_c_util)
