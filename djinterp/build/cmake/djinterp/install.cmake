# =============================================================================
# djinterp - build/cmake/djinterp/install.cmake
#
#   What `cmake --install` puts under a prefix, for a program outside the
# tree:
#     include/djinterp                    the headers
#     lib/                                every library djinterp_add_library
#                                         made, and the runtime
#     lib/cmake/djinterp/                 the package find_package(djinterp)
#                                         reads
#     lib/pkgconfig/djinterp.pc           the same for pkg-config
#   and, where re_std was not installed already but built with (re_std.cmake),
# re_std's own headers and package, which every one of these asks for. They
# have no machine code, so CMake's and pkg-config's files are under share/:
# a program that names a prefix in PKG_CONFIG_PATH names lib/pkgconfig and
# share/pkgconfig.
#
#     find_package(djinterp 0.8 REQUIRED)
#     target_link_libraries(program PRIVATE djinterp::c_core)
#
#   An installed library's name is its target's with djinterp:: for
# djinterp_: djinterp::c_core, djinterp::c_desc, djinterp::cpp.
# djinterp::headers is the headers alone, for a program that uses only what
# is all header: meta and most of the C++ side. pkg-config has two names,
# djinterp for every library and djinterp-headers for none.
#   A program that links a library is compiled with the knobs it was built
# with (memory's layout, the codecs it lacks), which the targets and the .pc
# file carry; one that takes the headers alone chooses its own.
#   A C program compiled as strict ISO C (CMake's C_EXTENSIONS OFF) names the
# POSIX it asks of the system's headers itself, as djinterp's own build does,
# since a header must not: _XOPEN_SOURCE=700 on Linux. Without it the headers
# that need POSIX, dmutex.h's among them, do not compile there.
#   To build and install without the tests:
#     cmake -S build/cmake/config -B out -DBUILD_TESTING=OFF
#     cmake --build out && cmake --install out --prefix <where>
#
#   Not installed:
#     net's and db's sources. Their libraries need outside ones, so each
#       comes with its module's manifest (manifest.cmake: LIBRARY, REQUIRES).
#       Their headers are, since the configuration header reads theirs.
#     the interpreter's C++ skeleton, which no command reaches, and the
#       programs' own headers (tools/).
#   DJINTERP_INSTALL=OFF makes no install rules. It is off by default where
# djinterp is a part of another project, which installs what it wants.
#
#   Included once every library is made.
# =============================================================================

