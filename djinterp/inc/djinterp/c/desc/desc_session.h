/*******************************************************************************
* djinterp [c][desc]                                              desc_session.h
*
*   desc: djinterp's natural language. One lexer, one parser and one
* intermediate form for every module and terp that takes words from people:
* rules (gameterp), scenarios and questions (simterp), interfaces (uxoxo),
* descriptions (desc), and the queries of math, dawk and genterp.
*
*   The engine knows no words and no language. It reads a sentence into the
* intermediate form - what the words say, not what they mean to anyone - and
* writes the intermediate form back into words, with one grammar for both, so
* whatever desc can write it can read. A language pack (desc_language.h)
* gives it a language; lexicons (desc_lexicon.h) give it words, in layers that
* merge and split; constructions, read from a grammar's text, pair a pattern of
* words with the term it means.
*
*   A receiver gives the intermediate form its meaning. The session offers a
* sentence's readings to a receiver in rank order; the receiver accepts the
* reading it can mean, refuses one it cannot (saying why), or passes, and it may
* say something back as terms, which the session writes. So a sentence two ways
* ambiguous in words is often one way meant, and a word the reader did not know
* but a receiver needed is met with "Did you mean ...?".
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
*   d_desc_new makes a session for a pack, with its core lexicon and grammar;
* d_desc_use adds a lexicon as a layer; d_desc_read reads one sentence into
* a report of its readings; d_desc_offer offers them to a receiver;
* d_desc_say writes a term; d_desc_converse does all of it for every sentence of
* a text, putting each reply.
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
* it replaced, kept only as the oracle the parser is checked against.
*
* CONFIGURATION
* -------------
*   cfg_desc_session.h.
*
*
* path:      /inc/djinterp/c/desc/desc_session.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.12.08
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  RESULTS
    -------
    1.  D_DESC_* (status)
    2.  dj_desc_part
    3.  dj_desc_reading
    4.  dj_desc_report
2.  RECEIVERS
    ---------
    1.  dj_desc_reply
    2.  fn_desc_accept
    3.  dj_desc_receiver
3.  THE SESSION
    -----------
    1.  Making and freeing
    2.  Words and grammar
    3.  Reading
    4.  Offering
    5.  Writing
    6.  Running a text
    7.  Ties
*/

#ifndef DJINTERP_C_DESC_SESSION_H
#define DJINTERP_C_DESC_SESSION_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "./desc_term.h"        // terms
#include "./desc_calc.h"        // sums, and their values
#include "./desc_pack.h"        // packs
#include "./desc_lexicon.h"     // lexicons
#include "./desc_language.h"    // packs
#include "./desc_style.h"       // styles, evidence
#include "./desc.h"             // fn_desc_put


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  RESULTS
//==============================================================================

// 1.1
// D_DESC_* (status)
//   constants: what a reading or an offer came to.
#define D_DESC_OK              0   // read, or accepted
#define D_DESC_NO_READING      1   // nothing in the grammar reads it
#define D_DESC_AMBIGUOUS       2   // two meanings, and nothing chose
#define D_DESC_REFUSED         3   // read, and refused by its receiver
#define D_DESC_NOT_MINE        4   // a receiver's pass: not for it
#define D_DESC_BUDGET          5   // the reading's budget was spent
#define D_DESC_TOO_LONG        6   // more tokens than D_CFG_DESC_TOKENS
#define D_DESC_BAD_TEXT        7   // a lexicon or grammar not loaded
#define D_DESC_NO_MEMORY       8
#define D_DESC_BAD_ARGUMENT    9

#define D_DESC_REPORT_TEXT D_CFG_DESC_REPORT_TEXT

