/*******************************************************************************
* djinterp [desc]                                                 desc_session.h
*
*   desc: djinterp's natural language. One lexer, one parser and one
* intermediate form for every module and terp that takes words from people:
* rules (gameterp), scenarios and questions (simterp), interfaces (uxoxo),
* descriptions (desc), and the queries of math, dawk and genterp.
*
*   The engine knows no words and no language. It reads a sentence into the
* intermediate form - what the words say, not what they mean to anyone - and
* writes the intermediate form back into words, with one grammar for both, so
* whatever desc can write it can read. A language (desc_language.h) gives it
* its habits and its forms; lexicons (desc_lexicon.h) give it words, in layers
* that merge and split; constructions, read from a grammar's text, pair a
* pattern of words with the term it means; and a module's pack (desc_pack.h)
* brings words, constructions and messages of its own.
*
*   A receiver gives the intermediate form its meaning. The session offers a
* sentence's readings to a receiver in rank order; the receiver accepts the
* reading it can mean, refuses one it cannot (saying why), or passes, and it may
* say something back as terms, which the session writes. So a sentence two ways
* ambiguous in words is often one way meant, and a word the reader did not know
* but a receiver needed is met with "Did you mean ...?". A receiver whose pack
* says what its sentences mean is given each as its logic form, one for all the
* ways there are to say it (desc_logic.h).
*
*   THE INTERMEDIATE FORM (version 0)
*
*   An utterance is (statement C), (question C) or (command C). A clause C is
* (clause VERB ROLE ...) - VERB a verb's sense or lemma: be, exist, have, or any
* verb a lexicon gives - and its roles, each a list headed by its role: (subj
* X), (obj X), (comp X), a preposition's own ((for X), (with X), (from X), (to
* X)), (where X), (modal may), (not), (tense past); clauses join as (and C ...).
* An entity X is (np NOUN MOD ...) with (det a), (num N), (plural), (adj A),
* (noun N), (apposition X), (rel C), a preposition's (of X), (new) for a word no
* lexicon had; (name N) with (new) likewise; a number; a text; (pronoun what);
* (place any (except X)); and (and X ...), (or X ...), (either X ...).
*
* HOW TO USE
* ----------
*   d_desc_new makes a session for a language, with its core lexicon and
* grammar; d_desc_use adds a lexicon as a layer; d_desc_read reads one sentence
* into a report of its readings; d_desc_offer offers them to a receiver;
* d_desc_say writes a term; d_desc_converse does all of it for every sentence of
* a text, putting each reply. d_desc_offer_group and d_desc_converse_group do
* the same with a group of receivers, asking which is meant where the session
* asks (section 3.8). A request asked politely, "can you push 5?" or "I want
* to push 5", reaches every receiver as the command it is (DS98 A); a question
* said under a verb of telling or knowing, "tell me what is on top", "do you
* know what is on top?", "I want to know what is on top" or "I wonder what is on
* top", as the question it asks (DS110 C), its meaning as read the same.
*
* OPTIONS
* -------
*   The style (desc_style.h) each write is given; the ties (section 3.7):
* whether a session parts readings that mean different things at the best
* cost, by which rules in what order, and whether it offers the ones the
* rules set aside. Each session has its own (d_desc_set_ties), made as the
* knobs D_CFG_DESC_TIES, D_CFG_DESC_TIE_RULES and D_CFG_DESC_TIE_OFFER give
* them; desc's djin holds the same three for a run to set (desc_options.h).
* And the reader a session reads with (d_desc_set_reader, section 3.3):
* step 5's parser, which reads every grammar desc loads, or the chart reader
* it replaced, kept only as the oracle the parser is checked against. And
* what a session does when a sentence offered to a group could mean more
* than one thing (d_desc_set_clarify, d_desc_set_clarify_list, section 3.8),
* made as D_CFG_DESC_CLARIFY and D_CFG_DESC_CLARIFY_LIST give it; desc's djin
* holds the same two (desc.clarify, desc.clarify_list). And the reader's
* tables (section 3.11): whether they are built with the exact pass
* (d_desc_set_lr_exact), the budget past which the chart reader reads
* (d_desc_set_lr_budget), and whether a grammar text that makes a conflict no
* line declares is refused (d_desc_set_grammar_strict), made as
* D_CFG_DESC_LR_EXACT, D_CFG_DESC_LR_BUDGET and D_CFG_DESC_GRAMMAR_STRICT give
* them.
*
* CONFIGURATION
* -------------
*   cfg_desc_session.h.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/desc/desc_session.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2027.01.01
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  RESULTS
    -------
    1.  Statuses
    2.  Parts
    3.  Readings
    4.  The report
2.  RECEIVERS
    ---------
    1.  Replies
    2.  Accepting
    3.  The receiver
3.  THE SESSION
    -----------
    1.  Making and freeing
    2.  Words and grammar
    3.  Reading
    4.  Offering
    5.  Writing
    6.  Running a text
    7.  Ties
    8.  Several receivers, and asking which is meant
    9.  One meaning for each fact
    10. Reading what is written two ways
    11. The reader's tables
    12. A host's build
*/

#ifndef DJINTERP_C_DESC_SESSION_H
#define DJINTERP_C_DESC_SESSION_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "./desc_term.h"        // terms
#include "./desc_calc.h"        // sums, and their values
#include "./desc_pack.h"        // packs
#include "./desc_logic.h"       // logic forms
#include "./desc_lexicon.h"     // lexicons
#include "./desc_language.h"    // languages
#include "./desc_style.h"       // styles, evidence
#include "./desc_facts.h"       // fn_desc_put
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // uint8_t, uint16_t, uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  RESULTS
//==============================================================================

// 1.1    Statuses
//------------------------------------------------------------------------------
//   what a reading or an offer came to.

// D_DESC_OK
//   constant: read, or accepted.
#define D_DESC_OK              0

// D_DESC_NO_READING
//   constant: nothing in the grammar reads it.
#define D_DESC_NO_READING      1

// D_DESC_AMBIGUOUS
//   constant: two meanings, and nothing chose.
#define D_DESC_AMBIGUOUS       2

// D_DESC_REFUSED
//   constant: read, and refused by its receiver.
#define D_DESC_REFUSED         3

// D_DESC_NOT_MINE
//   constant: a receiver's pass: not for it.
#define D_DESC_NOT_MINE        4

// D_DESC_BUDGET
//   constant: the reading's budget was spent.
#define D_DESC_BUDGET          5

// D_DESC_TOO_LONG
//   constant: more tokens than D_CFG_DESC_TOKENS.
#define D_DESC_TOO_LONG        6

// D_DESC_BAD_TEXT
//   constant: a text not read: a lexicon's, a grammar's or a pack's.
#define D_DESC_BAD_TEXT        7

// D_DESC_NO_MEMORY
//   constant: an allocation failed.
#define D_DESC_NO_MEMORY       8

// D_DESC_BAD_ARGUMENT
//   constant: an argument missing, or not one the call takes.
#define D_DESC_BAD_ARGUMENT    9

// D_DESC_ASKED
//   constant: not done yet: offered to several receivers, the session asked
// which is meant, and holds the sentence for the answer (DS92 A).
#define D_DESC_ASKED           10

// 1.2    Parts
//------------------------------------------------------------------------------
// dj_desc_part
//   struct: one part of what read a sentence: a construction, or a list ({list
// X and}, {join X ;}), where it stood - tokens [start, end) of the sentence as
// it was read, without its mark - and the part it is in, by its index. The
// whole is part 0, in itself; a part comes after the part it is in, and before
// the parts after it in the sentence. A run's items ({many X}) are parts of the
// construction whose run they are.
struct dj_desc_part
{
    uint32_t name;      // the construction's, a symbol; 0 for a list
    uint16_t start;     // its first token
    uint16_t end;       // the token after its last
    uint16_t parent;    // the part it is in; 0 for the whole
    uint16_t reserved;
};

