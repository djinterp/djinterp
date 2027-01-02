/*******************************************************************************
* djinterp [desc]                                     desc_session_tests_logic.c
*
*   Logic forms (desc_logic.h; DS99 A, DS101 A), tested on a small domain, a
* yard of carts and their drivers: each way there is to say a thing read into
* one form, and each form said as its one sentence, which reads back to it -
* facts, questions, commands and rules; what is refused, and by which line; a
* receiver given forms, its declarations refusing for it; a sentence said back
* as what it was taken to mean; the reply to a question of whether, and how a
* number stands to what is asked; declarations that do not read, each with why;
* and a corpus that says which sentences mean one thing.
*
*
* requires:  C17
* path:      /tests/djinterp/c/desc/desc_session_tests_logic.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "./desc_session_tests.h"  // corresponding header
// std
#include <stddef.h>  // NULL, size_t
#include <stdio.h>   // snprintf
#include <stdlib.h>  // free, malloc
#include <string.h>  // memcpy, strchr, strcmp, strlen, strstr
// djinterp
#include "../../../../inc/djinterp/c/desc/desc_en.h"       // English
#include "../../../../inc/djinterp/c/desc/desc_logic.h"    // logic forms
#include "../../../../inc/djinterp/c/desc/desc_session.h"  // sessions, packs
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t, int8_t, uint64_t


//==============================================================================
// 1.  A YARD
//==============================================================================

// D_TESTS_DESC_YARD_HEAD
//   constant: a yard's pack to its declarations: its words, and why it refuses
// a thing.
#define D_TESTS_DESC_YARD_HEAD                                                 \
    "pack test.yard\n"                                                         \
    "version 1\n"                                                              \
    "language en\n"                                                            \
    "ir 0\n"                                                                   \
    "== lexicon\n"                                                             \
    "noun yard\n"                                                              \
    "noun vehicle\n"                                                           \
    "noun cart\n"                                                              \
    "noun truck\n"                                                             \
    "noun driver\n"                                                            \
    "noun gate\n"                                                              \
    "noun box\n"                                                               \
    "noun turn\n"                                                              \
    "noun weight\n"                                                            \
    "verb weigh frame=obj\n"                                                   \
    "verb hold past=held frame=obj\n"                                          \
    "verb drive past=drove participle=driven frame=obj\n"                      \
    "verb park frame=obj?\n"                                                   \
    "verb open frame=obj?\n"                                                   \
    "adj full\n"                                                               \
    "== messages\n"                                                            \
    "can-say = I say what a cart holds, who drives it, and if the gate is "    \
    "open.\n"                                                                  \
    "tell-me = Tell me what must be, or ask.\n"                                \
    "how     = Say it another way.\n"                                          \
    "more    = I take no '%s'.\n"                                              \
    "boxes   = A cart holds boxes only.\n"                                     \
    "none    = I did none of it.\n"                                            \
    "other   = That is not the yard's.\n"

// D_TESTS_DESC_YARD_KINDS
//   constant: what a yard's sentences are of.
#define D_TESTS_DESC_YARD_KINDS                                                \
    "== logic\n"                                                               \
    "kind yard   own    : a yard\n"                                            \
    "kind driver thing  : a driver\n"                                          \
    "kind cart   thing  : a cart\n"                                            \
    "kind number number : a number\n"                                          \
    "kind boxes  whole  : 3\n"                                                 \
    "kind any    any    : a file\n"

// D_TESTS_DESC_YARD_LINES
//   constant: what is so of them, and what is done to them.
#define D_TESTS_DESC_YARD_LINES                                                \
    "define <cart> is full = <cart> holds 9 boxes\n"                           \
    "fact holds  : <cart> holds <boxes> boxes\n"                               \
    "fact holds  : <boxes> boxes are in <cart>\n"                              \
    "define <cart> is empty = <cart> does not hold a box\n"                    \
    "fact weight : the weight of <cart> is <number>\n"                         \
    "fact weight : <cart> weighs <number>\n"                                   \
    "fact drives : <driver> drives <cart>\n"                                   \
    "fact open   : the gate is open\n"                                         \
    "fact parked : <cart> is parked\n"                                         \
    "do drive    : drive <cart>\n"                                             \
    "do drive    : <driver> drives <cart>\n"                                   \
    "do park     : park <cart>\n"                                              \
    "do park     : <driver> parks <cart>\n"                                    \
    "do unlock once : open the gate  # the gate is one, and opens once\n"

// D_TESTS_DESC_YARD_REFUSES
//   constant: how it refuses the rest.
#define D_TESTS_DESC_YARD_REFUSES                                              \
    "refuse boxes : <cart> holds <any>\n"                                      \
    "refuse can-say question\n"                                                \
    "refuse tell-me statement\n"                                               \
    "refuse how     command\n"                                                 \
    "refuse more    more\n"                                                    \
    "refuse none    none\n"                                                    \
    "refuse other   other\n"

// D_TESTS_DESC_YARD
//   constant: the yard's pack, whole.
#define D_TESTS_DESC_YARD                                                      \
    D_TESTS_DESC_YARD_HEAD                                                     \
    D_TESTS_DESC_YARD_KINDS                                                    \
    D_TESTS_DESC_YARD_LINES                                                    \
    D_TESTS_DESC_YARD_REFUSES

static const char dj_internal_tests_desc_yard[] = D_TESTS_DESC_YARD;

// D_TESTS_DESC_FLEET
//   constant: a fleet's pack, in the yard's words: vehicles of two kinds, each
// with what every vehicle has, and what one says, a text.
#define D_TESTS_DESC_FLEET                                                     \
    D_TESTS_DESC_YARD_HEAD                                                     \
    "== logic\n"                                                               \
    "kind vehicle thing            : a vehicle\n"                              \
    "kind cart    thing of vehicle : a cart\n"                                 \
    "kind truck   thing of vehicle : a truck\n"                                \
    "kind driver  thing            : a driver\n"                               \
    "kind boxes   whole            : 3\n"                                      \
    "kind label   text             : \"x\"\n"                                  \
    "fact holds   : <vehicle> {holds|has} <boxes> boxes\n"                     \
    "fact in-yard : <vehicle> is in the yard\n"                                \
    "fact full    : <vehicle> is full\n"                                       \
    "fact open    : <vehicle> is open\n"                                       \
    "fact says    : <vehicle> says <label>\n"                                  \
    "fact has     : <driver> has <vehicle>\n"                                  \
    "do park      : park <vehicle>\n"                                          \
    "do park      : <driver> parks <vehicle>\n"                                \
    "refuse how     question\n"                                                \
    "refuse tell-me statement\n"

static const char dj_internal_tests_desc_fleet[] = D_TESTS_DESC_FLEET;

// dj_tests_desc_yard
//   struct: a session with a yard's pack in it, and what the pack says its
// sentences mean.
struct dj_tests_desc_yard
{
    struct dj_desc*       session;
    struct dj_desc_pack*  pack;
    struct dj_desc_logic* logic;
    char                  why[512];
};

/**
 * @brief A yard's pack loaded into a session, stamped with the set the first
 *        yard's was checked in.
 *
 * @note Checking a set of packs takes a second or so, and is done once: each
 *       yard's set is the same one, its words being the same.
 *
 * @param[in,out] _session   the session.
 * @param[in]     _text      the pack's text, its first line its name.
 * @param[in]     _flags     D_DESC_PACK_TRUSTED, or 0.
 * @param[out]    _pack      its handle, or `NULL` when it is not loaded.
 * @param[out]    _why       why it was not.
 * @param[in]     _capacity  _why's size in bytes.
 * @return the load's status, or D_DESC_NO_MEMORY.
 */
static int
d_internal_tests_desc_yard_load(
    struct dj_desc*       _session,
    const char*           _text,
    unsigned              _flags,
    struct dj_desc_pack** _pack,
    char*                 _why,
    size_t                _capacity
)
{
    static char  stamp[32] = { 0 };
    const char*  rest      = strchr(_text,
                                    '\n') + 1;
    const size_t size      = strlen(_text) + sizeof(stamp);
    char*        stamped   = malloc(size);
    int          status    = D_DESC_NO_MEMORY;

    // the pack, its stamp after its name
    if (stamped != NULL)
    {
        (void)snprintf(stamped,
                       size,
                       "%.*s%s%s",
                       (int)(rest - _text),
                       _text,
                       stamp,
                       rest);
        status = d_desc_pack_load(_session,
                                  stamped,
                                  strlen(stamped),
                                  _flags,
                                  NULL,
                                  _pack,
                                  _why,
                                  _capacity);
    }

    // the first that was checked: its set, for the rest
    if ( (status == D_DESC_OK) &&
         (stamp[0] == '\0') )
    {
        const uint64_t digest = d_desc_digest(_session);

        (void)snprintf(stamp,
                       sizeof(stamp),
                       "checked %08lx%08lx\n",
                       (unsigned long)((digest >> 32) & 0xFFFFFFFFul),
                       (unsigned long)(digest & 0xFFFFFFFFul));
    }

    free(stamped);

    return status;
}

/**
 * @brief A session with a yard's pack loaded, as the program's own: what holds
 *        a pack to its specs takes a while to make, and
 *        d_tests_desc_logic_checked has it made once.
 *
 * @param[out] _yard  the yard.
 * @param[in]  _text  the pack's text, its first line its name.
 * @return the load's status, or D_DESC_NO_MEMORY for no session.
 */
static int
d_internal_tests_desc_yard_open(
    struct dj_tests_desc_yard* _yard,
    const char*                _text
)
{
    int status = D_DESC_NO_MEMORY;

    _yard->session = d_desc_new(&dj_desc_en);
    _yard->pack    = NULL;
    _yard->why[0]  = '\0';

    // the pack, in a session there is
    if (_yard->session != NULL)
    {
        status = d_internal_tests_desc_yard_load(_yard->session,
                                                 _text,
                                                 D_DESC_PACK_TRUSTED,
                                                 &_yard->pack,
                                                 _yard->why,
                                                 sizeof(_yard->why));
    }

    _yard->logic = d_desc_pack_logic(_yard->pack);

    return status;
}

/**
 * @brief A sentence's logic form, by the first of its readings that has one, as
 *        a receiver is offered them.
 *
 * @param[in,out] _yard      the yard.
 * @param[in]     _said      the sentence.
 * @param[out]    _form      the form, written; or why there is none.
 * @param[in]     _capacity  _form's size in bytes.
 * @param[out]    _term      the form, or NULL.
 * @return D_DESC_OK; the reading's status where it does not read; else why its
 *         first reading has no form, a D_DESC_* status.
 */
