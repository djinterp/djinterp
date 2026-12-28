# =============================================================================
# djinterp - build/cmake/djinterp/runtime.cmake
#
#   djinterp_c_runtime: the shared C runtime, linked into every test and
# program. Needs libc only, and libm where the platform keeps it apart.
#   Besides env, the root and the stream it always held, it holds the plain
# and event kinds of the counter and the timer, dtime, string_fn and the
# memory functions string_fn calls (ruled 2026.11.17), and dstdlib, the
# environment's portable form (ruled 2026.11.22). Their atomic and mutex
# kinds are djinterp_c_sync's (sync.cmake).
#   dtime, string_fn with its memory functions, dstdlib and dio, the
# portable forms of the C runtime's calls, are listed once, in
# runtime_forms_sources.cmake, which a project outside the tree's build
# that makes them itself includes alone (the command-line kit's programs:
# ruled 2026.12.02).
#   It holds memory's four units, arena and pool among them, so that no leaf
# compiles its own. Memory's layout knobs are set here for the whole build,
# PUBLIC: every unit that links the runtime lays memory's types out as the
# runtime does, test or not (ruled 2026.11.26). DJINTERP_MEM_TALLY turns on
# the tally and its peaks (D_CFG_MEM_STATS, D_CFG_MEM_STATS_PEAK), as CI's
# builds do; DJINTERP_MEM_REDZONE the guard bands (D_CFG_MEM_REDZONE).
#   A leaf that needs another value of a knob builds what reads it
# itself, as the parse log's does; one that defines a knob that moves no
# field, as ostream_format_null's does, may compile memory's source again.
# =============================================================================

include("${CMAKE_CURRENT_LIST_DIR}/runtime_forms_sources.cmake")

set(_djinterp_runtime_sources
    # env moved from core/env/ to the top of the tree; its archive and
    # compress units are the util/ ones, whose headers the tree includes
    "${DJINTERP_SRC_ROOT}/djinterp/env/env.c"
    "${DJINTERP_SRC_ROOT}/djinterp/env/util/archive/env_archive.c"
    "${DJINTERP_SRC_ROOT}/djinterp/env/util/compress/env_compress.c"
    "${DJINTERP_SRC_ROOT}/djinterp/c/djinterp.c"
    # the compression options every DTest runner reaches, through the report
    # writer's archive (test_defaults.hpp): d_compress_options_init and its
    # kin, which the thread suites and others failed to link without
    "${DJINTERP_SRC_ROOT}/djinterp/c/util/compress/compress_common.c"
    # and the sinks compress_common.c writes through
    "${DJINTERP_SRC_ROOT}/djinterp/c/util/sink_common.c"
    # the output stream and its formatting half, which header-only C++ code
    # calls (pdf_builtin_backend.hpp's pdf_num, writer.hpp's sinks), so every
    # runner on DTest's report path needs them at link time
    "${DJINTERP_SRC_ROOT}/djinterp/c/util/ostream/ostream.c"
    "${DJINTERP_SRC_ROOT}/djinterp/c/text/ostream_format.c"
    # and text's float text, which ostream_format.c asks for the locale's
    # decimal point
    "${DJINTERP_SRC_ROOT}/djinterp/c/text/float_text.c"
    # the stream's string destination and the string it grows: the growing
    # sink of DTest's C helpers, and of any C that keeps what a producer
    # writes (ruled 2026.12.09)
    "${DJINTERP_SRC_ROOT}/djinterp/c/util/ostream/ostream_string.c"
    "${DJINTERP_SRC_ROOT}/djinterp/c/dstring.c"
    # text's UTF-8 and UTF-16 codec, which DTest's face reads its columns
    # with; it writes through the sinks above
    "${DJINTERP_SRC_ROOT}/djinterp/c/text/unicode/utf.c"
    # text's edit distance, which c/option's suggestions measure with; every
    # leaf that compiles option_env.c links this library
    "${DJINTERP_SRC_ROOT}/djinterp/c/text/text_distance.c"
    # the archive kernel the report runner packs through (d_archive_create_to_sink,
    # d_archive_extract and their kin), which three runners failed to link without
    "${DJINTERP_SRC_ROOT}/djinterp/c/util/archive/archive_common.c"
    # and its structure probes, which archive_detect.hpp forwards to
    "${DJINTERP_SRC_ROOT}/djinterp/c/util/archive/archive_detect.c"
    # the default memory source printf's heap fallback in ostream_format.c
    # draws from (d_mem_source_default), and the common layer it calls into;
    # both need only libc
    "${DJINTERP_SRC_ROOT}/djinterp/c/memory/mem_source.c"
    "${DJINTERP_SRC_ROOT}/djinterp/c/memory/mem_common.c"
    # memory's arena and pool, which desc's describers, the C++ faces and the
    # file tree's nodes call: here, so that no leaf compiles them itself
    "${DJINTERP_SRC_ROOT}/djinterp/c/memory/arena.c"
    "${DJINTERP_SRC_ROOT}/djinterp/c/memory/pool.c"
    # the portable forms of the C runtime's calls: the language root's time
    # and string functions, the memory functions the string functions call
    # (d_memcpy), the environment, read and set the same on every platform
    # (dstdlib.h), which any unit may need in place of getenv, and dio: the
    # measure of a format, which dstring.c and DTest's face take
    # (d_vformat_length), the C runtime's formatted allocation beside it,
    # and the fault hook filesys's operations ask
    ${DJINTERP_C_RUNTIME_FORMS_SOURCES}
    # the counter and the timer, plain and event kinds: libc only
    "${DJINTERP_SRC_ROOT}/djinterp/c/util/counter/counter.c"
    "${DJINTERP_SRC_ROOT}/djinterp/c/util/counter/counter_event.c"
    "${DJINTERP_SRC_ROOT}/djinterp/c/util/timer/timer.c"
    "${DJINTERP_SRC_ROOT}/djinterp/c/util/timer/timer_event.c"
)
add_library(djinterp_c_runtime STATIC ${_djinterp_runtime_sources})
djinterp_claim_sources(djinterp_c_runtime ${_djinterp_runtime_sources})