// 1.3    Readings
//------------------------------------------------------------------------------
// dj_desc_reading
//   struct: one reading: its meaning, the construction that read it and its
// parts, how its sentence was written, its penalty, the filler words it left
// out, and its rank among the readings as good. A reading's cost, by which
// readings are ranked, is its penalty and the words it left out, each 1
// (DS6 A); the penalty says only what was read. Its parts are NULL when it has
// more than D_CFG_DESC_PARTS; its seen is how its sentence was written, as it
// reads it (desc_style.h); its rank is its place among the readings of its
// cost, as the tie's rules place it, 0 first, readings the rules do not part
// sharing a rank (section 3.7); and its left_out counts the filler words it
// left out ("please"), which the report's ignored names for the first reading.
struct dj_desc_reading
{
    const struct dj_desc_term*     meaning;     // what it means: its
                                                // fact's one meaning where
                                                // the session folds (DS137
                                                // C)
    const struct dj_desc_term*     said;        // what it said, before the
                                                // folds
    const struct dj_desc_part*     parts;       // the whole first
    const struct dj_desc_evidence* seen;        // how it was written
    uint32_t                       name;        // the construction's, a
                                                // symbol
    uint16_t                       penalty;     // lower reads better: a
                                                // word no lexicon had
                                                // costs 1
    uint16_t                       part_count;  // its parts
    uint8_t                        rank;        // 0 first
    uint8_t                        left_out;    // filler words left out
    uint8_t                        reserved[2];
};

// 1.4    The report
//------------------------------------------------------------------------------
// D_DESC_REPORT_TEXT
//   constant: the size of each of a report's texts, and of a reply's why
// (D_CFG_DESC_REPORT_TEXT).
#define D_DESC_REPORT_TEXT D_CFG_DESC_REPORT_TEXT

// dj_desc_report
//   struct: what reading one sentence came to: its readings, best first - by
// cost (penalty and words left out), then rank - and how the first saw the
// sentence written. Its terms, parts and evidence last until the session's
// next reading. Its tied counts the readings kept that mean different things
// at the best cost, when two or more, else 0, and parted is the rule that
// left one of them first (D_DESC_TIE_*), or 0. Its stop is where reading
// stopped, a byte of the text, when nothing read it. Its read_as is how the
// reading taken would be written, when that reads cheaper than what was said
// (L22 A): "(I read that as: I am ready.)", or "" (d_desc_read_as).
struct dj_desc_report
{
    int                     status;                         // D_DESC_*
    uint16_t                count;                          // readings kept
    uint16_t                found;                          // before the cap
    uint16_t                tied;                           // tied readings
    uint8_t                 parted;                         // the rule
    uint8_t                 reserved;
    struct dj_desc_reading  readings[D_CFG_DESC_READINGS];  // best first
    struct dj_desc_evidence seen;                           // the first's
    uint32_t                start;                          // the sentence,
                                                            // in the text
    uint32_t                size;                           // its size
    uint32_t                stop;                           // where it
                                                            // stopped
    char                    message[D_DESC_REPORT_TEXT];    // why, said
    char                    suggestion[D_DESC_REPORT_TEXT]; // "Did you
                                                            // mean"
    char                    ignored[128];                   // words left out
    char                    read_as[D_DESC_REPORT_TEXT];    // said back
    uint16_t                undeclared;                     // conflicts no
                                                            // line declares,
                                                            // in the tables
                                                            // it was read
                                                            // with (DS142 C;
                                                            // d_desc_
                                                            // undeclared)
    uint8_t                 fallback;                       // 1: read with
                                                            // the chart
                                                            // reader, the
                                                            // tables past
                                                            // their budget
    uint8_t                 reserved2;
};


//==============================================================================
// 2.  RECEIVERS
//==============================================================================

struct dj_desc;

// 2.1    Replies
//------------------------------------------------------------------------------
// D_DESC_REPLY_TERMS
//   constant: the most terms a reply says (D_CFG_DESC_REPLY_TERMS).
#define D_DESC_REPLY_TERMS ((unsigned)D_CFG_DESC_REPLY_TERMS)

// dj_desc_reply
//   struct: what a receiver says back: terms to write, in order, and when it
// refuses, why, and the part of the reading it refused. A reply a group gives
// may lead a term with what it is about, where two of one kind answer
// ("Todo: I pushed 8; 8 is on top."; DS93 A), and names its receiver where
// the group has more than one of its kind: by its name, or its place
// (DS139 C), which d_desc_say_led writes in place of the receiver's "the
// stack": "Todo holds two numbers.", "The first stack is empty."; a
// receiver leaves its leads and names NULL.
struct dj_desc_reply
{
    const struct dj_desc_term* say[D_DESC_REPLY_TERMS];   // the terms
    uint8_t                    count;                     // how many
    uint8_t                    reserved[3];
    const struct dj_desc_term* about;                     // refused: the
                                                          // part, or NULL
    char                       why[D_DESC_REPORT_TEXT];   // refused: why
    const struct dj_desc_term* lead[D_DESC_REPLY_TERMS];  // each term's
                                                          // lead, or NULL
    const struct dj_desc_term* named[D_DESC_REPLY_TERMS]; // its receiver
                                                          // by its name,
                                                          // else place
    const struct dj_desc_term* placed[D_DESC_REPLY_TERMS];
                                                          // by its place
};

// 2.2    Accepting
//------------------------------------------------------------------------------
// fn_desc_accept
//   function pointer: a receiver's one operation. Given a reading's meaning -
// or, where the receiver has a logic, the meaning's logic form (desc_logic.h) -
// returns D_DESC_OK when it means that (and has acted on it), D_DESC_NOT_MINE
// when it is not something it reads, or D_DESC_REFUSED with why in _reply. A
// receiver that acts must act only on the reading it accepts; d_desc_offer asks
// it whether it would (_dry 1) before telling it to (_dry 0), so an ambiguity
// is found before anything changes.
typedef int (*fn_desc_accept)(void*                          _context,
                              struct dj_desc*                _session,
                              const struct dj_desc_term*     _meaning,
                              int                            _dry,
                              struct dj_desc_reply*          _reply);

// fn_desc_call
//   function pointer: what a receiver is called, for a question that asks
// which of several is meant (DS92 A): a term the session writes, such as
// (name todo), or NULL to be called as the session calls it - its name, and
// its place among those of its kind ("the second stack").
typedef const struct dj_desc_term* (*fn_desc_call)(void*           _context,
                                                   struct dj_desc* _session);

// 2.3    The receiver
//------------------------------------------------------------------------------
// dj_desc_receiver
//   struct: a receiver: its root (desc_object.h), its class
// dj_desc_receiver_meta; its name, its context and its operation, and the
// domain whose senses it takes (L21 A): a word the session's lexicons give
// senses in more than one domain reaches it in this domain's sense, or the
// core's when this domain gives the word none ("container.stack"; NULL for
// the core's alone). One with a logic, what its pack says its sentences mean
// (d_desc_pack_logic), is given logic forms: however a thing is said, one
// form (DS99 A).
struct dj_desc_receiver
{
    struct dj_desc_object  object;   // its root
    const char*            name;     // what it is called
    void*                  context;  // its own, given to accept
    fn_desc_accept         accept;   // its operation
    const char*            domain;   // whose senses it takes
    fn_desc_call           call;     // what a question calls it, or NULL
    struct dj_desc_logic*  logic;    // what its sentences mean, for one given
                                     // logic forms; or NULL
};

