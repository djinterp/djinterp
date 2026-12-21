/*******************************************************************************
* djinterp [log]                                                compress_codes.h
*
*   The log's table for compress, the module "compress" (the log's decision
* 87). The rows are c/util/compress's own, beside its status
* (compress_common.h, D_COMPRESS_LOG_CODES), and include nothing of the log's;
* this header and codes/compress_codes.c are the two lines that make them a
* table. The log registers it with the other tables below it (log_codes.h).
*
* HOW TO USE
* ----------
*     D_LOG(dj_log_code_compress_corrupt_input, ...);
*     const struct dj_msg_code* code =
*         d_log_code_find("compress", 8u, (int32_t)status);
*
* OPTIONS
* -------
*   log.compress.level sets the threshold for compress's codes, over log.level,
* as for every module's (log.h). The table adds no option of its own.
*
* CONFIGURATION
* -------------
*   D_CFG_LOG_CODES (cfg_log.h) builds the codes' names and templates,
* or keeps their numbers only. D_CFG_LOG_CODES_BELOW has the log
* register the table itself, or leaves it to the program, through
* d_log_codes_add. D_CFG_LOG_MODULES_MAX counts it with every other
* table.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/log/codes/compress_codes.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE TABLE
    ---------
*/

#ifndef DJINTERP_C_LOG_CODES_COMPRESS_CODES_H
#define DJINTERP_C_LOG_CODES_COMPRESS_CODES_H 1

// djinterp
#include "../../djinterp.h"                       // framework root
#include "../log.h"                               // the tables' kit
#include "../../util/compress/compress_common.h"  // the rows


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE TABLE
//==============================================================================

// dj_log_module_compress, and a code apiece, numbered as enum dj_pack_status
// numbers them: dj_log_code_compress_corrupt_input, ...
D_LOG_CODES_DECLARE(compress, D_COMPRESS_LOG_CODES)

D_EXTERN_C_END


#endif  // DJINTERP_C_LOG_CODES_COMPRESS_CODES_H