static int
d_internal_tests_desc_yard_form(
    struct dj_tests_desc_yard*  _yard,
    const char*                 _said,
    char*                       _form,
    size_t                      _capacity,
    const struct dj_desc_term** _term
)
{
    static struct dj_desc_report report;
    int                          status = d_desc_read(_yard->session,
                                                      _said,
                                                      strlen(_said),
                                                      &report);
    int                          first  = status;

    _form[0] = '\0';
    *_term   = NULL;

    // it does not read
    if (status != D_DESC_OK)
    {
        (void)snprintf(_form,
                       _capacity,
                       "%s",
                       report.message);

        return status;
    }

    // each reading, until one has a form
    for (size_t i = 0;
         ( (*_term == NULL) &&
           (i < report.count) );
         ++i)
    {
        struct dj_desc_reply reply = { 0 };

        status = d_desc_logic_form(_yard->session,
                                   _yard->logic,
                                   report.readings[i].meaning,
                                   _term,
                                   &reply);

        // the first's why
        if (i == 0u)
        {
            first = status;
            (void)snprintf(_form,
                           _capacity,
                           "%s",
                           reply.why);
        }
    }

    // the form written
    if (*_term != NULL)
    {
        (void)d_desc_term_write(_yard->session,
                                *_term,
                                _form,
                                _capacity);
        first = D_DESC_OK;
    }

    return first;
}


//==============================================================================
// 2.  FORMS
//==============================================================================

// dj_tests_desc_meant
//   struct: a sentence, its logic form, and the form's one sentence, NULL for
// that of the row before.
struct dj_tests_desc_meant
{
    const char* said;
    const char* form;
    const char* meant;
};

static const struct dj_tests_desc_meant dj_internal_tests_desc_facts[] =
{
    // a fact, by each thing it is of
    { "the cart holds 3 boxes",
      "(statement (holds (the cart) 3))",
      "The cart holds three boxes." },
    { "3 boxes are in the cart", "(statement (holds (the cart) 3))", NULL },
    { "cart holds 3 boxes", "(statement (holds (the cart) 3))", NULL },
    { "a cart holds more than 5 boxes",
      "(statement (holds (some cart) (rel > 5)))",
      "A cart holds more than 5 boxes." },
    { "every cart holds 4 boxes",
      "(statement (holds (every cart) 4))",
      "Every cart holds four boxes." },
    // a count with no number: at least one, or none
    { "the cart holds a box",
      "(statement (holds (the cart) (rel >= 1)))",
      "The cart holds boxes." },
    { "the cart holds some boxes",
      "(statement (holds (the cart) (rel >= 1)))", NULL },
    { "the cart holds no boxes",
      "(statement (not (holds (the cart) (rel >= 1))))",
      "The cart does not hold boxes." },
    { "the cart does not hold any boxes",
      "(statement (not (holds (the cart) (rel >= 1))))", NULL },
    // a word by the sentence that defines it, each way round
    { "the cart is full",
      "(statement (holds (the cart) 9))",
      "The cart is full." },
    { "the cart holds 9 boxes", "(statement (holds (the cart) 9))", NULL },
    { "the cart is not full",
      "(statement (not (holds (the cart) 9)))",
      "The cart is not full." },
    { "the cart is non-full", "(statement (not (holds (the cart) 9)))", NULL },
    // what is a thing's, however it is said to be its
    { "the weight of the cart is 5",
      "(statement (weight (the cart) 5))",
      "The weight of the cart is 5." },
    { "the cart's weight is 5", "(statement (weight (the cart) 5))", NULL },
    { "its weight is 5", "(statement (weight (the cart) 5))", NULL },
    { "the cart weighs 5", "(statement (weight (the cart) 5))", NULL },
    { "the weight of the cart is equal to 5",
      "(statement (weight (the cart) 5))", NULL },
    { "the cart's weight is the number 5",
      "(statement (weight (the cart) 5))", NULL },
    // a passive that says by whom, as what they do
    { "the driver drives the cart",
      "(statement (drives (the driver) (the cart)))",
      "The driver drives the cart." },
    { "the cart is driven by the driver",
      "(statement (drives (the driver) (the cart)))", NULL },
    // none, not every one, and what is said first over what is said after it
    { "nobody drives the cart",
      "(statement (not (drives (some driver) (the cart))))",
      "No driver drives the cart." },
    { "no driver drives the cart",
      "(statement (not (drives (some driver) (the cart))))", NULL },
    { "the cart is driven by nobody",
      "(statement (not (drives (some driver) (the cart))))", NULL },
    { "nobody drove the cart",
      "(statement (not (past (drives (some driver) (the cart)))))",
      "No driver drove the cart." },
    { "not every cart is parked",
      "(statement (not (parked (every cart))))",
      "Not every cart is parked." },
    { "some carts are not parked",
      "(statement (not (parked (every cart))))", NULL },
    { "a cart is not parked",
      "(statement (not (parked (every cart))))", NULL },
    { "no cart is parked",
      "(statement (not (parked (some cart))))", "No cart is parked." },
    { "every cart is not parked",
      "(statement (not (parked (some cart))))", NULL },
    { "the carts are not parked",
      "(statement (not (parked (some cart))))", NULL },
    { "carts are not parked",
      "(statement (not (parked (some cart))))", NULL },
    { "the carts are parked",
      "(statement (parked (every cart)))", "Every cart is parked." },
    { "not every cart must be parked",
      "(statement (not (must (parked (every cart)))))",
      "Not every cart must be parked." },
    { "the driver drives no cart",
      "(statement (not (drives (the driver) (some cart))))",
      "The driver does not drive a cart." },
    { "the driver does not drive any cart",
      "(statement (not (drives (the driver) (some cart))))", NULL },
    { "the driver does not drive every cart",
      "(statement (not (drives (the driver) (every cart))))",
      "The driver does not drive every cart." },
    { "every driver drives no cart",
      "(statement (not (drives (some driver) (some cart))))",
      "No driver drives a cart." },
    { "no driver drives no cart",
      "(statement (drives (every driver) (some cart)))",
      "Every driver drives a cart." },
    // a that-clause's fact is its own, whatever is said of its thing
    { "every cart that a driver drives is not parked",
      "(statement (not (parked (some cart (that (drives (some driver) "
      "(the cart)))))))",
      "No cart that a driver drives is parked." },
    { "some carts that are full are not parked",
      "(statement (not (parked (every cart (that (holds (the cart) 9))))))",
      "Not every full cart is parked." },
    // several under "not", and at another time
    { "every cart did not weigh 5 or 6",
      "(statement (not (past (or (weight (some cart) 5) "
      "(weight (some cart) 6)))))",
      "The weight of no cart was 5 or 6." },
    // the same of a word defined by what is not so
    { "every cart is empty",
      "(statement (not (holds (some cart) (rel >= 1))))",
      "No cart holds boxes." },
    { "every cart holds no boxes",
      "(statement (not (holds (some cart) (rel >= 1))))", NULL },
    { "some carts are empty",
      "(statement (not (holds (every cart) (rel >= 1))))",
      "Not every cart holds boxes." },
    { "no cart is empty",
      "(statement (holds (every cart) (rel >= 1)))",
      "Every cart holds boxes." },
    { "a cart is not empty",
      "(statement (holds (some cart) (rel >= 1)))", "A cart holds boxes." },
    // another time, how often, and what may be; now and still say no more
    { "the cart was full",
      "(statement (past (holds (the cart) 9)))",
      "The cart was full." },
    { "the driver has driven the cart",
      "(statement (perfect (drives (the driver) (the cart))))",
      "The driver has driven the cart." },
    { "the driver never drives the cart",
      "(statement (never (drives (the driver) (the cart))))",
      "The driver never drives the cart." },
    { "the gate is still open", "(statement (open))", "The gate is open." },
    { "the gate is open now", "(statement (open))", NULL },
    // several, each a fact of its own
    { "the cart is full, and the gate is open",
      "(statement (and (holds (the cart) 9) (open)))",
      "The cart is full; the gate is open." },
    { "if the gate is open, the cart is parked",
      "(statement (when (open) (parked (the cart))))",
      "When the gate is open, the cart is parked." }
};

static const struct dj_tests_desc_meant dj_internal_tests_desc_asks[] =
{
    // whether
    { "is the gate open?", "(question (open))", "Is the gate open?" },
    { "does the cart hold 9 boxes?",
      "(question (holds (the cart) 9))",
      "Is the cart full?" },
    { "is a cart full?", "(question (holds (some cart) 9))",
      "Is a cart full?" },
    { "is the gate not open?", "(question (not (open)))",
      "Is the gate not open?" },
    // of every one, of none, and of not every one
    { "are the carts full?", "(question (holds (every cart) 9))",
      "Is every cart full?" },
    { "is no cart full?", "(question (not (holds (some cart) 9)))",
      "Is no cart full?" },
    { "isn't every cart full?", "(question (not (holds (every cart) 9)))",
      "Is not every cart full?" },
    { "is the weight of the cart more than 3 plus 4?",
      "(question (weight (the cart) (rel > (calc (+ 3 4)))))",
      "Is the weight of the cart greater than 3 plus 4?" },
    { "is the cart's weight 5 or 6?",
      "(question (or (weight (the cart) 5) (weight (the cart) 6)))",
      "Is the weight of the cart 5 or 6?" },
    // what fills a place
    { "how many boxes does the cart hold?",
      "(question (holds (the cart) (what boxes)))",
      "How many boxes does the cart hold?" },
    { "how many boxes are in the cart?",
      "(question (holds (the cart) (what boxes)))", NULL },
    { "who drives the cart?",
      "(question (drives (what driver) (the cart)))",
      "Which driver drives the cart?" },
    { "which driver drives the cart?",
      "(question (drives (what driver) (the cart)))", NULL },
    { "what does the driver drive?",
      "(question (drives (the driver) (what cart)))",
      "Which cart does the driver drive?" },
    { "which cart does the driver drive?",
      "(question (drives (the driver) (what cart)))", NULL },
    { "what is the weight of the cart?",
      "(question (weight (the cart) (what number)))",
      "What is the weight of the cart?" },
    { "what is the cart's weight?",
      "(question (weight (the cart) (what number)))", NULL },
    { "what weight is the cart?",
      "(question (weight (the cart) (what number)))", NULL },
    { "tell me the weight of the cart",
      "(question (weight (the cart) (what number)))", NULL },
    { "show me its weight",
      "(question (weight (the cart) (what number)))", NULL },
    // asked politely, or under a verb of telling
    { "can you tell me how many boxes the cart holds?",
      "(question (holds (the cart) (what boxes)))",
      "How many boxes does the cart hold?" }
};