// 1.2
// dj_desc_part
//   struct: one part of what read a sentence: a construction, or a list
// ({list X and}, {join X ;}), where it stood - tokens [start, end) of the
// sentence as it was read, without its mark - and the part it is in, by its
// index. The whole is part 0, in itself; a part comes after the part it is
// in, and before the parts after it in the sentence. A run's items ({many
// X}) are parts of the construction whose run they are.
struct dj_desc_part
{
    uint32_t name;      // the construction's, a symbol; 0 for a list
    uint16_t start;     // its first token
    uint16_t end;       // the token after its last
    uint16_t parent;    // the part it is in; 0 for the whole
    uint16_t reserved;
};

// 1.3
// dj_desc_reading
//   struct: one reading: its meaning, the construction that read it and its
// parts, how its sentence was written, its penalty, the filler words it
// left out, and its rank among the readings as good. A reading's cost, by
// which readings are ranked, is its penalty and the words it left out, each
// 1 (DS6 A); the penalty says only what was read.
struct dj_desc_reading
{
    const struct dj_desc_term*       meaning;
    const struct dj_desc_part*       parts;   // the whole first; NULL when
                                              // more than D_CFG_DESC_PARTS
    const struct dj_desc_evidence*   seen;    // how its sentence was
                                              // written, as this reading
                                              // reads it (desc_style.h)
    uint32_t                         name;    // the construction's, a
                                              // symbol
    uint16_t                         penalty; // lower reads better: a
                                              // word no lexicon had costs 1
    uint16_t                         part_count;
    uint8_t                          rank;    // among the readings of its
                                              // cost, as the tie's rules
                                              // place it: 0 first; readings
                                              // the rules do not part share
                                              // a rank (section 3.7)
    uint8_t                          left_out;  // filler words it left out
                                                // ("please"), which the
                                                // report's ignored names for
                                                // the first
    uint8_t                          reserved[2];
};

// 1.4
// dj_desc_report
//   struct: what reading one sentence came to: its readings, best first - by
// cost (penalty and words left out), then rank - and how the first saw the
// sentence written. Its terms, parts and evidence last until the session's
// next reading.
struct dj_desc_report
{
    int                       status;
    uint16_t                  count;   // readings kept, best first
    uint16_t                  found;   // readings found, before the cap
    uint16_t                  tied;    // readings kept that mean
                                       // different things at the best
                                       // cost, when two or more; else 0
    uint8_t                   parted;  // the rule that left one of them
                                       // first (D_DESC_TIE_*); 0 if none
                                       // did
    uint8_t                   reserved;
    struct dj_desc_reading    readings[D_CFG_DESC_READINGS];
    struct dj_desc_evidence   seen;    // the first reading's
    uint32_t                  start;   // the sentence, in the text given
    uint32_t                  size;
    uint32_t                  stop;    // where reading stopped, a byte of
                                       // the text, when nothing read it
    char                      message[D_DESC_REPORT_TEXT];
    char                      suggestion[D_DESC_REPORT_TEXT];
    char                      ignored[128];  // words left out to read it,
                                             // the first reading's
    char                      read_as[D_DESC_REPORT_TEXT];  // how the
                                // reading taken would be written, when that
                                // reads cheaper than what was said (L22 A):
                                // "(I read that as: I am ready.)"; "" if not
                                // (d_desc_read_as)
};


//==============================================================================
// 2.  RECEIVERS
//==============================================================================

struct dj_desc;

// 2.1
// dj_desc_reply
//   struct: what a receiver says back: terms to write, in order, and when it
// refuses, why, and the part of the reading it refused.
#define D_DESC_REPLY_TERMS ((unsigned)D_CFG_DESC_REPLY_TERMS)
struct dj_desc_reply
{
    const struct dj_desc_term*   say[D_DESC_REPLY_TERMS];
    uint8_t                      count;
    uint8_t                      reserved[3];
    const struct dj_desc_term*   about;   // refused: the part; may be NULL
    char                         why[D_DESC_REPORT_TEXT];
};

