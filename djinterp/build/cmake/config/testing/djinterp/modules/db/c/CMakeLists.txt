# =============================================================================
# djinterp [test] -
# build/cmake/config/testing/djinterp/modules/db/c/CMakeLists.txt
#
#   Aggregate for modules/db/c's suites: recurses into each vendor's leaf
# (sqlite, mariadb, postgres, mongodb, neo4j), every one in DTest's C face.
#
#     - all_djinterp_c_modules_db : the subtree group target.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.11.10
# =============================================================================
djinterp_add_test_subtree(all_djinterp_c_modules_db)
