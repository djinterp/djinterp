# =============================================================================
# djinterp [test] -
# build/cmake/config/testing/djinterp/tools/dkey/CMakeLists.txt
#
#   dkey's test, a CTest test run as a CMake script (run_dkey.cmake):
#     - dkey_tests: keys made, encrypted with a passphrase and never
#       overwritten; passphrases changed and taken away; a module signed and
#       verified; a signature made in two steps (prepare, attach) equal to
#       one made in one; every change to the module, its signature or the
#       key file refused; secret key and passphrase files others can read
#       refused; and usage errors exiting 2.
#   Where an openssl of version 3 or later is on the build machine, its key
#   signs a module too, through prepare and attach; where none is, that
#   check is skipped, not failed.
#   Made only where dkey is (DJINTERP_BUILD_DKEY).
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.04
# =============================================================================

if (NOT TARGET dkey)
    return()
endif()

set(_launcher "")

if ( (CMAKE_CROSSCOMPILING) AND
     (CMAKE_CROSSCOMPILING_EMULATOR) )
    list(GET CMAKE_CROSSCOMPILING_EMULATOR 0 _launcher)
endif()

find_program(DJINTERP_DKEY_TEST_OPENSSL
             NAMES openssl
             DOC   "openssl that dkey_tests signs with, as a key outside dkey")

set(_openssl "")

if (DJINTERP_DKEY_TEST_OPENSSL)
    set(_openssl "${DJINTERP_DKEY_TEST_OPENSSL}")
endif()

add_test(NAME dkey_tests
         COMMAND "${CMAKE_COMMAND}"
                 "-DDKEY=$<TARGET_FILE:dkey>"
                 "-DLAUNCHER=${_launcher}"
                 "-DOPENSSL=${_openssl}"
                 "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/dkey_work"
                 -P "${CMAKE_CURRENT_LIST_DIR}/run_dkey.cmake")

set_tests_properties(dkey_tests PROPERTIES
    FAIL_REGULAR_EXPRESSION "FAIL ")