// 2.2
// fn_desc_accept
//   function type: a receiver's one operation. Given a reading's meaning,
// returns D_DESC_OK when it means that (and has acted on it),
// D_DESC_NOT_MINE when it is not something it reads, or D_DESC_REFUSED
// with why in _reply. A receiver that acts must act only on the reading it
// accepts; d_desc_offer asks it whether it would (_dry 1) before telling
// it to (_dry 0), so an ambiguity is found before anything changes.
typedef int (*fn_desc_accept)(void*                          _context,
                              struct dj_desc*                _session,
                              const struct dj_desc_term*     _meaning,
                              int                            _dry,
                              struct dj_desc_reply*          _reply);

// 2.3
// dj_desc_receiver
//   struct: a receiver: its name, its context and its operation, and the
// domain whose senses it takes (L21 A): a word the session's lexicons give
// senses in more than one domain reaches it in this domain's sense, or the
// core's when this domain gives the word none ("container.stack"; NULL for
// the core's alone).
struct dj_desc_receiver
{
    const char*      name;
    void*            context;
    fn_desc_accept   accept;
    const char*      domain;
};


//==============================================================================
// 3.  THE SESSION
//==============================================================================

// 3.1    Making and freeing
//------------------------------------------------------------------------------
// d_desc_new
//   function: a session for a language, with its core lexicon and grammar
// loaded; NULL when they do not load (a fault of the pack) or no memory.
struct dj_desc*   d_desc_new(const struct dj_desc_language* _language);
void              d_desc_free(struct dj_desc* _session);
const struct dj_desc_language* d_desc_language(
    const struct dj_desc* _session
);

// 3.2    Words and grammar
//------------------------------------------------------------------------------
// d_desc_use
//   function: reads through a lexicon of the session's language, above the
// lexicons used before it and below the session's own; it must outlive the
// session. Returns 0, or D_DESC_BAD_ARGUMENT (another language's, or too
// many layers).
int d_desc_use(struct dj_desc*                   _session,
               const struct dj_desc_lexicon*     _lexicon);

// d_desc_unuse
//   function: no longer reads through a lexicon it used (d_desc_use), so that
// the lexicon may be freed before the session. Returns 0, or
// D_DESC_BAD_ARGUMENT for one it does not use.
int d_desc_unuse(struct dj_desc*                 _session,
                 const struct dj_desc_lexicon*   _lexicon);

// d_desc_words
//   function: the session's own lexicon, the top layer: the words its
// receivers define.
struct dj_desc_lexicon* d_desc_words(struct dj_desc* _session);

// d_desc_grammar
//   function: adds a grammar text's constructions (bindings.html has the
// form). Returns 0, or the first bad line's number with why.
int d_desc_grammar(struct dj_desc*     _session,
                   const char*         _text,
                   size_t              _size,
                   char*               _why,
                   size_t              _why_capacity);

// d_desc_grammar_lines
//   function: d_desc_grammar of lines (NULL-ended), a module's grammar
// compiled in. The same lines given again are added once: a module made
// twice in one session does not double its constructions. Returns 0, the
// first bad line's number with why, or -1 (no memory, or more grammars than
// D_CFG_DESC_LEXICONS).
int d_desc_grammar_lines(struct dj_desc*      _session,
                         const char* const*   _lines,
                         char*                _why,
                         size_t               _why_capacity);

// d_desc_known
//   function: 1 when the session reads the text as a word of any of its
// lexicons, in any category and form; 0 when it is a word no lexicon has.
int d_desc_known(const struct dj_desc*     _session,
                 const char*               _text,
                 size_t                    _size);

// 3.3    Reading
//------------------------------------------------------------------------------
// d_desc_read
//   function: reads one sentence, from a copy of its text the session keeps
// until its next reading. Returns the report's status: OK with one
// or more readings (several when they mean different things; a receiver
// may still choose), and the first's read_as; NO_READING with where reading
// stopped, what was expected there and a suggestion when a nearby word
// reads; BUDGET or TOO_LONG.
int d_desc_read(struct dj_desc*            _session,
                const char*                _text,
                size_t                     _size,
                struct dj_desc_report*     _report);

