/*******************************************************************************
* djinterp [c][log]                                              archive_codes.h
*
*   The log's table for archive, the module "archive" (the log's decision 87).
* The rows are c/util/archive's own, beside its status (archive_common.h,
* D_ARCHIVE_LOG_CODES), and include nothing of the log's; this header and
* codes/archive_codes.c are the two lines that make them a table. The log
* registers it with the other tables below it (log_codes.h).
*
* HOW TO USE
* ----------
*     D_LOG(d_log_code_archive_corrupt_input, ...);
*     const struct dj_log_code* code =
*         d_log_code_find("archive", 7u, (int32_t)status);
*
*
* path:      /inc/djinterp/c/log/codes/archive_codes.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.02
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE TABLE
    ---------
*/

#ifndef DJINTERP_C_LOG_CODES_ARCHIVE_CODES_H
#define DJINTERP_C_LOG_CODES_ARCHIVE_CODES_H 1

// djinterp
#include "../../djinterp.h"                       // framework root
#include "../log.h"                               // the tables' kit
#include "../../util/archive/archive_common.h"    // the rows


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE TABLE
//==============================================================================

// d_log_module_archive, and a code apiece, numbered as enum dj_pack_status
// numbers them: d_log_code_archive_corrupt_input, ...
D_LOG_CODES_DECLARE(archive, D_ARCHIVE_LOG_CODES)


D_EXTERN_C_END


#endif  // DJINTERP_C_LOG_CODES_ARCHIVE_CODES_H
