/*******************************************************************************
* djinterp [test.compress]                             test_compress_options.hpp
*
* The compression options' comparisons, under DTest's namespace.
*   The comparison, pristine and diff surfaces this header once defined live on
* the vocabulary they describe, cpp/util/compress/compress_options.hpp, built
* on the kernel's knob table rather than a walk of fifty fields written by
* hand. What remains here is a set of using-declarations, so every `dt::` call
* site goes on compiling unchanged.
*
*   Why they moved. compress_options grew d_compress_options_equal,
* _are_default and _diff in the C kernel, backed by a dense knob table that
* carries each knob's name and owning codec. This header's chain of fields was
* a second copy of that table, edited by hand each time a knob was added, and
* would quietly have missed a knob that was not. compress_common.h is the one
* walk now.
*
*   What it costs a caller: nothing, as measured. A differential harness ran
* both over 19 option sets (361 ordered pairs) through every function here,
* and they never differed. The diff strings are the same to the byte, as the
* kernel's table of knob names holds the spellings ("zstd.window_log") the
* chain used.
*
*   New code includes cpp/util/compress/compress_options.hpp and drops the
* `dt::`; the names resolve in ::djinterp. This header can go once no call site
* names it. Its floor is C++11, djinterp.hpp's. It is not free of links: the
* kernel's walk lives in compress_common.c, so a unit using these comparators
* links it, as it already did, compress_options.hpp's operator== having called
* d_compress_options_equal since the kernel's refactor.
*
* HOW TO USE
* ----------
*   Nothing new: it keeps the dt:: call sites compiling. New code includes
* cpp/util/compress/compress_options.hpp.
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
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/test/cpp/compress/test_compress_options.hpp
* link(s):   compress_common.c
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.22
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  RE-EXPORTS
    ----------
    1.  Comparing a codec's block
    2.  Comparing the whole
    3.  The pristine defaults
    4.  Describing a difference
    5.  The builders
*/

#ifndef DJINTERP_TEST_COMPRESS_OPTIONS_HPP
#define DJINTERP_TEST_COMPRESS_OPTIONS_HPP 1

// the floor, for now: below C++11 this file is empty rather than an error
// (README rule 5). Every level compiles first; a port down to C++98 waits
// until something needs it.
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../../cpp/djinterp.hpp"                        // framework root
#include "../../../../cpp/util/compress/compress_options.hpp"  // the surface


NS_DJINTERP
NS_TEST


//==============================================================================
// 1.  RE-EXPORTS
//==============================================================================
//   lookup in the enclosing namespace would find these from inside
// djinterp::test already, but the call sites spell them dt::, which needs the
// name to be a member of djinterp::test. These declarations make it one
// without making a second definition.

// 1.1    Comparing a codec's block
//------------------------------------------------------------------------------
using ::djinterp::deflate_options_equal;
using ::djinterp::bzip2_options_equal;
using ::djinterp::lzma_options_equal;
using ::djinterp::zstd_options_equal;
using ::djinterp::lz4_options_equal;
using ::djinterp::brotli_options_equal;

// 1.2    Comparing the whole
//------------------------------------------------------------------------------
using ::djinterp::compress_options_equal;

// 1.3    The pristine defaults
//------------------------------------------------------------------------------
using ::djinterp::default_compress_options;
using ::djinterp::compress_options_are_default;

// 1.4    Describing a difference
//------------------------------------------------------------------------------
using ::djinterp::describe_compress_option_diff;
using ::djinterp::describe_compress_diff_from_default;

// 1.5    The builders
//------------------------------------------------------------------------------
using ::djinterp::compress_level_options;
using ::djinterp::deflate_tuned_options;
using ::djinterp::zstd_level_options;

NS_END  // test
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_TEST_COMPRESS_OPTIONS_HPP
