/*******************************************************************************
* djinterp [utility]                                  compress_options_tests.hpp
*
*   Unit-test header for compress_options.hpp - the codec-aware compression
* option vocabulary (the expanded, authoritative form of the minimal
* DCompressOptions that compress.hpp ships).  It declares every test function
* (all flat in djinterp::testing) and the shared check macro and helpers the
* section translation units use; it defines no test bodies itself.
*
*   compress_options.hpp is pure, header-only data: eight categorical enums,
* seven per-codec option structs, and the DCompressOptions aggregate, with all
* defaults set in constructors.  There is no behavior to drive - so this suite
* verifies the DATA CONTRACT the rest of the library relies on:
*   - every field's default matches its documented sentinel (the whole
*     "leave it to the backend" design rests on these, and several are
*     deliberately non-zero: lzma.check is crc64, lzma.lc/lp/pb and
*     brotli.quality are -1, zstd.content_size_flag / dict_id_flag are true,
*     DCompressOptions.level is -1);
*   - each categorical enum is a PLAIN enum (int-convertible, version-portable)
*     whose neutral first enumerator is 0 and whose ordering is stable;
*   - each struct is trivially copyable and standard-layout (the header's
*     "POD-ish, C++98-portable, ABI-stable" claim - though not is_trivial,
*     since the constructors are user-provided);
*   - the aggregate default-constructs each sub-block, and DCompressOptions has
*     value semantics (independent, deep copies).
*
*   The suite is header-only and does not link the compressor: facade-level
* consumption of options (the generic `level` mapped onto each codec) is
* covered by the compress suite's options section; compress.cpp currently reads
* only `level`, so the advanced per-codec fields are forward-looking vocabulary
* whose contract - defaults and layout - is what this suite pins.
*
*   The sections mirror the header's own table of contents, one .cpp per region:
*   - compress_options_tests_enums.cpp       the eight categorical enums
*   - compress_options_tests_deflate.cpp     DDeflateOptions
*   - compress_options_tests_bzip2.cpp       DBzip2Options
*   - compress_options_tests_lzma.cpp        DLzmaOptions
*   - compress_options_tests_zstd.cpp        DZstdOptions
*   - compress_options_tests_lz4.cpp         DLz4Options
*   - compress_options_tests_brotli.cpp      DBrotliOptions
*   - compress_options_tests_gzip.cpp        DGzipOptions
*   - compress_options_tests_aggregate.cpp   DCompressOptions
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/util/compress/compress_options_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.21
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SHARED HELPERS
    --------------
2.  TESTS
    -----
    1.  compress_options_tests_enums.cpp
    2.  compress_options_tests_deflate.cpp
    3.  compress_options_tests_bzip2.cpp
    4.  compress_options_tests_lzma.cpp
    5.  compress_options_tests_zstd.cpp
    6.  compress_options_tests_lz4.cpp
    7.  compress_options_tests_brotli.cpp
    8.  compress_options_tests_gzip.cpp
    9.  compress_options_tests_aggregate.cpp
*/

#ifndef DJINTERP_TESTS_COMPRESS_OPTIONS_
#define DJINTERP_TESTS_COMPRESS_OPTIONS_ 1

// std
#include <cstddef>      // size_t, offsetof
#include <cstdio>       // std::printf
#include <type_traits>  // std::is_trivially_copyable, std::is_enum
// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../../inc/djinterp/cpp/util/compress/compress_options.hpp"  // the vocabulary under test
// re_std
#include "../../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // INT32_MIN


