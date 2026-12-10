# =============================================================================
# djinterp [test] -
# build/cmake/config/testing/djinterp/modules/net/cpp/CMakeLists.txt
#
#  Aggregate for modules/net/cpp's programs: recurses into each leaf. The
# programs are net's C++ tests, each a main that runs its suite through
# DTest's C face, built at C++98 and C++20 and run by CTest on its exit
# status.
#
#    - all_djinterp_cpp_modules_net : the subtree group target.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.11.20
# =============================================================================
djinterp_add_test_subtree(all_djinterp_cpp_modules_net)