// D_DESC_RECEIVER_INIT
//   macro: a receiver's initialiser: its root of dj_desc_receiver_meta, then
// its name, context, operation and domain; a question calls it as the session
// does, and it is given meanings.
// A macro, so that it can initialise a static object.
#define D_DESC_RECEIVER_INIT(_name, _context, _accept, _domain)                \
    { D_DESC_OBJECT_INIT(&dj_desc_receiver_meta), (_name), (_context),         \
      (_accept), (_domain), NULL, NULL }

// D_DESC_RECEIVER_INIT_CALLED
//   macro: as D_DESC_RECEIVER_INIT, with what a question calls it (DS92 A).
// A macro, so that it can initialise a static object.
#define D_DESC_RECEIVER_INIT_CALLED(_name, _context, _accept, _domain, _call)  \
    { D_DESC_OBJECT_INIT(&dj_desc_receiver_meta), (_name), (_context),         \
      (_accept), (_domain), (_call), NULL }


//==============================================================================
// 3.  THE SESSION
//==============================================================================

// 3.1    Making and freeing
//------------------------------------------------------------------------------
/**
 * @brief Makes a session for a language, with its core lexicon and grammar
 *        loaded.
 *
 * @param[in] _language  the language; it must outlive the session.
 * @return the session, or `NULL` for no language, a language whose core does
 *         not load (a fault of the language's data), or no memory.
 */
struct dj_desc*
d_desc_new(
    const struct dj_desc_language* _language
);

/**
 * @brief Frees a session, and the packs it holds.
 *
 * @param[in,out] _session  the session; `NULL` does nothing.
 */
void
d_desc_free(
    struct dj_desc* _session
);

/**
 * @brief A session's language.
 *
 * @param[in] _session  the session.
 * @return the language, or `NULL` for no session.
 */
const struct dj_desc_language*
d_desc_language(
    const struct dj_desc* _session
);

// 3.2    Words and grammar
//------------------------------------------------------------------------------
/**
 * @brief Reads through a lexicon of the session's language, above the lexicons
 *        used before it and below the session's own.
 *
 * @note The lexicon must outlive the session, or be unused (d_desc_unuse)
 *       before it is freed. A lexicon used already is not used twice.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _lexicon  the lexicon.
 * @return D_DESC_OK, or D_DESC_BAD_ARGUMENT for no session, no lexicon, another
 *         language's or too many layers.
 */
int
d_desc_use(
    struct dj_desc*               _session,
    const struct dj_desc_lexicon* _lexicon
);

/**
 * @brief No longer reads through a lexicon the session used (d_desc_use), so
 *        that the lexicon may be freed before the session.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _lexicon  the lexicon.
 * @return D_DESC_OK, or D_DESC_BAD_ARGUMENT for one it does not use.
 */
int
d_desc_unuse(
    struct dj_desc*               _session,
    const struct dj_desc_lexicon* _lexicon
);

/**
 * @brief A session's own lexicon, the top layer: the words its receivers
 *        define.
 *
 * @param[in,out] _session  the session.
 * @return the lexicon, or `NULL` for no session.
 */
struct dj_desc_lexicon*
d_desc_words(
    struct dj_desc* _session
);

/**
 * @brief Adds a grammar text's constructions; bindings.html has the form.
 *
 * @param[in,out] _session       the session.
 * @param[in]     _text          the text.
 * @param[in]     _size          its size, in bytes.
 * @param[out]    _why           why the first bad line is bad; may be `NULL`.
 * @param[in]     _why_capacity  _why's size, in bytes.
 * @return 0; the first bad line's number; -1 for no session, no text or no
 *         memory; -2 for a text whose lines make a conflict no line declares,
 *         said in _why, where the session refuses one
 *         (d_desc_set_grammar_strict; DS142 C).
 */
int
d_desc_grammar(
    struct dj_desc* _session,
    const char*     _text,
    size_t          _size,
    char*           _why,
    size_t          _why_capacity
);

/**
 * @brief d_desc_grammar of lines: a module's grammar compiled in.
 *
 * @note The same lines given again are added once: a module made twice in one
 *       session does not double its constructions.
 *
 * @param[in,out] _session       the session.
 * @param[in]     _lines         the lines, `NULL`-ended.
 * @param[out]    _why           why the first bad line is bad; may be `NULL`.
 * @param[in]     _why_capacity  _why's size, in bytes.
 * @return 0; the first bad line's number; or -1 for no session, no lines, no
 *         memory or more grammars than D_CFG_DESC_LEXICONS.
 */
int
d_desc_grammar_lines(
    struct dj_desc*    _session,
    const char* const* _lines,
    char*              _why,
    size_t             _why_capacity
);

/**
 * @brief Whether a session reads a text as a word of any of its lexicons, in
 *        any category and form.
 *
 * @param[in] _session  the session.
 * @param[in] _text     the text's bytes.
 * @param[in] _size     how many bytes.
 * @return 1 when it is a word a lexicon has; 0 when no lexicon has it.
 */
int
d_desc_known(
    const struct dj_desc* _session,
    const char*           _text,
    size_t                _size
);

/**
 * @brief The word the session's language says a lemma with, in a category:
 *        an entry of that lemma's, else the first whose sense it is, so that
 *        a receiver names in French what a meaning names in English ("à
 *        travers" for through, "contre" for against; DS129 B).
 *
 * @param[in] _session   the session.
 * @param[in] _lemma     the lemma, as a meaning names it.
 * @param[in] _category  a D_DESC_CATEGORY_*, or 0 for any.
 * @return the entry's lemma; _lemma itself where the language has none.
 */
const char*
d_desc_word_of(
    const struct dj_desc* _session,
    const char*           _lemma,
    unsigned              _category
);

// 3.3    Reading
//------------------------------------------------------------------------------
/**
 * @brief Reads one sentence, from a copy of its text the session keeps until
 *        its next reading.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _text     the sentence's text.
 * @param[in]     _size     its size, in bytes.
 * @param[out]    _report   the report: its readings, best first, and what
 *                          reading came to.
 * @return the report's status: D_DESC_OK with one reading or more (several when
 *         they mean different things; a receiver may still choose), and the
 *         first's read_as; D_DESC_NO_READING with where reading stopped, what
 *         was expected there, and a suggestion when a nearby word reads;
 *         D_DESC_BUDGET when the session's scratch is spent; D_DESC_TOO_LONG;
 *         D_DESC_NO_MEMORY; D_DESC_BAD_ARGUMENT for a missing argument, or the
 *         chart reader on a grammar it cannot read.
 */
int
d_desc_read(
    struct dj_desc*        _session,
    const char*            _text,
    size_t                 _size,
    struct dj_desc_report* _report
);

/**
 * @brief How a reading of the session's last report would be written, said back
 *        when it saw past a slip (L22 A).
 *
 * @note The reading's meaning is written in the session's style, echoing how
 *       the sentence was written, and that text read apart (its terms are not
 *       the report's). When it reads to the same meaning as the reading's own,
 *       at a lower penalty, the line is the language's D_DESC_MESSAGE_READ_AS
 *       with it - "(I read that as: I am ready.)" for "I is ready". A reading
 *       whose cost is only a construction's own ("what is on top?") reads no
 *       cheaper, and nothing is said. d_desc_read fills the report's read_as
 *       for the first reading, d_desc_offer for the one it offers, before the
 *       receiver acts on it; d_desc_converse puts the line before the reply.
 *
 * @param[in,out] _session   the session.
 * @param[in]     _report    the session's last report.
 * @param[in]     _reading   the reading's index in it.
 * @param[out]    _out       where to write; "" when nothing is said.
 * @param[in]     _capacity  _out's size, in bytes.
 * @return the line's length, or 0 when nothing is said.
 */
