/*******************************************************************************
* djinterp [net]                                               reactor_codes.hpp
*
* The values of reactor.hpp's DEventMask::value, as #defines. Each value is
* defined and commented here and nowhere else: reactor.hpp's enum takes its
* values from these names. This file includes nothing and defines nothing but
* these names, each ending in _V, so a program can take every value without the
* module, and any value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/cpp/reactor_codes.hpp"
*     if (value == D_EVENT_MASK_NONE_V)
*         ...
*   or include reactor.hpp, which includes this file.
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
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/modules/net/cpp/reactor_codes.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.31
*                                                            revised: 2026.12.31
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DEventMask::value
    -----------------
    1.  D_EVENT_MASK_NONE_V
    2.  D_EVENT_MASK_READABLE_V
    3.  D_EVENT_MASK_WRITABLE_V
    4.  D_EVENT_MASK_ERROR_V
    5.  D_EVENT_MASK_HANGUP_V
*/

#ifndef DJINTERP_NET_REACTOR_CODES_HPP
#define DJINTERP_NET_REACTOR_CODES_HPP 1


//==============================================================================
// 1.  DEventMask::value
//==============================================================================
// DEventMask::value's values (reactor.hpp, 1).

// 1.1
// D_EVENT_MASK_NONE_V
//   value: no event.
#define D_EVENT_MASK_NONE_V      0u

// 1.2
// D_EVENT_MASK_READABLE_V
//   value: there is data to read, or its end.
#define D_EVENT_MASK_READABLE_V  (1u << 0)

// 1.3
// D_EVENT_MASK_WRITABLE_V
//   value: there is room to write.
#define D_EVENT_MASK_WRITABLE_V  (1u << 1)

// 1.4
// D_EVENT_MASK_ERROR_V
//   value: the descriptor has an error.
#define D_EVENT_MASK_ERROR_V     (1u << 2)

// 1.5
// D_EVENT_MASK_HANGUP_V
//   value: the other end is gone.
#define D_EVENT_MASK_HANGUP_V    (1u << 3)


#endif  // DJINTERP_NET_REACTOR_CODES_HPP