static const struct dj_tests_desc_meant dj_internal_tests_desc_tells[] =
{
    { "drive the cart", "(command (drive (you driver) (the cart)))",
      "Drive the cart." },
    { "please drive the cart",
      "(command (drive (you driver) (the cart)))", NULL },
    { "could you drive the cart?",
      "(command (drive (you driver) (the cart)))", NULL },
    { "drive cart",
      "(command (drive (you driver) (the cart)))", NULL },
    { "drive a cart", "(command (drive (you driver) (some cart)))",
      "Drive a cart." },
    { "open the gate", "(command (unlock))", "Open the gate." },
    // how many times, for what is not done once
    { "drive the cart twice",
      "(command (times 2 (drive (you driver) (the cart))))",
      "Drive the cart twice." },
    { "drive the cart 3 times",
      "(command (times 3 (drive (you driver) (the cart))))",
      "Drive the cart three times." },
    { "drive the cart once",
      "(command (drive (you driver) (the cart)))", "Drive the cart." },
    { "open the gate once", "(command (unlock))", "Open the gate." },
    // several, one with a condition, and one not to do
    { "park the cart and open the gate",
      "(command (and (park (you driver) (the cart)) (unlock)))",
      "Park the cart and open the gate." },
    { "park the cart and tell me whether gate is open",
      "(command (and (park (you driver) (the cart)) (question (open))))",
      "Park the cart and tell me whether the gate is open." },
    { "if the gate is open, park the cart",
      "(command (if (open) (park (you driver) (the cart))))",
      "If the gate is open, park the cart." },
    { "do not open the gate", "(command (not (unlock)))",
      "Do not open the gate." }
};

// the shape of DS101 A: which of a kind, what must, may, must not or cannot
// be, and when
static const struct dj_tests_desc_meant dj_internal_tests_desc_rules[] =
{
    { "each cart must hold at least 2 boxes",
      "(rule (each cart) must (holds (the cart) (rel >= 2)))",
      "Each cart must hold at least 2 boxes." },
    { "a cart must hold at least 2 boxes",
      "(rule (each cart) must (holds (the cart) (rel >= 2)))", NULL },
    { "every cart must hold at least 2 boxes",
      "(rule (each cart) must (holds (the cart) (rel >= 2)))", NULL },
    { "no cart may hold more than 5 boxes",
      "(rule (each cart) cannot (holds (the cart) (rel > 5)))",
      "No cart may hold more than 5 boxes." },
    { "a cart may not hold more than 5 boxes",
      "(rule (each cart) cannot (holds (the cart) (rel > 5)))", NULL },
    { "a cart cannot hold more than 5 boxes",
      "(rule (each cart) cannot (holds (the cart) (rel > 5)))", NULL },
    { "a cart may hold at most 5 boxes",
      "(rule (each cart) cannot (holds (the cart) (rel > 5)))", NULL },
    { "a cart may hold fewer than 5 boxes",
      "(rule (each cart) cannot (holds (the cart) (rel >= 5)))",
      "No cart may hold at least 5 boxes." },
    { "a cart must not be full",
      "(rule (each cart) must-not (holds (the cart) 9))",
      "Each cart must not be full." },
    { "no cart must be full",
      "(rule (each cart) must-not (holds (the cart) 9))", NULL },
    { "a driver may drive a cart",
      "(rule (each driver) may (drives (the driver) (a cart)))",
      "Each driver may drive a cart." },
    { "a driver can drive a cart",
      "(rule (each driver) may (drives (the driver) (a cart)))", NULL },
    { "some drivers must park the cart",
      "(rule (some driver) must (park (the driver) (the cart)))",
      "Some drivers must park the cart." },
    // a plural alone, "the" with one, and "any" are each of them, and what
    // they do it to is one of any
    { "drivers may not drive carts",
      "(rule (each driver) cannot (drives (the driver) (a cart)))",
      "No driver may drive a cart." },
    { "the drivers may not drive any cart",
      "(rule (each driver) cannot (drives (the driver) (a cart)))", NULL },
    { "carts that hold 9 boxes must be parked",
      "(rule (each cart (that (holds (the cart) 9))) must "
      "(parked (the cart)))",
      "Each full cart must be parked." },
    { "any driver may drive the cart",
      "(rule (each driver) may (drives (the driver) (the cart)))",
      "Each driver may drive the cart." },
    { "anyone may drive the cart",
      "(rule (each driver) may (drives (the driver) (the cart)))", NULL },
    { "someone must park the cart",
      "(rule (some driver) must (park (the driver) (the cart)))",
      "Some drivers must park the cart." },
    // of what is said first, though it is done to
    { "every cart must be driven by a driver",
      "(rule (each cart) must (drives (a driver) (the cart)))",
      "Each cart must be driven by a driver." },
    { "a cart may not be driven by a driver",
      "(rule (each cart) cannot (drives (a driver) (the cart)))",
      "No cart may be driven by a driver." },
    // what must be not so must not be, and what may not be not so, must
    { "drivers must drive no carts",
      "(rule (each driver) must-not (drives (the driver) (a cart)))",
      "Each driver must not drive a cart." },
    { "a cart must be empty",
      "(rule (each cart) must-not (holds (the cart) (rel >= 1)))",
      "Each cart must not hold boxes." },
    { "a cart may hold no boxes",
      "(rule (each cart) cannot (holds (the cart) (rel >= 1)))",
      "No cart may hold boxes." },
    { "no cart may be empty",
      "(rule (each cart) must (holds (the cart) (rel >= 1)))",
      "Each cart must hold boxes." },
    { "a cart must not be empty",
      "(rule (each cart) must (holds (the cart) (rel >= 1)))", NULL },
    { "a cart may be empty",
      "(rule (each cart) may (not (holds (the cart) (rel >= 1))))",
      "Each cart may be empty." },
    // not every one may, some may not; not every one may not, some may
    { "not every cart may be driven by a driver",
      "(rule (some cart) cannot (drives (a driver) (the cart)))",
      "Some carts cannot be driven by a driver." },
    { "not every driver must not drive the cart",
      "(rule (some driver) may (drives (the driver) (the cart)))",
      "Some drivers may drive the cart." },
    // of one thing, one done to, and one that is no thing's
    { "the cart must be parked",
      "(rule (the cart) must (parked (the cart)))",
      "The cart must be parked." },
    { "the gate must be open", "(rule (the yard) must (open))",
      "The gate must be open." },
    // of what a K has, and of one value or another
    { "the weight of a cart may not be more than 8",
      "(rule (each cart) cannot (weight (the cart) (rel > 8)))",
      "The weight of no cart may be greater than 8." },
    { "the weight of a cart cannot be more than 8",
      "(rule (each cart) cannot (weight (the cart) (rel > 8)))", NULL },
    { "a cart may weigh 5 or 6",
      "(rule (each cart) may (or (weight (the cart) 5) "
      "(weight (the cart) 6)))",
      "The weight of each cart may be 5 or 6." },
    // which: that ...
    { "a cart that is full must be parked",
      "(rule (each cart (that (holds (the cart) 9))) must "
      "(parked (the cart)))",
      "Each full cart must be parked." },
    { "a cart that is not full may not be parked",
      "(rule (each cart (that (not (holds (the cart) 9)))) cannot "
      "(parked (the cart)))",
      "No cart that is not full may be parked." },
    { "no driver may drive a cart that holds more than 5 boxes",
      "(rule (each driver) cannot (drives (the driver) "
      "(a cart (that (holds (the cart) (rel > 5))))))",
      "No driver may drive a cart that holds more than 5 boxes." },
    { "each cart that a driver drives must be full",
      "(rule (each cart (that (drives (some driver) (the cart)))) must "
      "(holds (the cart) 9))",
      "Each cart that a driver drives must be full." },
    // when, unless, after what, and within how long
    { "a driver may not drive a cart unless the gate is open",
      "(rule (each driver) cannot (drives (the driver) (a cart)) "
      "(unless (open)))",
      "No driver may drive a cart unless the gate is open." },
    { "when a cart must be full, the gate must be open",
      "(rule (the yard) must (open) (when (must (holds (some cart) 9))))",
      "When a cart must be full, the gate must be open." },
    { "if the gate is open, a driver may drive a cart",
      "(rule (each driver) may (drives (the driver) (a cart)) (when (open)))",
      "When the gate is open, each driver may drive a cart." },
    { "a driver must park the cart after the driver drives the cart",
      "(rule (each driver) must (park (the driver) (the cart)) "
      "(after (drives (the driver) (the cart))))",
      "Each driver must park the cart after the driver drives the cart." },
    { "a driver must park the cart within 3 turns",
      "(rule (each driver) must (park (the driver) (the cart)) "
      "(within 3 turn))",
      "Each driver must park the cart within three turns." },
    { "every cart that holds 9 boxes must be parked within 3 turns after a "
      "driver parks it",
      "(rule (each cart (that (holds (the cart) 9))) must (parked (the cart)) "
      "(within 3 turn) (after (park (some driver) (the cart))))",
      "Each full cart must be parked within three turns after a driver parks "
      "it." },
    { "a driver must park a cart within 3 turns after the driver drives the "
      "cart",
      "(rule (each driver) must (park (the driver) (a cart)) "
      "(within 3 turn) (after (drives (the driver) (the cart))))",
      "Each driver must park a cart within three turns after the driver "
      "drives the cart." }
};

/**
 * @brief Each sentence of a table read into the form its row has, and the form
 *        said as its one sentence, which reads back to the same form.
 *
 * @param[in,out] _suite  the suite.
 * @param[in,out] _yard   the yard.
 * @param[in]     _rows   the table.
 * @param[in]     _count  how many rows.
 */
static void
d_internal_tests_desc_logic_rows(
    struct dj_test_suite*             _suite,
    struct dj_tests_desc_yard*        _yard,
    const struct dj_tests_desc_meant* _rows,
    size_t                            _count
)
{
    char                       got[512]  = { 0 };
    char                       said[256] = { 0 };
    const struct dj_desc_term* form      = NULL;
    const char*                meant     = "";

    // each sentence
    for (size_t i = 0; i < _count; ++i)
    {
        // its form, or why it has none
        (void)d_internal_tests_desc_yard_form(_yard,
                                              _rows[i].said,
                                              got,
                                              sizeof(got),
                                              &form);
        D_TEST_CHECK_TEXT(_suite,
                          _rows[i].said,
                          d_test_text_cstr(got),
                          d_test_text_cstr(_rows[i].form));
        said[0] = '\0';
        meant   = (_rows[i].meant != NULL) ? _rows[i].meant : meant;

        // the form's one sentence, the same for each way to say it
        (void)d_desc_logic_say(_yard->session,
                               _yard->logic,
                               form,
                               NULL,
                               said,
                               sizeof(said));
        D_TEST_CHECK_TEXT(_suite,
                          _rows[i].form,
                          d_test_text_cstr(said),
                          d_test_text_cstr(meant));

        // and back
        (void)d_internal_tests_desc_yard_form(_yard,
                                              said,
                                              got,
                                              sizeof(got),
                                              &form);
        D_TEST_CHECK_TEXT(_suite,
                          said,
                          d_test_text_cstr(got),
                          d_test_text_cstr(_rows[i].form));
    }

    return;
}

