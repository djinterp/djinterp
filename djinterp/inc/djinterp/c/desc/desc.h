/*******************************************************************************
* djinterp [desc]                                                         desc.h
*
*   desc's front door (DS84 A): one include for both its halves. The facts half
* (desc_facts.h) describes anything as facts - a key, a label, a value, its
* layer, its importance, its kind of truth - for a machine to write as text,
* JSON, markdown or key=value lines. The language half (desc_session.h) reads
* sentences into meanings, offers them to the receivers that act on them, and
* says meanings back as sentences, in a language such as desc_en.h's.
*   Including this header costs the session's declarations as well as the
* facts': a describer, a machine, or anything else that needs only facts may
* include desc_facts.h instead, which allocates nothing and needs no unit to
* link.
*
* HOW TO USE
* ----------
*   Include it to use desc: to describe a type or write a machine (the facts
* half), or to read, offer and say sentences (the language half). A program
* that talks needs a language too: include its header, desc_en.h for English.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. desc's run-time choices
* are desc_options.h's.
*
* CONFIGURATION
* -------------
*   Each half's: desc_facts.h reads cfg_desc.h, and desc_session.h its
* cfg_desc_session.h. Set a knob with -D, or in cfg_custom.h, before any
* djinterp header.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/desc/desc.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.12
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_C_DESC_H
#define DJINTERP_C_DESC_H 1

// djinterp
#include "./desc_facts.h"    // the facts half: facts, machines, sinks
#include "./desc_session.h"  // the language half: sessions, readings, receivers


#endif  // DJINTERP_C_DESC_H
