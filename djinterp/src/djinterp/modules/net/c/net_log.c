/*******************************************************************************
* djinterp [net]                                                       net_log.c
*
* net's table of codes, defined, and its registration.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/net/c/net_log.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.19
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/net/c/net_log.h"  // corresponding header


//==============================================================================
// 1.  THE TABLE
//==============================================================================

// 1.1    Defined
//------------------------------------------------------------------------------
D_LOG_CODES_DEFINE(net,
                   "net",
                   D_NET_LOG_CODES)

// 1.2    Registering
//------------------------------------------------------------------------------
/*
d_net_log_add
  d_log_module_add, for net's table.
*/
int
d_net_log_add(void)
{
    return d_log_module_add(&dj_log_module_net);
}