size_t
d_desc_read_as(
    struct dj_desc*              _session,
    const struct dj_desc_report* _report,
    size_t                       _reading,
    char*                        _out,
    size_t                       _capacity
);

// D_DESC_READER_*
//   constants: the readers a session reads with.

// D_DESC_READER_CHART
//   constant: the chart reader the parser replaced, kept only as the oracle
// the parser is checked against: it reads S, then Q, leaves out filler words
// only when nothing reads the sentence with them, at no cost, and reads no
// grammar whose category can begin with itself.
#define D_DESC_READER_CHART   0u

// D_DESC_READER_GLR
//   constant: step 5's parser: parsegen's generalized LR parser on the LALR(1)
// tables of the session's grammar, reading S and Q in one parse, a filler
// word left out at a cost of 1 (DS6 A), every grammar desc loads; where
// nothing reads, it says why itself (DS8 A).
#define D_DESC_READER_GLR     1u

/**
 * @brief Sets the reader a session reads with, from its next reading on.
 *
 * @note A session's first reader is D_DESC_READER_GLR. A session told to read
 *       with the chart reader whose grammar later comes to begin a category
 *       with itself reads nothing: D_DESC_BAD_ARGUMENT.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _reader   D_DESC_READER_*.
 * @return D_DESC_OK, or D_DESC_BAD_ARGUMENT, the session unchanged, for a
 *         reader there is not, or the chart reader for a grammar whose category
 *         can begin with itself.
 */
int
d_desc_set_reader(
    struct dj_desc* _session,
    unsigned        _reader
);

/**
 * @brief The reader that read a session's last sentence, or the one set before
 *        any.
 *
 * @param[in] _session  the session.
 * @return D_DESC_READER_*; D_DESC_READER_CHART for no session.
 */
unsigned
d_desc_reader(
    const struct dj_desc* _session
);

/**
 * @brief One of the engine's sentences, in the session's language, and in
 *        the address of the style it replies in (d_desc_replying; DS140 B)
 *        where the language has a line for that address.
 *
 * @param[in] _session  the session.
 * @param[in] _message  D_DESC_MESSAGE_*.
 * @return the sentence, or "" where its language gives none.
 */
const char*
d_desc_message(
    const struct dj_desc* _session,
    unsigned              _message
);

/**
 * @brief One of the engine's sentences, its %s or %lu filled by a word: a
 *        receiver says "I don't know the word '%s'." so, in whatever language
 *        the session reads.
 *
 * @param[in]  _session    the session.
 * @param[in]  _message    D_DESC_MESSAGE_*.
 * @param[in]  _word       the word's bytes.
 * @param[in]  _word_size  how many bytes.
 * @param[out] _out        where to write; always terminated when _capacity is
 *                         not 0.
 * @param[in]  _capacity   _out's size, in bytes.
 */
void
d_desc_message_fill(
    const struct dj_desc* _session,
    unsigned              _message,
    const char*           _word,
    size_t                _word_size,
    char*                 _out,
    size_t                _capacity
);

/**
 * @brief The style a session writes its replies in now (DS140 B): the one
 *        d_desc_converse or d_desc_converse_group was given, while it reads
 *        and offers a sentence and writes what is said back. A receiver
 *        finds its messages with it (d_desc_pack_say_as), as the engine finds
 *        its own (d_desc_message), so a message is in the reply's address;
 *        and d_desc_say writes in it when given no style.
 *
 * @param[in] _session  the session.
 * @return the style, or `NULL` outside a conversation, or for one given no
 *         style: the knobs' style then.
 */
const struct dj_desc_style*
d_desc_replying(
    const struct dj_desc* _session
);

/**
 * @brief How a session's sentences have been written, each one that read folded
 *        in (d_desc_evidence_fold): the evidence a reply echoes, so that it
 *        follows the conversation and not only the sentence it answers.
 *
 * @param[in] _session  the session.
 * @return the evidence, or `NULL` for no session.
 */
const struct dj_desc_evidence*
d_desc_heard(
    const struct dj_desc* _session
);

/**
 * @brief Writes the words a term was read from, as written, out of the
 *        session's copy of its last reading's text: what a receiver quotes back
 *        ("I don't know the word 'nubmers'").
 *
 * @param[in]  _session   the session.
 * @param[in]  _term      a term of the last reading.
 * @param[out] _out       where to write; always terminated.
 * @param[in]  _capacity  _out's size, in bytes; 0 gives 0.
 * @return their length, as d_desc_term_write gives it; 0 for a term not read.
 */
size_t
d_desc_source(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _term,
    char*                      _out,
    size_t                     _capacity
);

// 3.4    Offering
//------------------------------------------------------------------------------
/**
 * @brief Offers a report's readings to a receiver, best first, and tells it the
 *        one it accepts.
 *
 * @note Two readings it would accept, equally good - of one cost and one rank
 *       (section 3.7) - are D_DESC_AMBIGUOUS, and it is told neither. A reading
 *       the tie's rules set aside is offered only when the session's ties say
 *       so, and then only when every reading before it is refused. When it
 *       refuses every reading, the first refusal is reported, with a suggestion
 *       where the refused part holds a word no lexicon had and a nearby word
 *       would be accepted. A receiver that refuses as it acts has its why
 *       reported the same way.
 *
 * @param[in,out] _session   the session.
 * @param[in]     _text      the sentence's text, as read.
 * @param[in]     _size      its size, in bytes.
 * @param[in]     _receiver  the receiver.
 * @param[in,out] _report    the sentence's report, from d_desc_read.
 * @param[out]    _reply     what the receiver said back.
 * @return the report's status: D_DESC_OK when one reading was accepted and
 *         acted on; D_DESC_AMBIGUOUS; D_DESC_REFUSED; D_DESC_NOT_MINE when the
 *         receiver passed every reading; the report's status as it came, when
 *         it was not D_DESC_OK; D_DESC_BAD_ARGUMENT for a missing argument.
 */
int
d_desc_offer(
    struct dj_desc*                _session,
    const char*                    _text,
    size_t                         _size,
    const struct dj_desc_receiver* _receiver,
    struct dj_desc_report*         _report,
    struct dj_desc_reply*          _reply
);

/**
 * @brief A meaning as a receiver of a domain takes it (L21 A).
 *
 * @note Each word with senses in other domains (D_DESC_TERM_FLAG_SENSES) takes
 *       the sense of the nearest domain the receiver's is within -
 *       "container.stack" is within "container" - or its own sense where none
 *       is; the rest is as it is. d_desc_offer gives each receiver its meaning
 *       so, by its domain.
 *
 * @param[in,out] _session  the session, whose scratch holds the scoped meaning.
 * @param[in]     _meaning  the meaning.
 * @param[in]     _domain   the receiver's domain, or `NULL` for the core's.
 * @return the scoped meaning; the meaning itself when it holds no senses;
 *         `NULL` when the scratch is spent or for no session.
 */
const struct dj_desc_term*
d_desc_scope_meaning(
    struct dj_desc*            _session,
    const struct dj_desc_term* _meaning,
    const char*                _domain
);

