/*******************************************************************************
* djinterp [desc]                                                    desc_pack.h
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
* its key, for a native receiver to say, and d_desc_pack_say_as its line for
* a style's address where the pack has one (DS140 B). d_desc_digest and
* d_desc_check are desc_pack's (the probe that checks and stamps a pack).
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
* default limits, and D_CFG_DESC_FRAME_PHRASES, the most phrases a frame of a
* pack's lexicon may list unless its limits say fewer (cfg_desc_session.h).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/desc/desc_pack.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.07
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PACKS
    -----
    1.  Trust
    2.  Limits
    3.  The pack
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
// djinterp
#include "../djinterp.h"     // framework root
#include "./desc_lexicon.h"  // lexicons
#include "./desc_style.h"    // styles
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // uint64_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  PACKS
//==============================================================================

// 1.1    Trust
//------------------------------------------------------------------------------
// D_DESC_PACK_TRUSTED
//   constant: the pack is the program's own, compiled into it as desc's own
// data is (desc_gen): its text is not read by the specs' readers,
// which desc's gates have held its files to; its limits and checks are as any
// pack's.
#define D_DESC_PACK_TRUSTED 0x0001u

// 1.2    Limits
//------------------------------------------------------------------------------
// dj_desc_pack_limits
//   struct: what a pack may hold. A pack past one is refused, TOO_LONG; a
// frame of its lexicon's past frame_phrases is a line its lexicon refuses,
// BAD_TEXT, said with how many phrases it lists (DS67 A).
struct dj_desc_pack_limits
{
    size_t   bytes;           // its text
    size_t   lines;           // its lines, every part's
    size_t   entries;         // its lexicon's entries
    size_t   constructions;   // its grammar's constructions and expect lines
    size_t   messages;        // its messages
    size_t   sentences;       // its corpus's sentences
    size_t   frame_phrases;   // the most phrases a frame of its lexicon's may
                              // list, and words its refuses= may name: 0, or
                              // more than D_CFG_DESC_FRAME_PHRASES, for that
                              // knob (DS67 A)
};

// 1.3    The pack
//------------------------------------------------------------------------------
// dj_desc_pack
//   struct: a pack a session holds, until it is unloaded or the session freed.
struct dj_desc_pack;


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

struct dj_desc;

// 2.1    Loading and unloading
//------------------------------------------------------------------------------
/**
 * @brief Gives the knobs' limits (D_CFG_DESC_PACK_*).
 *
 * @param[out] _limits  the limits; `NULL` does nothing.
 */
void
d_desc_pack_limits_default(
    struct dj_desc_pack_limits* _limits
);

/**
 * @brief Reads a pack into a session, checks the set of grammars it makes with
 *        the rest, and gives its handle.
 *
 * @note The same pack loaded again - as a module made twice in a session loads
 *       it - gives the same handle, held once more, and each load is unloaded
 *       once. On any status but D_DESC_OK the session is as it was.
 *
 * @param[in,out] _session       the session.
 * @param[in]     _text          the pack's text.
 * @param[in]     _size          its size, in bytes.
 * @param[in]     _flags         D_DESC_PACK_TRUSTED, or 0.
 * @param[in]     _limits        what the pack may hold, or `NULL` for the
 *                               knobs'.
 * @param[out]    _pack          its handle, or `NULL` when it is not loaded;
 *                               may be `NULL`.
 * @param[out]    _why           why it was not loaded, or empty; may be `NULL`.
 * @param[in]     _why_capacity  _why's size, in bytes.
 * @return D_DESC_OK; D_DESC_BAD_TEXT when its text is not a pack (its line and
 *         column, and what could have come there, in _why); D_DESC_TOO_LONG
 *         past a limit; D_DESC_REFUSED when the session will not hold it -
 *         another language's, a meaning of another version, another pack of
 *         that name held already, a category the core does not open or one
 *         another has, a conflict no expect line declares - with why;
 *         D_DESC_NO_MEMORY; D_DESC_BAD_ARGUMENT for no session or no text.
 */
int
d_desc_pack_load(
    struct dj_desc*                   _session,
    const char*                       _text,
    size_t                            _size,
    unsigned                          _flags,
    const struct dj_desc_pack_limits* _limits,
    struct dj_desc_pack**             _pack,
    char*                             _why,
    size_t                            _why_capacity
);

/**
 * @brief Undoes one load of a pack; the last takes it out of its session and
 *        frees it: its words, its constructions and its messages.
 *
 * @param[in,out] _session  the session.
 * @param[in,out] _pack     the pack.
 * @return D_DESC_OK, or D_DESC_BAD_ARGUMENT for a pack the session does not
 *         hold.
 */
int
d_desc_pack_unload(
    struct dj_desc*      _session,
    struct dj_desc_pack* _pack
);

// 2.2    What a pack holds
//------------------------------------------------------------------------------
/**
 * @brief A pack's name: "container.stack".
 *
 * @param[in] _pack  the pack.
 * @return its name, or `NULL` for no pack.
 */
