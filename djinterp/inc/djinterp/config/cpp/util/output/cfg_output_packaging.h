/*******************************************************************************
* djinterp [utility]                                      cfg_output_packaging.h
*
*   Build-time defaults for output packaging: what DOutputConfig does with a
* document when its caller does not say - write it as it is, compress it, or put
* it in a container - and with which codec and container.
*   Every knob here is a DEFAULT. DOutputConfig's members are the runtime
* options and always win; these choose only what a default-constructed
* DOutputConfig holds (the owner's ruling of 2026-11-09: complete
* configurability when the user decides, sensible defaults when not). How a
* container compresses its entries is cfg_archive.h's, and a codec's tuning is
* cfg_compress.h's.
*   The knobs are C's, config/c/util/output/cfg_output_packaging.h, which this
* includes, so that C and C++ start from one set.
*
*   targets:  cpp/util/output/output_packaging.hpp -> D_INTERNAL_OUTPUT_*
*   requires: cfg_common.h
*
* HOW TO USE
* ----------
*   Included by cpp/util/output/output_packaging.hpp; the knobs are set as
* config/c/util/output/cfg_output_packaging.h says.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_CFG_OUTPUT_PACK, D_CFG_OUTPUT_CODEC and D_CFG_OUTPUT_FORMAT, in the C
* header it includes.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/config/cpp/util/output/cfg_output_packaging.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.09
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_CONFIG_CPP_UTIL_OUTPUT_CFG_OUTPUT_PACKAGING_H
#define DJINTERP_CONFIG_CPP_UTIL_OUTPUT_CFG_OUTPUT_PACKAGING_H 1

// djinterp
#include "../../../c/util/output/cfg_output_packaging.h"  // the knobs, C's


#endif  // DJINTERP_CONFIG_CPP_UTIL_OUTPUT_CFG_OUTPUT_PACKAGING_H
