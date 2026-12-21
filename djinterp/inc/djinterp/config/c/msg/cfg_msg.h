/*******************************************************************************
* djinterp [msg]                                                       cfg_msg.h
*
* Configuration for c/msg: what a build of the message codes' first layer
* has (msg_code.h). The layer holds only types and constants, so its one knob
* adds to the vocabulary of classes; the log's knobs (cfg_log.h) choose what
* the log does with the codes.
*   targets:  c/msg/msg_code.h ->
*                 D_CFG_MSG_CLASSES_EXTRA
*   requires: cfg_common.h
*
* HOW TO USE
* ----------
*   msg_code.h includes it. A build sets a knob by defining it before the
* first include, or on the command line; each knob left undefined takes the
* default shown here.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   Every D_CFG_MSG_* knob the targets list, each described where it is
* defined.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/config/c/msg/cfg_msg.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.12
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  KNOBS
    -----
    1.  Classes
         1.  D_CFG_MSG_CLASSES_EXTRA
*/

#ifndef DJINTERP_CONFIG_C_MSG_CFG_MSG_H
#define DJINTERP_CONFIG_C_MSG_CFG_MSG_H 1

// djinterp
#include "../../cfg_common.h"  // D_CFG_NORM, user overrides


//==============================================================================
// 1.  KNOBS
//==============================================================================

// 1.1    Classes
//------------------------------------------------------------------------------
// 1.1.1
// D_CFG_MSG_CLASSES_EXTRA
//   configuration: a program's own classes, for its own code tables, after
// the vocabulary (msg_code.h, D_MSG_CLASSES): a macro of one parameter listing
// them, each X(ID, "family.name"), the ID a row's class token:
//     #define D_CFG_MSG_CLASSES_EXTRA(X) X(BILL_DECLINED, "bill.declined")
// A name must not repeat the vocabulary's; the codes manifest refuses it,
// and the tree's own tables use only the vocabulary. None by default.
#ifndef D_CFG_MSG_CLASSES_EXTRA
    #define D_CFG_MSG_CLASSES_EXTRA(X)
#endif  // D_CFG_MSG_CLASSES_EXTRA


#endif  // DJINTERP_CONFIG_C_MSG_CFG_MSG_H