/*
d_tests_desc_logic_forms
  What a sentence means to a domain, one form for each way to say it.
  Tests the following:
  - facts, each way there is to say one its one form, and back
  - questions
  - commands
  - rules (DS101 A)
*/
static void
d_tests_desc_logic_forms(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_desc_yard yard = { 0 };
    const int                 open = d_internal_tests_desc_yard_open(
        &yard,
        dj_internal_tests_desc_yard);

    (void)d_test_suite_test(_suite,
                            "facts, each way there is to say one its one "
                            "form, and back");
    D_TEST_CHECK_TEXT(_suite,
                      "a yard's pack loads",
                      d_test_text_cstr(yard.why),
                      d_test_text_cstr(""));
    D_TEST_CHECK(_suite,
                 ( (open == D_DESC_OK) &&
                   (yard.logic != NULL) ));

    // no declarations: nothing to read by
    if (yard.logic == NULL)
    {
        d_desc_free(yard.session);

        return;
    }

    d_internal_tests_desc_logic_rows(
        _suite,
        &yard,
        dj_internal_tests_desc_facts,
        sizeof(dj_internal_tests_desc_facts) /
            sizeof(dj_internal_tests_desc_facts[0]));

    (void)d_test_suite_test(_suite,
                            "questions");
    d_internal_tests_desc_logic_rows(
        _suite,
        &yard,
        dj_internal_tests_desc_asks,
        sizeof(dj_internal_tests_desc_asks) /
            sizeof(dj_internal_tests_desc_asks[0]));

    (void)d_test_suite_test(_suite,
                            "commands");
    d_internal_tests_desc_logic_rows(
        _suite,
        &yard,
        dj_internal_tests_desc_tells,
        sizeof(dj_internal_tests_desc_tells) /
            sizeof(dj_internal_tests_desc_tells[0]));

    (void)d_test_suite_test(_suite,
                            "rules (DS101 A)");
    d_internal_tests_desc_logic_rows(
        _suite,
        &yard,
        dj_internal_tests_desc_rules,
        sizeof(dj_internal_tests_desc_rules) /
            sizeof(dj_internal_tests_desc_rules[0]));

    d_desc_free(yard.session);

    return;
}


//==============================================================================
// 3.  REFUSALS, AND KINDS OF A KIND
//==============================================================================

// dj_tests_desc_unmeant
//   struct: a sentence that has no form in the yard, the status it has instead,
// and why.
struct dj_tests_desc_unmeant
{
    const char* said;
    int         status;
    const char* why;
};

static const struct dj_tests_desc_unmeant dj_internal_tests_desc_unmeants[] =
{
    // a refuse line's template, and each shape's
    { "the cart holds a file", D_DESC_REFUSED, "A cart holds boxes only." },
    { "is the driver full?", D_DESC_REFUSED,
      "I say what a cart holds, who drives it, and if the gate is open." },
    { "tell me the yard", D_DESC_REFUSED,
      "I say what a cart holds, who drives it, and if the gate is open." },
    { "the driver is full", D_DESC_REFUSED,
      "Tell me what must be, or ask." },
    { "drive the gate", D_DESC_REFUSED, "Say it another way." },
    { "open the gate twice", D_DESC_REFUSED, "I take no 'twice'." },
    { "drive the cart slowly", D_DESC_REFUSED, "I take no 'slowly'." },
    // a word no lexicon has
    { "drive the zorp", D_DESC_REFUSED, "I don't know the word 'zorp'." },
    { "is the zorp open?", D_DESC_REFUSED, "I don't know the word 'zorp'." },
    // one of several refused: none is done
    { "park the cart and open the gate twice", D_DESC_REFUSED,
      "I take no 'twice'. I did none of it." },
    { "park the cart and push 5", D_DESC_REFUSED,
      "Push 5. That is not the yard's." },
    // a condition the domain does not know, and one under which another's
    // command is
    { "if the driver is full, park the cart", D_DESC_REFUSED,
      "I say what a cart holds, who drives it, and if the gate is open." },
    { "if the gate is open, push 5", D_DESC_NOT_MINE, "" },
    // another's
    { "push 5", D_DESC_NOT_MINE, "" },
    { "push 5 and pop", D_DESC_NOT_MINE, "" },
    { "thanks", D_DESC_NOT_MINE, "" }
};

/*
d_tests_desc_logic_refused
  What a domain's sentences do not mean, and why.
  Tests the following:
  - a sentence with no form, refused as the declarations say
  - a form that no template says
*/
static void
d_tests_desc_logic_refused(
    struct dj_test_suite* _suite
)
{
    static const char* const unsaid[] =
    {
        "(statement (melts (the cart)))", "(statement (holds (the cart)))",
        "(rule (each cart) must)", "(answer 5)", "(command (open))",
        "(rule (each cart) must (melts (the cart)))", "5", NULL
    };
    struct dj_tests_desc_yard  yard     = { 0 };
    char                       got[512] = { 0 };
    const struct dj_desc_term* form     = NULL;

    (void)d_test_suite_test(_suite,
                            "a sentence with no form, refused as the "
                            "declarations say");
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_yard_open(
                     &yard,
                     dj_internal_tests_desc_yard) == D_DESC_OK);

    // no declarations: nothing to refuse by
    if (yard.logic == NULL)
    {
        d_desc_free(yard.session);

        return;
    }

    // each sentence
    for (size_t i = 0;
         i < sizeof(dj_internal_tests_desc_unmeants) /
             sizeof(dj_internal_tests_desc_unmeants[0]);
         ++i)
    {
        const struct dj_tests_desc_unmeant* row =
            &dj_internal_tests_desc_unmeants[i];

        D_TEST_CHECK(_suite,
                     d_internal_tests_desc_yard_form(&yard,
                                                     row->said,
                                                     got,
                                                     sizeof(got),
                                                     &form) == row->status);
        D_TEST_CHECK_TEXT(_suite,
                          row->said,
                          d_test_text_cstr(got),
                          d_test_text_cstr(row->why));
    }

    (void)d_test_suite_test(_suite,
                            "a form that no template says");

    // each form, or what is none
    for (size_t i = 0; unsaid[i] != NULL; ++i)
    {
        form = d_desc_term_read(yard.session,
                                unsaid[i],
                                strlen(unsaid[i]));
        got[0] = 'x';
        D_TEST_CHECK(_suite,
                     ( (form != NULL)                         &&
                       (d_desc_logic_meaning(yard.session,
                                             yard.logic,
                                             form) == NULL)   &&
                       (d_desc_logic_say(yard.session,
                                         yard.logic,
                                         form,
                                         NULL,
                                         got,
                                         sizeof(got)) == 0u)  &&
                       (got[0] == '\0') ));
    }

    d_desc_free(yard.session);

    return;
}

// what is so of a kind is so of each kind of it; a thing is narrowed by what is
// said with it; and "it" is what a condition, or a rule, is of
static const struct dj_tests_desc_meant dj_internal_tests_desc_fleets[] =
{
    // a kind of a kind, told by its own name
    { "the truck is full",
      "(statement (full (the truck)))", "The truck is full." },
    { "every vehicle must be in the yard",
      "(rule (each vehicle) must (in-yard (the vehicle)))",
      "Each vehicle must be in the yard." },
    { "every cart must be in the yard",
      "(rule (each cart) must (in-yard (the cart)))",
      "Each cart must be in the yard." },
    { "every driver must park a cart",
      "(rule (each driver) must (park (a cart) (the driver)))",
      "Each driver must park a cart." },
    { "park the truck",
      "(command (park (the truck) (you driver)))", "Park the truck." },
    // narrowed by an adjective, by where it is, by what it has, and by whose
    // it is
    { "every full truck must be in the yard",
      "(rule (each truck (that (full (the truck)))) must "
      "(in-yard (the truck)))",
      "Each full truck must be in the yard." },
    { "every truck that is full must be in the yard",
      "(rule (each truck (that (full (the truck)))) must "
      "(in-yard (the truck)))", NULL },
    { "every vehicle in the yard must be full",
      "(rule (each vehicle (that (in-yard (the vehicle)))) must "
      "(full (the vehicle)))",
      "Each vehicle that is in the yard must be full." },
    { "every cart with 9 boxes must be in the yard",
      "(rule (each cart (that (holds (the cart) 9))) must "
      "(in-yard (the cart)))",
      "Each cart that holds nine boxes must be in the yard." },
    { "no truck with more than 5 boxes may be open",
      "(rule (each truck (that (holds (the truck) (rel > 5)))) cannot "
      "(open (the truck)))",
      "No truck that holds more than 5 boxes may be open." },
    { "every cart of a driver must be in the yard",
      "(rule (each cart (that (has (the cart) (some driver)))) must "
      "(in-yard (the cart)))",
      "Each cart of a driver must be in the yard." },
    { "every cart that a driver has must be in the yard",
      "(rule (each cart (that (has (the cart) (some driver)))) must "
      "(in-yard (the cart)))", NULL },
    // by several
    { "every full truck in the yard must be open",
      "(rule (each truck (that (and (full (the truck)) "
      "(in-yard (the truck))))) must (open (the truck)))",
      "Each full truck that is in the yard must be open." },
    { "a full open cart must be in the yard",
      "(rule (each cart (that (and (full (the cart)) (open (the cart))))) "
      "must (in-yard (the cart)))",
      "Each full open cart must be in the yard." },
    // in a fact, and in what is asked
    { "the full cart is open",
      "(statement (open (the cart (that (full (the cart))))))",
      "The full cart is open." },
    { "which full cart is in the yard?",
      "(question (in-yard (what cart (that (full (the cart))))))",
      "Which full cart is in the yard?" },
    { "some full carts are not open",
      "(statement (not (open (every cart (that (full (the cart)))))))",
      "Not every full cart is open." },
    // a text, as it is said
    { "every truck must say \"go\"",
      "(rule (each truck) must (says (the truck) \"go\"))",
      "Each truck must say \"go\"." },
    { "no truck may say \"go\" or \"stop\"",
      "(rule (each truck) cannot (or (says (the truck) \"go\") "
      "(says (the truck) \"stop\")))",
      "No truck may say \"go\" or \"stop\"." },
    // what has to be must be, and a rule is so at all times
    { "every cart has to be open",
      "(rule (each cart) must (open (the cart)))",
      "Each cart must be open." },
    { "carts need to be open",
      "(rule (each cart) must (open (the cart)))", NULL },
    { "every cart must always be open",
      "(rule (each cart) must (open (the cart)))", NULL },
    { "every cart must never be open",
      "(rule (each cart) must-not (open (the cart)))",
      "Each cart must not be open." },
    { "a cart may never be open",
      "(rule (each cart) cannot (open (the cart)))",
      "No cart may be open." },
    { "no cart may ever be open",
      "(rule (each cart) cannot (open (the cart)))", NULL },
    { "does the cart have to be open?",
      "(question (must (open (the cart))))",
      "Must the cart be open?" },
    // "it" is what the rule is of, or what the condition names
    { "every cart must be open unless it is full",
      "(rule (each cart) must (open (the cart)) (unless (full (the cart))))",
      "Each cart must be open unless it is full." },
    { "unless a cart is full, the cart must be open",
      "(rule (each cart) must (open (the cart)) (unless (full (the cart))))",
      NULL },
    { "every cart must be open if it is full",
      "(rule (each cart) must (open (the cart)) (when (full (the cart))))",
      "When a cart is full, it must be open." },
    { "if a cart is full, it must be open",
      "(rule (each cart) must (open (the cart)) (when (full (the cart))))",
      NULL },
    { "whenever a cart is full, it must be open",
      "(rule (each cart) must (open (the cart)) (when (full (the cart))))",
      NULL },
    { "every cart must be open whenever it is full",
      "(rule (each cart) must (open (the cart)) (when (full (the cart))))",
      NULL },
    { "when a full cart is in the yard, it must be open",
      "(rule (each cart (that (full (the cart)))) must (open (the cart)) "
      "(when (in-yard (the cart))))",
      "When a full cart is in the yard, it must be open." },
    { "if a cart is not full, it must not be open",
      "(rule (each cart) must-not (open (the cart)) "
      "(when (not (full (the cart)))))",
      "When a cart is not full, it must not be open." },
    { "a cart may not be open if it is full",
      "(rule (each cart) cannot (open (the cart)) (when (full (the cart))))",
      "When a cart is full, it cannot be open." },
    { "if a driver has a cart, the driver must park the cart",
      "(rule (each driver) must (park (the cart) (the driver)) "
      "(when (has (some cart) (the driver))))",
      "When a driver has a cart, the driver must park the cart." },
    { "if a cart is full, a driver must park it",
      "(rule (each driver) must (park (the cart) (the driver)) "
      "(when (full (some cart))))",
      "When a cart is full, each driver must park the cart." },
    { "if a cart is full, it is open",
      "(statement (when (full (some cart)) (open (the cart))))",
      "When a cart is full, the cart is open." },
    { "every time a cart is full, it is open",
      "(statement (when (full (some cart)) (open (the cart))))",
      NULL },
    { "every cart must be open unless a truck is full",
      "(rule (each cart) must (open (the cart)) (unless (full (some truck))))",
      "Each cart must be open unless a truck is full." }
};

