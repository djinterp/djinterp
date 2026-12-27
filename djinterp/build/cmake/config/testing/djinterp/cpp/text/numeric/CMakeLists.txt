# =============================================================================
# testing/djinterp/cpp/text/numeric/
#   AGGREGATE only - recurses into the child directories that carry a
# CMakeLists (number_text/) and publishes all_djinterp_cpp_text_numeric over
# every test exe at or below here. The parent aggregate recurses straight
# through this file.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.25
# =============================================================================

djinterp_add_test_subtree(all_djinterp_cpp_text_numeric)