# ---------------------------------------------------------------------------
# Compression backends.  compress_common.c (in the runtime) and the
# compress/archive TUs call every codec whose header env_compress.h detects
# (zlib, bzip2, xz, zstd, lz4, brotli), so a header found without its library
# would fail at link time.  Each library CMake finds is linked; for each one
# it does not, the codec's knob in cfg_compress.h is set off, which that
# header supports ("turning one OFF while it is installed").  Both are PUBLIC,
# so every unit that links djinterp_c_runtime sees the same choice.
#   DJINTERP_CODECS is what was found besides zlib, and
# DJINTERP_OUTSIDE_LIBRARIES every library the runtime links, by name, for the
# installed package (install.cmake): a codec's file is this machine's, so the
# installed runtime links djinterp::codec_<name>, which the package makes.
set(DJINTERP_CODECS "")
set(DJINTERP_OUTSIDE_LIBRARIES "")
find_package(ZLIB)
if(ZLIB_FOUND)
    list(APPEND DJINTERP_OUTSIDE_LIBRARIES z)
    target_link_libraries(djinterp_c_runtime PUBLIC ZLIB::ZLIB)
else()
    target_compile_definitions(djinterp_c_runtime PUBLIC
        D_CFG_COMPRESS_CODEC_DEFLATE=0)
endif()
foreach(_codec bz2:BZIP2 lzma:LZMA zstd:ZSTD lz4:LZ4)
    string(REPLACE ":" ";" _codec "${_codec}")
    list(GET _codec 0 _lib)
    list(GET _codec 1 _knob)
    find_library(DJINTERP_CODEC_${_lib} ${_lib})
    if(DJINTERP_CODEC_${_lib})
        target_link_libraries(djinterp_c_runtime PUBLIC
            "$<BUILD_INTERFACE:${DJINTERP_CODEC_${_lib}}>"
            "$<INSTALL_INTERFACE:djinterp::codec_${_lib}>")
        list(APPEND DJINTERP_CODECS ${_lib})
    else()
        target_compile_definitions(djinterp_c_runtime PUBLIC
            D_CFG_COMPRESS_CODEC_${_knob}=0)
    endif()