// several things said of one, or of each
static const struct dj_tests_desc_meant dj_internal_tests_desc_severals[] =
{
    { "is the cart open and full?",
      "(question (and (open (the cart)) (full (the cart))))",
      "Is the cart open and full?" },
    { "is the cart not full or open?",
      "(question (not (or (full (the cart)) (open (the cart)))))",
      "Is the cart not full or open?" },
    { "the cart is open and full",
      "(statement (and (open (the cart)) (full (the cart))))",
      "The cart is open and full." },
    { "every cart must be full or open",
      "(rule (each cart) must (or (full (the cart)) (open (the cart))))",
      "Each cart must be full or open." },
    { "no cart may be open or full",
      "(rule (each cart) cannot (or (open (the cart)) (full (the cart))))",
      "No cart may be open or full." },
    { "a cart may not be open and full",
      "(rule (each cart) cannot (and (open (the cart)) (full (the cart))))",
      "No cart may be open and full." },
    { "a cart must not be open or full",
      "(rule (each cart) must-not (or (open (the cart)) (full (the cart))))",
      "Each cart must be neither open nor full." },
    // so many of a thing, the thing said once
    { "every cart must hold 3 boxes or 4 boxes",
      "(rule (each cart) must (or (holds (the cart) 3) (holds (the cart) 4)))",
      "Each cart must hold three boxes or four boxes." },
    { "every cart must hold 3 or 4 boxes",
      "(rule (each cart) must (or (holds (the cart) 3) (holds (the cart) 4)))",
      NULL },
    { "does the cart hold 3 or 4 boxes?",
      "(question (or (holds (the cart) 3) (holds (the cart) 4)))",
      "Does the cart hold three boxes or four boxes?" }
};

static const struct dj_tests_desc_unmeant dj_internal_tests_desc_strays[] =
{
    // what no line says of the kind, though it does of another
    { "every driver must be full", D_DESC_REFUSED,
      "Tell me what must be, or ask." },
    { "the yard must be open", D_DESC_REFUSED,
      "Tell me what must be, or ask." },
    { "every truck must say 5", D_DESC_REFUSED,
      "Tell me what must be, or ask." },
    // every cart full, or every cart open, is not "every cart is full or open"
    { "is every cart full or open?", D_DESC_REFUSED, "Say it another way." },
    // what need not be may be or not
    { "a cart does not have to be open", D_DESC_REFUSED,
      "Tell me what must be, or ask." },
    // two rules, which are said each alone
    { "carts and trucks must be open", D_DESC_REFUSED,
      "Tell me what must be, or ask." },
    { "every cart must be open, and it must be full", D_DESC_REFUSED,
      "Tell me what must be, or ask." }
};

/*
d_tests_desc_logic_kinds
  A domain with a kind of a kind, and with texts.
  Tests the following:
  - a kind of a kind, a thing narrowed, a text, and "it"
  - several things said of one
  - what is said of no such kind, or of two in one rule
*/
static void
d_tests_desc_logic_kinds(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_desc_yard  fleet    = { 0 };
    char                       got[512] = { 0 };
    const struct dj_desc_term* form     = NULL;
    const int                  open     = d_internal_tests_desc_yard_open(
        &fleet,
        dj_internal_tests_desc_fleet);

    (void)d_test_suite_test(_suite,
                            "a kind of a kind, a thing narrowed, a text, and "
                            "\"it\"");
    D_TEST_CHECK_MSG(_suite,
                     "a fleet's pack loads, and its declarations hold",
                     ( (open == D_DESC_OK) &&
                       (d_desc_logic_check(fleet.session,
                                           fleet.logic,
                                           fleet.why,
                                           sizeof(fleet.why)) == D_DESC_OK) ),
                     fleet.why);

    // no declarations: nothing to read by
    if (fleet.logic == NULL)
    {
        d_desc_free(fleet.session);

        return;
    }

    d_internal_tests_desc_logic_rows(
        _suite,
        &fleet,
        dj_internal_tests_desc_fleets,
        sizeof(dj_internal_tests_desc_fleets) /
            sizeof(dj_internal_tests_desc_fleets[0]));

    (void)d_test_suite_test(_suite,
                            "several things said of one");
    d_internal_tests_desc_logic_rows(
        _suite,
        &fleet,
        dj_internal_tests_desc_severals,
        sizeof(dj_internal_tests_desc_severals) /
            sizeof(dj_internal_tests_desc_severals[0]));

    (void)d_test_suite_test(_suite,
                            "what is said of no such kind, or of two in one "
                            "rule");

    // each sentence
    for (size_t i = 0;
         i < sizeof(dj_internal_tests_desc_strays) /
             sizeof(dj_internal_tests_desc_strays[0]);
         ++i)
    {
        const struct dj_tests_desc_unmeant* row =
            &dj_internal_tests_desc_strays[i];

        D_TEST_CHECK(_suite,
                     d_internal_tests_desc_yard_form(&fleet,
                                                     row->said,
                                                     got,
                                                     sizeof(got),
                                                     &form) == row->status);
        D_TEST_CHECK_TEXT(_suite,
                          row->said,
                          d_test_text_cstr(got),
                          d_test_text_cstr(row->why));
    }

    d_desc_free(fleet.session);

    return;
}

/*
d_tests_desc_logic_nothing
  Each function with a part of what it takes left out.
  Tests the following:
  - functions given nothing
*/
static void
d_tests_desc_logic_nothing(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_desc_yard  yard  = { 0 };
    struct dj_desc_reply       reply = { 0 };
    const struct dj_desc_term* form  = NULL;

    (void)d_test_suite_test(_suite,
                            "functions given nothing");
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_yard_open(
                     &yard,
                     dj_internal_tests_desc_yard) == D_DESC_OK);

    // no declarations: nothing to call them with
    if (yard.logic == NULL)
    {
        d_desc_free(yard.session);

        return;
    }

    const struct dj_desc_term* five = d_desc_term_read(yard.session,
                                                       "5",
                                                       1u);

    D_TEST_CHECK(_suite,
                 d_desc_pack_logic(NULL) == NULL);
    D_TEST_CHECK(_suite,
                 ( (d_desc_logic_form(NULL,
                                      yard.logic,
                                      five,
                                      &form,
                                      NULL) == D_DESC_BAD_ARGUMENT)  &&
                   (d_desc_logic_form(yard.session,
                                      NULL,
                                      five,
                                      &form,
                                      NULL) == D_DESC_BAD_ARGUMENT)  &&
                   (d_desc_logic_form(yard.session,
                                      yard.logic,
                                      NULL,
                                      &form,
                                      NULL) == D_DESC_BAD_ARGUMENT)  &&
                   (d_desc_logic_form(yard.session,
                                      yard.logic,
                                      five,
                                      NULL,
                                      NULL) == D_DESC_BAD_ARGUMENT) ));
    D_TEST_CHECK(_suite,
                 ( (d_desc_logic_meaning(NULL,
                                         yard.logic,
                                         five) == NULL)  &&
                   (d_desc_logic_meaning(yard.session,
                                         NULL,
                                         five) == NULL)  &&
                   (d_desc_logic_meaning(yard.session,
                                         yard.logic,
                                         NULL) == NULL)  &&
                   (d_desc_logic_say(yard.session,
                                     yard.logic,
                                     NULL,
                                     NULL,
                                     NULL,
                                     0u) == 0u) ));
    D_TEST_CHECK(_suite,
                 ( (d_desc_logic_answer(NULL,
                                        yard.logic,
                                        five,
                                        1) == NULL)                 &&
                   (d_desc_logic_answer(yard.session,
                                        yard.logic,
                                        NULL,
                                        1) == NULL)                 &&
                   (d_desc_answer(NULL,
                                  five,
                                  1) == NULL)                       &&
                   (d_desc_answer(yard.session,
                                  NULL,
                                  1) == NULL)                       &&
                   (d_desc_answer(yard.session,
                                  five,
                                  1) == NULL)                       &&
                   (d_desc_logic_check(NULL,
                                       yard.logic,
                                       NULL,
                                       0u) == D_DESC_BAD_ARGUMENT)  &&
                   (d_desc_logic_check(yard.session,
                                       NULL,
                                       NULL,
                                       0u) == D_DESC_BAD_ARGUMENT)  &&
                   (d_desc_logic_more(yard.session,
                                      NULL,
                                      "twice",
                                      0u,
                                      &reply) == D_DESC_REFUSED)    &&
                   (reply.why[0] == '\0') ));
    D_TEST_CHECK(_suite,
                 ( (d_desc_set_meant(NULL,
                                     1u) == D_DESC_BAD_ARGUMENT)  &&
                   (d_desc_set_meant(yard.session,
                                     2u) == D_DESC_BAD_ARGUMENT)  &&
                   (d_desc_meant(NULL) == 0u) ));

    d_desc_free(yard.session);

    return;
}


