/*******************************************************************************
* djinterp [test]                                              cfg_test_object.h
*
*   Configuration for the DTest node module.
*
*   targets:  modules/test/c/test_object.h, modules/test/c/test_common.h
*   requires: cfg_common.h
*
*   Granularity is the module, and after rev13 that is what the file set
* actually is: cfg_test.h had grown to serve four modules at once, which made
* it the thing the rule forbids at a larger scale than the sibling it was
* written to prevent. There is deliberately no copy for the C++ face: a knob's
* value must be identical in both faces (dconfig 6.2), and two files, one per
* face, would be that rule broken by directory structure rather than by
* anyone's decision.
*   The file declares knobs, not types. D_CFG_* originates here with a default
* and a validation block; the typedef that turns it into a type lives at the
* top of the module header that owns the type, where a reader looking for
* dj_test_status, dj_test_type_id or dj_test_callable_id finds it in the file
* that uses it. A config header that also typedefs is a second place to look
* for one answer.
*   The three type knobs are validated by static assertion, not by #error. A
* knob that names a type cannot be checked by the preprocessor: there is no
* directive that can ask whether int32_t is signed. The boolean knob gets its
* #error in section 2; the three type knobs get signedness and width
* assertions in test_common.h, beside the typedefs they produce.
*
* HOW TO USE
* ----------
*   Nothing to call: dconfig.h includes this file. Define a knob before that,
* or pass it with -D, to change its default.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_CFG_TEST_STATUS_TYPE (int32_t), D_CFG_TEST_TYPE_ID_TYPE (int32_t),
* D_CFG_TEST_CALLABLE_ID_TYPE (uint32_t) and D_CFG_TEST_OBJECT_VALIDATE_STATUS
* (1).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/config/c/cfg_test_object.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.11
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  USER KNOBS
    ----------
2.  VALIDATION
    ----------
3.  RESOLVED
    --------
*/

#ifndef DJINTERP_CONFIG_C_TEST_CFG_TEST_OBJECT_H
#define DJINTERP_CONFIG_C_TEST_CFG_TEST_OBJECT_H 1

// djinterp
#include "../../../../config/cfg_common.h"  // D_CFG_IS_BOOL, D_CFG_IS_ON,
                                            // D_CFG_TESTING


//==============================================================================
// 1.  USER KNOBS
//==============================================================================

// D_CFG_TEST_STATUS_TYPE
//   knob: type of dj_test_status. Must be a signed integral type: the value
// set is dense from 0 and d_test_status_is_valid rejects on `< 0`, which an
// unsigned type cannot express.
//   The default, int32_t, is what the field was before it was configurable.
#ifndef D_CFG_TEST_STATUS_TYPE
    #define D_CFG_TEST_STATUS_TYPE int32_t
#endif  // D_CFG_TEST_STATUS_TYPE

// D_CFG_TEST_TYPE_ID_TYPE
//   knob: type of dj_test_type_id. Must be a signed integral type.
//   The default, int32_t, is what the type was before it was configurable.
#ifndef D_CFG_TEST_TYPE_ID_TYPE
    #define D_CFG_TEST_TYPE_ID_TYPE int32_t
#endif  // D_CFG_TEST_TYPE_ID_TYPE

// D_CFG_TEST_CALLABLE_ID_TYPE
//   knob: type of dj_test_callable_id. Must be an unsigned integral type.
//   The default is uint32_t. Zero stays reserved as D_TEST_NO_CALLABLE at any
// width.
#ifndef D_CFG_TEST_CALLABLE_ID_TYPE
    #define D_CFG_TEST_CALLABLE_ID_TYPE uint32_t
#endif  // D_CFG_TEST_CALLABLE_ID_TYPE

// D_CFG_TEST_OBJECT_VALIDATE_STATUS
//   knob: an out-of-range status handed to set_status is stored as ERROR
// rather than passed through. On by default, and it is the same rule
// d_test_event_make and d_test_event_status_change already apply: three
// modules agreeing about what an invalid status means, which is a thing to
// state once and read three times rather than to reimplement.
#ifndef D_CFG_TEST_OBJECT_VALIDATE_STATUS
    #define D_CFG_TEST_OBJECT_VALIDATE_STATUS 1
#endif  // D_CFG_TEST_OBJECT_VALIDATE_STATUS


//==============================================================================
// 2.  VALIDATION
//==============================================================================

#if !D_CFG_IS_BOOL(D_CFG_TEST_OBJECT_VALIDATE_STATUS)
    #error "D_CFG_TEST_OBJECT_VALIDATE_STATUS must be 0 or 1"
#endif


//==============================================================================
// 3.  RESOLVED
//==============================================================================
// what the module reads. A test build forces the check on whatever the knob
// says, as cfg_test_counter.h forces its bounds check: the oracle's whole job
// is to catch the case the knob would hide.

// D_INTERNAL_TEST_OBJECT_VALIDATE_STATUS
//   internal: 1 when set_status stores an out-of-range status as ERROR:
// D_CFG_TEST_OBJECT_VALIDATE_STATUS, forced on in a test build.
#if ( D_CFG_IS_ON(D_CFG_TESTING) ||                                            \
      D_CFG_IS_ON(D_CFG_TEST_OBJECT_VALIDATE_STATUS) )
    #define D_INTERNAL_TEST_OBJECT_VALIDATE_STATUS 1
#else
    #define D_INTERNAL_TEST_OBJECT_VALIDATE_STATUS 0
#endif


#endif  // DJINTERP_CONFIG_C_TEST_CFG_TEST_OBJECT_H
