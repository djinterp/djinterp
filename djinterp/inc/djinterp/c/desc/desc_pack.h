/*******************************************************************************
* djinterp [c][desc]                                                 desc_pack.h
*
*   Packs (desc's parser plan, step 7): a module's words, constructions,
* sentences and corpus, carried as one text that a session loads while it
* runs, and may unload. A pack's header says what it is - its name, its
* version, its language, the version of the meaning it reads and writes, the
* native receiver it is made for, the categories of the core it adds to and
* those it defines - and its parts are a lexicon, a grammar, messages and a
* corpus, each in its own format (res/abnf/desc/desc_pack.abnf).
*
*   A pack is untrusted input. Its text is held to its specs by readers made
* from them (L48 B, L49 A), whole, before desc reads a line of it, and to the
* limits its loader is given. It adds constructions only to the categories
* the core grammar opens, and the categories it defines are its own: a
* session refuses one that another pack or the core has. Its constructions
* are known by its name, "container.stack:cmd.call", so two packs never
* share one; inside its own grammar, its expect lines and its style's names
* say them as written. Its words carry their senses to every receiver, and
* each receiver takes the sense of its own domain (L21 A,
* dj_desc_receiver's domain). Its meanings are data and never run code; only
* a native receiver, which the program links, carries code.
*
*   Load order never matters. A session's grammar is made, each time a pack
* comes or goes, of the core's, then the program's own (d_desc_grammar),
* then each pack's, by name, so what the writer tries first and what the
* tie rule "order" puts first are the same whatever the order packs came in.
*
*   Checking. A session checks the set of grammars a pack makes with the
* rest, as desc's step 4 gate does: every conflict declared (DS3 A), every
* expect line's word on a conflict, every construction usable. A pack that
* fails is refused, and the session is left as it was, with why: the
* sentence that reads two ways and what read it so. A pack's "checked"
* digest names the set of grammars it was checked in - the core's, the
* program's and the packs' - which is all a conflict depends on; a session
* that holds that set, and no other, trusts it and checks nothing
* (d_desc_digest). Its corpus is read, each sentence as its line says, when
* the pack is built and stamped (desc_pack) and by d_desc_check, not at a
* load: a session's language may write a sentence otherwise than the pack's
* does - its number words, a variant's spelling - which says nothing against
* the pack. A session keeps the parser's tables of the last sets it read
* with, by their digests, so a pack unloaded and loaded again costs no new
* tables.
*
* HOW TO USE
* ----------
*   d_desc_pack_load reads a pack into a session and gives its handle;
* d_desc_pack_unload takes it out again. d_desc_pack_say gives a message by
* its key, for a native receiver to say. d_desc_digest and d_desc_check
* are desc_pack's (the probe that checks and stamps a pack).
*
* OPTIONS
* -------
*   dj_desc_pack_limits: what a pack may hold; D_DESC_PACK_TRUSTED for a
* pack the program carries itself, compiled in, whose text the specs'
* readers need not read.
*
* CONFIGURATION
* -------------
*   D_CFG_DESC_PACKS, the most packs a session holds; D_CFG_DESC_PACK_*, the
* default limits (cfg_desc_session.h).
*
*
* path:      /inc/djinterp/c/desc/desc_pack.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.07
*                                                            revised: 2026.12.07
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PACKS
    -----
    1.  D_DESC_PACK_TRUSTED
    2.  dj_desc_pack_limits
    3.  dj_desc_pack
2.  OPERATIONS
    ----------
    1.  Loading and unloading
    2.  What a pack holds
    3.  The set a session holds
*/

#ifndef DJINTERP_C_DESC_PACK_H
#define DJINTERP_C_DESC_PACK_H 1

// std
#include <stddef.h>  // size_t
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // uint64_t
// djinterp
#include "../djinterp.h"        // framework root
#include "./desc_lexicon.h"     // lexicons


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  PACKS
//==============================================================================

// 1.1
// D_DESC_PACK_TRUSTED
//   flag: the pack is the program's own, compiled into it as desc's own
// data is (scripts/gen_desc.py): its text is not read by the specs' readers,
// which desc's gates have held its files to; its limits and checks are as
// any pack's.
#define D_DESC_PACK_TRUSTED 0x0001u