//==============================================================================
// 4.  A RECEIVER OF FORMS
//==============================================================================

// dj_tests_desc_keeper
//   struct: a yard's keeper, a receiver: what it was given last, and whether
// its gate is open.
struct dj_tests_desc_keeper
{
    struct dj_desc_logic* logic;      // the yard's
    char                  got[256];   // the form, or the meaning, written
    int                   done;       // how many it has done
    int                   open;       // 1 while the gate is
};

/**
 * @brief The keeper's operation: it takes whatever it is given, opens its gate
 *        when told, and answers whether it is open.
 *
 * @param[in,out] _context  the keeper.
 * @param[in,out] _session  the session.
 * @param[in]     _form     the form, or the meaning where it has no logic.
 * @param[in]     _dry      1 when only asked.
 * @param[out]    _reply    the answer.
 * @return D_DESC_OK.
 */
static int
d_internal_tests_desc_keeper_take(
    void*                      _context,
    struct dj_desc*            _session,
    const struct dj_desc_term* _form,
    int                        _dry,
    struct dj_desc_reply*      _reply
)
{
    struct dj_tests_desc_keeper* keeper =
        (struct dj_tests_desc_keeper*)_context;
    const struct dj_desc_term*   what   = d_desc_term_item(_form,
                                                           1);

    // only asked
    if (_dry)
    {
        return D_DESC_OK;
    }

    (void)d_desc_term_write(_session,
                            _form,
                            keeper->got,
                            sizeof(keeper->got));
    ++keeper->done;
    keeper->open |= d_desc_term_is(_session,
                                   what,
                                   "unlock");

    // whether the gate is open
    if ( (keeper->logic != NULL) &&
         (d_desc_term_is(_session,
                         _form,
                         "question")) )
    {
        _reply->say[0] = d_desc_logic_answer(_session,
                                             keeper->logic,
                                             what,
                                             keeper->open);
        _reply->count  = (_reply->say[0] != NULL) ? 1u : 0u;
    }

    return D_DESC_OK;
}

// dj_tests_desc_lines
//   struct: the lines a session put.
struct dj_tests_desc_lines
{
    char   text[512];
    size_t size;
};

/**
 * @brief Keeps each line a session puts, a newline after it.
 *
 * @param[in,out] _context  the lines.
 * @param[in]     _text     the line.
 * @param[in]     _size     its size in bytes.
 * @return 0, or 1 where there is no room.
 */
static int
d_internal_tests_desc_lines_put(
    void*       _context,
    const char* _text,
    size_t      _size
)
{
    struct dj_tests_desc_lines* lines = (struct dj_tests_desc_lines*)_context;

    // no room for it
    if (lines->size + _size + 2u > sizeof(lines->text))
    {
        return 1;
    }

    memcpy(lines->text + lines->size,
           _text,
           _size);
    lines->size                += _size;
    lines->text[lines->size++]  = '\n';
    lines->text[lines->size]    = '\0';

    return 0;
}

/**
 * @brief What a session puts for a text said to a receiver.
 *
 * @param[in,out] _session   the session.
 * @param[in]     _receiver  the receiver.
 * @param[in]     _text      the text.
 * @param[out]    _lines     the lines.
 * @return the lines' text.
 */
static const char*
d_internal_tests_desc_lines_of(
    struct dj_desc*                _session,
    const struct dj_desc_receiver* _receiver,
    const char*                    _text,
    struct dj_tests_desc_lines*    _lines
)
{
    _lines->size    = 0u;
    _lines->text[0] = '\0';
    (void)d_desc_converse(_session,
                          _text,
                          strlen(_text),
                          _receiver,
                          NULL,
                          d_internal_tests_desc_lines_put,
                          _lines);

    return _lines->text;
}

/*
d_tests_desc_logic_receiver
  A receiver given logic forms.
  Tests the following:
  - a receiver given one form for each way to say a thing
  - its declarations refusing for it
  - a sentence said back as what it was taken to mean
  - one with no logic, given meanings
*/
static void
d_tests_desc_logic_receiver(
    struct dj_test_suite* _suite
)
{
    static const char* const    ways[] =
    {
        "is the gate open?", "is the gate still open?", "is the gate open now?",
        "tell me whether the gate is open",
        "can you tell me whether the gate is open?", NULL
    };
    struct dj_tests_desc_yard   yard   = { 0 };
    struct dj_tests_desc_keeper keeper = { NULL, { 0 }, 0, 0 };
    struct dj_tests_desc_lines  lines  = { { 0 }, 0u };
    struct dj_desc_receiver     taker  = D_DESC_RECEIVER_INIT(
        "yard",
        &keeper,
        d_internal_tests_desc_keeper_take,
        "test.yard");

    (void)d_test_suite_test(_suite,
                            "a receiver given one form for each way to say a "
                            "thing");
    D_TEST_CHECK(_suite,
                 ( (d_internal_tests_desc_yard_open(
                        &yard,
                        dj_internal_tests_desc_yard) == D_DESC_OK) &&
                   (taker.logic == NULL) ));
    taker.logic  = yard.logic;
    keeper.logic = yard.logic;

    // each way asks one thing, and is answered as one
    for (size_t i = 0; ways[i] != NULL; ++i)
    {
        D_TEST_CHECK_TEXT(_suite,
                          ways[i],
                          d_test_text_cstr(d_internal_tests_desc_lines_of(
                              yard.session,
                              &taker,
                              ways[i],
                              &lines)),
                          d_test_text_cstr("No, the gate is not open.\n"));
        D_TEST_CHECK_TEXT(_suite,
                          ways[i],
                          d_test_text_cstr(keeper.got),
                          d_test_text_cstr("(question (open))"));
    }

    (void)d_internal_tests_desc_lines_of(yard.session,
                                         &taker,
                                         "open the gate. is the gate open?",
                                         &lines);
    D_TEST_CHECK_TEXT(_suite,
                      "opened, it is",
                      d_test_text_cstr(lines.text),
                      d_test_text_cstr("Yes, the gate is open.\n"));

    (void)d_test_suite_test(_suite,
                            "its declarations refusing for it");
    keeper.done = 0;
    D_TEST_CHECK_TEXT(_suite,
                      "refused, the receiver not told",
                      d_test_text_cstr(d_internal_tests_desc_lines_of(
                          yard.session,
                          &taker,
                          "open the gate twice",
                          &lines)),
                      d_test_text_cstr("I take no 'twice'.\n"));
    D_TEST_CHECK(_suite,
                 keeper.done == 0);

    (void)d_test_suite_test(_suite,
                            "a sentence said back as what it was taken to "
                            "mean");
    D_TEST_CHECK(_suite,
                 ( (d_desc_meant(yard.session) == 0u)   &&
                   (d_desc_set_meant(yard.session,
                                     1u) == D_DESC_OK)  &&
                   (d_desc_meant(yard.session) == 1u) ));
    D_TEST_CHECK_TEXT(_suite,
                      "said otherwise",
                      d_test_text_cstr(d_internal_tests_desc_lines_of(
                          yard.session,
                          &taker,
                          "is the gate still open?",
                          &lines)),
                      d_test_text_cstr(
                          "(I read that as: Is the gate open?)\n"
                          "Yes, the gate is open.\n"));
    D_TEST_CHECK_TEXT(_suite,
                      "said as its one sentence",
                      d_test_text_cstr(d_internal_tests_desc_lines_of(
                          yard.session,
                          &taker,
                          "is the gate open?",
                          &lines)),
                      d_test_text_cstr("Yes, the gate is open.\n"));

    (void)d_test_suite_test(_suite,
                            "one with no logic, given meanings");
    taker.logic  = NULL;
    keeper.logic = NULL;
    (void)d_internal_tests_desc_lines_of(yard.session,
                                         &taker,
                                         "is the gate open?",
                                         &lines);
    D_TEST_CHECK_TEXT(_suite,
                      "the meaning, as it is said",
                      d_test_text_cstr(keeper.got),
                      d_test_text_cstr(
                          "(question (clause be (subj (np gate (det the))) "
                          "(comp (adj open))))"));

    d_desc_free(yard.session);

    return;
}


//==============================================================================
// 5.  WHAT A RECEIVER NEEDS
//==============================================================================

// dj_tests_desc_stand
//   struct: what is asked of a number, the number, and how it stands: 1 or 0,
// or below 0 where what is asked has no exact value.
struct dj_tests_desc_stand
{
    const char* asked;
    const char* number;
    int         stands;
};

static const struct dj_tests_desc_stand dj_internal_tests_desc_stands[] =
{
    { "5", "5", 1 },
    { "5", "6", 0 },
    { "5.0", "5", 1 },
    { "-5", "5", 0 },
    { "(calc (+ 2 3))", "5", 1 },
    { "(rel < 5)", "4.99", 1 },
    { "(rel < 5)", "5", 0 },
    { "(rel < -5)", "-6", 1 },
    { "(rel <= 5)", "5", 1 },
    { "(rel <= 5)", "50", 0 },
    { "(rel >= 0.5)", "0.50", 1 },
    { "(rel >= 1)", "0", 0 },
    { "(rel > 999999999999999999)", "0.1", 0 },
    { "(rel > 0.1)", "999999999999999999", 1 },
    { "(rel > (calc (* 2 3)))", "7", 1 },
    { "(rel between 1 9)", "9", 1 },
    { "(rel between 9 1)", "1", 1 },
    { "(rel between 1 9)", "10", 0 },
    { "(some number)", "0", 1 },
    // what has no exact value, or is no number
    { "(calc (/ 1 3))", "0", -1 },
    { "(rel > (calc (/ 1 0)))", "0", -1 },
    { "(rel beyond 5)", "5", -1 },
    { "(the cart)", "5", -1 }
};