// d_desc_read_as
//   function: L22 A: how a reading of the session's last report would be
// written, said back when it saw past a slip. The reading's meaning is
// written in the session's style, echoing how the sentence was written, and
// that text read apart (its terms are not the report's); when it reads to
// the same meaning as its first, at a lower penalty, the line is the pack's
// D_DESC_MESSAGE_READ_AS with it - "(I read that as: I am ready.)" for "I is
// ready" - and its length is returned. A reading whose cost is only a
// construction's own ("what is on top?") reads no cheaper, and nothing is
// said: 0, with _out "". d_desc_read fills the report's read_as for the
// first reading, d_desc_offer for the one it offers, before the receiver
// acts on it; d_desc_converse puts the line before the reply.
size_t d_desc_read_as(struct dj_desc*                 _session,
                      const struct dj_desc_report*    _report,
                      size_t                          _reading,
                      char*                           _out,
                      size_t                          _capacity);

// D_DESC_READER_CHART, D_DESC_READER_GLR
//   constants: the readers a session reads with. GLR is step 5's parser:
// parsegen's generalized LR parser on the LALR(1) tables of the session's
// grammar, reading S and Q in one parse, a filler word left out at a cost of
// 1 (DS6 A), every grammar desc loads; where nothing reads, it says why
// itself (DS8 A). CHART is the chart reader it replaced, kept only as the
// oracle the parser is checked against: it reads S, then Q, leaves out
// filler words only when nothing reads the sentence with them, at no cost,
// and reads no grammar whose category can begin with itself.
#define D_DESC_READER_CHART   0u
#define D_DESC_READER_GLR     1u

// d_desc_set_reader, d_desc_reader
//   functions: sets the reader a session reads with from its next reading on
// (a session's first is GLR), returning 0, or D_DESC_BAD_ARGUMENT, the
// session unchanged, for a reader there is not or the chart reader for a
// grammar whose category can begin with itself; and the reader that read
// the session's last sentence, or the one set before any. A session told to
// read with the chart reader whose grammar later comes to begin a category
// with itself reads nothing: D_DESC_BAD_ARGUMENT. A build whose parsegen
// grammars cannot allocate reads nothing either: D_DESC_NO_MEMORY.
int      d_desc_set_reader(struct dj_desc* _session, unsigned _reader);
unsigned d_desc_reader(const struct dj_desc* _session);

// d_desc_message, d_desc_message_fill
//   functions: one of the engine's sentences (D_DESC_MESSAGE_*), in the
// session's language, "" where its pack gives none; and that sentence with
// its %s or %lu filled by _word, into _out. A receiver says "I don't know
// the word '%s'." so, in whatever language the session reads.
const char* d_desc_message(const struct dj_desc*     _session,
                           unsigned                  _message);
void        d_desc_message_fill(const struct dj_desc*     _session,
                                unsigned                  _message,
                                const char*               _word,
                                size_t                    _word_size,
                                char*                     _out,
                                size_t                    _capacity);

// d_desc_heard
//   function: how the session's sentences have been written, each one that
// read folded in (d_desc_evidence_fold): the evidence a reply echoes, so
// that it follows the conversation and not only the sentence it answers.
const struct dj_desc_evidence* d_desc_heard(
    const struct dj_desc* _session);

// d_desc_source
//   function: the words a term was read from, as written, out of the
// session's copy of its last reading's text: what a receiver quotes back
// ("I don't know the word 'nubmers'"). Returns their length, as
// d_desc_term_write does; 0 for a term not read.
size_t d_desc_source(const struct dj_desc*          _session,
                     const struct dj_desc_term*     _term,
                     char*                          _out,
                     size_t                         _capacity);