/**
 * @brief A receiver's answer, yes or no, to the question it is being given:
 *        the statement that says how things are, with yes before one that says
 *        what the question asks without its not, and no before one that says it
 *        is not so (DS218 A).
 *
 * @note Asked "is 5 on the stack?" and "isn't 5 on the stack?" alike, a stack
 *       that holds 5 says "Yes, the stack holds 5." and one that does not "No,
 *       the stack does not hold 5."; French says si for the yes where the
 *       question has a not, "Si, la pile contient 5.". The not is the
 *       question's own, as it was said: "is the stack not empty?" has one, and
 *       "is there anything on the stack?" and "is the stack non-empty?", which
 *       ask the same, have none. The session knows it while it gives a receiver
 *       its question; at any other time there is none.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _said     the statement that says how things are, (statement
 *                          P).
 * @param[in]     _holds    1 when what is asked, its not included, is so, else
 *                          0.
 * @return (statement P (yes)), (statement P (yes not)) where the question has a
 *         not, or (statement P (no)); `NULL` for no session, for what is no
 *         statement, or when the scratch is spent.
 */
const struct dj_desc_term*
d_desc_answer(
    struct dj_desc*            _session,
    const struct dj_desc_term* _said,
    int                        _holds
);

// 3.5    Writing
//------------------------------------------------------------------------------
/**
 * @brief Writes a term in words, by the constructions that can say it, as a
 *        style says.
 *
 * @param[in,out] _session   the session.
 * @param[in]     _term      the term.
 * @param[in]     _style     the style, or `NULL` for the one the session
 *                           replies in now (d_desc_replying), else the
 *                           defaults.
 * @param[out]    _out       where to write; may be `NULL` when _capacity is 0.
 * @param[in]     _capacity  _out's size, in bytes.
 * @return the length, as d_desc_term_write gives it; 0 when no construction
 *         says it.
 */
size_t
d_desc_say(
    struct dj_desc*             _session,
    const struct dj_desc_term*  _term,
    const struct dj_desc_style* _style,
    char*                       _out,
    size_t                      _capacity
);

/**
 * @brief Gives back the session's scratch, as its next reading would (DS188
 *        A): the terms its last reading made, those d_desc_term_read and
 *        d_desc_fact made since, and the text d_desc_source quotes. A write
 *        gives back what it takes itself; a host that writes terms it reads
 *        with d_desc_term_read, and reads no sentence between, calls this
 *        once it holds none of them.
 *
 * @note Not from a receiver's call: the reading the session offers it is in
 *       the scratch.
 *
 * @param[in,out] _session  the session.
 * @return D_DESC_OK; D_DESC_BAD_ARGUMENT with no session.
 * @post every term and reading the session made before is invalid, as after
 *       d_desc_read.
 */
int
d_desc_scratch_clear(
    struct dj_desc* _session
);

// 3.6    Running a text
//------------------------------------------------------------------------------
//   fn_desc_put (desc_facts.h) takes each line of output; nonzero stops the
// run.

/**
 * @brief Reads every sentence of a text, offers each to a receiver, and puts
 *        each reply, refusal and suggestion, written in a style.
 *
 * @note A sentence ends at its mark or its line; a line starting with # is a
 *       comment. A reply echoes the conversation (d_desc_heard) where the style
 *       says so. A nonzero put stops the run.
 *
 * @param[in,out] _session   the session.
 * @param[in]     _text      the text.
 * @param[in]     _size      its size, in bytes.
 * @param[in]     _receiver  the receiver.
 * @param[in]     _style     the style, or `NULL` for the defaults.
 * @param[in]     _put       takes each line of output (desc_facts.h).
 * @param[in,out] _context   _put's own.
 * @return how many sentences were not accepted, or -1 for a missing argument.
 */
int
d_desc_converse(
    struct dj_desc*                _session,
    const char*                    _text,
    size_t                         _size,
    const struct dj_desc_receiver* _receiver,
    const struct dj_desc_style*    _style,
    fn_desc_put                    _put,
    void*                          _context
);

// 3.7    Ties
//------------------------------------------------------------------------------
//   A tie is two readings or more that mean different things at the best
// cost. A receiver parts many, as a reading it refuses is never acted on.
// What the session does with the rest is its ties (DS5 A): it refuses them,
// as AMBIGUOUS, or it parts them by rules taken in order, each keeping, of the
// readings still tied, the ones it likes best, until one is left. A tie the
// rules leave is refused, unless a rule that always parts ends the chain
// (first). The rules order the readings of each higher cost the same way,
// for when the better ones are refused. A session is made with the ties the
// knobs give (D_CFG_DESC_TIES, D_CFG_DESC_TIE_RULES, D_CFG_DESC_TIE_OFFER);
// desc's djin holds the same three for a run to set (desc.ties,
// desc.tie_rules, desc.tie_offer; desc_options.h), and d_desc_set_ties_text
// takes them as it holds them.

// D_DESC_TIE_*
//   constants: the rules, by the names a chain's text gives them. Each
// compares the readings still tied and keeps those it likes best; one that
// cannot compare them keeps them all.

// D_DESC_TIE_END
//   constant: ends a chain.
#define D_DESC_TIE_END        0u

// D_DESC_TIE_NEAR
//   constant: near: each phrase, clause and list with the nearest word that can
// take it: the least sum, over the parts that hold words, of where each starts
// less where the part it is in starts.
#define D_DESC_TIE_NEAR       1u

// D_DESC_TIE_FAR
//   constant: far: the greatest such sum.
#define D_DESC_TIE_FAR        2u

// D_DESC_TIE_FEWER
//   constant: fewer: the fewest constructions.
#define D_DESC_TIE_FEWER      3u

// D_DESC_TIE_MORE
//   constant: more: the most constructions.
#define D_DESC_TIE_MORE       4u

// D_DESC_TIE_SHALLOW
//   constant: shallow: the meaning least nested.
#define D_DESC_TIE_SHALLOW    5u

// D_DESC_TIE_DEEP
//   constant: deep: the meaning most nested.
#define D_DESC_TIE_DEEP       6u

// D_DESC_TIE_ORDER
//   constant: order: the constructions the grammars give first, compared as
// they read the sentence, left to right: it hangs on the order grammars were
// added in.
#define D_DESC_TIE_ORDER      7u

// D_DESC_TIE_RANK
//   constant: rank: the least sum of the constructions' rank=, the order the
// writer tries them in.
#define D_DESC_TIE_RANK       8u

// D_DESC_TIE_KNOWN
//   constant: known: the fewest words no lexicon had.
#define D_DESC_TIE_KNOWN      9u

// D_DESC_TIE_HEARD
//   constant: heard: the most constructions the session has lately read with
// (what echo keeps; d_desc_heard).
#define D_DESC_TIE_HEARD      10u

// D_DESC_TIE_MACHINE
//   constant: machine: the ties' fn_desc_tie.
#define D_DESC_TIE_MACHINE    11u

// D_DESC_TIE_FIRST
//   constant: first: the first as read; always parts.
#define D_DESC_TIE_FIRST      12u

// D_DESC_TIE_RULE_COUNT
//   constant: how many rules there are, D_DESC_TIE_END among them.
#define D_DESC_TIE_RULE_COUNT 13u

// D_DESC_TIES_*
//   constants: what a session does with a tie its receiver does not part.

// D_DESC_TIES_REFUSE
//   constant: refuses it: AMBIGUOUS.
#define D_DESC_TIES_REFUSE   0u

// D_DESC_TIES_RESOLVE
//   constant: parts it by its rules.
#define D_DESC_TIES_RESOLVE  1u

// D_DESC_TIE_CHAIN
//   constant: the most rules a chain holds.
#define D_DESC_TIE_CHAIN ((unsigned)D_CFG_DESC_TIE_CHAIN)

// fn_desc_tie
//   function pointer: the machine rule (D_DESC_TIE_MACHINE), a program's own.
// Given the readings still tied, in the order read, it sets _keep[i] to 1 for
// each it keeps and to 0 for the rest, and returns 0; or it returns nonzero,
// and they are all kept (it cannot tell them apart). One that keeps none
// keeps them all.
typedef int (*fn_desc_tie)(void*                            _context,
                           const struct dj_desc*            _session,
                           const struct dj_desc_reading*    _tied,
                           size_t                           _count,
                           uint8_t*                         _keep);

