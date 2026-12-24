#*******************************************************************************
# djinterp [test]                                                 CMakeLists.txt
#
# Test leaf for what `cmake --install` puts under a prefix
# (build/cmake/djinterp/install.cmake). run_install.cmake installs this build
# into a folder of its own and builds tests/djinterp/tools/install against
# it, a project outside the tree that has the prefix and nothing else: with
# find_package, and, where there is a pkg-config, with djinterp.pc. It needs
# the libraries built, as `all` does; where there is nothing to install
# (DJINTERP_INSTALL off) there is no test.
#
# path:      /build/cmake/config/testing/djinterp/tools/install/CMakeLists.txt
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
#                                                            revised: 2026.12.22
#*******************************************************************************

if (NOT DJINTERP_INSTALL OR NOT BUILD_TESTING)
    return()
endif()

find_program(DJINTERP_PKG_CONFIG NAMES pkg-config pkgconf)

# the flags of the build's configuration go to the project as its own: a
# library built with them, under the sanitizers above all, links only into a
# program built with them too. A generator of several configurations has no
# one build type, and passes none.
string(TOUPPER "${CMAKE_BUILD_TYPE}" _djinterp_install_config)

add_test(NAME djinterp_install_tests
    COMMAND "${CMAKE_COMMAND}"
        "-DBUILD=${CMAKE_BINARY_DIR}"
        "-DCONFIG=$<CONFIG>"
        "-DCONSUMER=${DJINTERP_TESTS_ROOT}/djinterp/tools/install"
        "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/work"
        "-DGENERATOR=${CMAKE_GENERATOR}"
        "-DPLATFORM=${CMAKE_GENERATOR_PLATFORM}"
        "-DTOOLSET=${CMAKE_GENERATOR_TOOLSET}"
        "-DTOOLCHAIN=${CMAKE_TOOLCHAIN_FILE}"
        "-DC_COMPILER=${CMAKE_C_COMPILER}"
        "-DCXX_COMPILER=${CMAKE_CXX_COMPILER}"
        "-DC_FLAGS=${CMAKE_C_FLAGS}"
        "-DCXX_FLAGS=${CMAKE_CXX_FLAGS}"
        "-DC_CONFIG_FLAGS=${CMAKE_C_FLAGS_${_djinterp_install_config}}"
        "-DCXX_CONFIG_FLAGS=${CMAKE_CXX_FLAGS_${_djinterp_install_config}}"
        "-DPKG_CONFIG=${DJINTERP_PKG_CONFIG}"
        "-DVERSION=${PROJECT_VERSION}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/run_install.cmake")
set_tests_properties(djinterp_install_tests PROPERTIES
    TIMEOUT 900
    LABELS  tools)