// 3.4    Offering
//------------------------------------------------------------------------------
// d_desc_offer
//   function: offers a report's readings to a receiver, best first, and
// tells it the one it accepts. Two readings it would accept, equally good -
// of one cost and one rank (section 3.7) - are AMBIGUOUS, and it is told
// neither. A reading the tie's rules set aside is offered only when the
// session's ties say so, and then only when every reading before it is
// refused. When it refuses every reading, the
// first refusal is reported, with a suggestion where the refused part holds
// a word no lexicon had and a nearby word would be accepted. A receiver that
// refuses as it acts has its why reported the same way.
int d_desc_offer(struct dj_desc*                    _session,
                 const char*                        _text,
                 size_t                             _size,
                 const struct dj_desc_receiver*     _receiver,
                 struct dj_desc_report*             _report,
                 struct dj_desc_reply*              _reply);

// d_desc_scope_meaning
//   function: a meaning as a receiver of a domain takes it (L21 A): each
// word with senses in other domains (D_DESC_TERM_FLAG_SENSES) in the sense
// of the nearest domain the receiver's is within - "container.stack" is
// within "container" - or in its own sense where none is; the rest as it
// is. d_desc_offer gives each receiver its meaning so, by its domain (NULL:
// the core's). The meaning itself when it holds no senses; NULL when the
// scratch is spent.
const struct dj_desc_term* d_desc_scope_meaning(
                               struct dj_desc*                _session,
                               const struct dj_desc_term*     _meaning,
                               const char*                    _domain);

// 3.5    Writing
//------------------------------------------------------------------------------
// d_desc_say
//   function: writes a term in words, as the style says (NULL: the
// defaults), by the constructions that can say it. Returns the length, as
// d_desc_term_write does; 0 when no construction says it.
size_t d_desc_say(struct dj_desc*                 _session,
                  const struct dj_desc_term*      _term,
                  const struct dj_desc_style*     _style,
                  char*                           _out,
                  size_t                          _capacity);

// 3.6    Running a text
//------------------------------------------------------------------------------
// fn_desc_put (desc.h) takes each line of output; nonzero stops the run.

// d_desc_converse
//   function: reads every sentence of a text (a sentence ends at its mark or
// its line; a line starting with # is a comment), offers each to the
// receiver, and puts each reply, refusal and suggestion, written in the
// style (echoing the conversation, d_desc_heard, where the style says so).
// Returns the number of sentences not accepted.
int d_desc_converse(struct dj_desc*                _session,
                    const char*                    _text,
                    size_t                         _size,
                    const struct dj_desc_receiver* _receiver,
                    const struct dj_desc_style*    _style,
                    fn_desc_put                    _put,
                    void*                          _context);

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
#define D_DESC_TIE_END        0u   // ends a chain
#define D_DESC_TIE_NEAR       1u   // near: each phrase, clause and list with
                                   // the nearest word that can take it: the
                                   // least sum, over the parts that hold
                                   // words, of where each starts less where
                                   // the part it is in starts
#define D_DESC_TIE_FAR        2u   // far: the greatest such sum
#define D_DESC_TIE_FEWER      3u   // fewer: the fewest constructions
#define D_DESC_TIE_MORE       4u   // more: the most constructions
#define D_DESC_TIE_SHALLOW    5u   // shallow: the meaning least nested
#define D_DESC_TIE_DEEP       6u   // deep: the meaning most nested
#define D_DESC_TIE_ORDER      7u   // order: the constructions the grammars
                                   // give first, compared as they read the
                                   // sentence, left to right: it hangs on
                                   // the order grammars were added in
#define D_DESC_TIE_RANK       8u   // rank: the least sum of the
                                   // constructions' rank=, the order the
                                   // writer tries them in
#define D_DESC_TIE_KNOWN      9u   // known: the fewest words no lexicon had
#define D_DESC_TIE_HEARD      10u  // heard: the most constructions the
                                   // session has lately read with (what echo
                                   // keeps; d_desc_heard)
#define D_DESC_TIE_MACHINE    11u  // machine: the ties' fn_desc_tie
#define D_DESC_TIE_FIRST      12u  // first: the first as read; always parts
#define D_DESC_TIE_RULE_COUNT 13u

