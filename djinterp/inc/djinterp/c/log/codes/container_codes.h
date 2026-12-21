/*******************************************************************************
* djinterp [log]                                               container_codes.h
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
*     D_LOG(dj_log_code_container_index_range, ...);
*     const struct dj_msg_code* code =
*         d_log_code_find("container", 9u, (int32_t)d_container_code(s));
*
* OPTIONS
* -------
*   log.container.level sets the threshold for the containers' codes, over
* log.level, as for every module's (log.h). The table adds no option of its
* own.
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
* path:      /inc/djinterp/c/log/codes/container_codes.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.28
*                                                            revised: 2026.12.21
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
#include "../../djinterp.h"                   // framework root
#include "../log.h"                           // the tables' kit
#include "../../container/container_codes.h"  // the rows


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE TABLE
//==============================================================================

// dj_log_module_container, and a code apiece: dj_log_code_container_empty,
// dj_log_code_container_index_range, ...
D_LOG_CODES_DECLARE(container, D_CONTAINER_LOG_CODES)

D_EXTERN_C_END


#endif  // DJINTERP_C_LOG_CODES_CONTAINER_CODES_H