/*
d_tests_desc_logic_helpers
  What a receiver of forms needs besides.
  Tests the following:
  - the reply to a question of whether, as it truly is
  - how a number stands to what is asked
  - a word an action does not take
*/
static void
d_tests_desc_logic_helpers(
    struct dj_test_suite* _suite
)
{
    static const char* const   asked[] =
    {
        "(open)", "Yes, the gate is open.", "No, the gate is not open.",
        "(not (open))", "Yes, the gate is not open.", "No, the gate is open.",
        "(holds (the cart) 9)", "Yes, the cart is full.",
        "No, the cart is not full.",
        "(parked (every cart))", "Yes, every cart is parked.",
        "No, not every cart is parked.",
        "(parked (some cart))", "Yes, a cart is parked.",
        "No, no cart is parked.", NULL
    };
    struct dj_tests_desc_yard  yard     = { 0 };
    struct dj_desc_reply       reply    = { 0 };
    const struct dj_desc_term* about    = NULL;
    char                       got[256] = { 0 };

    (void)d_test_suite_test(_suite,
                            "the reply to a question of whether, as it truly "
                            "is");
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_yard_open(
                     &yard,
                     dj_internal_tests_desc_yard) == D_DESC_OK);

    // no declarations: nothing to answer with
    if (yard.logic == NULL)
    {
        d_desc_free(yard.session);

        return;
    }

    // each fact asked, so and not so
    for (size_t i = 0; asked[i] != NULL; i += 3u)
    {
        const struct dj_desc_term* fact = d_desc_term_read(yard.session,
                                                           asked[i],
                                                           strlen(asked[i]));

        // so, then not so
        for (int holds = 1; holds >= 0; --holds)
        {
            const char*                want  = asked[i + (holds ? 1u : 2u)];
            const struct dj_desc_term* said  = d_desc_logic_answer(
                yard.session,
                yard.logic,
                fact,
                holds);

            got[0] = '\0';

            // written, where something says it
            if (said != NULL)
            {
                (void)d_desc_say(yard.session,
                                 said,
                                 NULL,
                                 got,
                                 sizeof(got));
            }

            D_TEST_CHECK_TEXT(_suite,
                              asked[i],
                              d_test_text_cstr(got),
                              d_test_text_cstr(want));
        }
    }

    D_TEST_CHECK(_suite,
                 d_desc_logic_answer(yard.session,
                                     yard.logic,
                                     d_desc_term_read(yard.session,
                                                      "(melts (the cart))",
                                                      18u),
                                     1) == NULL);

    (void)d_test_suite_test(_suite,
                            "how a number stands to what is asked");

    // each number, by what is asked of it
    for (size_t i = 0;
         i < sizeof(dj_internal_tests_desc_stands) /
             sizeof(dj_internal_tests_desc_stands[0]);
         ++i)
    {
        const struct dj_tests_desc_stand* row =
            &dj_internal_tests_desc_stands[i];
        const struct dj_desc_term*        what = d_desc_term_read(
            yard.session,
            row->asked,
            strlen(row->asked));
        const struct dj_desc_term*        n    = d_desc_term_read(
            yard.session,
            row->number,
            strlen(row->number));
        const int                         got_it = d_desc_logic_stands(
            yard.session,
            what,
            &n->number,
            &about);

        D_TEST_CHECK_MSG(_suite,
                         row->asked,
                         ( (row->stands < 0) ? ( (got_it < 0) &&
                                                 (about != NULL) )
                                             : ( (got_it == row->stands) &&
                                                 (about == NULL) ) ),
                         row->number);
    }

    (void)d_test_suite_test(_suite,
                            "a word an action does not take");
    D_TEST_CHECK(_suite,
                 d_desc_logic_more(yard.session,
                                   yard.logic,
                                   "twice",
                                   D_DESC_CATEGORY_ADV,
                                   &reply) == D_DESC_REFUSED);
    D_TEST_CHECK_TEXT(_suite,
                      "in the domain's words",
                      d_test_text_cstr(reply.why),
                      d_test_text_cstr("I take no 'twice'."));

    d_desc_free(yard.session);

    return;
}


//==============================================================================
// 6.  DECLARATIONS
//==============================================================================

// D_TESTS_DESC_DECLARES_*
//   constants: when declarations that do not read are found out.

// D_TESTS_DESC_DECLARES_LOAD
//   constant: as their pack is loaded, by its spec or by a line.
#define D_TESTS_DESC_DECLARES_LOAD   0

// D_TESTS_DESC_DECLARES_CHECK
//   constant: when they are checked; a session leaves out what it cannot read.
#define D_TESTS_DESC_DECLARES_CHECK  1

// D_TESTS_DESC_DECLARES_NEVER
//   constant: not at all.
#define D_TESTS_DESC_DECLARES_NEVER  2

// dj_tests_desc_declared
//   struct: declarations that do not read, after a yard's kinds; whether their
// pack is loaded as the program's own, not held to its spec, whose readers take
// a while to make; when that is found out; and a part of why.
struct dj_tests_desc_declared
{
    const char* text;
    int         own;
    int         when;
    const char* why;
};

static const struct dj_tests_desc_declared dj_internal_tests_desc_declareds[] =
{
    // a line that is none
    { "kind cart thing : a cart\n", 1, D_TESTS_DESC_DECLARES_LOAD,
      "a second kind cart" },
    { "kind lorry beast : a cart\n", 0, D_TESTS_DESC_DECLARES_LOAD, "line" },
    { "kind lorry beast : a cart\n", 1, D_TESTS_DESC_DECLARES_LOAD,
      "its class own, thing, number, whole, word, text or any, not 'beast'" },
    // of a kind that is declared above, both things
    { "kind lorry thing of beast : a cart\n", 1, D_TESTS_DESC_DECLARES_LOAD,
      "beast" },
    { "kind lorry thing of boxes : a cart\n", 1, D_TESTS_DESC_DECLARES_LOAD,
      "boxes" },
    { "kind lorry whole of cart : 4\n", 1, D_TESTS_DESC_DECLARES_LOAD,
      "" },
    { "kind lorry thing of cart : a turn\n", 0, D_TESTS_DESC_DECLARES_NEVER,
      "" },
    { "kind lorry thing\n", 1, D_TESTS_DESC_DECLARES_LOAD,
      "a kind is \"kind NAME CLASS : PHRASE\"" },
    { "kind\n", 1, D_TESTS_DESC_DECLARES_LOAD, "a kind is" },
    { "fact lorry\n", 1, D_TESTS_DESC_DECLARES_LOAD, "a line begins kind" },
    { "fact lorry :\n", 1, D_TESTS_DESC_DECLARES_LOAD, "a line begins kind" },
    { "fact lorry the gate is open\n", 1, D_TESTS_DESC_DECLARES_LOAD,
      "a line begins kind" },
    { "facts lorry : the gate is open\n", 1, D_TESTS_DESC_DECLARES_LOAD,
      "a line begins kind, fact, do, define or refuse" },
    { "define the gate is open\n", 1, D_TESTS_DESC_DECLARES_LOAD,
      "a define line is \"define TEMPLATE = SENTENCE\"" },
    { "refuse melts : drive <cart>\n", 1, D_TESTS_DESC_DECLARES_LOAD,
      "its pack has no message melts" },
    { "refuse how rule\nrefuse how rule\n", 1, D_TESTS_DESC_DECLARES_LOAD,
      "once each: 'rule'" },
    { "fact lorry : <cart> is full\ndo lorry : drive <cart>\n", 1,
      D_TESTS_DESC_DECLARES_LOAD, "lorry names both a fact and an action" },
    { "fact lorry : <lorry> is full\n", 1, D_TESTS_DESC_DECLARES_LOAD,
      "has a slot of no kind declared" },
    // a template that is no sentence, or says nothing declared, which only a
    // session's grammar and words can tell
    { "kind lorry thing : is full\n", 1, D_TESTS_DESC_DECLARES_CHECK,
      "kind lorry: 'is full' is not said as things are" },
    { "kind lorry thing : a zorp\n", 1, D_TESTS_DESC_DECLARES_CHECK,
      "kind lorry: 'a zorp' is not said as things are, in words a lexicon "
      "has" },
    { "fact lorry : <cart> is in the zorp\n", 1, D_TESTS_DESC_DECLARES_CHECK,
      "no lexicon has its word 'zorp'" },
    { "fact lorry : <cart> full the\n", 1, D_TESTS_DESC_DECLARES_CHECK,
      "'a cart full the' does not read as a sentence" },
    { "fact lorry : <cart> {is full\n", 0, D_TESTS_DESC_DECLARES_LOAD,
      "line" },
    { "fact lorry : <cart> {is full\n", 1, D_TESTS_DESC_DECLARES_CHECK,
      "does not read as a sentence" },
    { "fact lorry : <cart> is full\nfact lorry : the gate is open\n", 1,
      D_TESTS_DESC_DECLARES_CHECK, "lacks a slot its other templates have" },
    { "define <cart> is full = the gate is full\n", 1,
      D_TESTS_DESC_DECLARES_CHECK,
      "the sentence that defines 'a cart is full'" },
    { "fact lorry : <cart> is full\n"
      "define the gate is open = <cart> is full\n", 1,
      D_TESTS_DESC_DECLARES_CHECK, "the sentence that defines" },
    // more than one, the first said; and a template a line before it reads
    { "fact lorry : <cart> full the\nfact truck : <cart> the full\n", 1,
      D_TESTS_DESC_DECLARES_CHECK, "with each of its slots; and 1 more" },
    { "fact lorry : <cart> is full\nfact truck : <cart> is full\n", 1,
      D_TESTS_DESC_DECLARES_CHECK,
      "'<cart> is full' means another thing by a line before it" },
    { "fact lorry : <cart> is full\nrefuse how : <cart> is full\n", 1,
      D_TESTS_DESC_DECLARES_CHECK, "'<cart> is full' is not refused with how" },
    // tabs, a comment, a blank line and a kind after what it is of: read
    { "\nfact\tlorry\t:\t<truck>\tis\tfull\t# so\n"
      "kind\ttruck\tthing\t:\ta\tturn\n"
      "define\t<truck>\tis\topen\t=\t<truck>\tis\tfull\n"
      "do\tstop\tonce\t:\tpark\t<truck>\n", 0,
      D_TESTS_DESC_DECLARES_NEVER, "" }
};

/**
 * @brief When declarations are refused, and why.
 *
 * @param[in]  _row       the declarations' row.
 * @param[out] _why       why; "" where they are not.
 * @param[in]  _capacity  its size in bytes.
 * @return D_TESTS_DESC_DECLARES_*.
 */
static int
d_internal_tests_desc_declared_when(
    const struct dj_tests_desc_declared* _row,
    char*                                _why,
    size_t                               _capacity
)
{
    static char                text[2048];
    struct dj_desc*            session = d_desc_new(&dj_desc_en);
    struct dj_desc_pack*       pack    = NULL;
    struct dj_desc_reply       reply   = { 0 };
    const struct dj_desc_term* form    = NULL;
    int                        when    = D_TESTS_DESC_DECLARES_LOAD;

    _why[0] = '\0';
    (void)snprintf(text,
                   sizeof(text),
                   "%s%s%s",
                   D_TESTS_DESC_YARD_HEAD,
                   D_TESTS_DESC_YARD_KINDS,
                   _row->text);

    // loaded: refused by a check, or not at all; a form is given either way
    if (d_internal_tests_desc_yard_load(session,
                                        text,
                                        _row->own ? D_DESC_PACK_TRUSTED : 0u,
                                        &pack,
                                        _why,
                                        _capacity) == D_DESC_OK)
    {
        const int status = d_desc_logic_form(session,
                                             d_desc_pack_logic(pack),
                                             d_desc_term_read(session,
                                                              "(answer 5)",
                                                              10u),
                                             &form,
                                             &reply);

        when = (status != D_DESC_NOT_MINE) ? D_TESTS_DESC_DECLARES_LOAD
            : (d_desc_logic_check(session,
                                  d_desc_pack_logic(pack),
                                  _why,
                                  _capacity) == D_DESC_BAD_TEXT)
                  ? D_TESTS_DESC_DECLARES_CHECK
                  : D_TESTS_DESC_DECLARES_NEVER;
    }

    d_desc_free(session);

    return when;
}