// D_DESC_TIES_REFUSE, D_DESC_TIES_RESOLVE
//   constants: what a session does with a tie its receiver does not part.
#define D_DESC_TIES_REFUSE   0u  // refuses it: AMBIGUOUS
#define D_DESC_TIES_RESOLVE  1u  // parts it by its rules

// D_DESC_TIE_CHAIN
//   constant: the most rules a chain holds.
#define D_DESC_TIE_CHAIN ((unsigned)D_CFG_DESC_TIE_CHAIN)

// fn_desc_tie
//   function type: the machine rule (D_DESC_TIE_MACHINE), a program's own.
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
// rules in which order, and whether d_desc_offer offers a reading the rules
// set aside.
struct dj_desc_ties
{
    uint8_t        accept;   // D_DESC_TIES_REFUSE or D_DESC_TIES_RESOLVE
    uint8_t        offer;    // 1: a reading the rules set aside is offered
                             // when every reading before it is refused; 0:
                             // it is never offered, as if it were not read
    uint8_t        count;    // rules in the chain
    uint8_t        reserved;
    uint8_t        rules[D_DESC_TIE_CHAIN];  // D_DESC_TIE_*, in order
    fn_desc_tie    machine;  // D_DESC_TIE_MACHINE's; NULL keeps all
    void*          context;  // given to it
};

// d_desc_ties_default
//   function: the ties the knobs give: D_CFG_DESC_TIES, D_CFG_DESC_TIE_RULES
// and D_CFG_DESC_TIE_OFFER, and no machine. Returns 0, or D_DESC_BAD_ARGUMENT
// when the rules' text is not a chain (d_desc_ties_parse), and then the chain
// is near alone.
int d_desc_ties_default(struct dj_desc_ties* _ties);

// d_desc_set_ties, d_desc_ties
//   functions: sets a session's ties for its next reading on, returning 0, or
// D_DESC_BAD_ARGUMENT, the session unchanged, for an accept or an offer that
// is not 0 or 1, a chain past D_DESC_TIE_CHAIN or a rule there is not; and a
// session's ties.
int d_desc_set_ties(struct dj_desc*                _session,
                    const struct dj_desc_ties*     _ties);
const struct dj_desc_ties* d_desc_ties(const struct dj_desc* _session);

// d_desc_set_ties_text
//   function: sets a session's ties as desc's djin holds them: whether to
// part a tie, whether to offer a reading set aside, and the chain as text
// (d_desc_ties_parse). The session's machine is kept. Returns as
// d_desc_set_ties.
int d_desc_set_ties_text(struct dj_desc*     _session,
                         unsigned            _accept,
                         unsigned            _offer,
                         const char*         _rules,
                         size_t              _size);

// d_desc_ties_parse, d_desc_ties_write
//   functions: reads a chain - rules' names, any case, joined by commas, white
// space around each skipped; "" is no rule - into _ties's rules and count;
// and writes a chain as such text, its names joined by commas. Parse returns
// 0, or D_DESC_BAD_ARGUMENT, _ties unchanged, for a name there is not, an
// empty name or a chain past D_DESC_TIE_CHAIN. Write returns the text's
// length, as snprintf does: _capacity or more, it did not fit.
int    d_desc_ties_parse(struct dj_desc_ties*    _ties,
                         const char*             _text,
                         size_t                  _size);
size_t d_desc_ties_write(const struct dj_desc_ties*   _ties,
                         char*                        _out,
                         size_t                       _capacity);

// d_desc_tie_name, d_desc_tie_find
//   functions: a rule's name ("" for none); and the rule a name is, any case
// (D_DESC_TIE_END for none).
const char* d_desc_tie_name(unsigned _rule);
unsigned    d_desc_tie_find(const char* _name, size_t _size);


D_EXTERN_C_END


#endif  // DJINTERP_C_DESC_SESSION_H
