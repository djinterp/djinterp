/*******************************************************************************
* djinterp [utility]                                    compress_options_codes.h
*
* The values of compress_options.h's enums, as #defines: dj_deflate_strategy,
* dj_lzma_check, dj_lzma_mode, dj_lzma_mf, dj_zstd_strategy, dj_lz4_block_size,
* dj_lz4_block_mode and dj_brotli_mode. Each value is defined and commented here
* and nowhere else: compress_options.h's enums take their values from these
* names. This file includes nothing and defines nothing but these names, each
* ending in _V, so a program can take every value without the module, and any
* value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/c/util/compress/compress_options_codes.h"
*
*     if (strategy == D_DEFLATE_STRATEGY_FILTERED_V)
*     {
*         ...
*     }
*
*   or include compress_options.h, which includes this file.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/compress/compress_options_codes.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  dj_deflate_strategy
    -------------------
    1.  D_DEFLATE_STRATEGY_DEFAULT_V
    2.  D_DEFLATE_STRATEGY_FILTERED_V
    3.  D_DEFLATE_STRATEGY_HUFFMAN_ONLY_V
    4.  D_DEFLATE_STRATEGY_RLE_V
    5.  D_DEFLATE_STRATEGY_FIXED_V
2.  dj_lzma_check
    -------------
    1.  D_LZMA_CHECK_NONE_V
    2.  D_LZMA_CHECK_CRC32_V
    3.  D_LZMA_CHECK_CRC64_V
    4.  D_LZMA_CHECK_SHA256_V
3.  dj_lzma_mode
    ------------
    1.  D_LZMA_MODE_FAST_V
    2.  D_LZMA_MODE_NORMAL_V
4.  dj_lzma_mf
    ----------
    1.  D_LZMA_MF_HC3_V
    2.  D_LZMA_MF_HC4_V
    3.  D_LZMA_MF_BT2_V
    4.  D_LZMA_MF_BT3_V
    5.  D_LZMA_MF_BT4_V
5.  dj_zstd_strategy
    ----------------
    1.  D_ZSTD_STRATEGY_FAST_V
    2.  D_ZSTD_STRATEGY_DFAST_V
    3.  D_ZSTD_STRATEGY_GREEDY_V
    4.  D_ZSTD_STRATEGY_LAZY_V
    5.  D_ZSTD_STRATEGY_LAZY2_V
    6.  D_ZSTD_STRATEGY_BTLAZY2_V
    7.  D_ZSTD_STRATEGY_BTOPT_V
    8.  D_ZSTD_STRATEGY_BTULTRA_V
    9.  D_ZSTD_STRATEGY_BTULTRA2_V
6.  dj_lz4_block_size
    -----------------
    1.  D_LZ4_BLOCK_SIZE_DEFAULT_V
    2.  D_LZ4_BLOCK_SIZE_64KB_V
    3.  D_LZ4_BLOCK_SIZE_256KB_V
    4.  D_LZ4_BLOCK_SIZE_1MB_V
    5.  D_LZ4_BLOCK_SIZE_4MB_V
7.  dj_lz4_block_mode
    -----------------
    1.  D_LZ4_BLOCK_MODE_LINKED_V
    2.  D_LZ4_BLOCK_MODE_INDEPENDENT_V
8.  dj_brotli_mode
    --------------
    1.  D_BROTLI_MODE_GENERIC_V
    2.  D_BROTLI_MODE_TEXT_V
    3.  D_BROTLI_MODE_FONT_V
*/

#ifndef DJINTERP_C_UTIL_COMPRESS_OPTIONS_CODES_H
#define DJINTERP_C_UTIL_COMPRESS_OPTIONS_CODES_H 1


//==============================================================================
// 1.  dj_deflate_strategy
//==============================================================================
// dj_deflate_strategy's values (compress_options.h, 1.2.1). zlib's Z_*
// strategies (zlib.h, deflateInit2).

// 1.1
// D_DEFLATE_STRATEGY_DEFAULT_V
//   value: Z_DEFAULT_STRATEGY: for ordinary data.
#define D_DEFLATE_STRATEGY_DEFAULT_V       0

// 1.2
// D_DEFLATE_STRATEGY_FILTERED_V
//   value: Z_FILTERED: for data from a filter or predictor, small values spread
// somewhat at random; fewer string matches, more Huffman coding.
#define D_DEFLATE_STRATEGY_FILTERED_V      1