if (CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    set(_djinterp_install_default ON)
else()
    set(_djinterp_install_default OFF)
endif()
option(DJINTERP_INSTALL "make rules to install the headers and libraries"
       ${_djinterp_install_default})
if (NOT DJINTERP_INSTALL)
    return()
endif()

include(CMakePackageConfigHelpers)

set(_djinterp_package_dir "${CMAKE_INSTALL_LIBDIR}/cmake/djinterp")

# -----------------------------------------------------------------------------
# 1. the headers
# -----------------------------------------------------------------------------
#   Every file less what a header's folder can hold besides.
install(DIRECTORY
        "${DJINTERP_INC_ROOT}/djinterp"
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
    COMPONENT   djinterp_headers
    PATTERN "djinterp/tools"             EXCLUDE
    PATTERN "djinterp/modules/interp/cpp" EXCLUDE
    PATTERN "djinterp/c/desc/desc_djin.h" EXCLUDE
    PATTERN ".*"                         EXCLUDE
    PATTERN "*~"                         EXCLUDE)

# the licence, which is beside the tree in the repository
if (EXISTS "${DJINTERP_PROJECT_ROOT}/../LICENSE")
    install(FILES "${DJINTERP_PROJECT_ROOT}/../LICENSE"
        DESTINATION "${CMAKE_INSTALL_DATADIR}/licenses/djinterp"
        COMPONENT   djinterp_headers)
endif()

# the notices of the work that parts of the tree follow, which go with them
file(GLOB _djinterp_notices "${DJINTERP_PROJECT_ROOT}/docs/*_license.txt")
if (_djinterp_notices)
    install(FILES ${_djinterp_notices}
        DESTINATION "${CMAKE_INSTALL_DATADIR}/licenses/djinterp"
        COMPONENT   djinterp_headers)
endif()

add_library(djinterp_header_only INTERFACE)
target_include_directories(djinterp_header_only INTERFACE
    "$<BUILD_INTERFACE:${DJINTERP_INC_ROOT}>"
    "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>")
target_link_libraries(djinterp_header_only INTERFACE re_std::re_std)
set_target_properties(djinterp_header_only PROPERTIES EXPORT_NAME headers)

# -----------------------------------------------------------------------------
# 2. the libraries
# -----------------------------------------------------------------------------
get_property(_djinterp_libraries GLOBAL PROPERTY DJINTERP_LIBRARIES)

# a shared library's number; below 1.0 a minor version may break what the one
# before it had, so it is in the number too
set(_djinterp_soversion "${PROJECT_VERSION_MAJOR}")
if (PROJECT_VERSION_MAJOR EQUAL 0)
    string(APPEND _djinterp_soversion ".${PROJECT_VERSION_MINOR}")
endif()

foreach(_library IN LISTS _djinterp_libraries)
    string(REGEX REPLACE "^djinterp_" "" _name "${_library}")
    set_target_properties(${_library} PROPERTIES
        EXPORT_NAME ${_name}
        VERSION     "${PROJECT_VERSION}"
        SOVERSION   "${_djinterp_soversion}")
endforeach()

install(TARGETS ${_djinterp_libraries} djinterp_header_only
    EXPORT   djinterp_targets
    ARCHIVE  DESTINATION "${CMAKE_INSTALL_LIBDIR}" COMPONENT djinterp_libraries
    LIBRARY  DESTINATION "${CMAKE_INSTALL_LIBDIR}" COMPONENT djinterp_libraries
    RUNTIME  DESTINATION "${CMAKE_INSTALL_BINDIR}" COMPONENT djinterp_libraries)

# -----------------------------------------------------------------------------
# 3. the package
# -----------------------------------------------------------------------------
install(EXPORT  djinterp_targets
    FILE        djinterp-targets.cmake
    NAMESPACE   djinterp::
    DESTINATION "${_djinterp_package_dir}"
    COMPONENT   djinterp_libraries)

# it finds everything from its own folder, so a plain configure_file does; the
# way from there to the prefix, unless the libraries' folder is a whole path
if (IS_ABSOLUTE "${CMAKE_INSTALL_LIBDIR}")
    set(_djinterp_package_prefix "${CMAKE_INSTALL_PREFIX}")
else()
    string(REGEX REPLACE "[^/]+" ".." _djinterp_package_prefix
           "${_djinterp_package_dir}")
    set(_djinterp_package_prefix
        "\${CMAKE_CURRENT_LIST_DIR}/${_djinterp_package_prefix}")
endif()
configure_file(
    "${DJINTERP_LIBRARY_ROOT}/djinterp-config.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/djinterp-config.cmake"
    @ONLY)

# and the package's versions agree as the libraries' numbers do
if (PROJECT_VERSION_MAJOR EQUAL 0)
    set(_djinterp_compatibility SameMinorVersion)
else()
    set(_djinterp_compatibility SameMajorVersion)
endif()
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/djinterp-config-version.cmake"
    VERSION       "${PROJECT_VERSION}"
    COMPATIBILITY ${_djinterp_compatibility})

install(FILES
        "${CMAKE_CURRENT_BINARY_DIR}/djinterp-config.cmake"
        "${CMAKE_CURRENT_BINARY_DIR}/djinterp-config-version.cmake"
    DESTINATION "${_djinterp_package_dir}"
    COMPONENT   djinterp_libraries)

