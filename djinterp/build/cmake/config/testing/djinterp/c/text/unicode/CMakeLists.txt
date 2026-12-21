# =============================================================================
# testing/djinterp/c/text/unicode/
#   AGGREGATE only - recurses into the child directories that carry a
# CMakeLists (utf/) and publishes all_djinterp_c_text_unicode over every test
# exe at or below here. The parent aggregate recurses straight through this
# file.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.19
# =============================================================================

djinterp_add_test_subtree(all_djinterp_c_text_unicode)
