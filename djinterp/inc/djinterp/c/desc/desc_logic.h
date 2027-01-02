/*******************************************************************************
* djinterp [desc]                                                   desc_logic.h
*
*   What a sentence means to a domain: its logic form (DS99 A, DS101 A). desc's
* intermediate form says what the words say, so "how big is the stack?", "what
* is its size?" and "how many numbers does it hold?" are three terms; to a
* stack they ask one thing. A domain declares, in sentences of its language,
* what can be said, asked and told of it, and each sentence that means one of
* them is read into one logic form, which the domain's receiver takes. Each
* logic form is said as one sentence, the first its declarations have for it,
* which reads back to the same form.
*
*   THE DECLARATIONS are a part of the domain's pack, "logic", one a line
* (res/abnf/desc/desc_logic.abnf; bindings.html, section 6.5):
*
*     kind stack own : a stack
*     kind number number : a number, an item, a thing
*     kind count whole : 2
*     define <stack> is empty = <stack> does not hold a number
*     fact holds : <stack> holds <number>
*     fact holds : <number> is on <stack>
*     fact size : <stack> holds <count> numbers
*     fact size : how big is <stack>?
*     do push : push <number> [onto <stack>]
*     refuse push-what : push
*     refuse can-say question
*
*   A kind types an argument, and says how a slot of it is said in a template;
* "kind cart thing of vehicle : a cart" is one that stands wherever the other
* does. A fact is a template that says it; one that is a question or a command
* asks for the slot it does not have. An action is a template that tells it, a
* command, or a statement of who does it, which a rule says: "a driver parks the
* cart"; one declared "do NAME once" takes no "twice". A define gives a word its
* meaning by a sentence of what is declared. A refuse names the message that a
* sentence of a shape is refused with. {a|b} is one of several; [words] may be
* left out, and [a|b] is one of several or none. A slot of the domain's own kind
* that a template leaves out is that thing. Nothing is ignored: a part of a
* sentence that no template has is refused, or the sentence is not the domain's.
*
*   THE LOGIC FORM is a term, in desc's term notation:
*
*     (statement P)      a fact said
*     (question P)       whether P; what fills its (what K), where it has one
*     (command A)        an action to do now
*     (rule Q FORCE P COND ...)   what must, must-not, may or cannot be of Q
*
*   P is (NAME ARG ...), a fact with its arguments in the order the domain
* declares their kinds; (not P); (and P ...), (or P ...); or P as said at
* another time, how often or with a modal: (past P), (future P), (always P),
* (can P). A is an action likewise, (and A ...), (if P A), (unless P A), (when P
* A), (not A), (times N A), or (question P), what one command among others asks:
* "pop and tell me the top". ARG is a value, a number, a text, a sum (calc ...)
* or a (name X); (the K), the domain's own or the one K spoken of; (some K),
* (every K); (what K), what is asked for; a K perhaps with (that P), its place
* in P taken by (the K); (you K), the K told to do it; (rel OP X) or (rel
* between X Y), what stands so to X; (and ARG ...), (or ARG ...), (range X Y);
* or a fact's value, the fact without its last argument, (top (the stack)). Q is
* (each K), (some K) or a thing; COND is (when P), (unless P), (after A) or
* (within N UNIT). What is the same to every domain is one form: "the stack's
* size" is "the size of the stack", "tell me X" asks what X is, "holds no
* numbers" is not holding some, "non-empty" is not empty, "push 5 onto stack"
* leaves out "the", and now, still, also and their like say nothing more.
*
*   HOW MANY OF A THING. (not P) is said outside of P's things: (not (parked
* (some cart))), no cart is parked; (not (parked (every cart))), not every cart
* is. A thing said first is over what is said after it, "not" among it, so that
* "some carts are not parked" is the second, "every cart is not parked" and "the
* carts are not parked" the first, and "every driver drives no cart" that no
* driver drives one; "carts" and "any cart" are over nothing said beside them.
* Where a fact has some of one kind and every of another, the form does not say
* which is over which, no more than "a driver drives every cart" does. In a rule
* "a K", "Ks", "the Ks", "any K" and "every K" are each K, and "no K may" says
* that each K cannot; what must be not so must not be, and what may not be not
* so, must; "may hold at most 5" cannot hold more than 5; and what has to be, or
* must always be, must. "It" in a rule's condition is what the rule is of, and
* "if a cart is full, it must be parked" is the rule of each cart, when it is
* full. A thing narrowed, "a full cart", "a cart with 5 boxes", is (some cart
* (that P)); several facts of one thing are joined, (or P ...), "the cart is
* full or parked", and so is a rule's P. Two rules in a sentence are refused.
*
* HOW TO USE
* ----------
*   A receiver that takes logic forms gives its declarations as
* dj_desc_receiver's logic (d_desc_pack_logic); the session then gives its
* accept a logic form in place of a meaning, and refuses what the declarations
* refuse itself. d_desc_logic_form reads a meaning into its form, and
* d_desc_logic_say says a form as its one sentence, for a program that wants
* either alone. d_desc_logic_answer makes the reply to a question, yes or no
* before the form's sentence, as it truly is. d_desc_logic_stands says whether
* a number is what an argument asks. d_desc_logic_check checks the
* declarations: each template reads, and each form's sentence reads back to it.
*
* OPTIONS
* -------
*   Whether a session says a sentence back as its form's one sentence before
* the reply, "(I read that as: How many numbers does the stack hold?)", where
* it was said otherwise: d_desc_set_meant, made as D_CFG_DESC_MEANT gives it.
*
* CONFIGURATION
* -------------
*   D_CFG_DESC_MEANT; D_CFG_DESC_LOGIC_KINDS, _NOUNS and _LINES, a domain's
* bounds (cfg_desc_session.h).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/desc/desc_logic.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  A DOMAIN'S DECLARATIONS
    -----------------------
2.  FORMS
    -----
    1.  A meaning's form
    2.  A form's one sentence
    3.  A receiver's helpers
    4.  Checking
    5.  Saying back what was meant
*/