/*
d_tests_desc_logic_declared
  A domain's declarations: what is refused, when and why; and what a session
that does not read one of them makes of the rest.
  Tests the following:
  - declarations that do not read, each with why
*/
static void
d_tests_desc_logic_declared(
    struct dj_test_suite* _suite
)
{
    char why[512] = { 0 };

    (void)d_test_suite_test(_suite,
                            "declarations that do not read, each with why");

    // each, when and why it is refused
    for (size_t i = 0;
         i < sizeof(dj_internal_tests_desc_declareds) /
             sizeof(dj_internal_tests_desc_declareds[0]);
         ++i)
    {
        const struct dj_tests_desc_declared* row  =
            &dj_internal_tests_desc_declareds[i];
        const int                            when =
            d_internal_tests_desc_declared_when(row,
                                                why,
                                                sizeof(why));

        D_TEST_CHECK_MSG(_suite,
                         row->text,
                         ( (when == row->when) &&
                           (strstr(why,
                                   row->why) != NULL) ),
                         why);
    }

    return;
}

/*
d_tests_desc_logic_left_out
  A session that does not read one of a domain's templates, as one with words of
its own may not.
  Tests the following:
  - a template a session does not read, left out, the rest as they were
  - one of a word the session lacks, read once it has the word
*/
static void
d_tests_desc_logic_left_out(
    struct dj_test_suite* _suite
)
{
    static const char          some[] =
        D_TESTS_DESC_YARD_HEAD
        D_TESTS_DESC_YARD_KINDS
        "fact heavy : <cart> is weighty\n"
        D_TESTS_DESC_YARD_LINES
        D_TESTS_DESC_YARD_REFUSES;
    char                       why[512] = { 0 };
    char                       got[256] = { 0 };
    struct dj_tests_desc_yard  yard     = { 0 };
    struct dj_desc_lexicon*    words    = d_desc_lexicon_new(&dj_desc_en,
                                                             "yard's own");
    const struct dj_desc_term* form     = NULL;

    (void)d_test_suite_test(_suite,
                            "a template a session does not read, left out, the "
                            "rest as they were");
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_yard_open(&yard,
                                                 some) == D_DESC_OK);
    (void)d_internal_tests_desc_yard_form(&yard,
                                          "the cart holds 3 boxes",
                                          got,
                                          sizeof(got),
                                          &form);
    D_TEST_CHECK_TEXT(_suite,
                      "another's form",
                      d_test_text_cstr(got),
                      d_test_text_cstr("(statement (holds (the cart) 3))"));
    D_TEST_CHECK_MSG(_suite,
                     "a check says which",
                     ( (d_desc_logic_check(yard.session,
                                           yard.logic,
                                           why,
                                           sizeof(why)) == D_DESC_BAD_TEXT) &&
                       (strstr(why,
                               "'a cart is weighty' does not read") != NULL) ),
                     why);

    (void)d_test_suite_test(_suite,
                            "one of a word the session lacks, read once it has "
                            "the word");
    D_TEST_CHECK(_suite,
                 ( (d_desc_lexicon_load(words,
                                        "adj weighty\n",
                                        12u,
                                        NULL,
                                        0u) == 0) &&
                   (d_desc_use(yard.session,
                               words) == D_DESC_OK) ));
    (void)d_internal_tests_desc_yard_form(&yard,
                                          "is the cart weighty?",
                                          got,
                                          sizeof(got),
                                          &form);
    D_TEST_CHECK_TEXT(_suite,
                      "its own form",
                      d_test_text_cstr(got),
                      d_test_text_cstr("(question (heavy (the cart)))"));
    D_TEST_CHECK_MSG(_suite,
                     "and its check passes",
                     d_desc_logic_check(yard.session,
                                        yard.logic,
                                        why,
                                        sizeof(why)) == D_DESC_OK,
                     why);
    d_desc_free(yard.session);
    d_desc_lexicon_free(words);

    return;
}

// dj_tests_desc_corpora
//   struct: a corpus of a yard's pack, the status its check has, and a part of
// why.
struct dj_tests_desc_corpora
{
    const char* text;
    int         status;
    const char* why;
};

static const struct dj_tests_desc_corpora dj_internal_tests_desc_corporas[] =
{
    { D_TESTS_DESC_YARD
      "== corpus\n"
      "is the gate still open? == is the gate open?\n"
      "the cart holds 9 boxes == The cart is full.\n"
      "drive the cart\n"
      "please drive the cart == drive the cart\n",
      D_DESC_OK, "" },
    // what means another thing, what is not its form's one sentence, and what
    // means nothing
    { D_TESTS_DESC_YARD
      "== corpus\n"
      "is the gate open? == is the cart full?\n",
      D_DESC_REFUSED, "it read Is the gate open?" },
    { D_TESTS_DESC_YARD
      "== corpus\n"
      "is the gate open? == is the gate still open?\n",
      D_DESC_REFUSED, "Is the gate open?" },
    { D_TESTS_DESC_YARD
      "== corpus\n"
      "is the driver full? == is the gate open?\n",
      D_DESC_REFUSED, "I say what a cart holds" },
    { D_TESTS_DESC_YARD
      "== corpus\n"
      "the the gate == is the gate open?\n",
      D_DESC_REFUSED, "I could not read" },
    // in a pack that does not say what its sentences mean
    { D_TESTS_DESC_YARD_HEAD
      "== corpus\n"
      "the gate is open now == the gate is open\n",
      D_DESC_REFUSED, "corpus, line" },
    // declarations that say another thing, before any corpus
    { D_TESTS_DESC_YARD
      "refuse how : <cart> is full\n",
      D_DESC_REFUSED, "test.yard's logic, line" }
};

/*
d_tests_desc_logic_checked
  A pack's declarations and corpus checked, and declarations read again.
  Tests the following:
  - a pack held to its specs, its declarations with it
  - a pack checked with its declarations, and its corpus's "=="
  - declarations read again once the session's grammar is another
*/
static void
d_tests_desc_logic_checked(
    struct dj_test_suite* _suite
)
{
    static const char          kettle[] =
        "pack test.kettle\nversion 1\nlanguage en\nir 0\nextends S\n"
        "== lexicon\nnoun kettle\nverb boil\n"
        "== grammar\nS cmd.boil : {=boil.base} dry => (command (boil))\n";
    char                       why[1024] = { 0 };
    char                       got[256]  = { 0 };
    struct dj_tests_desc_yard  yard      = { 0 };
    struct dj_desc_pack*       other     = NULL;
    const struct dj_desc_term* form      = NULL;

    (void)d_test_suite_test(_suite,
                            "a pack held to its specs, its declarations with "
                            "it");
    yard.session = d_desc_new(&dj_desc_en);
    D_TEST_CHECK_MSG(_suite,
                     "the yard's pack",
                     ( (d_desc_pack_load(yard.session,
                                         dj_internal_tests_desc_yard,
                                         strlen(dj_internal_tests_desc_yard),
                                         0u,
                                         NULL,
                                         &other,
                                         why,
                                         sizeof(why)) == D_DESC_OK) &&
                       (d_desc_check(yard.session,
                                     why,
                                     sizeof(why)) == D_DESC_OK) ),
                     why);
    d_desc_free(yard.session);

    (void)d_test_suite_test(_suite,
                            "a pack checked with its declarations, and its "
                            "corpus's \"==\"");

    // each corpus
    for (size_t i = 0;
         i < sizeof(dj_internal_tests_desc_corporas) /
             sizeof(dj_internal_tests_desc_corporas[0]);
         ++i)
    {
        const struct dj_tests_desc_corpora* row =
            &dj_internal_tests_desc_corporas[i];

        why[0] = '\0';
        D_TEST_CHECK_MSG(_suite,
                         row->why,
                         ( (d_internal_tests_desc_yard_open(&yard,
                                                            row->text) ==
                            D_DESC_OK)                                 &&
                           (d_desc_check(yard.session,
                                         why,
                                         sizeof(why)) == row->status)  &&
                           (strstr(why,
                                   row->why) != NULL) ),
                         (yard.why[0] != '\0') ? yard.why : why);
        d_desc_free(yard.session);
    }

    (void)d_test_suite_test(_suite,
                            "declarations read again once the session's "
                            "grammar is another");
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_yard_open(
                     &yard,
                     dj_internal_tests_desc_yard) == D_DESC_OK);

    // before another pack, with it, and without it again
    for (int with = 0; with < 3; ++with)
    {
        const int status = (with == 0) ? D_DESC_OK
            : (with == 1) ? d_desc_pack_load(yard.session,
                                             kettle,
                                             strlen(kettle),
                                             0u,
                                             NULL,
                                             &other,
                                             why,
                                             sizeof(why))
                          : d_desc_pack_unload(yard.session,
                                               other);

        D_TEST_CHECK_MSG(_suite,
                         "the pack put in, or taken out",
                         status == D_DESC_OK,
                         why);
        (void)d_internal_tests_desc_yard_form(&yard,
                                              "is the gate still open?",
                                              got,
                                              sizeof(got),
                                              &form);
        D_TEST_CHECK_TEXT(_suite,
                          "the same form",
                          d_test_text_cstr(got),
                          d_test_text_cstr("(question (open))"));
    }

    d_desc_free(yard.session);

    return;
}


//==============================================================================
// 7.  THE SECTION
//==============================================================================

/*
d_tests_desc_logic
  The logic forms' section of the suite.
  Tests the following:
  - d_tests_desc_logic_forms
  - d_tests_desc_logic_refused
  - d_tests_desc_logic_kinds
  - d_tests_desc_logic_nothing
  - d_tests_desc_logic_receiver
  - d_tests_desc_logic_helpers
  - d_tests_desc_logic_declared
  - d_tests_desc_logic_checked
*/
void
d_tests_desc_logic(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_block(_suite,
                             "desc_logic");
    d_tests_desc_logic_forms(_suite);
    d_tests_desc_logic_refused(_suite);
    d_tests_desc_logic_kinds(_suite);
    d_tests_desc_logic_nothing(_suite);
    d_tests_desc_logic_receiver(_suite);
    d_tests_desc_logic_helpers(_suite);
    d_tests_desc_logic_declared(_suite);
    d_tests_desc_logic_left_out(_suite);
    d_tests_desc_logic_checked(_suite);

    return;
}
