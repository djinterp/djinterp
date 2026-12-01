/*******************************************************************************
* djinterp [c][log]                                            container_codes.h
*
*   The log's table for the C containers, the module "container" (the
* log's decision 87). The rows are c/container's own, beside its enum
* (container_codes.h, D_CONTAINER_LOG_CODES), and include nothing of the
* log's; this header and codes/container_codes.c are the two lines that
* make them a table. The log registers it with the other tables below it
* (log_codes.h).
*
* HOW TO USE
* ----------
*     D_LOG(d_log_code_container_index_range, ...);
*     const struct dj_log_code* code =
*         d_log_code_find("container", 9u, (int32_t)d_container_code(s));
*
*
* path:      /inc/djinterp/c/log/codes/container_codes.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.28
*                                                            revised: 2026.11.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE TABLE
    ---------
*/

#ifndef DJINTERP_C_LOG_CODES_CONTAINER_CODES_H
#define DJINTERP_C_LOG_CODES_CONTAINER_CODES_H 1

// djinterp
#include "../../djinterp.h"                           // framework root
#include "../log.h"                                   // the tables' kit
#include "../../container/container_codes.h"          // the rows


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE TABLE
//==============================================================================

// d_log_module_container, and a code apiece: d_log_code_container_empty,
// d_log_code_container_index_range, ...
D_LOG_CODES_DECLARE(container, D_CONTAINER_LOG_CODES)


D_EXTERN_C_END


#endif  // DJINTERP_C_LOG_CODES_CONTAINER_CODES_H