#ifndef DJINTERP_C_DESC_LOGIC_H
#define DJINTERP_C_DESC_LOGIC_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../djinterp.h"   // framework root
#include "./desc_term.h"   // terms
#include "./desc_style.h"  // styles


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  A DOMAIN'S DECLARATIONS
//==============================================================================

struct dj_desc;
struct dj_desc_pack;
struct dj_desc_reply;

// dj_desc_logic
//   struct: a domain's declarations, held by its pack (desc_pack.h) and lasting
// as long as it. Its templates are read by the session's own grammar and words
// the first time a form is asked for, and again where the grammar has changed
// since. One they do not read, as where a session's own lexicon says a word
// otherwise than the pack's does, is left out in that session, the rest as they
// were; d_desc_logic_check says which.
struct dj_desc_logic;

/**
 * @brief A pack's declarations of what its domain's sentences mean.
 *
 * @param[in] _pack  the pack.
 * @return the declarations, or `NULL` when the pack has no logic part or for no
 *         pack.
 */
struct dj_desc_logic*
d_desc_pack_logic(
    const struct dj_desc_pack* _pack
);


//==============================================================================
// 2.  FORMS
//==============================================================================

// 2.1    A meaning's form
//------------------------------------------------------------------------------
/**
 * @brief Reads a meaning into its logic form.
 *
 * @note The meaning is taken as a receiver of the domain takes it: its words in
 *       the domain's senses, a request asked politely as its command, a
 *       question said under a verb of telling as that question.
 *
 * @param[in,out] _session  the session, whose scratch holds the form until its
 *                          next reading.
 * @param[in,out] _logic    the domain's declarations.
 * @param[in]     _meaning  the meaning, as a reading gives it.
 * @param[out]    _form     the form; `NULL` unless D_DESC_OK.
 * @param[out]    _reply    where it is refused: the part refused, and why, in
 *                          the domain's words; may be `NULL`.
 * @return D_DESC_OK; D_DESC_REFUSED, as the declarations refuse it, or for a
 *         word no lexicon has; D_DESC_NOT_MINE for what is not the domain's;
 *         D_DESC_NO_MEMORY; or D_DESC_BAD_ARGUMENT.
 */
int
d_desc_logic_form(
    struct dj_desc*             _session,
    struct dj_desc_logic*       _logic,
    const struct dj_desc_term*  _meaning,
    const struct dj_desc_term** _form,
    struct dj_desc_reply*       _reply
);

// 2.2    A form's one sentence
//------------------------------------------------------------------------------
/**
 * @brief The meaning a logic form is said as: the first template of the
 *        domain's that says it, its slots filled.
 *
 * @param[in,out] _session  the session, whose scratch holds the meaning until
 *                          its next reading.
 * @param[in,out] _logic    the domain's declarations.
 * @param[in]     _form     the form: a statement, a question, a command or a
 *                          rule.
 * @return the meaning, or `NULL` when no template says it, for a missing
 *         argument, or when the scratch is spent.
 */
const struct dj_desc_term*
d_desc_logic_meaning(
    struct dj_desc*            _session,
    struct dj_desc_logic*      _logic,
    const struct dj_desc_term* _form
);

/**
 * @brief Writes a logic form as its one sentence.
 *
 * @param[in,out] _session   the session.
 * @param[in,out] _logic     the domain's declarations.
 * @param[in]     _form      the form.
 * @param[in]     _style     the style, or `NULL`, as d_desc_say takes it.
 * @param[out]    _out       where to write; may be `NULL` when _capacity is 0.
 * @param[in]     _capacity  _out's size, in bytes.
 * @return the length, as d_desc_say gives it; 0 when nothing says it.
 */