// D_CO_CHECK
//   macro: the section suites' assertion primitive.  Evaluates _cond and, if it
// is false, prints the condition and where it is, then returns false from the
// enclosing bool() test function.  Unique two-letter prefix (CO == Compress
// Options) so it never collides with a co-compiled suite's macro (e.g. the
// compress suite's D_CP_CHECK).
#define D_CO_CHECK(_cond)                                                      \
    do                                                                         \
    {                                                                          \
        if (!(_cond))                                                          \
        {                                                                      \
            std::printf("      [check] FAIL: %s  (%s:%d)\n",                   \
                        #_cond, __FILE__, __LINE__);                           \
            return false;                                                      \
        }                                                                      \
    }                                                                          \
    while (false)

NS_DJINTERP
NS_TESTING


//==============================================================================
// 1.  SHARED HELPERS
//==============================================================================
//   Small compile-time-property probes used across the section suites.  They
// are function templates (implicitly inline), so every translation unit that
// includes this header may instantiate them without an ODR conflict.

// pod_ish_layout
//   helper: true iff Type is safe to treat as portable, ABI-stable plain data -
// trivially copyable (memcpy-safe), standard-layout (predictable field order,
// no reordering), trivially destructible, and non-polymorphic (no vtable).
// This is exactly the header's "POD-ish" claim; note it does NOT require
// is_trivial, because DCompressOptions has a user-provided constructor that
// runs d_compress_options_init.
template<typename Type>
inline
bool
pod_ish_layout()
{
    return ( (std::is_trivially_copyable<Type>::value)      &&
             (std::is_standard_layout<Type>::value)         &&
             (std::is_trivially_destructible<Type>::value)  &&
             (!std::is_polymorphic<Type>::value) );
}

// plain_enum
//   helper: true iff Enum is a PLAIN (unscoped) enum - one that converts
// implicitly to int (an enum class would not).  Confirms the header's choice of
// version-portable plain enums over enum class.
template<typename Enum>
inline
bool
plain_enum()
{
    return ( (std::is_enum<Enum>::value) &&
             (std::is_convertible<Enum, int>::value) );
}


//==============================================================================
// 2.  TESTS
//==============================================================================
// A group per section file.

// 2.1    compress_options_tests_enums.cpp
//------------------------------------------------------------------------------
bool
tests_compress_options_enum_deflate_strategy();

bool
tests_compress_options_enum_lzma_check();

bool
tests_compress_options_enum_lzma_mode();

bool
tests_compress_options_enum_lzma_match_finder();

bool
tests_compress_options_enum_zstd_strategy();

bool
tests_compress_options_enum_lz4_block_size();

bool
tests_compress_options_enum_lz4_block_mode();

bool
tests_compress_options_enum_brotli_mode();

bool
tests_compress_options_enum_neutral_defaults_are_zero();

bool
tests_compress_options_enum_are_plain();

// 2.2    compress_options_tests_deflate.cpp
//------------------------------------------------------------------------------
bool
tests_compress_options_deflate_defaults();

bool
tests_compress_options_deflate_fields();

bool
tests_compress_options_deflate_layout();

// 2.3    compress_options_tests_bzip2.cpp
//------------------------------------------------------------------------------
bool
tests_compress_options_bzip2_defaults();

bool
tests_compress_options_bzip2_fields();

bool
tests_compress_options_bzip2_layout();

// 2.4    compress_options_tests_lzma.cpp
//------------------------------------------------------------------------------
bool
tests_compress_options_lzma_defaults();

bool
tests_compress_options_lzma_sentinels();

bool
tests_compress_options_lzma_fields();

bool
tests_compress_options_lzma_layout();

// 2.5    compress_options_tests_zstd.cpp
//------------------------------------------------------------------------------
bool
tests_compress_options_zstd_defaults();

bool
tests_compress_options_zstd_flag_defaults();

bool
tests_compress_options_zstd_fields();

bool
tests_compress_options_zstd_layout();

// 2.6    compress_options_tests_lz4.cpp
//------------------------------------------------------------------------------
bool
tests_compress_options_lz4_defaults();

bool
tests_compress_options_lz4_fields();

bool
tests_compress_options_lz4_layout();

// 2.7    compress_options_tests_brotli.cpp
//------------------------------------------------------------------------------
bool
tests_compress_options_brotli_defaults();

bool
tests_compress_options_brotli_fields();

bool
tests_compress_options_brotli_layout();

// 2.8    compress_options_tests_gzip.cpp
//------------------------------------------------------------------------------
bool
tests_compress_options_gzip_defaults();

bool
tests_compress_options_gzip_fields();

bool
tests_compress_options_gzip_layout();

// 2.9    compress_options_tests_aggregate.cpp
//------------------------------------------------------------------------------
bool
tests_compress_options_aggregate_level_default();

bool
tests_compress_options_aggregate_subobjects_defaulted();

bool
tests_compress_options_aggregate_independence();

bool
tests_compress_options_aggregate_value_semantics();

bool
tests_compress_options_aggregate_layout();

bool
tests_compress_options_aggregate_unset_sentinel();

NS_END  // testing
NS_END  // djinterp


#endif  // DJINTERP_TESTS_COMPRESS_OPTIONS_
