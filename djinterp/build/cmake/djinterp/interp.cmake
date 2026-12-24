# =============================================================================
# djinterp - build/cmake/djinterp/interp.cmake
#
#   djinterp_c_interp: the interp module's C side (modules/interp/c), a
# program's djins: their records, the set of them and their settings. The C++
# side is a preview that no command reaches, built by its own leaf and in no
# library (the interpreter's design, decision 1).
#   awk's djin (awk_djin.c) is not in it either: it runs its command through
# dawk's interpreter, which is dawk's program's and in no library, so the
# djinterp program and awk's suite build it with dawk's sources, as their
# leaves say.
# =============================================================================

file(GLOB _djinterp_interp CONFIGURE_DEPENDS
    "${DJINTERP_SRC_ROOT}/djinterp/modules/interp/c/*.c")
list(FILTER _djinterp_interp EXCLUDE REGEX "/awk_djin\\.c$")

djinterp_add_library(djinterp_c_interp
    SOURCES
        ${_djinterp_interp}
    LINKS
        djinterp_c_core)
