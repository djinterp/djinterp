# =============================================================================
# djinterp - build/cmake/djinterp/math.cmake
#
#   djinterp_cpp_math: what the math module (modules/math) can compile once.
#     cpp/expr/expr.cpp          the run-time expression language
#     cpp/expr/expr_entry.cpp    its calls for C, math/c/expr/expr.h
#     c/settings.c               the module's settings
#     c/math_djin.c              its djin, the command math
#   The rest of the module is headers, and needs no library.
#
#   DJINTERP_MATH_LIBRARY makes it. It is off by default: the language takes
# minutes to compile optimized, and more than a gigabyte, and a program may
# keep it in its headers, as it does without this.
#
#     cmake -DDJINTERP_MATH_LIBRARY=ON ...
#     target_link_libraries(program PRIVATE djinterp_cpp_math)
#
#   A unit that links it reads the language's declarations alone, in seconds,
# where one that keeps it in its headers compiles it again: the target carries
# D_CFG_MATH_EXPR_COMPILED, which chooses that (cfg_expr.h). Installed, it is
# djinterp::cpp_math. A C program links it too, by the C++ compiler, which
# CMake sees to.
#
#   DJINTERP_MATH_DEFINITIONS, NAME=VALUE and more of them, are knobs of
# cfg_expr.h's for the library and for whatever links it alike. Three limits
# are the library's own, whatever a program that links it says: a compiled
# term's stack, a folded sum's terms and a Taylor polynomial's order.
#
#     cmake -DDJINTERP_MATH_LIBRARY=ON
#           "-DDJINTERP_MATH_DEFINITIONS=D_CFG_MATH_EXPR_TAYLOR_ORDER=64" ...
#
#   Built as C++17, as djinterp_cpp is; its types are the same at every level
# from C++11 up, so a program may be at any of them.
# =============================================================================

option(DJINTERP_MATH_LIBRARY
       "compile the math module's expression language once, as a library"
       OFF)
set(DJINTERP_MATH_DEFINITIONS "" CACHE STRING
    "knobs of the math module's library and of what links it: NAME=VALUE;...")

if (NOT DJINTERP_MATH_LIBRARY)
    return()
endif()

set(_math "${DJINTERP_SRC_ROOT}/djinterp/modules/math")

djinterp_add_library(djinterp_cpp_math
    SOURCES
        "${_math}/cpp/expr/expr.cpp"
        "${_math}/cpp/expr/expr_entry.cpp"
        "${_math}/c/settings.c"
        "${_math}/c/math_djin.c"
    LINKS
        djinterp_c_interp
        djinterp_c_parse
        djinterp_c_core)
target_compile_features(djinterp_cpp_math PRIVATE cxx_std_17)
target_compile_definitions(djinterp_cpp_math PUBLIC
    D_CFG_MATH_EXPR_COMPILED=1
    ${DJINTERP_MATH_DEFINITIONS})

# unoptimized, the language has more sections than an object file for Windows
# holds unless told otherwise
if (MSVC)
    set_source_files_properties("${_math}/cpp/expr/expr.cpp" PROPERTIES
        COMPILE_OPTIONS /bigobj)
elseif (MINGW)
    set_source_files_properties("${_math}/cpp/expr/expr.cpp" PROPERTIES
        COMPILE_OPTIONS -Wa,-mbig-obj)
endif()
