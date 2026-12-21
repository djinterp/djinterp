/*******************************************************************************
* djinterp [event]                                                     event.hpp
*
*   The event system's umbrella: one include for all of it. Each header
* carries its own traits and concepts (the former *_traits.hpp and
* *_concepts.hpp companions were absorbed), each including the one below
* it: event_dispatcher.hpp, the facade of a registry and a queue, over
* event_registry.hpp, typed binding, dispatch, runs, merging and the
* compiled step, over event_table.hpp, the type-erased store with its masks
* and merge, over event_handler.hpp, the step, its verdict normalization,
* its traits and the seq/skip monoid, over event_common.hpp, the alphabet:
* the verdict, event_traits, the D_EVENT macros and the event concepts.
*
*   After the companion note "Definition of an Event": the alphabet, an
* occurrence and its payload are event_common.hpp's, as is the verdict set
* P = {pass, consume}; a handler h : S x A_e -> S x P and the sequencing
* monoid are event_handler.hpp's; the erasure kappa, the mask m and the
* merge are event_table.hpp's and event_registry.hpp's; dispatch, runs and
* staging are event_registry.hpp's; the queue, its processing, deferral's
* coherence and the fused path's coherence with the erased one are
* event_dispatcher.hpp's.
*
* HOW TO USE
* ----------
*   #include "djinterp/cpp/event/event.hpp" for the whole system; each
* header may be included alone for its part.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   The event system's (config/c/event/). From C++11; below it, the header
* is empty.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/event/event.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.03.11
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_EVENT_HPP
#define DJINTERP_EVENT_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../djinterp.hpp"         // framework root
#include "./event_common.hpp"      // the alphabet
#include "./event_registry.hpp"    // the registry
#include "./event_table.hpp"       // the erased store
#include "./event_handler.hpp"     // the handler step
#include "./event_dispatcher.hpp"  // the facade

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_EVENT_HPP
