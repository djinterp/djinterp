#*******************************************************************************
# djinterp [tools]                                             run_install.cmake
#
# Installs a build of djinterp under a prefix of its own, moves it, and builds
# and runs a project that has only the prefix.
#   The prefix is moved after the install, so a path of the build or of the
# first prefix left in an installed file is a failure. So is a header the
# library has and the install lacks, unless install.cmake says it is not
# installed.
#
#   usage:  cmake -DBUILD=<djinterp's build> -DCONFIG=<its configuration>
#                 -DCONSUMER=<the project> -DWORK=<a folder to use>
#                 -DGENERATOR=<CMake's generator> -DVERSION=<djinterp's>
#                 -DC_COMPILER=<cc> -DCXX_COMPILER=<c++>
#                 [-DPLATFORM=<>] [-DTOOLSET=<>] [-DTOOLCHAIN=<file>]
#                 [-DC_FLAGS=<>] [-DCXX_FLAGS=<>] [-DPKG_CONFIG=<program>]
#                 [-DC_CONFIG_FLAGS=<>] [-DCXX_CONFIG_FLAGS=<>]
#                 -P run_install.cmake
#   exit:   0 when every step passes; otherwise an error naming the first that
#           did not
#
# path:      /build/cmake/config/testing/djinterp/tools/install/run_install.cmake
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
#                                                            revised: 2026.12.28
#*******************************************************************************
cmake_minimum_required(VERSION 3.21)

foreach(_needed BUILD CONSUMER WORK GENERATOR VERSION C_COMPILER CXX_COMPILER)
    if ("${${_needed}}" STREQUAL "")
        message(FATAL_ERROR "run_install: -D${_needed}= is missing; the usage "
                            "is in this file's banner")
    endif()
endforeach()

# djinterp_install_run
#   function: runs a command, and stops with its output where it fails.
function(djinterp_install_run _what)
    execute_process(COMMAND ${ARGN}
        RESULT_VARIABLE _result
        OUTPUT_VARIABLE _output
        ERROR_VARIABLE  _output)
    if (NOT _result EQUAL 0)
        message(FATAL_ERROR "run_install: ${_what} failed (${_result}):\n"
                            "${_output}")
    endif()
    message(STATUS "run_install: ${_what}: ok")
endfunction()

set(_config "")
if (CONFIG)
    set(_config --config "${CONFIG}")
endif()

# -----------------------------------------------------------------------------
# 1. the install, moved
# -----------------------------------------------------------------------------
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
djinterp_install_run("the install"
    "${CMAKE_COMMAND}" --install "${BUILD}" ${_config}
    --prefix "${WORK}/first")
file(RENAME "${WORK}/first" "${WORK}/prefix")

file(GLOB_RECURSE _texts "${WORK}/prefix/*.cmake" "${WORK}/prefix/*.pc")
foreach(_text IN LISTS _texts)
    file(READ "${_text}" _content)
    foreach(_path "${BUILD}" "${WORK}/first")
        string(FIND "${_content}" "${_path}" _at)
        if (NOT _at EQUAL -1)
            message(FATAL_ERROR "run_install: ${_text} names ${_path}, which "
                                "no other machine has")
        endif()
    endforeach()
endforeach()

# -----------------------------------------------------------------------------
# 2. the consumer, through find_package
# -----------------------------------------------------------------------------
set(_configure
    "${CMAKE_COMMAND}" -S "${CONSUMER}" -G "${GENERATOR}"
    "-DCMAKE_C_COMPILER=${C_COMPILER}"
    "-DCMAKE_CXX_COMPILER=${CXX_COMPILER}"
    "-DCMAKE_C_FLAGS=${C_FLAGS}"
    "-DCMAKE_CXX_FLAGS=${CXX_FLAGS}"
    "-DDJINTERP_WANTED=${VERSION}")
if (CONFIG)
    list(APPEND _configure "-DCMAKE_BUILD_TYPE=${CONFIG}")
    # the configuration's flags, under its own name, where the build had any
    string(TOUPPER "${CONFIG}" _config_name)
    if (NOT "${C_CONFIG_FLAGS}" STREQUAL "")
        list(APPEND _configure
            "-DCMAKE_C_FLAGS_${_config_name}=${C_CONFIG_FLAGS}")
    endif()
    if (NOT "${CXX_CONFIG_FLAGS}" STREQUAL "")
        list(APPEND _configure
            "-DCMAKE_CXX_FLAGS_${_config_name}=${CXX_CONFIG_FLAGS}")
    endif()
endif()
if (PLATFORM)
    list(APPEND _configure -A "${PLATFORM}")
endif()
if (TOOLSET)
    list(APPEND _configure -T "${TOOLSET}")
endif()
if (TOOLCHAIN)
    list(APPEND _configure "-DCMAKE_TOOLCHAIN_FILE=${TOOLCHAIN}")
endif()

djinterp_install_run("find_package's configure"
    ${_configure} -B "${WORK}/found" "-DCMAKE_PREFIX_PATH=${WORK}/prefix")
djinterp_install_run("find_package's build"
    "${CMAKE_COMMAND}" --build "${WORK}/found" ${_config})
djinterp_install_run("find_package's programs"
    "${CMAKE_CTEST_COMMAND}" --test-dir "${WORK}/found" -C "${CONFIG}"
    --output-on-failure)

# -----------------------------------------------------------------------------
# 3. the consumer, through pkg-config
# -----------------------------------------------------------------------------
#   A .pc file's flags are a Unix compiler's.
if (NOT PKG_CONFIG OR CMAKE_HOST_WIN32)
    message(STATUS "run_install: no pkg-config; djinterp.pc is not tried")
    return()
endif()

# djinterp.pc is beside the libraries, and re_std.pc, which it requires, under
# share/: the two folders pkg-config looks in where it knows the prefix
file(GLOB_RECURSE _packages "${WORK}/prefix/*/djinterp.pc"
                            "${WORK}/prefix/*/re_std.pc")
set(_pc_dirs "")
foreach(_pc IN LISTS _packages)
    get_filename_component(_pc_dir "${_pc}" DIRECTORY)
    list(APPEND _pc_dirs "${_pc_dir}")
endforeach()
list(JOIN _pc_dirs ":" _pc_dirs)
set(ENV{PKG_CONFIG_PATH} "${_pc_dirs}")

djinterp_install_run("pkg-config's configure"
    ${_configure} -B "${WORK}/packaged" -DDJINTERP_THROUGH_PKG_CONFIG=ON
    "-DPKG_CONFIG_EXECUTABLE=${PKG_CONFIG}")
djinterp_install_run("pkg-config's build"
    "${CMAKE_COMMAND}" --build "${WORK}/packaged" ${_config})
djinterp_install_run("pkg-config's programs"
    "${CMAKE_CTEST_COMMAND}" --test-dir "${WORK}/packaged" -C "${CONFIG}"
    --output-on-failure)