# -----------------------------------------------------------------------------
# 4. pkg-config
# -----------------------------------------------------------------------------
#   The archives in an order that a linker which reads each once can follow:
# the reverse of the order they are made in, since a library is made after
# those it links. DTest's are left out, since a unit that links them is
# compiled as a test (D_TESTING); a suite finds them with CMake. A library's
# knobs are in its target's properties, some as generator expressions, so the
# file is written when the build is generated.
set(_djinterp_pc_libs "")
set(_djinterp_pc_defines "")
foreach(_library IN LISTS _djinterp_libraries)
    if (NOT _library MATCHES "^djinterp_c_test")
        string(PREPEND _djinterp_pc_libs "-l${_library} ")
        list(APPEND _djinterp_pc_defines
            "$<TARGET_PROPERTY:${_library},INTERFACE_COMPILE_DEFINITIONS>")
    endif()
endforeach()
foreach(_library IN LISTS DJINTERP_OUTSIDE_LIBRARIES
                          DJINTERP_SYNC_OUTSIDE_LIBRARIES CMAKE_DL_LIBS)
    string(APPEND _djinterp_pc_libs "-l${_library} ")
endforeach()
string(APPEND _djinterp_pc_libs "${CMAKE_THREAD_LIBS_INIT}")
string(STRIP "${_djinterp_pc_libs}" _djinterp_pc_libs)

# the join's separator is what makes each a flag, so the first is written out
set(_djinterp_pc_defines
    "$<REMOVE_DUPLICATES:$<GENEX_EVAL:${_djinterp_pc_defines}>>")
set(_djinterp_pc_defines
    "$<$<BOOL:${_djinterp_pc_defines}>:-D$<JOIN:${_djinterp_pc_defines}, -D>>")

# the prefix is where the file is found, so that an install can be moved; a
# folder given as an absolute path stays that, and one that leads out of the
# prefix names the prefix configured. The way up from the file's folder is
# worked out on the path's words alone, under a stand-in for the prefix, since
# file(RELATIVE_PATH) takes only whole paths and on Windows "/" is not one
if (IS_ABSOLUTE "${CMAKE_INSTALL_LIBDIR}")
    set(_djinterp_pc_prefix "${CMAKE_INSTALL_PREFIX}")
    set(_djinterp_pc_libdir "${CMAKE_INSTALL_LIBDIR}")
else()
    cmake_path(SET _djinterp_pc_where NORMALIZE
               "prefix/${CMAKE_INSTALL_LIBDIR}/pkgconfig")
    if (_djinterp_pc_where MATCHES "^prefix/")
        set(_djinterp_pc_prefix "prefix")
        cmake_path(RELATIVE_PATH _djinterp_pc_prefix
                   BASE_DIRECTORY "${_djinterp_pc_where}")
        set(_djinterp_pc_prefix "\${pcfiledir}/${_djinterp_pc_prefix}")
    else()
        set(_djinterp_pc_prefix "${CMAKE_INSTALL_PREFIX}")
    endif()
    set(_djinterp_pc_libdir "\${prefix}/${CMAKE_INSTALL_LIBDIR}")
endif()
if (IS_ABSOLUTE "${CMAKE_INSTALL_INCLUDEDIR}")
    set(_djinterp_pc_includedir "${CMAKE_INSTALL_INCLUDEDIR}")
else()
    set(_djinterp_pc_includedir "\${prefix}/${CMAKE_INSTALL_INCLUDEDIR}")
endif()

foreach(_name djinterp djinterp-headers)
    configure_file("${DJINTERP_LIBRARY_ROOT}/${_name}.pc.in"
                   "${CMAKE_CURRENT_BINARY_DIR}/${_name}.pc.gen" @ONLY)
    file(GENERATE
        OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/$<CONFIG>/${_name}.pc"
        INPUT  "${CMAKE_CURRENT_BINARY_DIR}/${_name}.pc.gen")
    install(FILES "${CMAKE_CURRENT_BINARY_DIR}/$<CONFIG>/${_name}.pc"
        DESTINATION "${CMAKE_INSTALL_LIBDIR}/pkgconfig"
        COMPONENT   djinterp_libraries)
endforeach()