size_t
d_desc_logic_say(
    struct dj_desc*             _session,
    struct dj_desc_logic*       _logic,
    const struct dj_desc_term*  _form,
    const struct dj_desc_style* _style,
    char*                       _out,
    size_t                      _capacity
);

// 2.3    A receiver's helpers
//------------------------------------------------------------------------------
/**
 * @brief The reply to a question of whether a fact is so: yes or no, then the
 *        fact as it truly is, said as its one sentence: asked whether the stack
 *        is empty, "Yes, the stack is empty." or "No, the stack is not empty.";
 *        and asked "isn't the stack empty?" the same two, the yes and the no
 *        taken from the question as it was said (DS218 A; d_desc_answer).
 *
 * @param[in,out] _session  the session.
 * @param[in,out] _logic    the domain's declarations.
 * @param[in]     _fact     the fact asked: a question's P, (not P) among them.
 * @param[in]     _holds    1 when the fact asked, its not included, is so, else
 *                          0.
 * @return the statement to reply with, a meaning; `NULL` when nothing says it.
 */
const struct dj_desc_term*
d_desc_logic_answer(
    struct dj_desc*            _session,
    struct dj_desc_logic*      _logic,
    const struct dj_desc_term* _fact,
    int                        _holds
);

/**
 * @brief Whether a number is what an argument asks: equal to a number or a
 *        sum, or standing to it as (rel OP X) or (rel between X Y) says, worked
 *        out exactly; any number is a (some K).
 *
 * @param[in,out] _session  the session.
 * @param[in]     _asked    the argument.
 * @param[in]     _number   the number.
 * @param[out]    _about    where the argument has no exact value, the part that
 *                          has none, else `NULL`; may be `NULL`.
 * @return 1 when it is, 0 when not; or below 0 where the argument is no number,
 *         or a sum with no exact value: -D_DESC_CALC_*, d_desc_calc_value's
 *         answer.
 */
int
d_desc_logic_stands(
    struct dj_desc*              _session,
    const struct dj_desc_term*   _asked,
    const struct dj_desc_number* _number,
    const struct dj_desc_term**  _about
);

/**
 * @brief Refuses a form for a part of its sentence the action does not take,
 *        as a "refuse KEY more" line says it, naming the word.
 *
 * @param[in,out] _session   the session.
 * @param[in,out] _logic     the domain's declarations.
 * @param[in]     _word      the word, as a meaning names it: "twice".
 * @param[in]     _category  its D_DESC_CATEGORY_*, or 0 for any.
 * @param[out]    _reply     the refusal.
 * @return D_DESC_REFUSED.
 */
int
d_desc_logic_more(
    struct dj_desc*       _session,
    struct dj_desc_logic* _logic,
    const char*           _word,
    unsigned              _category,
    struct dj_desc_reply* _reply
);

// 2.4    Checking
//------------------------------------------------------------------------------
/**
 * @brief Checks a domain's declarations: each template reads, to a sentence of
 *        the kind its line says; each slot is one the domain declares; and each
 *        form's one sentence, written with things of its kinds, reads back to
 *        the same form.
 *
 * @param[in,out] _session       the session; its last reading is not kept.
 * @param[in,out] _logic         the declarations.
 * @param[out]    _why           why it is refused, its line first; may be
 *                               `NULL` when _why_capacity is 0.
 * @param[in]     _why_capacity  _why's size, in bytes.
 * @return D_DESC_OK; D_DESC_BAD_TEXT, with why; D_DESC_NO_MEMORY; or
 *         D_DESC_BAD_ARGUMENT.
 */
int
d_desc_logic_check(
    struct dj_desc*       _session,
    struct dj_desc_logic* _logic,
    char*                 _why,
    size_t                _why_capacity
);

// 2.5    Saying back what was meant
//------------------------------------------------------------------------------
/**
 * @brief Sets whether a sentence offered to a receiver of logic forms is said
 *        back as its form's one sentence, before the reply, where it was said
 *        otherwise: the report's read_as.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _on       1 to say it back, 0 not (D_CFG_DESC_MEANT's
 *                          default).
 * @return D_DESC_OK, or D_DESC_BAD_ARGUMENT for no session or neither.
 */
int
d_desc_set_meant(
    struct dj_desc* _session,
    unsigned        _on
);

/**
 * @brief Whether a session says a sentence back as its form's one sentence
 *        (D_CFG_DESC_MEANT until set).
 *
 * @param[in] _session  the session.
 * @return 1 when it does; 0 when not, or with no session.
 */
unsigned
d_desc_meant(
    const struct dj_desc* _session
);

D_EXTERN_C_END


#endif  // DJINTERP_C_DESC_LOGIC_H