const char*
d_desc_pack_name(
    const struct dj_desc_pack* _pack
);

/**
 * @brief A pack's version.
 *
 * @param[in] _pack  the pack.
 * @return its version, or 0 for no pack.
 */
unsigned long
d_desc_pack_version(
    const struct dj_desc_pack* _pack
);

/**
 * @brief The native receiver a pack is made for.
 *
 * @param[in] _pack  the pack.
 * @return the receiver's name, or `NULL` when it names none or for no pack.
 */
const char*
d_desc_pack_receiver(
    const struct dj_desc_pack* _pack
);

/**
 * @brief A pack's message by its key: "push-what".
 *
 * @param[in] _pack  the pack.
 * @param[in] _key   the key.
 * @return the message, lasting as long as the pack, or `NULL` for a key it has
 *         not.
 */
const char*
d_desc_pack_say(
    const struct dj_desc_pack* _pack,
    const char*                _key
);

/**
 * @brief A pack's message by its key, in a style's address (DS140 B): its
 *        line for that address, "push-what.familiar", where the pack has one,
 *        else its plain line, "push-what". A receiver passes the style it
 *        replies in (d_desc_replying).
 *
 * @param[in] _pack   the pack.
 * @param[in] _key    the key.
 * @param[in] _style  the style, or `NULL` for the knob's address,
 *                    D_CFG_DESC_STYLE_ADDRESS.
 * @return the message, lasting as long as the pack, or `NULL` for a key it has
 *         not.
 */
const char*
d_desc_pack_say_as(
    const struct dj_desc_pack*  _pack,
    const char*                 _key,
    const struct dj_desc_style* _style
);

/**
 * @brief A pack's lexicon, whose entries have its name as their domain.
 *
 * @note A receiver may give it live words (d_desc_lexicon_source).
 *
 * @param[in,out] _pack  the pack.
 * @return the lexicon, or `NULL` for no pack.
 */
struct dj_desc_lexicon*
d_desc_pack_words(
    struct dj_desc_pack* _pack
);

/**
 * @brief Whether a pack's "checked" digest named the set of grammars the
 *        session held, so the session checked nothing.
 *
 * @param[in] _pack  the pack.
 * @return 1 when the session trusted it; 0 when it checked the set, or for no
 *         pack.
 */
int
d_desc_pack_trusted(
    const struct dj_desc_pack* _pack
);

// 2.3    The set a session holds
//------------------------------------------------------------------------------
/**
 * @brief The packs a session holds, by name.
 *
 * @param[in]  _session   the session.
 * @param[out] _packs     the packs, as many as _capacity takes; may be `NULL`.
 * @param[in]  _capacity  how many _packs takes.
 * @return how many packs it holds, or 0 for no session.
 */
size_t
d_desc_packs(
    const struct dj_desc*       _session,
    const struct dj_desc_pack** _packs,
    size_t                      _capacity
);

/**
 * @brief The digest of the set of grammars a session holds now - the core's,
 *        the program's and every pack's, as composed - which a pack's "checked"
 *        names.
 *
 * @note A language's variant that shares its grammar ("en-GB", "en") makes the
 *       same digest.
 *
 * @param[in,out] _session  the session.
 * @return the digest, or 0 for no session.
 */
uint64_t
d_desc_digest(
    struct dj_desc* _session
);

/**
 * @brief Checks the set of grammars a session holds, as a load checks a pack -
 *        its conflicts and its expect lines - and reads every pack's corpus,
 *        each line as it says, as desc_pack does before it stamps a pack.
 *
 * @note The corpus is read without changing what the session has heard.
 *
 * @param[in,out] _session       the session.
 * @param[out]    _why           why it refused; may be `NULL`.
 * @param[in]     _why_capacity  _why's size, in bytes.
 * @return D_DESC_OK; D_DESC_REFUSED, with why; D_DESC_NO_MEMORY;
 *         D_DESC_BAD_ARGUMENT for no session.
 */
int
d_desc_check(
    struct dj_desc* _session,
    char*           _why,
    size_t          _why_capacity
);

/**
 * @brief Sets whether a load's or a check's refusal says each finding that
 *        fails, "; " between two, as many as fit and how many more (DS154 C),
 *        or the first alone.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _all      1 for each (D_CFG_DESC_CHECK_ALL's default), 0 for
 *                          the first.
 * @return D_DESC_OK, or D_DESC_BAD_ARGUMENT for no session or neither.
 */
int
d_desc_set_check_all(
    struct dj_desc* _session,
    unsigned        _all
);

/**
 * @brief Whether a load's or a check's refusal says each finding that fails
 *        (D_CFG_DESC_CHECK_ALL until set).
 *
 * @param[in] _session  the session.
 * @return 1 for each; 0 for the first, or with no session.
 */
unsigned
d_desc_check_all(
    const struct dj_desc* _session
);

D_EXTERN_C_END


#endif  // DJINTERP_C_DESC_PACK_H
