# =============================================================================
# djinterp [test] -
# build/cmake/config/testing/djinterp/modules/net/CMakeLists.txt
#
#   Aggregate for the net module's suites: recurses into its C leaves (c/)
# and its C++ leaves (cpp/).
#
#     - all_djinterp_modules_net : the subtree group target.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.02
# =============================================================================
# feature-test macros come from the build, never from a source (the style
# guides): glibc and musl hide POSIX in a strict ISO mode, so Linux defines
# _XOPEN_SOURCE=700, as the ladders do; Windows names the oldest version net
# targets, Vista's, whose Winsock net's TCP layer needs
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    add_compile_definitions(_XOPEN_SOURCE=700)
elseif(WIN32)
    add_compile_definitions(_WIN32_WINNT=0x0600)
endif()

djinterp_add_test_subtree(all_djinterp_modules_net)
