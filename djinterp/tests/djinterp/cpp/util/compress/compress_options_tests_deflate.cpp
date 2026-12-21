/*******************************************************************************
* djinterp [utility]                          compress_options_tests_deflate.cpp
*
*   Tests for the DEFLATE block (DDeflateOptions): window bits, memory level and
* strategy (compress_options.hpp section 2).
* The block is the core's struct; a pristine one has every knob UNSET.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/util/compress/compress_options_tests_deflate.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.21
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "./compress_options_tests.hpp"  // corresponding header


NS_DJINTERP
NS_TESTING

/*
tests_compress_options_deflate_defaults
  Confirms the deflate block of a default-constructed compress_options is
  pristine: every knob UNSET, which the core resolves at dispatch.
  (DDeflateOptions is the core's plain struct and has no constructor of its
  own; a block is initialised by the option set it lives in.)
  Tests the following:
  - each of the 3 knobs is D_COMPRESS_KNOB_UNSET

*/
bool
tests_compress_options_deflate_defaults()
{
    DCompressOptions o;
    D_CO_CHECK(o.deflate.window_bits == D_COMPRESS_KNOB_UNSET);
    D_CO_CHECK(o.deflate.mem_level == D_COMPRESS_KNOB_UNSET);
    D_CO_CHECK(o.deflate.strategy == D_COMPRESS_KNOB_UNSET);

    return true;
}

/*
tests_compress_options_deflate_fields
  Confirms each knob is a distinct, writable member - assigning one leaves the
  others untouched (no aliasing or packing surprise).
  Tests the following:
  - each written knob reads back its value
  - every knob not yet written is still UNSET

*/
bool
tests_compress_options_deflate_fields()
{
    DCompressOptions o;

    o.deflate.window_bits = 15;
    D_CO_CHECK(o.deflate.window_bits == 15);
    D_CO_CHECK(o.deflate.mem_level == D_COMPRESS_KNOB_UNSET);
    D_CO_CHECK(o.deflate.strategy == D_COMPRESS_KNOB_UNSET);

    o.deflate.mem_level = 9;
    D_CO_CHECK(o.deflate.window_bits == 15);
    D_CO_CHECK(o.deflate.mem_level == 9);
    D_CO_CHECK(o.deflate.strategy == D_COMPRESS_KNOB_UNSET);

    o.deflate.strategy = deflate_strategy_rle;
    D_CO_CHECK(o.deflate.window_bits == 15);
    D_CO_CHECK(o.deflate.mem_level == 9);
    D_CO_CHECK(o.deflate.strategy == deflate_strategy_rle);

    return true;
}

/*
tests_compress_options_deflate_layout
  Confirms DDeflateOptions is portable plain data of exactly its knobs: 3
  int32_t fields, no padding, so the C and C++ faces share one layout.
  Tests the following:
  - the struct is trivially copyable, standard-layout, trivially destructible
    and non-polymorphic
  - its size is 3 int32_t

*/
bool
tests_compress_options_deflate_layout()
{
    D_CO_CHECK(pod_ish_layout<DDeflateOptions>());
    D_CO_CHECK(sizeof(DDeflateOptions) == (3 * sizeof(int32_t)));

    return true;
}

NS_END  // testing
NS_END  // djinterp
