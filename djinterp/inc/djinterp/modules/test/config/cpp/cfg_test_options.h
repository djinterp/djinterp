/*******************************************************************************
* djinterp [test]                                             cfg_test_options.h
*
* Build-time defaults for how DTest packs its report, as the C++ face reads
* them.
*   The knobs themselves are both faces', in the C config beside this one
* (config/c/cfg_test_output.h): whether the report file is written as it is,
* compressed or put in a container; with which codec and container; and
* whether the container's entries are stored or compressed. They speak the
* library's numbers. This file includes them, and gives the C++ face the one
* value it reads in an order of its own.
*
*   Every knob is a default. A DTestOptionSet's slots (pack, compressor,
* archive_format, compress_opts and archive_opts) are the run-time options and
* always win; the knobs choose only what default_test_options() holds (the
* owner's ruling of 2026-11-09: complete configurability when the user
* decides, sensible defaults when not).
*
*   targets:  modules/test/cpp/test_options.hpp -> D_INTERNAL_TEST_OUTPUT_*
*   requires: cfg_test_output.h (the knobs, and the library's defaults they
*             fall back to)
*
* HOW TO USE
* ----------
*   Nothing to call: dconfig.h includes this file. Define a knob before that, or
* pass it with -D, to change its default.
*
*     c++ -DD_CFG_TEST_OUTPUT_PACK=2 -DD_CFG_TEST_OUTPUT_FORMAT=3 ...
*
* OPTIONS
* -------
*   Each knob is only a default: a DTestOptionSet's pack, compressor,
* archive_format, compress_opts and archive_opts slots are the run-time options
* and always win.
*
* CONFIGURATION
* -------------
*   The knobs of cfg_test_output.h: D_CFG_TEST_OUTPUT_PACK,
* D_CFG_TEST_OUTPUT_CODEC, D_CFG_TEST_OUTPUT_FORMAT, D_CFG_TEST_OUTPUT_LEVEL and
* D_CFG_TEST_OUTPUT_STORE_ONLY.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/config/cpp/cfg_test_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.09
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  RESOLVED FOR THE C++ FACE
    -------------------------
*/

#ifndef DJINTERP_CONFIG_CPP_TEST_CFG_TEST_OPTIONS_H
#define DJINTERP_CONFIG_CPP_TEST_CFG_TEST_OPTIONS_H 1

// djinterp
#include "../../../../config/cfg_common.h"  // root first
#include "../../../../config/cpp/util/output/cfg_output_packaging.h"  // the library's defaults
#include "../c/cfg_test_output.h"  // the knobs, D_INTERNAL_TEST_OUTPUT_PACK,
                                   // _CODEC, _STORE_ONLY and _LEVEL


//==============================================================================
// 1.  RESOLVED FOR THE C++ FACE
//==============================================================================

// D_INTERNAL_TEST_OUTPUT_FORMAT
//   macro: the container as a DTestArchiveFormat ordinal: dj_format_id's gz (2)
// and tar.gz (3) swap places. DTestOutputPack and DTestCompressor share the
// library's order, so cfg_test_output.h's PACK and CODEC serve them as they
// are.
#if ( D_INTERNAL_TEST_OUTPUT_FORMAT_ID == 2 )
    #define D_INTERNAL_TEST_OUTPUT_FORMAT 3
#elif ( D_INTERNAL_TEST_OUTPUT_FORMAT_ID == 3 )
    #define D_INTERNAL_TEST_OUTPUT_FORMAT 2
#else
    #define D_INTERNAL_TEST_OUTPUT_FORMAT D_INTERNAL_TEST_OUTPUT_FORMAT_ID
#endif


#endif  // DJINTERP_CONFIG_CPP_TEST_CFG_TEST_OPTIONS_H