// 1.2
// dj_desc_pack_limits
//   struct: what a pack may hold. A pack past one is refused, TOO_LONG.
struct dj_desc_pack_limits
{
    size_t   bytes;           // its text
    size_t   lines;           // its lines, every part's
    size_t   entries;         // its lexicon's entries
    size_t   constructions;   // its grammar's constructions and expect lines
    size_t   messages;        // its messages
    size_t   sentences;       // its corpus's sentences
};

// 1.3
// dj_desc_pack
//   struct: a pack a session holds, until it is unloaded or the session
// freed.
struct dj_desc_pack;


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

struct dj_desc;

// 2.1    Loading and unloading
//------------------------------------------------------------------------------
// d_desc_pack_limits_default
//   function: the knobs' limits (D_CFG_DESC_PACK_*).
void d_desc_pack_limits_default(struct dj_desc_pack_limits* _limits);

// d_desc_pack_load
//   function: reads a pack into a session, checks the set it makes with the
// rest, and gives its handle. The same pack loaded again - as a module made
// twice in a session loads it - gives the same handle, held once more, and
// each load is unloaded once. Returns D_DESC_OK; D_DESC_BAD_TEXT when its
// text is not a pack (its line and column, and what could have come there,
// in _why); D_DESC_TOO_LONG past a limit; D_DESC_REFUSED when the session
// will not hold it - another language's, a meaning of another version,
// another pack of that name held already, a category the core does not open
// or one another has, a conflict no expect line declares - with why;
// D_DESC_NO_MEMORY; D_DESC_BAD_ARGUMENT. On any but OK the session is as
// it was. _limits may be NULL for the knobs'.
int d_desc_pack_load(struct dj_desc*                     _session,
                     const char*                         _text,
                     size_t                              _size,
                     unsigned                            _flags,
                     const struct dj_desc_pack_limits*   _limits,
                     struct dj_desc_pack**               _pack,
                     char*                               _why,
                     size_t                              _why_capacity);

// d_desc_pack_unload
//   function: undoes one load of a pack; the last takes it out of its session
// and frees it: its words, its constructions and its messages. Returns
// D_DESC_OK, or D_DESC_BAD_ARGUMENT for a pack the session does not hold.
int d_desc_pack_unload(struct dj_desc*        _session,
                       struct dj_desc_pack*   _pack);

// 2.2    What a pack holds
//------------------------------------------------------------------------------
// d_desc_pack_name, d_desc_pack_version, d_desc_pack_receiver
//   functions: its name ("container.stack"); its version; the native
// receiver it is made for, or NULL.
const char*   d_desc_pack_name(const struct dj_desc_pack* _pack);
unsigned long d_desc_pack_version(const struct dj_desc_pack* _pack);
const char*   d_desc_pack_receiver(const struct dj_desc_pack* _pack);

// d_desc_pack_say
//   function: a message by its key ("push-what"), or NULL for a key it has
// not; it lasts as long as the pack.
const char* d_desc_pack_say(const struct dj_desc_pack*   _pack,
                            const char*                  _key);

// d_desc_pack_words
//   function: its lexicon, whose entries have its name as their domain; a
// receiver may give it live words (d_desc_lexicon_source).
struct dj_desc_lexicon* d_desc_pack_words(struct dj_desc_pack* _pack);

// d_desc_pack_trusted
//   function: 1 when its "checked" digest named the set the session held, so
// the session checked nothing; 0 when it checked the set.
int d_desc_pack_trusted(const struct dj_desc_pack* _pack);

// 2.3    The set a session holds
//------------------------------------------------------------------------------
// d_desc_packs
//   function: the packs a session holds, by name, into _packs, as many as
// _capacity takes; returns how many it holds.
size_t d_desc_packs(const struct dj_desc*          _session,
                    const struct dj_desc_pack**    _packs,
                    size_t                         _capacity);

// d_desc_digest
//   function: the digest of the set of grammars the session holds now, the
// core's, the program's and every pack's, as composed: what a pack's
// "checked" names. A language's variant that shares its grammar ("en-GB",
// "en") makes the same digest. 0 for no session.
uint64_t d_desc_digest(struct dj_desc* _session);

// d_desc_check
//   function: checks the set the session holds, as a load checks a pack -
// its conflicts and expect lines - and reads every pack's corpus, each line
// as it says, as desc_pack does before it stamps a pack. Returns D_DESC_OK,
// or D_DESC_REFUSED with why; D_DESC_NO_MEMORY.
int d_desc_check(struct dj_desc*   _session,
                 char*             _why,
                 size_t            _why_capacity);


D_EXTERN_C_END


#endif  // DJINTERP_C_DESC_PACK_H