// dj_desc_ties
//   struct: what a session does with a tie: refuse it or part it, by which
// rules in which order, and whether d_desc_offer offers a reading the rules set
// aside. Its offer is 1 when a reading the rules set aside is offered once
// every reading before it is refused; 0 when it is never offered, as if it were
// not read.
struct dj_desc_ties
{
    uint8_t     accept;                   // D_DESC_TIES_*
    uint8_t     offer;                    // 1 or 0
    uint8_t     count;                    // rules in the chain
    uint8_t     reserved;
    uint8_t     rules[D_DESC_TIE_CHAIN];  // D_DESC_TIE_*, in order
    fn_desc_tie machine;                  // D_DESC_TIE_MACHINE's; NULL
                                          // keeps all
    void*       context;                  // given to it
};

/**
 * @brief Gives the ties the knobs give: D_CFG_DESC_TIES, D_CFG_DESC_TIE_RULES
 *        and D_CFG_DESC_TIE_OFFER, and no machine.
 *
 * @param[out] _ties  the ties.
 * @return D_DESC_OK, or D_DESC_BAD_ARGUMENT for no ties, or when the rules'
 *         text is not a chain (d_desc_ties_parse), and then the chain is near
 *         alone.
 */
int
d_desc_ties_default(
    struct dj_desc_ties* _ties
);

/**
 * @brief Sets a session's ties, from its next reading on.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _ties     the ties, copied.
 * @return D_DESC_OK, or D_DESC_BAD_ARGUMENT, the session unchanged, for an
 *         accept or an offer that is not 0 or 1, a chain past D_DESC_TIE_CHAIN,
 *         or a rule there is not.
 */
int
d_desc_set_ties(
    struct dj_desc*            _session,
    const struct dj_desc_ties* _ties
);

/**
 * @brief A session's ties.
 *
 * @param[in] _session  the session.
 * @return the ties, or `NULL` for no session.
 */
const struct dj_desc_ties*
d_desc_ties(
    const struct dj_desc* _session
);

/**
 * @brief Sets a session's ties as desc's djin holds them: whether to part a
 *        tie, whether to offer a reading set aside, and the chain as text
 *        (d_desc_ties_parse).
 *
 * @note The session's machine is kept.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _accept   D_DESC_TIES_REFUSE or D_DESC_TIES_RESOLVE.
 * @param[in]     _offer    1 to offer a reading the rules set aside, else 0.
 * @param[in]     _rules    the chain's text.
 * @param[in]     _size     its size, in bytes.
 * @return as d_desc_set_ties, or D_DESC_BAD_ARGUMENT for a chain's text that is
 *         not one.
 */
int
d_desc_set_ties_text(
    struct dj_desc* _session,
    unsigned        _accept,
    unsigned        _offer,
    const char*     _rules,
    size_t          _size
);

/**
 * @brief Reads a chain into ties' rules and count: rules' names, any case,
 *        joined by commas, white space around each skipped; "" is no rule.
 *
 * @param[in,out] _ties  the ties.
 * @param[in]     _text  the text.
 * @param[in]     _size  its size, in bytes.
 * @return D_DESC_OK, or D_DESC_BAD_ARGUMENT, _ties unchanged, for a name there
 *         is not, an empty name or a chain past D_DESC_TIE_CHAIN.
 */
int
d_desc_ties_parse(
    struct dj_desc_ties* _ties,
    const char*          _text,
    size_t               _size
);

/**
 * @brief Writes ties' chain as text, its rules' names joined by commas.
 *
 * @param[in]  _ties      the ties.
 * @param[out] _out       where to write.
 * @param[in]  _capacity  _out's size, in bytes.
 * @return the text's length, as snprintf gives it: _capacity or more, it did
 *         not fit; 0 for no ties.
 */
size_t
d_desc_ties_write(
    const struct dj_desc_ties* _ties,
    char*                      _out,
    size_t                     _capacity
);

/**
 * @brief A tie rule's name: "near".
 *
 * @param[in] _rule  D_DESC_TIE_*.
 * @return its name, or "" for none.
 */
const char*
d_desc_tie_name(
    unsigned _rule
);

/**
 * @brief The tie rule a name is, any case.
 *
 * @param[in] _name  the name's bytes.
 * @param[in] _size  how many bytes.
 * @return D_DESC_TIE_*, or D_DESC_TIE_END for none.
 */
unsigned
d_desc_tie_find(
    const char* _name,
    size_t      _size
);

// 3.8    Several receivers, and asking which is meant
//------------------------------------------------------------------------------
//   a sentence offered to a group of receivers, each as d_desc_offer offers a
// reading to one (DS92 A). Where one reading is taken by one receiver, it is
// done; where more than one would take it, or its readings tie and the tie
// rules leave the tie, the sentence could mean more than one thing. With
// asking off, as by default, that is refused, the message naming what it
// could be about. With asking on, the session asks which is meant, in its
// language ("Do you mean todo or chores?"; for a tie, each reading said back),
// and holds the sentence for the next one alone: an answer (a name; what it
// is, "the stack todo", "the second stack", "the second one"; its place, "the
// first", "2"; "both" or "all"; "neither" or "never mind") acts on the
// sentence it answers, and a sentence that is no answer drops the question
// and is read as new. Where asking is on, a question about fewer things than
// the list's bound is answered for each (DS93 A), each answer led by what it
// is about where two are of one kind; a command is always asked about.
//   The words that point (DS95 A): "it" means the one the last sentence was
// about, where one was and it would take the sentence; "this" and "that" are
// asked about; "these", "those", "they" and "them" mean the ones the last
// sentence was about where it was about more than one, else every one that
// would take the sentence: a question about them is answered for each, and a
// command to them is asked once ("Do you mean todo and chores?"), yes doing
// it to each. And asked which it meant (DS94 A), "which one?", "which stack
// do you mean?", "what do you mean?", the session says what its last reply
// was about: "I mean chores."

// D_DESC_CLARIFY_OFF
//   constant: a sentence that could mean more than one thing is refused.
#define D_DESC_CLARIFY_OFF 0u

// D_DESC_CLARIFY_ASK
//   constant: the session asks which is meant.
#define D_DESC_CLARIFY_ASK 1u

/**
 * @brief Sets what a session does with a sentence that could mean more than
 *        one thing, offered to a group.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _mode     D_DESC_CLARIFY_OFF or D_DESC_CLARIFY_ASK.
 * @return D_DESC_OK, or D_DESC_BAD_ARGUMENT for no session or another mode.
 */
int
d_desc_set_clarify(
    struct dj_desc* _session,
    unsigned        _mode
);

/**
 * @brief What a session does with a sentence that could mean more than one
 *        thing (D_CFG_DESC_CLARIFY until set).
 *
 * @param[in] _session  the session.
 * @return D_DESC_CLARIFY_*; D_DESC_CLARIFY_OFF with no session.
 */
unsigned
d_desc_clarify(
    const struct dj_desc* _session
);

/**
 * @brief Sets the list's bound: where the session asks, a question about fewer
 *        things than this is answered for each instead (DS93 A).
 *
 * @param[in,out] _session  the session.
 * @param[in]     _below    the bound, 0 to 255; 0 never lists.
 * @return D_DESC_OK, or D_DESC_BAD_ARGUMENT for no session or a bound past
 *         255.
 */
int
d_desc_set_clarify_list(
    struct dj_desc* _session,
    unsigned        _below
);

