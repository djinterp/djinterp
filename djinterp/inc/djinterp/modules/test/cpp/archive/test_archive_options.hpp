/*******************************************************************************
* djinterp [test.archive]                               test_archive_options.hpp
*
* The archive options' comparisons, under DTest's namespace.
*   The comparison, pristine and diff surfaces this header once defined live on
* the vocabulary they describe, cpp/util/archive/archive_options.hpp, built on
* the kernel's knob table rather than a walk written block by block. What
* remains here is a set of using-declarations, so every `dt::` call site goes
* on compiling unchanged.
*
*   Why they moved. archive_options grew d_archive_options_equal,
* _are_default, _codec_is_default and _diff in the C kernel, backed by a dense
* knob table carrying each knob's name and owning format. This header's chain
* of fields was a second copy of that table, edited by hand each time a knob
* was added; archive_common.h is the one walk now.
*
*   Measured, not assumed. A differential harness ran both over 28 option sets
* (784 ordered pairs, 8498 checks). They agree on every predicate and every
* comparator, the text knobs included: "unset" and "set to empty" compare
* equal under both, as archive_options::span says. The one difference is the
* order of fields in describe_option_diff: the kernel writes them in the knob
* table's order, where the chain wrote some text knobs ahead of numeric
* siblings of lower number ("comment, preserve_permissions" against
* "preserve_permissions, comment"). The set of fields is the same in every
* case, and all seven exact-string assertions in the suites still hold, as
* none spans two knobs whose order changed.
*
*   The codec stays coarse. describe_option_diff still names the archive's
* knobs and each format's one by one, and the embedded codec as a block
* ("codec.zstd"), with codec.level named. That is now derived from
* d_compress_knob_codec and the knobs' names (d_compress_knob_name), not kept
* by hand, so it cannot drift from the codec set: a block that moved is named
* by its knobs' prefix, a knob's name up to its dot, so the coarse name is the
* prefix of every fine one ("codec.lzma" for the lzma.* knobs, though the
* container that codec writes is xz). This header still gives both surfaces,
* as archive_options.hpp includes compress_options.hpp and this header
* test_compress_options.hpp.
*
*   New code includes cpp/util/archive/archive_options.hpp and drops the
* `dt::`; the names resolve in ::djinterp. This header can go once no call site
* names it. Its floor is C++11, djinterp.hpp's. It is not free of links: the
* kernel's walk lives in archive_common.c and compress_common.c, so a unit
* using these comparators links both, as it already did, archive_options.hpp's
* operator== having called d_archive_options_equal since the kernel's
* refactor.
*
* HOW TO USE
* ----------
*   Nothing new: it keeps the dt:: call sites compiling. New code includes
* cpp/util/archive/archive_options.hpp.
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
* path:      /inc/djinterp/modules/test/cpp/archive/test_archive_options.hpp
* link(s):   archive_common.c, compress_common.c
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.22
*                                                            revised: 2026.12.15
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  RE-EXPORTS
    ----------
    1.  Comparing a format's block
    2.  Comparing the whole
    3.  The pristine defaults
    4.  Describing a difference
    5.  The builders
*/

#ifndef DJINTERP_TEST_ARCHIVE_OPTIONS_HPP
#define DJINTERP_TEST_ARCHIVE_OPTIONS_HPP 1

// the floor, for now: below C++11 this file is empty rather than an error
// (README rule 5). Every level compiles first; a port down to C++98 waits
// until something needs it.
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../../cpp/djinterp.hpp"                       // framework root
#include "../../../../cpp/util/archive/archive_options.hpp"  // the surface
#include "../compress/test_compress_options.hpp"           // the codec's


NS_DJINTERP
NS_TEST


//==============================================================================
// 1.  RE-EXPORTS
//==============================================================================
//   lookup in the enclosing namespace would find these from inside
// djinterp::test already, but the call sites spell them dt::, which needs the
// name to be a member of djinterp::test. These declarations make it one
// without making a second definition.

// 1.1    Comparing a format's block
//------------------------------------------------------------------------------
using ::djinterp::zip_options_equal;
using ::djinterp::tar_options_equal;
using ::djinterp::gz_options_equal;
using ::djinterp::sevenzip_options_equal;
using ::djinterp::rar_options_equal;

// 1.2    Comparing the whole
//------------------------------------------------------------------------------
using ::djinterp::archive_options_equal;

// 1.3    The pristine defaults
//------------------------------------------------------------------------------
using ::djinterp::default_archive_options;
using ::djinterp::options_are_default;
using ::djinterp::codec_is_default;

// 1.4    Describing a difference
//------------------------------------------------------------------------------
using ::djinterp::describe_option_diff;
using ::djinterp::describe_diff_from_default;

// 1.5    The builders
//------------------------------------------------------------------------------
using ::djinterp::store_only_options;
using ::djinterp::level_options;
using ::djinterp::codec_level_options;
using ::djinterp::zip_method_options;
using ::djinterp::zip_encrypted_options;

NS_END  // test
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_TEST_ARCHIVE_OPTIONS_HPP