endforeach()
# brotli is three libraries: all three, or the codec is off
set(_brotli_libs "")
set(_brotli_count 0)
foreach(_lib brotlienc brotlidec brotlicommon)
    find_library(DJINTERP_CODEC_${_lib} ${_lib})
    if(DJINTERP_CODEC_${_lib})
        list(APPEND _brotli_libs
            "$<BUILD_INTERFACE:${DJINTERP_CODEC_${_lib}}>"
            "$<INSTALL_INTERFACE:djinterp::codec_${_lib}>")
        math(EXPR _brotli_count "${_brotli_count} + 1")
    endif()
endforeach()
if(_brotli_count EQUAL 3)
    target_link_libraries(djinterp_c_runtime PUBLIC ${_brotli_libs})
    list(APPEND DJINTERP_CODECS brotlienc brotlidec brotlicommon)
else()
    target_compile_definitions(djinterp_c_runtime PUBLIC
        D_CFG_COMPRESS_CODEC_BROTLI=0)
endif()
list(APPEND DJINTERP_OUTSIDE_LIBRARIES ${DJINTERP_CODECS})

#   The build links each codec it found, above, so MSVC's auto-link
# requests (env_compress_link.h), which name a library by its file and its
# build type, are off: they would ask for a file the build did not find,
# such as zlibd.lib in a Debug build where vcpkg's lib/ holds zlib.lib. A
# program built without CMake keeps them, as the header's default.
if(MSVC)
    target_compile_definitions(djinterp_c_runtime PUBLIC
        D_CFG_ENV_AUTOLINK=0)
endif()


djinterp_library_includes(djinterp_c_runtime)

# A 32-bit POSIX system's off_t and time_t, 64 bits wide in the library as
# c/filesys asserts, are so in whatever links it.
if (UNIX AND NOT APPLE AND CMAKE_SIZEOF_VOID_P EQUAL 4)
    target_compile_definitions(djinterp_c_runtime PUBLIC
        _FILE_OFFSET_BITS=64
        _TIME_BITS=64)
endif()

# ---------------------------------------------------------------------------
# Memory's layout knobs, one value for the whole build. Each moves a field of
# memory's public types (the tally's block, its peaks) or the bytes a request
# takes (the guard bands), so a unit that disagreed with the runtime would
# read the runtime's arenas, pools and sources laid out otherwise. PUBLIC, so
# a test unit's D_TESTING cannot change them.
option(DJINTERP_MEM_TALLY
       "memory's tally and its peaks in every allocator, for the whole build"
       OFF)
option(DJINTERP_MEM_REDZONE
       "memory's guard bands around every block, for the whole build"
       OFF)
if (DJINTERP_MEM_TALLY)
    set(_djinterp_mem_tally 1)
else()
    set(_djinterp_mem_tally 0)
endif()
if (DJINTERP_MEM_REDZONE)
    set(_djinterp_mem_redzone 1)
else()
    set(_djinterp_mem_redzone 0)
endif()
target_compile_definitions(djinterp_c_runtime PUBLIC
    D_CFG_MEM_STATS=${_djinterp_mem_tally}
    D_CFG_MEM_STATS_PEAK=${_djinterp_mem_tally}
    D_CFG_MEM_REDZONE=${_djinterp_mem_redzone})

target_compile_features(djinterp_c_runtime PRIVATE c_std_17)

set_target_properties(djinterp_c_runtime PROPERTIES
    POSITION_INDEPENDENT_CODE ON
    FOLDER                    "djinterp/runtime"
)

if (MSVC)
    target_compile_definitions(djinterp_c_runtime PRIVATE _UNICODE UNICODE)
    target_compile_options(djinterp_c_runtime PRIVATE
        /W3 /sdl /permissive- /Zc:preprocessor)
endif()

# libm, where the platform keeps it apart from libc, for every unit that
# links the runtime
if (NOT MSVC)
    find_library(DJINTERP_LIBM m)
    if (DJINTERP_LIBM)
        target_link_libraries(djinterp_c_runtime PUBLIC
            "$<BUILD_INTERFACE:${DJINTERP_LIBM}>"
            "$<INSTALL_INTERFACE:m>")
        list(APPEND DJINTERP_OUTSIDE_LIBRARIES m)
    endif()
endif()