/**
 * @brief The list's bound (D_CFG_DESC_CLARIFY_LIST until set).
 *
 * @param[in] _session  the session.
 * @return the bound; 0 with no session.
 */
unsigned
d_desc_clarify_list(
    const struct dj_desc* _session
);

/**
 * @brief Offers a sentence's readings to a group of receivers, as d_desc_offer
 *        offers them to one, and asks which is meant where the session asks;
 *        or, where it holds a question, takes the sentence as its answer.
 *
 * @note The report is the sentence's, read with d_desc_read. Receivers past
 *       D_CFG_DESC_GROUP are offered nothing. The group need not be the same
 *       between a question and its answer, but its order should be: an answer
 *       by place counts in the order the question named.
 *
 * @param[in,out] _session    the session.
 * @param[in]     _text       the sentence, as read.
 * @param[in]     _size       its size in bytes.
 * @param[in]     _receivers  the group, in order.
 * @param[in]     _count      how many.
 * @param[in,out] _report     its report, as for d_desc_offer.
 * @param[out]    _reply      what was said back: what was done, a question, or
 *                            a list's answers, led where two are of a kind.
 * @return D_DESC_OK when done or answered; D_DESC_ASKED when the session asked
 *         which is meant, the question in _reply; D_DESC_AMBIGUOUS where it
 *         does not ask; D_DESC_REFUSED; D_DESC_NOT_MINE when no receiver reads
 *         it; the report's status where it holds no reading; or
 *         D_DESC_BAD_ARGUMENT.
 */
int
d_desc_offer_group(
    struct dj_desc*                       _session,
    const char*                           _text,
    size_t                                _size,
    const struct dj_desc_receiver* const* _receivers,
    size_t                                _count,
    struct dj_desc_report*                _report,
    struct dj_desc_reply*                 _reply
);

/**
 * @brief As d_desc_converse, to a group: each sentence read and offered with
 *        d_desc_offer_group, and its reply put, each term after its lead.
 *
 * @param[in,out] _session    the session.
 * @param[in]     _text       the text.
 * @param[in]     _size       its size in bytes.
 * @param[in]     _receivers  the group, in order.
 * @param[in]     _count      how many.
 * @param[in]     _style      how to write the replies, or NULL for the
 *                            session's default.
 * @param[in]     _put        takes each line of output (desc_facts.h).
 * @param[in,out] _context    the put's own.
 * @return how many sentences failed: a question asked is not a failure; -1
 *         for an argument missing.
 */
int
d_desc_converse_group(
    struct dj_desc*                       _session,
    const char*                           _text,
    size_t                                _size,
    const struct dj_desc_receiver* const* _receivers,
    size_t                                _count,
    const struct dj_desc_style*           _style,
    fn_desc_put                           _put,
    void*                                 _context
);

/**
 * @brief Writes a reply's term after its lead, where it has one: "Todo: I
 *        pushed 8; 8 is on top."; a term that names its receiver, as a
 *        group's reply names it among others of its kind (DS139 C), is said
 *        with it named and no lead: "Todo holds two numbers.", or by its
 *        place where the style's named is D_DESC_NAMED_PLACE: "The first
 *        stack holds two numbers."
 *
 * @param[in,out] _session   the session.
 * @param[in]     _reply     the reply.
 * @param[in]     _index     the term's.
 * @param[in]     _style     how to write it, or NULL for the session's
 *                           default.
 * @param[out]    _out       where to write.
 * @param[in]     _capacity  _out's size, in bytes.
 * @return the text's length, 0 for no term or no room.
 */
size_t
d_desc_say_led(
    struct dj_desc*             _session,
    const struct dj_desc_reply* _reply,
    size_t                      _index,
    const struct dj_desc_style* _style,
    char*                       _out,
    size_t                      _capacity
);

// 3.9    One meaning for each fact
//------------------------------------------------------------------------------
//   A grammar's fold lines, "fold NAME : VARIANT => FACT" (DS137 C), say a
// meaning that says a fact another way and the fact's one meaning: "there are
// no numbers on the stack" folds into "the stack is empty". A reading folds
// each variant into its fact where the session folds, so a receiver sees one
// meaning for each fact, and the reading keeps what was said
// (dj_desc_reading's said); writing folds always, but for the folds the
// style leaves out (dj_desc_style's unfold), so a fact is said as its one
// sentence. A pack's grammar may have folds of its own. A variant's slot may
// name a class, "$1:{noun.kind}" (DS145 C): it binds only a word of that
// category flagged so, or of that domain or one under it, in some layer; and
// a host adds folds of what only it knows as it reads (d_desc_fold_add).

/**
 * @brief Sets whether a session's readings fold a variant's meaning into its
 *        fact's (DS137 C); a receiver that needs the form said sets it off.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _on       1 to fold, 0 not.
 * @return D_DESC_OK, or D_DESC_BAD_ARGUMENT for no session or neither.
 */
int
d_desc_set_fold(
    struct dj_desc* _session,
    unsigned        _on
);

/**
 * @brief Whether a session's readings fold (D_CFG_DESC_FOLD until set).
 *
 * @param[in] _session  the session.
 * @return 1 when they do; 0 when not, or with no session.
 */
unsigned
d_desc_fold(
    const struct dj_desc* _session
);

/**
 * @brief The fact a term says: the term with the grammar's folds applied, so
 *        that a meaning said another way is its fact's, as a reading folds
 *        it and as writing says it ("there are three numbers on the stack"
 *        is "the stack holds three numbers").
 *
 * @param[in,out] _session  the session, whose scratch holds the term until its
 *                          next reading.
 * @param[in]     _term     the term.
 * @return the fact's term; _term itself where no fold applies, the scratch is
 *         spent, or _session is `NULL`.
 */
const struct dj_desc_term*
d_desc_fact(
    struct dj_desc*            _session,
    const struct dj_desc_term* _term
);

/**
 * @brief Adds fold lines a host makes as it reads, "fold NAME : VARIANT =>
 *        FACT" (DS145 C), one for each kind it learns: kept, composed after
 *        every grammar, so that a pack's load or another grammar keeps them,
 *        and leaving the grammar's tables as they are. A text refused leaves
 *        the folds as they were.
 *
 * @param[in,out] _session       the session.
 * @param[in]     _lines         the fold lines, one a line, as a grammar has
 *                               them; blank lines and comments too.
 * @param[in]     _size          its size in bytes.
 * @param[out]    _why           where to say why a line is refused; may be
 *                               `NULL` when _why_capacity is 0.
 * @param[in]     _why_capacity  _why's size in bytes.
 * @return 0; the first bad line's number, a line that is no fold line among
 *         them; or -1 for no session, no text or no memory.
 */
int
d_desc_fold_add(
    struct dj_desc* _session,
    const char*     _lines,
    size_t          _size,
    char*           _why,
    size_t          _why_capacity
);

// 3.10   Reading what is written two ways
//------------------------------------------------------------------------------
/**
 * @brief Sets whether a word's 's reads as "is" as well as the possessive
 *        (DS149 A): "the board's open" read both ways, the grammar choosing,
 *        "is" the first way, or before a noun the possessive (DS211 A); never
 *        written.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _on       1 to read it so, 0 the possessive alone.
 * @return D_DESC_OK, or D_DESC_BAD_ARGUMENT for no session or neither.
 */
int
d_desc_set_noun_is(
    struct dj_desc* _session,
    unsigned        _on
);

/**
 * @brief Whether a word's 's reads as "is" too (D_CFG_DESC_NOUN_IS until set).
 *
 * @param[in] _session  the session.
 * @return 1 when it does; 0 when not, or with no session.
 */
unsigned
d_desc_noun_is(
    const struct dj_desc* _session
);

