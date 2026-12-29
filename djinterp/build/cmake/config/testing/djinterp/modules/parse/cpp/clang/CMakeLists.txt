# djinterp/parse - the test leaf of the front ends that read through libclang
#
#   The runner (main(), here in the config tree) links with the section units
# clang_tests_*.cpp, in tests/, and with the front ends' own units, which no
# library of the framework's has. Every include in them is a path relative to
# its file, so the leaf adds no include directory but libclang's.
#   D_CFG_PARSE_LIBCLANG is 1 in both programs:
#     - parse_clang_tests          with libclang, where it is found: its C
#                                  interface, <clang-c/Index.h>, and the library
#                                  of the same LLVM, 14 or newer. LLVM's own
#                                  directories are looked in, the newest first,
#                                  and before them the one that
#                                  DJINTERP_LIBCLANG_ROOT names, as
#                                  -DDJINTERP_LIBCLANG_ROOT=/usr/lib/llvm-18
#                                  does, in a build directory not configured
#                                  before. One this build cannot link, as a
#                                  32-bit build a 64-bit one, is passed over
#     - parse_clang_without_tests  without it, where the compiler does not find
#                                  <clang-c/Index.h> by itself: every parse is
#                                  refused, and the tests that read are skipped
#
#   djinterp_add_test_executable links djinterp_c_runtime, defines
# D_TESTING=1, builds C++20 and C17, sets the output directory, and
# registers the executable with CTest. Run them with
#     ctest -R parse_clang
#
# path: /build/cmake/config/testing/djinterp/modules/parse/cpp/clang/CMakeLists.txt

include(CheckCXXSourceCompiles)
include(CheckIncludeFileCXX)
include(CMakePushCheckState)

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/modules/parse/cpp/clang")
set(_front_ends "${DJINTERP_SRC_ROOT}/djinterp/modules/parse/cpp/parsers")

# the section units, a scratch main() left beside them dropped
file(GLOB _sources CONFIGURE_DEPENDS "${_tests_dir}/clang_tests_*.cpp")
list(FILTER _sources EXCLUDE REGEX "_main\\.cpp$")

list(APPEND _sources
    "${CMAKE_CURRENT_SOURCE_DIR}/clang_tests_runner.cpp"
    "${_front_ends}/c/c_parser.cpp"
    "${_front_ends}/cpp/clang_reader.cpp"
    "${_front_ends}/cpp/clang_util.cpp"
    "${_front_ends}/cpp/cpp_def_parser.cpp"
    "${_front_ends}/cpp/cpp_parser.cpp")

# ---- libclang ----------------------------------------------------------------
#   A distribution keeps each LLVM in a directory of its own, and LLVM's
# installer and Homebrew each have one place.
set(DJINTERP_LIBCLANG_ROOT "" CACHE PATH
    "the LLVM directory, with include/ and lib/, whose libclang is tested")

file(GLOB _llvm_roots "/usr/lib/llvm-*" "/usr/lib64/llvm*")
list(SORT _llvm_roots COMPARE NATURAL ORDER DESCENDING)
list(PREPEND _llvm_roots ${DJINTERP_LIBCLANG_ROOT})
list(APPEND _llvm_roots
    "/opt/homebrew/opt/llvm"
    "/usr/local/opt/llvm"
    "C:/Program Files/LLVM")

find_path(DJINTERP_LIBCLANG_INCLUDE_DIR
    NAMES clang-c/Index.h
    HINTS ${_llvm_roots}
    PATH_SUFFIXES include)
mark_as_advanced(DJINTERP_LIBCLANG_INCLUDE_DIR)

# the library of the same LLVM
if (DJINTERP_LIBCLANG_INCLUDE_DIR)
    get_filename_component(_llvm_root
        "${DJINTERP_LIBCLANG_INCLUDE_DIR}" DIRECTORY)
    find_library(DJINTERP_LIBCLANG_LIBRARY
        NAMES clang libclang
        HINTS "${_llvm_root}"
        PATH_SUFFIXES lib lib64)
    mark_as_advanced(DJINTERP_LIBCLANG_LIBRARY)
endif()

# whether this build can use the two: they may be of another architecture, or
# older than LLVM 14, whose C interface is 0.62
if (DJINTERP_LIBCLANG_INCLUDE_DIR AND DJINTERP_LIBCLANG_LIBRARY)
    cmake_push_check_state()
    list(APPEND CMAKE_REQUIRED_INCLUDES  "${DJINTERP_LIBCLANG_INCLUDE_DIR}")
    list(APPEND CMAKE_REQUIRED_LIBRARIES "${DJINTERP_LIBCLANG_LIBRARY}")
    check_cxx_source_compiles("
        #include <clang-c/Index.h>
        #if ( (CINDEX_VERSION_MAJOR == 0) && (CINDEX_VERSION_MINOR < 62) )
        #   error \"libclang is older than LLVM 14's\"
        #endif
        int main()
        {
            clang_disposeIndex(clang_createIndex(0, 0));

            return 0;
        }
        " DJINTERP_LIBCLANG_LINKS)
    cmake_pop_check_state()
endif()

if (DJINTERP_LIBCLANG_LINKS)
    message(STATUS "djinterp: parse: libclang: ${DJINTERP_LIBCLANG_LIBRARY}")

    djinterp_add_test_executable(parse_clang_tests
        SOURCES   ${_sources}
        DEFINES   D_CFG_PARSE_LIBCLANG=1
        LIBRARIES "${DJINTERP_LIBCLANG_LIBRARY}")

    #   LLVM's own header is not the framework's to keep free of warnings. The
    # directory has more in it where they are installed, libc++abi's
    # <cxxabi.h> and libunwind's <unwind.h>, which GCC would take for its own,
    # so it is looked in after the compiler's.
    if (MSVC)
        target_include_directories(parse_clang_tests SYSTEM PRIVATE
            "${DJINTERP_LIBCLANG_INCLUDE_DIR}")
    else()
        target_compile_options(parse_clang_tests PRIVATE
            "SHELL:-idirafter \"${DJINTERP_LIBCLANG_INCLUDE_DIR}\"")
    endif()

    # Windows finds a DLL beside the program before one on the PATH
    if (WIN32)
        find_file(DJINTERP_LIBCLANG_DLL
            NAMES libclang.dll
            HINTS "${_llvm_root}"
            PATH_SUFFIXES bin)
        mark_as_advanced(DJINTERP_LIBCLANG_DLL)
    endif()

    if (DJINTERP_LIBCLANG_DLL)
        add_custom_command(TARGET parse_clang_tests POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                    "${DJINTERP_LIBCLANG_DLL}"
                    "$<TARGET_FILE_DIR:parse_clang_tests>"
            VERBATIM)
    endif()
else()
    message(STATUS
        "djinterp: parse: no libclang to link: its front ends are not tested")
endif()

# ---- without it --------------------------------------------------------------
check_include_file_cxx(clang-c/Index.h DJINTERP_LIBCLANG_BY_ITSELF)

if (NOT DJINTERP_LIBCLANG_BY_ITSELF)
    djinterp_add_test_executable(parse_clang_without_tests
        SOURCES ${_sources}
        DEFINES D_CFG_PARSE_LIBCLANG=1)
endif()