// 1.3
// D_DEFLATE_STRATEGY_HUFFMAN_ONLY_V
//   value: Z_HUFFMAN_ONLY: Huffman coding alone, no string matches.
#define D_DEFLATE_STRATEGY_HUFFMAN_ONLY_V  2

// 1.4
// D_DEFLATE_STRATEGY_RLE_V
//   value: Z_RLE: matches at a distance of one only, a run-length encoding.
#define D_DEFLATE_STRATEGY_RLE_V           3

// 1.5
// D_DEFLATE_STRATEGY_FIXED_V
//   value: Z_FIXED: the fixed Huffman codes only, never dynamic ones.
#define D_DEFLATE_STRATEGY_FIXED_V         4


//==============================================================================
// 2.  dj_lzma_check
//==============================================================================
// dj_lzma_check's values (compress_options.h, 1.2.2). The .xz format's Check
// IDs (The .xz File Format, 2.1.1.2), which are liblzma's LZMA_CHECK_*.

// 2.1
// D_LZMA_CHECK_NONE_V
//   value: None: no check (The .xz File Format, 2.1.1.2).
#define D_LZMA_CHECK_NONE_V    0

// 2.2
// D_LZMA_CHECK_CRC32_V
//   value: CRC32, 4 bytes (The .xz File Format, 2.1.1.2).
#define D_LZMA_CHECK_CRC32_V   1

// 2.3
// D_LZMA_CHECK_CRC64_V
//   value: CRC64, 8 bytes (The .xz File Format, 2.1.1.2).
#define D_LZMA_CHECK_CRC64_V   4

// 2.4
// D_LZMA_CHECK_SHA256_V
//   value: SHA-256, 32 bytes (The .xz File Format, 2.1.1.2).
#define D_LZMA_CHECK_SHA256_V  10


//==============================================================================
// 3.  dj_lzma_mode
//==============================================================================
// dj_lzma_mode's values (compress_options.h, 1.2.3). liblzma's LZMA_MODE_*
// (lzma/lzma12.h).

// 3.1
// D_LZMA_MODE_FAST_V
//   value: LZMA_MODE_FAST: the quick search, for the hash-chain match finders.
#define D_LZMA_MODE_FAST_V    1

// 3.2
// D_LZMA_MODE_NORMAL_V
//   value: LZMA_MODE_NORMAL: the slower, better search, for the binary-tree
// match finders.
#define D_LZMA_MODE_NORMAL_V  2


//==============================================================================
// 4.  dj_lzma_mf
//==============================================================================
// dj_lzma_mf's values (compress_options.h, 1.2.4). liblzma's LZMA_MF_*
// (lzma/lzma12.h).

// 4.1
// D_LZMA_MF_HC3_V
//   value: LZMA_MF_HC3: a hash chain over 2- and 3-byte hashing.
#define D_LZMA_MF_HC3_V  0x03

// 4.2
// D_LZMA_MF_HC4_V
//   value: LZMA_MF_HC4: a hash chain over 2-, 3- and 4-byte hashing.
#define D_LZMA_MF_HC4_V  0x04

// 4.3
// D_LZMA_MF_BT2_V
//   value: LZMA_MF_BT2: a binary tree over 2-byte hashing.
#define D_LZMA_MF_BT2_V  0x12

// 4.4
// D_LZMA_MF_BT3_V
//   value: LZMA_MF_BT3: a binary tree over 2- and 3-byte hashing.
#define D_LZMA_MF_BT3_V  0x13

// 4.5
// D_LZMA_MF_BT4_V
//   value: LZMA_MF_BT4: a binary tree over 2-, 3- and 4-byte hashing.
#define D_LZMA_MF_BT4_V  0x14


//==============================================================================
// 5.  dj_zstd_strategy
//==============================================================================
// dj_zstd_strategy's values (compress_options.h, 1.2.5). Zstandard's
// ZSTD_strategy (zstd.h), from the fastest to the strongest.

// 5.1
// D_ZSTD_STRATEGY_FAST_V
//   value: ZSTD_fast: one hash table, the fastest.
#define D_ZSTD_STRATEGY_FAST_V      1

// 5.2
// D_ZSTD_STRATEGY_DFAST_V
//   value: ZSTD_dfast: two hash tables.
#define D_ZSTD_STRATEGY_DFAST_V     2

// 5.3
// D_ZSTD_STRATEGY_GREEDY_V
//   value: ZSTD_greedy: greedy matching over a hash chain.
#define D_ZSTD_STRATEGY_GREEDY_V    3