// 3.11   The reader's tables
//------------------------------------------------------------------------------
//   Step 5's parser reads with LR tables made of the grammar as it is, the
// first time it is read. They are made without the exact pass by default
// (DS147 A), stop at a budget past which the chart reader reads (DS142 C),
// and a grammar text whose lines make a conflict no line declares is taken
// and said, or refused where the session is strict.
/**
 * @brief Sets whether the reader's tables are built with the exact pass, a
 *        second build that marks which conflicts are the grammar's own
 *        (DS147 A): a reading runs the same tables either way, so it is left
 *        out by default.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _on       1 to build with it, 0 without.
 * @return D_DESC_OK, or D_DESC_BAD_ARGUMENT for no session or neither.
 */
int
d_desc_set_lr_exact(
    struct dj_desc* _session,
    unsigned        _on
);

/**
 * @brief Whether the reader's tables are built with the exact pass
 *        (D_CFG_DESC_LR_EXACT until set).
 *
 * @param[in] _session  the session.
 * @return 1 when they are; 0 when not, or with no session.
 */
unsigned
d_desc_lr_exact(
    const struct dj_desc* _session
);

/**
 * @brief The conflicts no line declares in the tables the session reads with
 *        (DS142 C), each said in _why as a pack's check says it, as many as
 *        fit: what d_desc_grammar takes and a pack's load would refuse. The
 *        tables are made where they are not yet. Without the exact pass
 *        (d_desc_set_lr_exact) each of their conflicts is counted as the
 *        grammar's, so LALR(1)'s merged states may add one a pack's IELR(1)
 *        check would not find; with it, none.
 *
 * @param[in,out] _session       the session.
 * @param[out]    _why           where to say them; may be `NULL` when
 *                               _why_capacity is 0.
 * @param[in]     _why_capacity  _why's size in bytes.
 * @return how many there are; -1 for no session, or tables that could not be
 *         made.
 */
int
d_desc_undeclared(
    struct dj_desc* _session,
    char*           _why,
    size_t          _why_capacity
);

/**
 * @brief Sets the most LR items the reader's tables may hold, all together
 *        (DS142 C): past it, a session reads with the chart reader, which
 *        needs no tables, and its report says so (fallback). The readers the
 *        session keeps are made again within it.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _items    the budget; 0 for parsegen's own cap
 *                          (D_CFG_DESC_LR_BUDGET's default).
 * @return D_DESC_OK, or D_DESC_BAD_ARGUMENT for no session.
 */
int
d_desc_set_lr_budget(
    struct dj_desc* _session,
    uint32_t        _items
);

/**
 * @brief The most LR items the reader's tables may hold (D_CFG_DESC_LR_BUDGET
 *        until set).
 *
 * @param[in] _session  the session.
 * @return the budget, 0 for parsegen's own cap; 0 with no session.
 */
uint32_t
d_desc_lr_budget(
    const struct dj_desc* _session
);

/**
 * @brief Sets whether d_desc_grammar refuses a text whose lines make a
 *        conflict no line declares, as a pack's load does (DS142 C), by
 *        IELR(1) tables built as its check builds them, or takes it, and says
 *        it at the first read's report (undeclared) and by d_desc_undeclared,
 *        of the tables it reads with.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _strict   1 to refuse, 0 to take (D_CFG_DESC_GRAMMAR_STRICT's
 *                          default).
 * @return D_DESC_OK, or D_DESC_BAD_ARGUMENT for no session or neither.
 */
int
d_desc_set_grammar_strict(
    struct dj_desc* _session,
    unsigned        _strict
);

/**
 * @brief Whether d_desc_grammar refuses a text whose lines make a conflict
 *        no line declares (D_CFG_DESC_GRAMMAR_STRICT until set).
 *
 * @param[in] _session  the session.
 * @return 1 when it does; 0 when not, or with no session.
 */
unsigned
d_desc_grammar_strict(
    const struct dj_desc* _session
);

// 3.12   A host's build
//------------------------------------------------------------------------------
//   A host built with desc's headers of another day than the library's can
// read a struct at its old size (DS153 A). D_DESC_CHECK() passes the host's
// sizes of desc's public structs, as its headers have them, and the library
// compares them with its own: 0 when all are the same. A struct is added to
// D_DESC_STRUCTS at its end, so that each keeps its place.

// D_DESC_STRUCTS
//   x-macro: each public struct D_DESC_CHECK compares, a row each: _X(name),
// in order.
#define D_DESC_STRUCTS(_X)                                                     \
    _X(dj_desc_part)                                                           \
    _X(dj_desc_reading)                                                        \
    _X(dj_desc_report)                                                         \
    _X(dj_desc_reply)                                                          \
    _X(dj_desc_receiver)                                                       \
    _X(dj_desc_ties)                                                           \
    _X(dj_desc_tally)                                                          \
    _X(dj_desc_evidence)                                                       \
    _X(dj_desc_style)                                                          \
    _X(dj_desc_number)                                                         \
    _X(dj_desc_term)                                                           \
    _X(dj_desc_feature_name)                                                   \
    _X(dj_desc_layout)                                                         \
    _X(dj_desc_entry)                                                          \
    _X(dj_desc_analysis)                                                       \
    _X(dj_desc_source)                                                         \
    _X(dj_desc_profile)                                                        \
    _X(dj_desc_form_spec)                                                      \
    _X(dj_desc_orthography)                                                    \
    _X(dj_desc_letter_class)                                                   \
    _X(dj_desc_head)                                                           \
    _X(dj_desc_rule_test)                                                      \
    _X(dj_desc_rule_step)                                                      \
    _X(dj_desc_rule)                                                           \
    _X(dj_desc_rule_set)                                                       \
    _X(dj_desc_morphology)                                                     \
    _X(dj_desc_language)                                                       \
    _X(dj_desc_meta)                                                           \
    _X(dj_desc_object)                                                         \
    _X(dj_desc_pack_limits)                                                    \
    _X(dj_desc_fact)                                                           \
    _X(dj_desc_machine)                                                        \
    _X(dj_desc_sink)

// D_DESC_SIZE_OF
//   macro: one struct's size, as the host's headers have it, and a comma.
#define D_DESC_SIZE_OF(_name) sizeof(struct _name),

// D_DESC_CHECK
//   macro: how many of desc's public structs the host's headers give another
// size than the library's; 0 when none, -1 where their lists differ.
#define D_DESC_CHECK()                                                         \
    d_desc_check_sizes(NULL,                                                   \
                       0u,                                                     \
                       D_DESC_STRUCTS(D_DESC_SIZE_OF) (size_t)0)

// D_DESC_CHECK_WHY
//   macro: D_DESC_CHECK, the structs that differ named in _why.
#define D_DESC_CHECK_WHY(_why, _capacity)                                      \
    d_desc_check_sizes((_why),                                                 \
                       (_capacity),                                            \
                       D_DESC_STRUCTS(D_DESC_SIZE_OF) (size_t)0)

/**
 * @brief Compares a host's sizes of desc's public structs with the
 *        library's (DS153 A): D_DESC_CHECK and D_DESC_CHECK_WHY call it.
 *
 * @param[out] _why       where to name each struct that differs, with both
 *                        sizes; may be `NULL` when _capacity is 0.
 * @param[in]  _capacity  _why's size in bytes.
 * @param[in]  ...        the host's sizes, as size_t, in D_DESC_STRUCTS'
 *                        order, then (size_t)0.
 * @return how many differ; 0 when none; -1 where the host's list is longer or
 *         shorter than the library's.
 */
int
d_desc_check_sizes(
    char*  _why,
    size_t _capacity,
    ...
);

D_EXTERN_C_END


#endif  // DJINTERP_C_DESC_SESSION_H
