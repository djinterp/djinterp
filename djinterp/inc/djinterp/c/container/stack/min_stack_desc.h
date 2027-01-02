/*******************************************************************************
* djinterp [container]                                          min_stack_desc.h
*
*   min_stack in words: a desc receiver for a min_stack of numbers. It takes
* commands (push 3, 8 and 13; pop; pop two numbers; clear the stack; describe
* the stack; push 1 to 5; push 5 three times; pop twice; undo, which puts the
* stack back as the last command that changed it found it, DS118 A), answers
* questions (what is on top? how many numbers are on the stack? is the stack
* empty? is 4 on the stack? is the top at least 5?), and describes the stack
* ("The stack holds three numbers: 13, 8 and 3; 13 is on top."). Every reply is
* a term in desc's intermediate form, written by desc's grammar in the session's
* style, so the same reply comes back in words or digits, with or without a
* serial comma, or as the question was asked.
*   However a thing is said, it is one thing to the stack: "push 5", "add 5 to
* it" and "could you push a 5?" are one action, and "is 4 on the stack?", "is
* there a 4?" and "does it contain 4?" one question, answered alike: "Yes, the
* stack holds 4." Its pack declares which sentences mean one thing
* (desc_logic.h; DS99 A).
*   It brings its own words - stack, number, top, push, pop, clear, describe,
* hold, call, name, empty, undo - as a lexicon the session uses, its own
* constructions, its own sentences, and what sentences mean to it, in the
* session's language, all of them data (res/desc/<tag>/container.stack.lex,
* .gram, .msg and .logic, made C by desc_gen): another language's words mean
* what these do, so the same command is the same term. And it can be named:
* "call the stack todo" makes "todo" a word, a name of the stack's, for as long
* as the stack is called so ("push 5 onto todo"); a word the session already
* knows is refused as a name, and "call the stack list" makes "todo" unknown
* again. The name is a live word: the stack's lexicon reads it from the stack as
* it stands (dj_desc_source), not from a copy. The stack holds copies of the
* exact numbers it was given (2.5 is 25 x 10^-1, not a double).
*
* HOW TO USE
* ----------
*   d_min_stack_desc_new(session) makes the stack and its words; give
* d_min_stack_desc_receiver to d_desc_offer or d_desc_converse. The stack is
* the receiver's: push and pop it only through words, or through
* d_min_stack_desc_stack's nodes if their values are left as numbers.
*   Several stacks can share a session: give their receivers together to
* d_desc_offer_group or d_desc_converse_group (DS92 A). Each takes only its
* own name, "it", "this" and "that" as itself, and "these", "those", "they"
* and "them" as including it; its receiver's call names it in the session's
* question ("Do you mean todo or chores?").
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. The session's style
* says how the replies are written.
*
* CONFIGURATION
* -------------
*   D_CFG_DESC_ENABLED; each language's knob (D_CFG_DESC_ENGLISH) gives
* the stack that language's words, where its data has them.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/container/stack/min_stack_desc.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE RECEIVER
    ------------
    1.  The description
    2.  Making and freeing
    3.  Reading it
*/

#ifndef DJINTERP_C_CONTAINER_STACK_MIN_STACK_DESC_H
#define DJINTERP_C_CONTAINER_STACK_MIN_STACK_DESC_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "./min_stack.h"               // dj_min_stack
#include "../../desc/desc_session.h"   // dj_desc, dj_desc_receiver


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE RECEIVER
//==============================================================================

// 1.1    The description
//------------------------------------------------------------------------------
// dj_min_stack_desc
//   struct: a stack of numbers and the receiver that speaks for it.
// forward declarations
struct dj_min_stack_desc;

// 1.2    Making and freeing
//------------------------------------------------------------------------------
/**
 * @brief Makes an empty stack of numbers, and loads its words into the session:
 *        its pack in the session's language, and a lexicon of its own for the
 *        names it is given.
 *
 * @note The session must outlive the stack.
 *
 * @param[in,out] _session  the session, which holds the stack's pack and uses
 *                          its words until the stack is freed.
 * @return the stack, or `NULL` when it has no pack in the session's language,
 *         its pack does not load, or no memory is left.
 */
struct dj_min_stack_desc*
d_min_stack_desc_new(
    struct dj_desc* _session
);

/**
 * @brief Frees a stack: its numbers, its words in the session, and its hold on
 *        its pack.
 *
 * @param[in,out] _stack  the stack; `NULL` does nothing.
 */
void
d_min_stack_desc_free(
    struct dj_min_stack_desc* _stack
);

// 1.3    Reading it
//------------------------------------------------------------------------------
/**
 * @brief The stack's receiver, to offer readings to (d_desc_offer).
 *
 * @param[in] _stack  the stack.
 * @return the receiver, of the domain container.stack; it lasts as long as the
 *         stack.
 */
const struct dj_desc_receiver*
d_min_stack_desc_receiver(
    const struct dj_min_stack_desc* _stack
);

/**
 * @brief The stack itself, its values each a struct dj_desc_number.
 *
 * @param[in,out] _stack  the stack's binding.
 * @return the stack, owned by the binding.
 */
struct dj_min_stack*
d_min_stack_desc_stack(
    struct dj_min_stack_desc* _stack
);

/**
 * @brief How many numbers the stack holds.
 *
 * @param[in] _stack  the stack.
 * @return the count.
 */
size_t
d_min_stack_desc_count(
    const struct dj_min_stack_desc* _stack
);

/**
 * @brief What the stack is called ("todo").
 *
 * @param[in] _stack  the stack.
 * @return the name, or "" while it has none.
 */
const char*
d_min_stack_desc_name(
    const struct dj_min_stack_desc* _stack
);

/**
 * @brief The stack described, as a term to write (d_desc_say): "The stack is
 *        empty.", "The stack holds one number: 5.", "The stack holds three
 *        numbers: 13, 8 and 3; 13 is on top."
 *
 * @param[in,out] _stack  the stack, whose session's scratch holds the term
 *                        until its next reading.
 * @return the term, or `NULL` when _stack is `NULL` or the scratch is spent.
 */
const struct dj_desc_term*
d_min_stack_desc_describe(
    struct dj_min_stack_desc* _stack
);

D_EXTERN_C_END


#endif  // DJINTERP_C_CONTAINER_STACK_MIN_STACK_DESC_H