// 5.4
// D_ZSTD_STRATEGY_LAZY_V
//   value: ZSTD_lazy: lazy matching, one position ahead.
#define D_ZSTD_STRATEGY_LAZY_V      4

// 5.5
// D_ZSTD_STRATEGY_LAZY2_V
//   value: ZSTD_lazy2: lazy matching, two positions ahead.
#define D_ZSTD_STRATEGY_LAZY2_V     5

// 5.6
// D_ZSTD_STRATEGY_BTLAZY2_V
//   value: ZSTD_btlazy2: lazy matching, two positions ahead, over a binary
// tree.
#define D_ZSTD_STRATEGY_BTLAZY2_V   6

// 5.7
// D_ZSTD_STRATEGY_BTOPT_V
//   value: ZSTD_btopt: optimal parsing over a binary tree.
#define D_ZSTD_STRATEGY_BTOPT_V     7

// 5.8
// D_ZSTD_STRATEGY_BTULTRA_V
//   value: ZSTD_btultra: optimal parsing with a wider search.
#define D_ZSTD_STRATEGY_BTULTRA_V   8

// 5.9
// D_ZSTD_STRATEGY_BTULTRA2_V
//   value: ZSTD_btultra2: ZSTD_btultra with a first pass over the first block,
// the strongest.
#define D_ZSTD_STRATEGY_BTULTRA2_V  9


//==============================================================================
// 6.  dj_lz4_block_size
//==============================================================================
// dj_lz4_block_size's values (compress_options.h, 1.2.6). LZ4's
// LZ4F_blockSizeID_t (lz4frame.h); 4 to 7 are the LZ4 frame format's Block
// Maximum Size codes, in its BD byte.

// 6.1
// D_LZ4_BLOCK_SIZE_DEFAULT_V
//   value: LZ4F_default: the library's choice, 64 KB.
#define D_LZ4_BLOCK_SIZE_DEFAULT_V  0

// 6.2
// D_LZ4_BLOCK_SIZE_64KB_V
//   value: LZ4F_max64KB: blocks of at most 64 KB.
#define D_LZ4_BLOCK_SIZE_64KB_V     4

// 6.3
// D_LZ4_BLOCK_SIZE_256KB_V
//   value: LZ4F_max256KB: blocks of at most 256 KB.
#define D_LZ4_BLOCK_SIZE_256KB_V    5

// 6.4
// D_LZ4_BLOCK_SIZE_1MB_V
//   value: LZ4F_max1MB: blocks of at most 1 MB.
#define D_LZ4_BLOCK_SIZE_1MB_V      6

// 6.5
// D_LZ4_BLOCK_SIZE_4MB_V
//   value: LZ4F_max4MB: blocks of at most 4 MB.
#define D_LZ4_BLOCK_SIZE_4MB_V      7


//==============================================================================
// 7.  dj_lz4_block_mode
//==============================================================================
// dj_lz4_block_mode's values (compress_options.h, 1.2.7). LZ4's
// LZ4F_blockMode_t (lz4frame.h).

// 7.1
// D_LZ4_BLOCK_MODE_LINKED_V
//   value: LZ4F_blockLinked: a block may refer to the blocks before it.
#define D_LZ4_BLOCK_MODE_LINKED_V       0

// 7.2
// D_LZ4_BLOCK_MODE_INDEPENDENT_V
//   value: LZ4F_blockIndependent: each block stands alone, the frame's Block
// Independence flag set.
#define D_LZ4_BLOCK_MODE_INDEPENDENT_V  1


//==============================================================================
// 8.  dj_brotli_mode
//==============================================================================
// dj_brotli_mode's values (compress_options.h, 1.2.8). Brotli's BROTLI_MODE_*
// (brotli/encode.h).

// 8.1
// D_BROTLI_MODE_GENERIC_V
//   value: BROTLI_MODE_GENERIC: no assumption about the input.
#define D_BROTLI_MODE_GENERIC_V  0

// 8.2
// D_BROTLI_MODE_TEXT_V
//   value: BROTLI_MODE_TEXT: UTF-8 text.
#define D_BROTLI_MODE_TEXT_V     1

// 8.3
// D_BROTLI_MODE_FONT_V
//   value: BROTLI_MODE_FONT: WOFF 2.0 font data.
#define D_BROTLI_MODE_FONT_V     2


#endif  // DJINTERP_C_UTIL_COMPRESS_OPTIONS_CODES_H
