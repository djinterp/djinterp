/*******************************************************************************
* djinterp [desc]                                                  desc_elicit.c
*
*   The word form (desc_elicit.h). The form reads its language's questions
* (elicit.def's lines) once, when made, as strictly as desc_elicit.abnf says
* them, and holds them to what its word's category asks. Each answer is kept
* under its question's name, so that a review row and a Sheet's column can
* name it, and the entry is settled from them. For a verb: the forms the rules
* make, each one people said is wrong replaced by the one they typed, or by
* the flag double where it makes every form they gave; the frames, the fewest
* that let exactly the sentences people accepted, each with the phrases they
* took and the role each marks; refuses=, the phrases any verb may take that
* they did not take (DS37 A). For a noun: its plural, the same way, or the
* flag invariant where it is the word itself; mass or plural-only, by whether
* it is counted; an or a, where people chose otherwise than the language's
* rules; and the sense it is, where the lexicons have more than one. For every
* word, its gloss, only in words a lexicon has (L23 A).
*   The next question is the one whose answer the words already settled
* foresee least: the sum, over its choices, of the entropy of how many of
* those words take each; a question with no such count is worth a bit a
* choice. Likelihood orders questions and never answers one.
*   Once every question is answered, the form loads the settled line into a
* layer of its own, reads through the session the sentences the line decides
* (and those its language gives every word of the category), keeps what does
* not read as judged, and asks people to pick, among them all, those they can
* say: a choice they pick that they had rejected, or one they leave that they
* had accepted, asks the question it came from again. A sentence reads when
* its first reading puts the word where the sentence puts it, as its choice
* says (at "(subj (np {base} ...))"), or anywhere where it says nothing, and
* holds no word desc does not know, whatever its cost (DS104 A).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/desc/desc_elicit.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../inc/djinterp/c/desc/desc_elicit.h"  // corresponding header
// std
#include <stddef.h>  // NULL, size_t
#include <stdio.h>   // snprintf
#include <stdlib.h>  // calloc, free, qsort, strtoul
#include <string.h>  // memchr, memcmp, memcpy, strchr, strcmp, strlen
// djinterp
#include "./desc_internal.h"  // dj_desc, dj_desc_frame,
                              // d_desc_internal_frame_read
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // uint16_t


//==============================================================================
// 1.  THE FORM'S RECORD
//==============================================================================

// 1.1    Limits
//------------------------------------------------------------------------------
// D_INTERNAL_DESC_ELICIT_ITEMS
//   constant: the most lines of each kind a language's questions hold: words,
// asks, choices, roles, marks, phrases and groups, each,
// D_CFG_DESC_ELICIT_LINES (DS102 A).
#define D_INTERNAL_DESC_ELICIT_ITEMS    ((size_t)D_CFG_DESC_ELICIT_LINES)

// D_INTERNAL_DESC_ELICIT_TABLES
//   constant: how many kinds of line a form keeps a table of.
#define D_INTERNAL_DESC_ELICIT_TABLES   7u

// D_INTERNAL_DESC_ELICIT_ANSWERS
//   constant: the most answers a form keeps.
#define D_INTERNAL_DESC_ELICIT_ANSWERS  64u

// D_INTERNAL_DESC_ELICIT_WORD
//   constant: the most bytes of a word, a form or a preposition, its end
// included.
#define D_INTERNAL_DESC_ELICIT_WORD     48u

// D_INTERNAL_DESC_ELICIT_CHECKS
//   constant: the most sentences the form checks at its end.
#define D_INTERNAL_DESC_ELICIT_CHECKS   D_DESC_ELICIT_CHOICES

// D_INTERNAL_DESC_ELICIT_FINDINGS
//   constant: the bytes of what the check found: room for a finding of each
// of a noun's 42 sentences (DS97 A's sweep).
#define D_INTERNAL_DESC_ELICIT_FINDINGS 4096u

// D_INTERNAL_DESC_ELICIT_REST
//   constant: the word that stands for any run of items in a choice's place,
// "(subj (np {base} ...))" (DS104 A).
#define D_INTERNAL_DESC_ELICIT_REST     "..."

// D_INTERNAL_DESC_ELICIT_DEPTH
//   constant: the deepest a reading's meaning is searched for a choice's
// place, which no sentence of a form comes near.
#define D_INTERNAL_DESC_ELICIT_DEPTH    32u

// D_INTERNAL_DESC_ELICIT_SENSES
//   constant: the most entries of a noun's spelling the form tells apart.
#define D_INTERNAL_DESC_ELICIT_SENSES   8u

// 1.2    The questions as read
//------------------------------------------------------------------------------
// dj_internal_desc_slice
//   struct: a part of a question line: where it starts and how long it is.
struct dj_internal_desc_slice
{
    const char* at;
    size_t      n;
};

// dj_internal_desc_pair
//   struct: a question line: a word's, a role's, a phrase's or a group's name
// (a phrase's and a mark's: its preposition), and its text (a mark's: its
// roles, a group's: its prepositions, one space apart), and whether a phrase's
// sentences are said in the perfect; an ask's name and prompt, with its kind,
// its patterns and its choices; a choice's name and text, and where its word
// stands in the sentence's meaning, where it says (DS104 A).
struct dj_internal_desc_pair
{
    struct dj_internal_desc_slice name;
    struct dj_internal_desc_slice text;
    struct dj_internal_desc_slice place;    // a choice's: at "(...)", or
                                            // none
    struct dj_internal_desc_slice pattern;  // an ask's
    struct dj_internal_desc_slice perfect;  // an ask's pattern in the perfect
                                            // (DS68 A)
    unsigned                      kind;     // an ask's: D_DESC_ELICIT_*
    unsigned                      in_perfect;  // a phrase's, or a pattern
                                               // line's: 1 in the perfect
    size_t                        first;    // an ask's first choice
    size_t                        count;    // its choices
};

// dj_internal_desc_questions
//   struct: a language's questions, a table for each kind of line in the
// order of D_INTERNAL_DESC_ELICIT_WORDS to _GROUP.
struct dj_internal_desc_questions
{
    struct dj_internal_desc_pair
        tables[D_INTERNAL_DESC_ELICIT_TABLES][D_INTERNAL_DESC_ELICIT_ITEMS];
    size_t counts[D_INTERNAL_DESC_ELICIT_TABLES];
};

// the kinds of line, in the order of dj_internal_desc_questions's tables, and
// a pattern, which belongs to the ask before it
enum
{
    D_INTERNAL_DESC_ELICIT_WORDS = 0,
    D_INTERNAL_DESC_ELICIT_ASK,
    D_INTERNAL_DESC_ELICIT_CHOICE,
    D_INTERNAL_DESC_ELICIT_ROLE,
    D_INTERNAL_DESC_ELICIT_MARK,
    D_INTERNAL_DESC_ELICIT_PHRASE,
    D_INTERNAL_DESC_ELICIT_GROUP,
    D_INTERNAL_DESC_ELICIT_PATTERN
};

// 1.3    What a category asks
//------------------------------------------------------------------------------
// dj_internal_desc_need
//   struct: an ask a category's form needs: its name past the category's
// ("takes" for verb.takes) and its kind.
struct dj_internal_desc_need
{
    const char* name;
    unsigned    kind;  // D_DESC_ELICIT_*
};

// dj_internal_desc_elicit_seen
//   struct: a question whose sentences the check reads: its name past the
// category's, and which: D_INTERNAL_DESC_ELICIT_ALL its every choice, judged
// as answered; _PICKED those picked; _SETTLED every choice, accepted, once the
// question is answered (a form's sentence shows the form settled).
struct dj_internal_desc_elicit_seen
{
    const char* name;
    unsigned    which;
};

// D_INTERNAL_DESC_ELICIT_ALL
//   constant: the check reads every choice, as judged.
#define D_INTERNAL_DESC_ELICIT_ALL      0u

// D_INTERNAL_DESC_ELICIT_PICKED
//   constant: the check reads the choices picked.
#define D_INTERNAL_DESC_ELICIT_PICKED   1u

// D_INTERNAL_DESC_ELICIT_SETTLED
//   constant: the check reads every choice, accepted, once answered.
#define D_INTERNAL_DESC_ELICIT_SETTLED  2u

// dj_internal_desc_kind
//   struct: a category the form asks about: its category, the start of its
// questions' names, the asks it needs and the questions its check reads.
struct dj_internal_desc_kind
{
    unsigned                            category;  // D_DESC_CATEGORY_*
    const char*                         prefix;    // "verb"
    const struct dj_internal_desc_need* needs;     // NULL name-ended
    const struct dj_internal_desc_elicit_seen* seen;      // NULL name-ended
};

// dj_internal_desc_elicit_verb_needs
//   constant: the asks a verb's form needs.
static const struct dj_internal_desc_need
dj_internal_desc_elicit_verb_needs[] =
{
    { "forms",    D_DESC_ELICIT_PICK },
    { "form",     D_DESC_ELICIT_TYPE },
    { "takes",    D_DESC_ELICIT_PICK },
    { "preps",    D_DESC_ELICIT_PICK },
    { "role",     D_DESC_ELICIT_ONE },
    { "adjuncts", D_DESC_ELICIT_PICK },
    { "stative",  D_DESC_ELICIT_JUDGE },
    { "passive",  D_DESC_ELICIT_JUDGE },
    { "subject",  D_DESC_ELICIT_PICK },
    { "object",   D_DESC_ELICIT_PICK },
    { "gloss",    D_DESC_ELICIT_TYPE },
    { "check",    D_DESC_ELICIT_PICK },
    { NULL,       0u }
};

// dj_internal_desc_elicit_noun_needs
//   constant: the asks a noun's form needs.
static const struct dj_internal_desc_need
dj_internal_desc_elicit_noun_needs[] =
{
    { "count",   D_DESC_ELICIT_PICK },
    { "forms",   D_DESC_ELICIT_PICK },
    { "form",    D_DESC_ELICIT_TYPE },
    { "article", D_DESC_ELICIT_ONE },
    { "sense",   D_DESC_ELICIT_ONE },
    { "type",    D_DESC_ELICIT_PICK },
    { "name",    D_DESC_ELICIT_JUDGE },
    { "gloss",   D_DESC_ELICIT_TYPE },
    { "check",   D_DESC_ELICIT_PICK },
    { NULL,      0u }
};

// dj_internal_desc_elicit_adj_needs
//   constant: the asks an adjective's form needs.
static const struct dj_internal_desc_need
dj_internal_desc_elicit_adj_needs[] =
{
    { "grade",       D_DESC_ELICIT_PICK },
    { "forms",       D_DESC_ELICIT_PICK },
    { "form",        D_DESC_ELICIT_TYPE },
    { "complements", D_DESC_ELICIT_PICK },
    { "gloss",       D_DESC_ELICIT_TYPE },
    { "check",       D_DESC_ELICIT_PICK },
    { NULL,          0u }
};

// dj_internal_desc_elicit_adv_needs
//   constant: the asks an adverb's form needs.
static const struct dj_internal_desc_need
dj_internal_desc_elicit_adv_needs[] =
{
    { "position", D_DESC_ELICIT_PICK },
    { "kind",     D_DESC_ELICIT_ONE },
    { "gloss",    D_DESC_ELICIT_TYPE },
    { "check",    D_DESC_ELICIT_PICK },
    { NULL,       0u }
};

// dj_internal_desc_elicit_verb_seen
//   constant: the questions a verb's check reads: what it takes, every
// sentence, and the phrases it takes, those picked (a preposition not taken
// is no near miss of the verb's own).
static const struct dj_internal_desc_elicit_seen
dj_internal_desc_elicit_verb_seen[] =
{
    { "takes", D_INTERNAL_DESC_ELICIT_ALL },
    { "preps", D_INTERNAL_DESC_ELICIT_PICKED },
    { NULL,    0u }
};

// dj_internal_desc_elicit_noun_seen
//   constant: the questions a noun's check reads: whether it is counted, every
// sentence; its plural, as settled; and its article, the one picked.
static const struct dj_internal_desc_elicit_seen
dj_internal_desc_elicit_noun_seen[] =
{
    { "count",   D_INTERNAL_DESC_ELICIT_ALL },
    { "forms",   D_INTERNAL_DESC_ELICIT_SETTLED },
    { "article", D_INTERNAL_DESC_ELICIT_PICKED },
    { NULL,      0u }
};

// dj_internal_desc_elicit_adj_seen
//   constant: the questions an adjective's check reads: whether it is graded,
// every sentence; and its comparative and superlative, as settled.
static const struct dj_internal_desc_elicit_seen
dj_internal_desc_elicit_adj_seen[] =
{
    { "grade", D_INTERNAL_DESC_ELICIT_ALL },
    { "forms", D_INTERNAL_DESC_ELICIT_SETTLED },
    { NULL,    0u }
};

// dj_internal_desc_elicit_adv_seen
//   constant: the questions an adverb's check reads: where it stands, every
// sentence.
static const struct dj_internal_desc_elicit_seen
dj_internal_desc_elicit_adv_seen[] =
{
    { "position", D_INTERNAL_DESC_ELICIT_ALL },
    { NULL,       0u }
};

// dj_internal_desc_elicit_kinds
//   constant: the categories the form asks about.
static const struct dj_internal_desc_kind
dj_internal_desc_elicit_kinds[] =
{
    { D_DESC_CATEGORY_VERB,
      "verb",
      dj_internal_desc_elicit_verb_needs,
      dj_internal_desc_elicit_verb_seen },
    { D_DESC_CATEGORY_NOUN,
      "noun",
      dj_internal_desc_elicit_noun_needs,
      dj_internal_desc_elicit_noun_seen },
    { D_DESC_CATEGORY_ADJ,
      "adj",
      dj_internal_desc_elicit_adj_needs,
      dj_internal_desc_elicit_adj_seen },
    { D_DESC_CATEGORY_ADV,
      "adv",
      dj_internal_desc_elicit_adv_needs,
      dj_internal_desc_elicit_adv_seen }
};

// D_INTERNAL_DESC_ELICIT_KINDS
//   constant: how many categories the form asks about.
#define D_INTERNAL_DESC_ELICIT_KINDS    4u

// dj_internal_desc_elicit_form_name
//   struct: a form the form asks about: its category, its name among the
// forms question's choices and in a sentence's {NAME}, and its number.
struct dj_internal_desc_elicit_form_name
{
    unsigned    category;  // D_DESC_CATEGORY_*
    const char* name;      // "past"
    unsigned    form;      // D_DESC_WORD_FORM_*
};

// dj_internal_desc_elicit_forms
//   constant: the forms the form asks about, each category's together: a
// verb's s, past, participle and -ing; a noun's plural; an adjective's
// comparative and superlative (DS61 A).
static const struct dj_internal_desc_elicit_form_name
dj_internal_desc_elicit_forms[] =
{
    { D_DESC_CATEGORY_VERB, "s",           D_DESC_WORD_FORM_S },
    { D_DESC_CATEGORY_VERB, "past",        D_DESC_WORD_FORM_PAST },
    { D_DESC_CATEGORY_VERB, "part",        D_DESC_WORD_FORM_PARTICIPLE },
    { D_DESC_CATEGORY_VERB, "ing",         D_DESC_WORD_FORM_ING },
    { D_DESC_CATEGORY_NOUN, "plural",      D_DESC_WORD_FORM_PLURAL },
    { D_DESC_CATEGORY_ADJ,  "comparative", D_DESC_WORD_FORM_COMPARATIVE },
    { D_DESC_CATEGORY_ADJ,  "superlative", D_DESC_WORD_FORM_SUPERLATIVE }
};

// D_INTERNAL_DESC_ELICIT_FORMS
//   constant: how many forms the form asks about, of every category; as a
// form's index, none.
#define D_INTERNAL_DESC_ELICIT_FORMS    7u

// 1.4    The form
//------------------------------------------------------------------------------
// dj_internal_desc_answer
//   struct: an answer kept: its question's name and what was said.
struct dj_internal_desc_answer
{
    char name[D_DESC_ELICIT_NAME];
    char text[D_DESC_ELICIT_TEXT];
};

// dj_internal_desc_check
//   struct: a sentence the form checks at its end: its text, the question it
// came from ("" for one the language gives every word of the category),
// whether people accepted it, and how desc read it: whether its first reading
// puts the word where the sentence puts it and holds no word desc does not
// know (DS104 A), whether it read at all, and that reading's cost.
struct dj_internal_desc_check
{
    char     text[D_DESC_ELICIT_TEXT];
    char     from[D_DESC_ELICIT_NAME];
    int      accepted;
    int      reads;     // 1: read as the sentence says
    int      read;      // 1: a reading at all
    unsigned cost;      // the first reading's penalty
};

// dj_desc_elicit
//   struct: a form: its session and word, its language's questions, and its
// answers.
struct dj_desc_elicit
{
    struct dj_desc*                     session;
    struct dj_desc_lexicon*             scratch;     // the word as settled
                                                     // so far
    const struct dj_internal_desc_kind* kind;        // its category's
    const struct dj_desc_entry*         now;         // the entry as last
                                                     // made, in scratch
    char                                lemma[D_INTERNAL_DESC_ELICIT_WORD];
    struct dj_desc_entry                had;         // its entry in the
                                                     // session's layers, or
                                                     // its lemma alone
    char                                ruled[D_INTERNAL_DESC_ELICIT_FORMS]
                                             [D_INTERNAL_DESC_ELICIT_WORD];
                                                     // an adjective's forms
                                                     // as the rules make
                                                     // them, "" for none
    const struct dj_desc_entry*         senses[D_INTERNAL_DESC_ELICIT_SENSES];
    size_t                              sense_count; // a noun's, by layer
    struct dj_internal_desc_questions   q;
    char                                preps[D_DESC_ELICIT_CHOICES]
                                             [D_INTERNAL_DESC_ELICIT_WORD];
    size_t                              prep_count;  // a frame's
                                                     // prepositions
    char                                free_[D_DESC_ELICIT_CHOICES]
                                             [D_INTERNAL_DESC_ELICIT_WORD];
    size_t                              free_count;  // the adjunct lines'
    struct dj_internal_desc_answer      answers[D_INTERNAL_DESC_ELICIT_ANSWERS];
    size_t                              answer_count;
    struct dj_internal_desc_check       checks[D_INTERNAL_DESC_ELICIT_CHECKS];
    size_t                              check_count;
    int                                 checked;     // 1: the check agreed
    char                                findings
                                            [D_INTERNAL_DESC_ELICIT_FINDINGS];
    struct dj_desc_elicit_question      asked;       // the last question
                                                     // given
    int                                 pending;     // 1: it awaits its
                                                     // answer
};


//==============================================================================
// 2.  TEXT
//==============================================================================

/**
 * @brief Whether a slice is a C string's text.
 *
 * @param[in] _s     the slice.
 * @param[in] _text  the text.
 * @return 1 when it is, else 0.
 */
static
int
d_internal_desc_elicit_is(
    struct dj_internal_desc_slice _s,
    const char*                   _text
)
{
    return ( (strlen(_text) == _s.n) &&
             (memcmp(_s.at,
                     _text,
                     _s.n) == 0) );
}

/**
 * @brief Appends text to a buffer, as much as fits, keeping it ended.
 *
 * @param[out]    _out       the buffer, or NULL to count alone.
 * @param[in]     _capacity  its size in bytes.
 * @param[in,out] _at        the bytes asked for so far.
 * @param[in]     _text      the text.
 * @param[in]     _n         its size in bytes.
 */
static
void
d_internal_desc_elicit_put(
    char*       _out,
    size_t      _capacity,
    size_t*     _at,
    const char* _text,
    size_t      _n
)
{
    // what fits, where there is a buffer
    if ( (_out != NULL)     &&
         (_capacity != 0u)  &&
         (*_at < _capacity - 1u) )
    {
        const size_t room = _capacity - 1u - *_at;
        const size_t k    = (_n < room) ? _n : room;

        memcpy(_out + *_at,
               _text,
               k);
        _out[*_at + k] = '\0';
    }

    *_at += _n;

    return;
}

/**
 * @brief Appends a C string to a buffer (d_internal_desc_elicit_put).
 *
 * @param[out]    _out       the buffer, or NULL to count alone.
 * @param[in]     _capacity  its size in bytes.
 * @param[in,out] _at        the bytes asked for so far.
 * @param[in]     _text      the text.
 */
static
void
d_internal_desc_elicit_puts(
    char*       _out,
    size_t      _capacity,
    size_t*     _at,
    const char* _text
)
{
    d_internal_desc_elicit_put(_out,
                               _capacity,
                               _at,
                               _text,
                               strlen(_text));

    return;
}

/**
 * @brief Writes why something was refused, when there is room for it.
 *
 * @param[out] _why       the buffer, or NULL.
 * @param[in]  _capacity  its size in bytes.
 * @param[in]  _text      why.
 * @param[in]  _what      what it was about, or NULL.
 * @return 1, what a refused answer returns.
 */
static
int
d_internal_desc_elicit_why(
    char*       _why,
    size_t      _capacity,
    const char* _text,
    const char* _what
)
{
    size_t at = 0u;

    // no buffer for why
    if ( (_why == NULL) ||
         (_capacity == 0u) )
    {
        return 1;
    }

    _why[0] = '\0';
    d_internal_desc_elicit_puts(_why,
                                _capacity,
                                &at,
                                _text);

    // and what it was about, where there is something
    if (_what != NULL)
    {
        d_internal_desc_elicit_puts(_why,
                                    _capacity,
                                    &at,
                                    ": '");
        d_internal_desc_elicit_puts(_why,
                                    _capacity,
                                    &at,
                                    _what);
        d_internal_desc_elicit_puts(_why,
                                    _capacity,
                                    &at,
                                    "'");
    }

    return 1;
}

/**
 * @brief The name a question of the form's category has: the category's
 *        prefix, a dot and the rest ("verb" and "takes": "verb.takes").
 *
 * @param[in]  _form  the form.
 * @param[in]  _rest  the name past the category's.
 * @param[out] _out   where to write: D_DESC_ELICIT_NAME bytes.
 * @return _out.
 */
static
const char*
d_internal_desc_elicit_name(
    const struct dj_desc_elicit* _form,
    const char*                  _rest,
    char*                        _out
)
{
    (void)snprintf(_out,
                   D_DESC_ELICIT_NAME,
                   "%s.%s",
                   _form->kind->prefix,
                   _rest);

    return _out;
}


//==============================================================================
// 3.  THE QUESTIONS, READ
//==============================================================================

// 3.1    A line's parts
//------------------------------------------------------------------------------
/**
 * @brief Whether a byte is one a name has: a small letter, a digit or "_".
 *
 * @param[in] _c  the byte.
 * @return 1 when it is, else 0.
 */
static
int
d_internal_desc_elicit_name_char(
    unsigned char _c
)
{
    return ( ( (_c >= 'a') &&
               (_c <= 'z') )  ||
             ( (_c >= '0') &&
               (_c <= '9') )  ||
             (_c == '_') );
}

/**
 * @brief Whether a word is a name, as desc_elicit.abnf says one: a small
 *        letter, then small letters, digits and "_"; or, with _joins, such
 *        names joined by one of its bytes ("verb.takes", "obj+that").
 *
 * @param[in] _s      the word.
 * @param[in] _joins  the bytes that may join names, or "".
 * @return 1 when it is, else 0.
 */
static
int
d_internal_desc_elicit_named_so(
    struct dj_internal_desc_slice _s,
    const char*                   _joins
)
{
    int start = 1;

    // each byte of the name
    for (size_t i = 0; i < _s.n; ++i)
    {
        const unsigned char c = (unsigned char)_s.at[i];

        // its first: a small letter
        if (start)
        {
            // anything else
            if ( (c < 'a') ||
                 (c > 'z') )
            {
                return 0;
            }

            start = 0;
        }
        else if ( (c != '\0') &&
                  (strchr(_joins,
                          (int)c) != NULL) )
        {
            start = 1;
        }
        else if (!d_internal_desc_elicit_name_char(c))
        {
            return 0;
        }
    }

    return ( (_s.n != 0u) &&
             (!start) );
}

/**
 * @brief Whether a word is a word of the language, as a preposition is: a
 *        small letter or one past ASCII, then those, "-" and "'".
 *
 * @param[in] _s  the word.
 * @return 1 when it is, else 0.
 */
static
int
d_internal_desc_elicit_lang_word(
    struct dj_internal_desc_slice _s
)
{
    // each byte of the word
    for (size_t i = 0; i < _s.n; ++i)
    {
        const unsigned char c      = (unsigned char)_s.at[i];
        const int           letter = ( ( (c >= 'a') &&
                                         (c <= 'z') ) ||
                                       (c >= 0x80u) );

        // a non-letter, first or other than a hyphen or apostrophe
        if ( (!letter) &&
             ( (i == 0u) ||
               ( (c != '-') &&
                 (c != '\'') ) ) )
        {
            return 0;
        }
    }

    return _s.n != 0u;
}

/**
 * @brief Whether a quoted text's bytes are those a text may hold: none of a
 *        quote, a backslash or a control byte, and a brace only around a
 *        slot's name, {NAME} or {NAME?}.
 *
 * @param[in] _s  the text, its quotes off.
 * @return 1 when they are, else 0.
 */
static
int
d_internal_desc_elicit_text_ok(
    struct dj_internal_desc_slice _s
)
{
    // each byte of the text, its slots checked
    for (size_t i = 0; i < _s.n; ++i)
    {
        const unsigned char c = (unsigned char)_s.at[i];

        // a slot: its name up to the closing brace
        if (c == '{')
        {
            const char* close = (const char*)memchr(_s.at + i,
                                                    '}',
                                                    _s.n - i);
            struct dj_internal_desc_slice slot = { _s.at + i + 1u, 0u };

            // a slot not closed
            if (close == NULL)
            {
                return 0;
            }

            slot.n = (size_t)(close - slot.at);

            // a ? at its end: may be left out
            if ( (slot.n > 1u) &&
                 (slot.at[slot.n - 1u] == '?') )
            {
                --slot.n;
            }

            // a slot of no name
            if (!d_internal_desc_elicit_named_so(slot,
                                                 ""))
            {
                return 0;
            }

            i = (size_t)(close - _s.at);
        }
        else if ( (c < 0x20u)   ||
                  (c == 0x7Fu)  ||
                  (c == '"')    ||
                  (c == '\\')   ||
                  (c == '}') )
        {
            return 0;
        }
    }

    return 1;
}

/**
 * @brief The next part of a question line: a word, up to white space, or a
 *        text in double quotes, its quotes off, which white space or the
 *        line's end must follow.
 *
 * @param[in,out] _at   where to read from; moved past the part.
 * @param[out]    _out  the part.
 * @return 1 for a word; 2 for a text; 0 at the line's end; -1 for a quote not
 *         closed, or one something follows.
 */
static
int
d_internal_desc_elicit_token(
    const char**                   _at,
    struct dj_internal_desc_slice* _out
)
{
    const char* p = *_at;

    // the spaces before the token
    while ( (*p == ' ') ||
            (*p == '\t') )
    {
        ++p;
    }

    *_at = p;

    // nothing left
    if (*p == '\0')
    {
        return 0;
    }

    // a quoted token: up to its quote
    if (*p == '"')
    {
        const char* end = strchr(p + 1,
                                 '"');

        // no closing quote, or none followed by a space or the end
        if ( (end == NULL) ||
             ( (end[1] != '\0')  &&
               (end[1] != ' ')   &&
               (end[1] != '\t') ) )
        {
            return -1;
        }

        _out->at = p + 1;
        _out->n  = (size_t)(end - p - 1);
        *_at     = end + 1;

        return 2;
    }

    _out->at = p;

    // else up to a space
    while ( (*p != '\0')  &&
            (*p != ' ')   &&
            (*p != '\t') )
    {
        ++p;
    }

    _out->n = (size_t)(p - _out->at);
    *_at    = p;

    return 1;
}

/**
 * @brief A question kind's name as a D_DESC_ELICIT_* kind.
 *
 * @param[in] _s  the name.
 * @return the kind, or 0 for none.
 */
static
unsigned
d_internal_desc_elicit_kind(
    struct dj_internal_desc_slice _s
)
{
    static const char* const names[] =
    {
        "judge",
        "pick",
        "one",
        "type"
    };

    // each kind's name, for this one
    for (unsigned i = 0u; i < 4u; ++i)
    {
        if (d_internal_desc_elicit_is(_s,
                                      names[i]))
        {
            return i + 1u;
        }
    }

    return 0u;
}

/**
 * @brief A line's kind, by its first word: an index of the form's tables, or
 *        D_INTERNAL_DESC_ELICIT_PATTERN.
 *
 * @param[in] _s  the first word.
 * @return the kind, or -1 for none.
 */
static
int
d_internal_desc_elicit_line_kind(
    struct dj_internal_desc_slice _s
)
{
    static const char* const names[] =
    {
        "word",
        "ask",
        "choice",
        "role",
        "mark",
        "phrase",
        "group",
        "pattern"
    };

    // each line kind's name, for this one
    for (int i = 0; i < 8; ++i)
    {
        if (d_internal_desc_elicit_is(_s,
                                      names[i]))
        {
            return i;
        }
    }

    return -1;
}

// 3.2    A line
//------------------------------------------------------------------------------
/**
 * @brief Reads a line's text, a quoted one that holds only what a text may.
 *
 * @param[in,out] _at   where to read from.
 * @param[out]    _out  the text.
 * @return NULL when read, else why not.
 */
static
const char*
d_internal_desc_elicit_text(
    const char**                   _at,
    struct dj_internal_desc_slice* _out
)
{
    const int got = d_internal_desc_elicit_token(_at,
                                                 _out);

    // no quoted text
    if (got != 2)
    {
        return (got < 0) ? "a quote not closed, or with no space after it"
                         : "a line with no quoted text where it needs one";
    }

    return d_internal_desc_elicit_text_ok(*_out)
           ? NULL
           : "a text with a quote, a backslash, a control byte, or a brace "
             "that is no {NAME}";
}

/**
 * @brief Reads the words that end a mark or a group line: one or more, each
 *        a name (a mark's roles) or a word of the language (a group's
 *        prepositions), kept as the text from the first to the last.
 *
 * @param[in,out] _at     where to read from.
 * @param[in]     _names  1 for names, 0 for words of the language.
 * @param[out]    _out    the words.
 * @return NULL when read, else why not.
 */
static
const char*
d_internal_desc_elicit_list(
    const char**                   _at,
    int                            _names,
    struct dj_internal_desc_slice* _out
)
{
    struct dj_internal_desc_slice w   = { NULL, 0u };
    int                           got = d_internal_desc_elicit_token(_at,
                                                                     &w);

    _out->at = *_at;
    _out->n  = 0u;

    // each word of the list
    while (got != 0)
    {
        // a word that is no name, or no language word
        if ( (got != 1)                                  ||
             ( (_names) &&
               (!d_internal_desc_elicit_named_so(w,
                                                 "")) )  ||
             ( (!_names) &&
               (!d_internal_desc_elicit_lang_word(w)) ) )
        {
            return _names ? "a mark's roles are names"
                          : "a group's prepositions are words of the "
                            "language";
        }

        // the first: where the list starts
        if (_out->n == 0u)
        {
            _out->at = w.at;
        }

        _out->n = (size_t)(w.at + w.n - _out->at);
        got     = d_internal_desc_elicit_token(_at,
                                               &w);
    }

    return (_out->n == 0u) ? "a mark or a group line names nothing" : NULL;
}

/**
 * @brief Reads the word "perfect" where a line may have it (DS68 A), before a
 *        pattern's text or after a phrase's; a token that is not it is left
 *        to be read.
 *
 * @param[in,out] _at  where to read from: past the word, where it is there.
 * @param[out]    _p   the fields: in_perfect set to 1 where it is.
 */
static
void
d_internal_desc_elicit_perfect(
    const char**                  _at,
    struct dj_internal_desc_pair* _p
)
{
    struct dj_internal_desc_slice w    = { NULL, 0u };
    const char*                   from = *_at;

    // the word, and nothing else, taken
    if ( (d_internal_desc_elicit_token(_at,
                                       &w) == 1) &&
         (d_internal_desc_elicit_is(w,
                                    "perfect")) )
    {
        _p->in_perfect = 1u;

        return;
    }

    *_at = from;

    return;
}

/**
 * @brief Reads the place a choice may have after its text (DS104 A): the word
 *        "at", then a quoted text; a token that is not "at" is left to be
 *        read.
 *
 * @param[in,out] _at  where to read from: past the place, where it is there.
 * @param[out]    _p   the fields: place set where it is.
 * @return NULL when read or not there, else why not.
 */
static
const char*
d_internal_desc_elicit_place(
    const char**                  _at,
    struct dj_internal_desc_pair* _p
)
{
    struct dj_internal_desc_slice w    = { NULL, 0u };
    const char*                   from = *_at;

    // no "at": nothing to read
    if ( (d_internal_desc_elicit_token(_at,
                                       &w) != 1) ||
         (!d_internal_desc_elicit_is(w,
                                     "at")) )
    {
        *_at = from;

        return NULL;
    }

    return d_internal_desc_elicit_text(_at,
                                       &_p->place);
}

/**
 * @brief Reads a line's fields past its kind, as its kind has them: a word's,
 *        a role's or a choice's name and text; an ask's name, kind and text;
 *        a pattern's text, "perfect" before it or not; a phrase's preposition
 *        and text, "perfect" after it or not; a mark's preposition and roles;
 *        a group's name and prepositions; then the line's end.
 *
 * @param[in]  _kind  the line's kind.
 * @param[in]  _at    the line past its kind.
 * @param[out] _p     the fields.
 * @return NULL when read, else why not.
 */
static
const char*
d_internal_desc_elicit_fields(
    int                           _kind,
    const char*                   _at,
    struct dj_internal_desc_pair* _p
)
{
    struct dj_internal_desc_slice end  = { NULL, 0u };
    const char*                   bad  = NULL;
    const int                     lang =
        ( (_kind == D_INTERNAL_DESC_ELICIT_MARK) ||
          (_kind == D_INTERNAL_DESC_ELICIT_PHRASE) );

    // an ask, choice, mark or group: its name first
    if (_kind != D_INTERNAL_DESC_ELICIT_PATTERN)
    {
        const char* joins = (_kind == D_INTERNAL_DESC_ELICIT_ASK)    ? "."
                          : (_kind == D_INTERNAL_DESC_ELICIT_CHOICE) ? "+"
                                                                     : "";

        // no name, or one that is no word
        if ( (d_internal_desc_elicit_token(&_at,
                                           &_p->name) != 1)     ||
             ( (lang) &&
               (!d_internal_desc_elicit_lang_word(_p->name)) )  ||
             ( (!lang) &&
               (!d_internal_desc_elicit_named_so(_p->name,
                                                 joins)) ) )
        {
            return lang ? "a preposition that is no word of the language"
                        : "a name that is no name";
        }
    }

    // an ask: its kind
    if (_kind == D_INTERNAL_DESC_ELICIT_ASK)
    {
        struct dj_internal_desc_slice k = { NULL, 0u };

        // no kind, or one that is none
        if ( (d_internal_desc_elicit_token(&_at,
                                           &k) != 1) ||
             ((_p->kind = d_internal_desc_elicit_kind(k)) == 0u) )
        {
            return "a question of no kind: judge, pick, one or type";
        }
    }

    // a mark or group: its list
    if ( (_kind == D_INTERNAL_DESC_ELICIT_MARK) ||
         (_kind == D_INTERNAL_DESC_ELICIT_GROUP) )
    {
        return d_internal_desc_elicit_list(&_at,
                                           _kind == D_INTERNAL_DESC_ELICIT_MARK,
                                           &_p->text);
    }

    // a pattern in the perfect says so before its text
    if (_kind == D_INTERNAL_DESC_ELICIT_PATTERN)
    {
        d_internal_desc_elicit_perfect(&_at,
                                       _p);
    }

    // else its quoted text
    if ((bad = d_internal_desc_elicit_text(&_at,
                                           &_p->text)) != NULL)
    {
        return bad;
    }

    // a phrase in the perfect says so after its text
    if (_kind == D_INTERNAL_DESC_ELICIT_PHRASE)
    {
        d_internal_desc_elicit_perfect(&_at,
                                       _p);
    }

    // a choice may say where its word stands, after its text
    if ( (_kind == D_INTERNAL_DESC_ELICIT_CHOICE) &&
         ((bad = d_internal_desc_elicit_place(&_at,
                                              _p)) != NULL) )
    {
        return bad;
    }

    return (d_internal_desc_elicit_token(&_at,
                                         &end) != 0)
           ? "more on a line than its kind has"
           : NULL;
}

/**
 * @brief Gives an ask the pattern a pattern line holds: its pattern in the
 *        perfect where the line says "perfect" (DS68 A), else its plain one.
 *
 * @param[in,out] _ask   the ask before the line.
 * @param[in]     _line  the pattern line's fields.
 */
static
void
d_internal_desc_elicit_pattern(
    struct dj_internal_desc_pair*       _ask,
    const struct dj_internal_desc_pair* _line
)
{
    // in the perfect, or plain
    if (_line->in_perfect != 0u)
    {
        _ask->perfect = _line->text;
    }
    else
    {
        _ask->pattern = _line->text;
    }

    return;
}

/**
 * @brief Reads one question line into the questions' tables: a word, an ask,
 *        a choice or a pattern of the ask before it, a role, a mark, a phrase
 *        or a group.
 *
 * @param[in,out] _q     the questions.
 * @param[in]     _line  the line.
 * @return NULL when read, else why not.
 */
static
const char*
d_internal_desc_elicit_line(
    struct dj_internal_desc_questions* _q,
    const char*                        _line
)
{
    struct dj_internal_desc_slice first = { NULL, 0u };
    struct dj_internal_desc_pair  p;  // filled before it is read
    const char*                   at    = _line;
    const char*                   bad   = NULL;
    const size_t                  asks  =
        _q->counts[D_INTERNAL_DESC_ELICIT_ASK];
    int                           kind  = -1;

    memset(&p,
           0,
           sizeof(p));

    // a line that begins with white space
    if ( (_line[0] == ' ') ||
         (_line[0] == '\t') )
    {
        return "a line that begins with white space";
    }

    // an empty line
    if (d_internal_desc_elicit_token(&at,
                                     &first) == 0)
    {
        return NULL;
    }

    // a line that is no question line
    if ((kind = d_internal_desc_elicit_line_kind(first)) < 0)
    {
        return "a line that is no question line";
    }

    // a choice or pattern before any ask
    if ( ( (kind == D_INTERNAL_DESC_ELICIT_CHOICE) ||
           (kind == D_INTERNAL_DESC_ELICIT_PATTERN) ) &&
         (asks == 0u) )
    {
        return "a choice or a pattern after no question";
    }

    // its fields refused
    if ((bad = d_internal_desc_elicit_fields(kind,
                                             at,
                                             &p)) != NULL)
    {
        return bad;
    }

    // a pattern: the last ask's, plain or in the perfect
    if (kind == D_INTERNAL_DESC_ELICIT_PATTERN)
    {
        d_internal_desc_elicit_pattern(
            &_q->tables[D_INTERNAL_DESC_ELICIT_ASK][asks - 1u],
            &p);

        return NULL;
    }

    // more lines of a kind than a form holds
    if (_q->counts[kind] >= D_INTERNAL_DESC_ELICIT_ITEMS)
    {
        return "more lines of a kind than a form holds";
    }

    // a name, text or place too long
    if ( (p.text.n >= D_DESC_ELICIT_TEXT)   ||
         (p.place.n >= D_DESC_ELICIT_TEXT)  ||
         (p.name.n >= D_DESC_ELICIT_NAME) )
    {
        return "a name or a text longer than a form holds";
    }

    // an ask: its choices start here
    if (kind == D_INTERNAL_DESC_ELICIT_ASK)
    {
        p.first = _q->counts[D_INTERNAL_DESC_ELICIT_CHOICE];
    }

    // a choice: one more of the last ask's
    if (kind == D_INTERNAL_DESC_ELICIT_CHOICE)
    {
        struct dj_internal_desc_pair* a =
            &_q->tables[D_INTERNAL_DESC_ELICIT_ASK][asks - 1u];

        // more choices than a question holds
        if (a->count >= D_DESC_ELICIT_CHOICES)
        {
            return "more choices than a question holds";
        }

        ++a->count;
    }

    _q->tables[kind][_q->counts[kind]++] = p;

    return NULL;
}

/**
 * @brief Reads a language's questions, every line
 *        (d_internal_desc_elicit_line).
 *
 * @param[out] _q             the questions, emptied first.
 * @param[in]  _elicit        the lines, NULL-ended.
 * @param[out] _why           which line did not read, and why; may be NULL.
 * @param[in]  _why_capacity  _why's size in bytes.
 * @return 0 when every line reads, else -1.
 */
static
int
d_internal_desc_elicit_read_all(
    struct dj_internal_desc_questions* _q,
    const char* const*                 _elicit,
    char*                              _why,
    size_t                             _why_capacity
)
{
    memset(_q,
           0,
           sizeof(*_q));

    // each line of the questions
    for (size_t i = 0; _elicit[i] != NULL; ++i)
    {
        const char* bad = d_internal_desc_elicit_line(_q,
                                                      _elicit[i]);

        // one refused: why, and its number
        if (bad != NULL)
        {
            if ( (_why != NULL) &&
                 (_why_capacity != 0u) )
            {
                (void)snprintf(_why,
                               _why_capacity,
                               "question line %lu: %s",
                               (unsigned long)(i + 1u),
                               bad);
            }

            return -1;
        }
    }

    return 0;
}

// 3.3    Finding lines
//------------------------------------------------------------------------------
/**
 * @brief An ask by its name.
 *
 * @param[in] _form  the form.
 * @param[in] _name  the name.
 * @return the ask, or NULL.
 */
static
const struct dj_internal_desc_pair*
d_internal_desc_elicit_ask(
    const struct dj_desc_elicit* _form,
    const char*                  _name
)
{
    const struct dj_internal_desc_pair* asks =
        _form->q.tables[D_INTERNAL_DESC_ELICIT_ASK];

    // each ask, for the one named
    for (size_t i = 0; i < _form->q.counts[D_INTERNAL_DESC_ELICIT_ASK]; ++i)
    {
        if (d_internal_desc_elicit_is(asks[i].name,
                                      _name))
        {
            return &asks[i];
        }
    }

    return NULL;
}

/**
 * @brief An ask of the form's category, by its name past the category's.
 *
 * @param[in] _form  the form.
 * @param[in] _rest  the name past the category's: "takes".
 * @return the ask, or NULL.
 */
static
const struct dj_internal_desc_pair*
d_internal_desc_elicit_own(
    const struct dj_desc_elicit* _form,
    const char*                  _rest
)
{
    char name[D_DESC_ELICIT_NAME] = { 0 };

    return d_internal_desc_elicit_ask(_form,
                                      d_internal_desc_elicit_name(_form,
                                                                  _rest,
                                                                  name));
}

/**
 * @brief A line of a table by its name: a word, a role, a mark, a phrase or a
 *        group.
 *
 * @param[in] _form  the form.
 * @param[in] _kind  the table: D_INTERNAL_DESC_ELICIT_*.
 * @param[in] _name  the name.
 * @param[in] _n     its size in bytes.
 * @return the line, or NULL.
 */
static
const struct dj_internal_desc_pair*
d_internal_desc_elicit_named(
    const struct dj_desc_elicit* _form,
    int                          _kind,
    const char*                  _name,
    size_t                       _n
)
{
    // each line of the kind, for the one named
    for (size_t i = 0; i < _form->q.counts[_kind]; ++i)
    {
        const struct dj_internal_desc_pair* p = &_form->q.tables[_kind][i];

        if ( (p->name.n == _n) &&
             (memcmp(p->name.at,
                     _name,
                     _n) == 0) )
        {
            return p;
        }
    }

    return NULL;
}

/**
 * @brief A choice of an ask, by its number among the ask's.
 *
 * @param[in] _form  the form.
 * @param[in] _ask   the ask.
 * @param[in] _c     the number.
 * @return the choice.
 */
static
const struct dj_internal_desc_pair*
d_internal_desc_elicit_choice(
    const struct dj_desc_elicit*        _form,
    const struct dj_internal_desc_pair* _ask,
    size_t                              _c
)
{
    return &_form->q.tables[D_INTERNAL_DESC_ELICIT_CHOICE][_ask->first + _c];
}

/**
 * @brief Whether a phrase line of the form's questions is said in the perfect
 *        (DS68 A).
 *
 * @param[in] _form  the form, its questions read.
 * @return 1 when one is, else 0.
 */
static
int
d_internal_desc_elicit_any_perfect(
    const struct dj_desc_elicit* _form
)
{
    const struct dj_internal_desc_questions* q = &_form->q;

    // each phrase line, for one in the perfect
    for (size_t i = 0; i < q->counts[D_INTERNAL_DESC_ELICIT_PHRASE]; ++i)
    {
        if (q->tables[D_INTERNAL_DESC_ELICIT_PHRASE][i].in_perfect != 0u)
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief Holds a language's questions to what the form's category asks: each
 *        ask it needs, of its kind; a choice of the forms question for each of
 *        the category's forms; a takes choice for each set of complements,
 *        each name one d_internal_desc_elicit_combo reads; and a pattern for
 *        each question about prepositions, and one in the perfect where a
 *        phrase is said in it (DS68 A).
 *
 * @param[in] _form  the form, its questions read.
 * @return NULL when they hold, else why not.
 */
static
const char*
d_internal_desc_elicit_complete(
    const struct dj_desc_elicit* _form
)
{
    // each ask the category needs, of its kind
    for (size_t i = 0; _form->kind->needs[i].name != NULL; ++i)
    {
        const struct dj_internal_desc_pair* ask =
            d_internal_desc_elicit_own(_form,
                                       _form->kind->needs[i].name);

        // one missing, or of another kind
        if ( (ask == NULL) ||
             (ask->kind != _form->kind->needs[i].kind) )
        {
            return "the questions lack one the category's form asks, or "
                   "give it another kind";
        }
    }

    const struct dj_internal_desc_pair* forms =
        d_internal_desc_elicit_own(_form,
                                   "forms");

    // each form of the category: a choice of the forms question
    for (size_t f = 0; f < D_INTERNAL_DESC_ELICIT_FORMS; ++f)
    {
        size_t c = 0u;

        // no forms question, or another category's form
        if ( (forms == NULL) ||
             (dj_internal_desc_elicit_forms[f].category !=
              _form->kind->category) )
        {
            continue;
        }

        while ( (c < forms->count) &&
                (!d_internal_desc_elicit_is(
                     d_internal_desc_elicit_choice(_form,
                                                   forms,
                                                   c)->name,
                     dj_internal_desc_elicit_forms[f].name)) )
        {
            ++c;
        }

        // a form with no choice
        if (c == forms->count)
        {
            return "the forms question lacks a choice for a form";
        }
    }

    // a verb with no pattern for a question about prepositions
    if ( (_form->kind->category == D_DESC_CATEGORY_VERB) &&
         ( (d_internal_desc_elicit_own(_form,
                                       "preps")->pattern.n == 0u) ||
           (d_internal_desc_elicit_own(_form,
                                       "adjuncts")->pattern.n == 0u) ) )
    {
        return "a question about prepositions has no pattern";
    }

    // a verb's phrase in the perfect, and a question about prepositions with
    // no pattern in the perfect to say it with
    if ( (_form->kind->category == D_DESC_CATEGORY_VERB)  &&
         (d_internal_desc_elicit_any_perfect(_form))      &&
         ( (d_internal_desc_elicit_own(_form,
                                       "preps")->perfect.n == 0u) ||
           (d_internal_desc_elicit_own(_form,
                                       "adjuncts")->perfect.n == 0u) ) )
    {
        return "a phrase in the perfect, and a question about prepositions "
               "with no pattern in the perfect";
    }

    return NULL;
}


//==============================================================================
// 4.  ANSWERS KEPT
//==============================================================================

/**
 * @brief The answer kept for a question, by its name.
 *
 * @param[in] _form  the form.
 * @param[in] _name  the question's name.
 * @return the answer's text, or NULL for none yet.
 */
static
const char*
d_internal_desc_elicit_said(
    const struct dj_desc_elicit* _form,
    const char*                  _name
)
{
    // each answer, for the question named
    for (size_t i = 0; i < _form->answer_count; ++i)
    {
        if (strcmp(_form->answers[i].name,
                   _name) == 0)
        {
            return _form->answers[i].text;
        }
    }

    return NULL;
}

/**
 * @brief The answer kept for a question of the form's category, by its name
 *        past the category's.
 *
 * @param[in] _form  the form.
 * @param[in] _rest  the name past the category's: "takes".
 * @return the answer's text, or NULL for none yet.
 */
static
const char*
d_internal_desc_elicit_own_said(
    const struct dj_desc_elicit* _form,
    const char*                  _rest
)
{
    char name[D_DESC_ELICIT_NAME] = { 0 };

    return d_internal_desc_elicit_said(_form,
                                       d_internal_desc_elicit_name(_form,
                                                                   _rest,
                                                                   name));
}

/**
 * @brief Keeps an answer under its question's name, over one kept before.
 *
 * @param[in,out] _form  the form.
 * @param[in]     _name  the question's name.
 * @param[in]     _text  the answer, as the form keeps it.
 * @return 0, or -1 when the form holds no more answers.
 */
static
int
d_internal_desc_elicit_keep(
    struct dj_desc_elicit* _form,
    const char*            _name,
    const char*            _text
)
{
    size_t i = 0u;

    // the answer to this question, if there is one
    while ( (i < _form->answer_count) &&
            (strcmp(_form->answers[i].name,
                    _name) != 0) )
    {
        ++i;
    }

    // no room for another
    if (i == D_INTERNAL_DESC_ELICIT_ANSWERS)
    {
        return -1;
    }

    (void)snprintf(_form->answers[i].name,
                   sizeof(_form->answers[i].name),
                   "%s",
                   _name);
    (void)snprintf(_form->answers[i].text,
                   sizeof(_form->answers[i].text),
                   "%s",
                   _text);
    _form->answer_count += (i == _form->answer_count) ? 1u : 0u;

    return 0;
}

/**
 * @brief Forgets the answer kept for a question, and those of the questions
 *        that it asked for: a form's, for its forms question; a phrase's
 *        role, for the phrases; so that they are asked again.
 *
 * @param[in,out] _form  the form.
 * @param[in]     _name  the question's name.
 */
static
void
d_internal_desc_elicit_forget(
    struct dj_desc_elicit* _form,
    const char*            _name
)
{
    char   forms[D_DESC_ELICIT_NAME] = { 0 };
    char   typed[D_DESC_ELICIT_NAME] = { 0 };
    size_t kept                      = 0u;

    (void)d_internal_desc_elicit_name(_form,
                                      "forms",
                                      forms);
    (void)d_internal_desc_elicit_name(_form,
                                      "form.",
                                      typed);
    int asked = (strcmp(_name,
                        forms) == 0) ? 1
              : (strcmp(_name,
                        "verb.preps") == 0) ? 2
                                                   : 0;

    // each answer, kept unless it is one forgotten
    for (size_t i = 0; i < _form->answer_count; ++i)
    {
        const char* n    = _form->answers[i].name;
        const int   gone = ( (strcmp(n,
                                     _name) == 0)               ||
                             ( (asked == 1) &&
                               (strncmp(n,
                                        typed,
                                        strlen(typed)) == 0) )  ||
                             ( (asked == 2) &&
                               (strncmp(n,
                                        "verb.role.",
                                        10u) == 0) ) );

        // kept
        if (!gone)
        {
            _form->answers[kept++] = _form->answers[i];
        }
    }

    _form->answer_count = kept;

    return;
}

/**
 * @brief Whether a kept pick or one answer names a choice: its name among the
 *        answer's words, one space apart.
 *
 * @param[in] _said  the answer kept, or NULL.
 * @param[in] _name  the choice's name.
 * @param[in] _n     its size in bytes.
 * @return 1 when it does, else 0.
 */
static
int
d_internal_desc_elicit_has(
    const char* _said,
    const char* _name,
    size_t      _n
)
{
    // each name of the answer
    for (const char* at = _said;
         ( (at != NULL) &&
           (*at != '\0') );
          )
    {
        const char*  space = strchr(at,
                                    ' ');
        const size_t k     = (space != NULL) ? (size_t)(space - at)
                                             : strlen(at);

        // the name asked
        if ( (k == _n) &&
             (memcmp(at,
                     _name,
                     _n) == 0) )
        {
            return 1;
        }

        at = (space != NULL) ? space + 1 : NULL;
    }

    return 0;
}

/**
 * @brief Whether a verb was said to take one of the phrases any verb may
 *        take: some answer to a verb.adjuncts question picked it.
 *
 * @param[in] _form  the form.
 * @param[in] _prep  the phrase's preposition.
 * @return 1 when it was, else 0.
 */
static
int
d_internal_desc_elicit_adjunct_taken(
    const struct dj_desc_elicit* _form,
    const char*                  _prep
)
{
    // each adjunct answer, for one that takes the preposition
    for (size_t a = 0; a < _form->answer_count; ++a)
    {
        if ( (strncmp(_form->answers[a].name,
                      "verb.adjuncts.",
                      14u) == 0) &&
             (d_internal_desc_elicit_has(_form->answers[a].text,
                                         _prep,
                                         strlen(_prep))) )
        {
            return 1;
        }
    }

    return 0;
}


//==============================================================================
// 5.  THE WORD AS SETTLED SO FAR
//==============================================================================

// 5.1    A verb's complements
//------------------------------------------------------------------------------
/**
 * @brief The complements a takes choice's name says: bare for none, or obj,
 *        that, to and as joined by "+", as D_DESC_FRAME_* bits.
 *
 * @param[in]  _s     the name.
 * @param[out] _bits  the bits.
 * @return 0, or -1 for a name that says none of them.
 */
static
int
d_internal_desc_elicit_combo(
    struct dj_internal_desc_slice _s,
    unsigned*                     _bits
)
{
    static const char* const names[] =
    {
        "obj",
        "that",
        "to",
        "as"
    };
    static const unsigned    bits[] =
    {
        D_DESC_FRAME_OBJ,
        D_DESC_FRAME_THAT,
        D_DESC_FRAME_TO,
        D_DESC_FRAME_AS
    };
    size_t at = 0u;

    *_bits = 0u;

    // bare: none
    if (d_internal_desc_elicit_is(_s,
                                  "bare"))
    {
        return 0;
    }

    // each name between the + marks
    while (at < _s.n)
    {
        size_t end = at;
        size_t i   = 0u;

        // up to the next +
        while ( (end < _s.n) &&
                (_s.at[end] != '+') )
        {
            ++end;
        }

        // which complement it is
        while ( (i < 4u) &&
                ( (strlen(names[i]) != end - at) ||
                  (memcmp(names[i],
                          _s.at + at,
                          end - at) != 0) ) )
        {
            ++i;
        }

        // a name that is none, or one twice
        if ( (i == 4u) ||
             ( (*_bits & bits[i]) != 0u ) )
        {
            return -1;
        }

        *_bits |= bits[i];
        at      = end + 1u;
    }

    return (_s.n == 0u) ? -1 : 0;
}

/**
 * @brief Whether the verb takes an object, by the takes answer: some sentence
 *        accepted with one.
 *
 * @param[in] _form  the form.
 * @return 1 when it does; 0 when not, not yet asked, or no verb.
 */
static
int
d_internal_desc_elicit_object(
    const struct dj_desc_elicit* _form
)
{
    const struct dj_internal_desc_pair* ask  =
        d_internal_desc_elicit_ask(_form,
                                   "verb.takes");
    const char*                         said =
        d_internal_desc_elicit_said(_form,
                                    "verb.takes");

    // each takes choice said, for one with an object
    for (size_t c = 0;
         ( (ask != NULL)   &&
           (said != NULL)  &&
           (c < ask->count) );
         ++c)
    {
        const struct dj_internal_desc_pair* ch   =
            d_internal_desc_elicit_choice(_form,
                                          ask,
                                          c);
        unsigned                            bits = 0u;

        if ( (d_internal_desc_elicit_has(said,
                                         ch->name.at,
                                         ch->name.n))    &&
             (d_internal_desc_elicit_combo(ch->name,
                                           &bits) == 0)  &&
             ( (bits & D_DESC_FRAME_OBJ) != 0u ) )
        {
            return 1;
        }
    }

    return 0;
}

// 5.2    A noun's flags
//------------------------------------------------------------------------------
/**
 * @brief A noun's flags as its answers settle them: mass where only an amount
 *        of it is said, plural-only where neither one nor an amount is;
 *        invariant where its plural typed is the word itself and one is
 *        said; and an or a where the article picked is not the one the
 *        language's rules would choose.
 *
 * @param[in] _form   the form.
 * @param[in] _flags  the flags the word had.
 * @return the flags.
 */
static
uint16_t
d_internal_desc_elicit_noun_flags(
    const struct dj_desc_elicit* _form,
    uint16_t                     _flags
)
{
    const char*                    count   =
        d_internal_desc_elicit_own_said(_form,
                                        "count");
    const char*                    plural  =
        d_internal_desc_elicit_own_said(_form,
                                        "form.plural");
    const char*                    article =
        d_internal_desc_elicit_own_said(_form,
                                        "article");
    const struct dj_desc_language* lang    = d_desc_language(_form->session);
    const int                      one     = d_internal_desc_elicit_has(count,
                                                                        "one",
                                                                        3u);
    const int                      much    = d_internal_desc_elicit_has(count,
                                                                        "much",
                                                                        4u);
    unsigned                       flags   = _flags;

    // a count said: mass, plural only, or neither
    if (count != NULL)
    {
        flags &= ~(unsigned)(D_DESC_FLAG_MASS | D_DESC_FLAG_PLURAL_ONLY |
                             D_DESC_FLAG_INVARIANT);
        flags |= ((much) &&
                  (!one)) ? D_DESC_FLAG_MASS
               : ((!much) &&
                  (!one)) ? D_DESC_FLAG_PLURAL_ONLY
                                 : 0u;
    }

    // one, with a plural the same as the lemma: invariant
    if ( (one)             &&
         (plural != NULL)  &&
         (strcmp(plural,
                 _form->lemma) == 0) )
    {
        flags |= D_DESC_FLAG_INVARIANT;
    }

    // an article said, where the language has a rule
    if ( (article != NULL)  &&
         (lang != NULL)     &&
         (lang->article != NULL) )
    {
        flags &= ~(unsigned)(D_DESC_FLAG_AN | D_DESC_FLAG_A);
        const char* rule = lang->article(lang,
                                         _form->lemma,
                                         strlen(_form->lemma),
                                         flags);

        // an article the rule would not give: flagged
        if ( (rule != NULL) &&
             (strcmp(rule,
                     article) != 0) )
        {
            flags |= (strcmp(article,
                             "an") == 0) ? D_DESC_FLAG_AN
                                                  : D_DESC_FLAG_A;
        }
    }

    return (uint16_t)flags;
}

// 5.3    An adjective's degree
//------------------------------------------------------------------------------
/**
 * @brief How one of the word's forms is said where it has none: the word line
 *        of the form's name, a space and the lemma ("more" and "careful":
 *        "more careful"); an adjective's comparative and superlative have
 *        one (DS61 A).
 *
 * @param[in]  _form      the form.
 * @param[in]  _f         the form's place in dj_internal_desc_elicit_forms.
 * @param[out] _out       where to write.
 * @param[in]  _capacity  _out's size in bytes.
 * @return 1 when the form is said so, else 0 and an empty _out.
 */
static
int
d_internal_desc_elicit_said_with(
    const struct dj_desc_elicit* _form,
    size_t                       _f,
    char*                        _out,
    size_t                       _capacity
)
{
    const char*                         name =
        dj_internal_desc_elicit_forms[_f].name;
    const struct dj_internal_desc_pair* w    =
        d_internal_desc_elicit_named(_form,
                                     D_INTERNAL_DESC_ELICIT_WORDS,
                                     name,
                                     strlen(name));

    _out[0] = '\0';

    // no word line of its name
    if (w == NULL)
    {
        return 0;
    }

    (void)snprintf(_out,
                   _capacity,
                   "%.*s %s",
                   (int)w->text.n,
                   w->text.at,
                   _form->lemma);

    return 1;
}

/**
 * @brief Keeps an adjective's forms as the rules make them from its lemma
 *        alone, no form listed and neither flag of degree (ungraded, more):
 *        what the flag more would lose, to list.
 *
 * @param[in,out] _form  the form; its scratch lexicon is used.
 */
static
void
d_internal_desc_elicit_ruled(
    struct dj_desc_elicit* _form
)
{
    struct dj_desc_entry        plain = _form->had;
    const struct dj_desc_entry* x     = NULL;

    plain.flags = (uint16_t)(plain.flags &
                             ~(unsigned)(D_DESC_FLAG_UNGRADED |
                                         D_DESC_FLAG_MORE));

    // each form of the category, unlisted
    for (size_t f = 0; f < D_INTERNAL_DESC_ELICIT_FORMS; ++f)
    {
        if (dj_internal_desc_elicit_forms[f].category == _form->kind->category)
        {
            plain.forms[dj_internal_desc_elicit_forms[f].form] = NULL;
        }
    }

    // no scratch entry made: none kept
    if ( (d_desc_lexicon_add(_form->scratch,
                             &plain,
                             D_DESC_POLICY_REPLACE) < 0) ||
         ((x = d_desc_internal_lexicon_find_own(
                   _form->scratch,
                   _form->lemma,
                   _form->kind->category)) == NULL) )
    {
        return;
    }

    // each form of the category, as made; "" for one it has none of
    for (size_t f = 0; f < D_INTERNAL_DESC_ELICIT_FORMS; ++f)
    {
        if ( (dj_internal_desc_elicit_forms[f].category ==
              _form->kind->category) &&
             (d_desc_lexicon_form(_form->scratch,
                                  x,
                                  dj_internal_desc_elicit_forms[f].form,
                                  _form->ruled[f],
                                  sizeof(_form->ruled[f])) == 0u) )
        {
            _form->ruled[f][0] = '\0';
        }
    }

    return;
}

/**
 * @brief An adjective's degree as its answers settle it, once its grade is
 *        said: ungraded, with neither form, where no sentence of its grade is
 *        said; else each form typed as its word line and lemma ("more real")
 *        unlisted, and where the rules make that form, the flag more, with
 *        each other form they make listed, which the flag would lose.
 *
 * @param[in]     _form  the form.
 * @param[in,out] _e     the entry as settled.
 */
static
void
d_internal_desc_elicit_degree(
    const struct dj_desc_elicit* _form,
    struct dj_desc_entry*        _e
)
{
    const char* grade                              =
        d_internal_desc_elicit_own_said(_form,
                                        "grade");
    int         with[D_INTERNAL_DESC_ELICIT_FORMS] = { 0 };
    int         more                               = 0;

    // its grade not said yet
    if (grade == NULL)
    {
        return;
    }

    int none = (strcmp(grade,
                       "none") == 0);

    // each of its forms: none where it is ungraded, or where it is said with
    // its word line
    for (size_t f = 0; f < D_INTERNAL_DESC_ELICIT_FORMS; ++f)
    {
        char           rest[D_DESC_ELICIT_NAME] = { 0 };
        char           said[D_DESC_ELICIT_TEXT] = { 0 };
        const unsigned w                        =
            dj_internal_desc_elicit_forms[f].form;

        // another category's
        if (dj_internal_desc_elicit_forms[f].category != D_DESC_CATEGORY_ADJ)
        {
            continue;
        }

        (void)snprintf(rest,
                       sizeof(rest),
                       "form.%s",
                       dj_internal_desc_elicit_forms[f].name);
        const char* typed = d_internal_desc_elicit_own_said(_form,
                                                            rest);
        with[f] = ( (typed != NULL)                                   &&
                    (d_internal_desc_elicit_said_with(_form,
                                                      f,
                                                      said,
                                                      sizeof(said)))  &&
                    (strcmp(typed,
                            said) == 0) );

        // ungraded, or said with its word line: none
        if ( (none) ||
             (with[f]) )
        {
            _e->forms[w] = NULL;
            more        |= ( (with[f]) &&
                             (_form->ruled[f][0] != '\0') );
        }
    }

    // the flag more: each form the rules make that is not said so, listed
    for (size_t f = 0;
         ( (more) &&
           (f < D_INTERNAL_DESC_ELICIT_FORMS) );
         ++f)
    {
        const unsigned w = dj_internal_desc_elicit_forms[f].form;

        if ( (dj_internal_desc_elicit_forms[f].category ==
              D_DESC_CATEGORY_ADJ)   &&
             (!with[f])              &&
             (_e->forms[w] == NULL)  &&
             (_form->ruled[f][0] != '\0') )
        {
            _e->forms[w] = _form->ruled[f];
        }
    }

    _e->flags = (uint16_t)( (_e->flags &
                             ~(unsigned)(D_DESC_FLAG_UNGRADED |
                                         D_DESC_FLAG_MORE)) |
                            (none ? D_DESC_FLAG_UNGRADED
                                  : more ? D_DESC_FLAG_MORE
                                         : 0u) );

    return;
}

// 5.4    The entry
//------------------------------------------------------------------------------
/**
 * @brief The entry the answers settle, its forms and flags: those it had,
 *        each form typed in place of the rules', a noun's flags, and an
 *        adjective's degree (d_internal_desc_elicit_degree); for a verb, the
 *        flag double in place of the forms typed, where it makes each of them
 *        and changes no other.
 *
 * @param[in,out] _form  the form.
 * @param[out]    _e     the entry; its texts the form's or the answers'.
 */
static
void
d_internal_desc_elicit_settled(
    struct dj_desc_elicit* _form,
    struct dj_desc_entry*  _e
)
{
    *_e = _form->had;

    // each form of the category, as typed
    for (size_t f = 0; f < D_INTERNAL_DESC_ELICIT_FORMS; ++f)
    {
        char rest[D_DESC_ELICIT_NAME] = { 0 };

        // another category's
        if (dj_internal_desc_elicit_forms[f].category != _form->kind->category)
        {
            continue;
        }

        (void)snprintf(rest,
                       sizeof(rest),
                       "form.%s",
                       dj_internal_desc_elicit_forms[f].name);
        const char* typed = d_internal_desc_elicit_own_said(_form,
                                                            rest);

        // a form typed; a noun's plural only where it differs
        if ( (typed != NULL) &&
             ( (_form->kind->category != D_DESC_CATEGORY_NOUN) ||
               (strcmp(typed,
                       _form->lemma) != 0) ) )
        {
            _e->forms[dj_internal_desc_elicit_forms[f].form] = typed;
        }
    }

    // a noun: its flags
    if (_form->kind->category == D_DESC_CATEGORY_NOUN)
    {
        _e->flags = d_internal_desc_elicit_noun_flags(_form,
                                                      _e->flags);

        // a mass noun has no plural
        if ( (_e->flags & D_DESC_FLAG_MASS) != 0u )
        {
            _e->forms[D_DESC_WORD_FORM_PLURAL] = NULL;
        }
    }

    // an adjective: its degree
    if (_form->kind->category == D_DESC_CATEGORY_ADJ)
    {
        d_internal_desc_elicit_degree(_form,
                                      _e);
    }

    return;
}

/**
 * @brief Leaves unlisted each form typed that the language's rules make for
 *        the entry anyway, its other fields as settled, so that only the
 *        forms the rules do not give are listed (L2).
 *
 * @param[in,out] _form  the form; its scratch lexicon is used.
 * @param[in,out] _e     the entry as settled.
 */
static
void
d_internal_desc_elicit_unlisted(
    struct dj_desc_elicit* _form,
    struct dj_desc_entry*  _e
)
{
    struct dj_desc_entry        plain = *_e;
    const struct dj_desc_entry* x     = NULL;

    // each form of the category, as it was
    for (size_t f = 0; f < D_INTERNAL_DESC_ELICIT_FORMS; ++f)
    {
        const unsigned w = dj_internal_desc_elicit_forms[f].form;

        if (dj_internal_desc_elicit_forms[f].category == _form->kind->category)
        {
            plain.forms[w] = _form->had.forms[w];
        }
    }

    // no scratch entry made
    if ( (d_desc_lexicon_add(_form->scratch,
                             &plain,
                             D_DESC_POLICY_REPLACE) < 0) ||
         ((x = d_desc_internal_lexicon_find_own(
                   _form->scratch,
                   _form->lemma,
                   _form->kind->category)) == NULL) )
    {
        return;
    }

    // each form the rules make anyway is left unlisted
    for (size_t f = 0; f < D_INTERNAL_DESC_ELICIT_FORMS; ++f)
    {
        const unsigned w                                 =
            dj_internal_desc_elicit_forms[f].form;
        char           made[D_INTERNAL_DESC_ELICIT_WORD] = { 0 };

        if ( (dj_internal_desc_elicit_forms[f].category ==
              _form->kind->category)                    &&
             (_e->forms[w] != _form->had.forms[w])      &&
             (_e->forms[w] != NULL)                     &&
             (d_desc_lexicon_form(_form->scratch,
                                  x,
                                  w,
                                  made,
                                  sizeof(made)) != 0u)  &&
             (strcmp(made,
                     _e->forms[w]) == 0) )
        {
            _e->forms[w] = _form->had.forms[w];
        }
    }

    return;
}

/**
 * @brief Whether a verb's entry, with the flag double and none of the forms
 *        typed, makes every form the entry as settled has: then the flag
 *        says them, and the forms need not be listed (L2).
 *
 * @param[in,out] _form  the form; its scratch lexicon is used.
 * @param[in]     _e     the entry as settled.
 * @return 1 when the flag makes them all, else 0.
 */
static
int
d_internal_desc_elicit_doubles(
    struct dj_desc_elicit*      _form,
    const struct dj_desc_entry* _e
)
{
    struct dj_desc_entry alt   = *_e;
    char                 made[2][D_INTERNAL_DESC_ELICIT_FORMS]
                             [D_INTERNAL_DESC_ELICIT_WORD] = { { { 0 } } };
    int                  typed = 0;

    // each verb form typed
    for (size_t f = 0; f < D_INTERNAL_DESC_ELICIT_FORMS; ++f)
    {
        const unsigned w = dj_internal_desc_elicit_forms[f].form;

        if ( (dj_internal_desc_elicit_forms[f].category ==
              D_DESC_CATEGORY_VERB) &&
             (_e->forms[w] != _form->had.forms[w]) )
        {
            alt.forms[w] = _form->had.forms[w];
            typed        = 1;
        }
    }

    alt.flags = (uint16_t)(alt.flags | D_DESC_FLAG_DOUBLE);

    // nothing typed, or doubled already
    if ( (!typed) ||
         ( (_e->flags & D_DESC_FLAG_DOUBLE) != 0u ) )
    {
        return 0;
    }

    // every form, made from the entry as settled, then from the flag
    for (size_t k = 0; k < 2u; ++k)
    {
        const struct dj_desc_entry* x = NULL;

        // no scratch entry made
        if ( (d_desc_lexicon_add(_form->scratch,
                                 (k == 0u) ? _e : &alt,
                                 D_DESC_POLICY_REPLACE) < 0) ||
             ((x = d_desc_internal_lexicon_find_own(
                       _form->scratch,
                       _form->lemma,
                       D_DESC_CATEGORY_VERB)) == NULL) )
        {
            return 0;
        }

        // each verb form, made
        for (size_t f = 0; f < D_INTERNAL_DESC_ELICIT_FORMS; ++f)
        {
            if (dj_internal_desc_elicit_forms[f].category ==
                D_DESC_CATEGORY_VERB)
            {
                (void)d_desc_lexicon_form(_form->scratch,
                                          x,
                                          dj_internal_desc_elicit_forms[f]
                                              .form,
                                          made[k][f],
                                          sizeof(made[k][f]));
            }
        }
    }

    // each form, the two ways
    for (size_t f = 0; f < D_INTERNAL_DESC_ELICIT_FORMS; ++f)
    {
        // one differs
        if (strcmp(made[0][f],
                   made[1][f]) != 0)
        {
            return 0;
        }
    }

    return 1;
}

/**
 * @brief The word's entry as settled so far, in the form's scratch lexicon
 *        (d_internal_desc_elicit_settled), its forms the rules make anyway
 *        unlisted (d_internal_desc_elicit_unlisted), and the flag double in
 *        place of a verb's forms where it makes them
 *        (d_internal_desc_elicit_doubles); kept as the form's now, which
 *        sentences are made from.
 *
 * @param[in,out] _form  the form.
 * @return the entry, or NULL for no memory.
 */
static
const struct dj_desc_entry*
d_internal_desc_elicit_entry(
    struct dj_desc_elicit* _form
)
{
    struct dj_desc_entry e;  // filled before it is read

    d_internal_desc_elicit_settled(_form,
                                   &e);
    d_internal_desc_elicit_unlisted(_form,
                                    &e);

    // a verb whose forms the flag double makes
    if ( (_form->kind->category == D_DESC_CATEGORY_VERB) &&
         (d_internal_desc_elicit_doubles(_form,
                                         &e)) )
    {
        // the forms typed left out
        for (size_t f = 0; f < D_INTERNAL_DESC_ELICIT_FORMS; ++f)
        {
            const unsigned w = dj_internal_desc_elicit_forms[f].form;

            if (dj_internal_desc_elicit_forms[f].category ==
                D_DESC_CATEGORY_VERB)
            {
                e.forms[w] = _form->had.forms[w];
            }
        }

        e.flags = (uint16_t)(e.flags | D_DESC_FLAG_DOUBLE);
    }

    _form->now = NULL;

    // the entry made: the form's now
    if (d_desc_lexicon_add(_form->scratch,
                           &e,
                           D_DESC_POLICY_REPLACE) == 0)
    {
        _form->now = d_desc_internal_lexicon_find_own(_form->scratch,
                                                      _form->lemma,
                                                      _form->kind->category);
    }

    return _form->now;
}

/**
 * @brief One of the word's forms as settled when its entry was last made
 *        (d_internal_desc_elicit_entry); its lemma where the entry has none
 *        of that form.
 *
 * @param[in]  _form      the form.
 * @param[in]  _which     D_DESC_WORD_FORM_*.
 * @param[out] _out       where to write.
 * @param[in]  _capacity  _out's size in bytes.
 */
static
void
d_internal_desc_elicit_form(
    const struct dj_desc_elicit* _form,
    unsigned                     _which,
    char*                        _out,
    size_t                       _capacity
)
{
    _out[0] = '\0';

    // no entry, or no such form: the lemma
    if ( (_form->now == NULL) ||
         (d_desc_lexicon_form(_form->scratch,
                              _form->now,
                              _which,
                              _out,
                              _capacity) == 0u) )
    {
        (void)snprintf(_out,
                       _capacity,
                       "%s",
                       _form->lemma);
    }

    return;
}


//==============================================================================
// 6.  SENTENCES
//==============================================================================

// dj_internal_desc_fill
//   struct: what a question's sentence is filled with besides the word's
// forms: a choice's preposition and what follows it, the sentence a question
// is about, and the form left blank (D_INTERNAL_DESC_ELICIT_FORMS for none).
struct dj_internal_desc_fill
{
    const char* prep;
    const char* phrase;
    const char* sentence;
    size_t      blank;
};

/**
 * @brief What one {NAME} of a sentence says, where it names the word itself:
 *        {base}; a form of the word's category, or "___" for the one left
 *        blank, or where it has none, its word line and lemma ("more
 *        careful"; d_internal_desc_elicit_said_with); {a}, the article the
 *        language's rules give the word as settled.
 *
 * @param[in]  _form      the form.
 * @param[in]  _s         the name, its braces off.
 * @param[in]  _blank     the form left blank, or D_INTERNAL_DESC_ELICIT_FORMS.
 * @param[out] _out       where to write.
 * @param[in]  _capacity  _out's size in bytes.
 * @return 1 when the name is one of these, else 0.
 */
static
int
d_internal_desc_elicit_slot_word(
    const struct dj_desc_elicit*  _form,
    struct dj_internal_desc_slice _s,
    size_t                        _blank,
    char*                         _out,
    size_t                        _capacity
)
{
    const struct dj_desc_language* lang = d_desc_language(_form->session);

    // each form of the category, for the one named
    for (size_t f = 0; f < D_INTERNAL_DESC_ELICIT_FORMS; ++f)
    {
        const struct dj_internal_desc_elicit_form_name* named =
            &dj_internal_desc_elicit_forms[f];

        if ( (named->category == _form->kind->category) &&
             (d_internal_desc_elicit_is(_s,
                                        named->name)) )
        {
            // the form left blank
            if (_blank == f)
            {
                (void)snprintf(_out,
                               _capacity,
                               "___");
            }
            // one it has none of: said with its word line, or the lemma
            else if ( ( (_form->now == NULL) ||
                        (d_desc_lexicon_form(_form->scratch,
                                             _form->now,
                                             named->form,
                                             _out,
                                             _capacity) == 0u) ) &&
                      (!d_internal_desc_elicit_said_with(_form,
                                                         f,
                                                         _out,
                                                         _capacity)) )
            {
                d_internal_desc_elicit_form(_form,
                                            named->form,
                                            _out,
                                            _capacity);
            }

            return 1;
        }
    }

    // {base}: the lemma
    if (d_internal_desc_elicit_is(_s,
                                  "base"))
    {
        d_internal_desc_elicit_form(_form,
                                    D_DESC_WORD_FORM_BASE,
                                    _out,
                                    _capacity);

        return 1;
    }

    // {a}: the article the rules give it
    if ( (d_internal_desc_elicit_is(_s,
                                    "a"))  &&
         (lang != NULL)                    &&
         (lang->article != NULL) )
    {
        (void)snprintf(_out,
                       _capacity,
                       "%s",
                       lang->article(lang,
                                     _form->lemma,
                                     strlen(_form->lemma),
                                     (_form->now != NULL) ? _form->now->flags
                                                          : 0u));

        return 1;
    }

    return 0;
}

/**
 * @brief What one {NAME} of a sentence says: the word itself
 *        (d_internal_desc_elicit_slot_word); a part of the fill ({prep},
 *        {phrase}, {sentence} and {blank}, the sentence with the form asked
 *        for left out); {object?}; or a word line's text.
 *
 * @param[in,out] _form      the form.
 * @param[in]     _s         the name, its braces off.
 * @param[in]     _fill      the fill.
 * @param[out]    _out       where to write.
 * @param[in]     _capacity  _out's size in bytes.
 * @return 0, or -1 for a name it does not know.
 */
static
int
d_internal_desc_elicit_slot(
    struct dj_desc_elicit*              _form,
    struct dj_internal_desc_slice       _s,
    const struct dj_internal_desc_fill* _fill,
    char*                               _out,
    size_t                              _capacity
)
{
    const char* const                   names[] =
    {
        "prep",
        "phrase",
        "sentence",
        "blank"
    };
    const char* const                   parts[] =
    {
        _fill->prep,
        _fill->phrase,
        _fill->sentence,
        _fill->sentence
    };
    const struct dj_internal_desc_pair* w       = NULL;

    _out[0] = '\0';

    // the word itself
    if (d_internal_desc_elicit_slot_word(_form,
                                         _s,
                                         _fill->blank,
                                         _out,
                                         _capacity))
    {
        return 0;
    }

    // else a part of the fill
    for (size_t k = 0; k < 4u; ++k)
    {
        // a part the sentence is not filled with is one it does not know
        if (d_internal_desc_elicit_is(_s,
                                      names[k]))
        {
            // a part the sentence is not filled with
            if (parts[k] == NULL)
            {
                return -1;
            }

            (void)snprintf(_out,
                           _capacity,
                           "%s",
                           parts[k]);

            return 0;
        }
    }

    // {object?}: an object, where the verb takes one
    if (d_internal_desc_elicit_is(_s,
                                  "object?"))
    {
        w = d_internal_desc_elicit_object(_form)
            ? d_internal_desc_elicit_named(_form,
                                           D_INTERNAL_DESC_ELICIT_WORDS,
                                           "object",
                                           6u)
            : NULL;
    }
    else if ((w = d_internal_desc_elicit_named(_form,
                                               D_INTERNAL_DESC_ELICIT_WORDS,
                                               _s.at,
                                               _s.n)) == NULL)
    {
        return -1;
    }

    // else a word line's text
    if (w != NULL)
    {
        (void)snprintf(_out,
                       _capacity,
                       "%.*s",
                       (int)w->text.n,
                       w->text.at);
    }

    return 0;
}

/**
 * @brief A question's sentence or prompt, filled: each {NAME} said
 *        (d_internal_desc_elicit_slot), white space between words one space,
 *        none at either end.
 *
 * @param[in,out] _form      the form.
 * @param[in]     _text      the text.
 * @param[in]     _fill      what it is filled with.
 * @param[out]    _out       where to write.
 * @param[in]     _capacity  _out's size in bytes.
 * @return 0, or -1 for a name it does not know.
 */
static
int
d_internal_desc_elicit_fill(
    struct dj_desc_elicit*              _form,
    struct dj_internal_desc_slice       _text,
    const struct dj_internal_desc_fill* _fill,
    char*                               _out,
    size_t                              _capacity
)
{
    char   made[D_DESC_ELICIT_TEXT * 2u] = { 0 };
    size_t at                            = 0u;

    // each byte of the text, its slots filled
    for (size_t i = 0; i < _text.n; ++i)
    {
        char                          part[D_DESC_ELICIT_TEXT] = { 0 };
        struct dj_internal_desc_slice name                     = { NULL, 0u };

        // not a slot: as it is
        if (_text.at[i] != '{')
        {
            d_internal_desc_elicit_put(made,
                                       sizeof(made),
                                       &at,
                                       _text.at + i,
                                       1u);

            continue;
        }

        const char* close = (const char*)memchr(_text.at + i,
                                                '}',
                                                _text.n - i);
        name.at = _text.at + i + 1u;
        name.n  = (close != NULL) ? (size_t)(close - name.at) : 0u;

        // a slot not closed, or one it does not know
        if ( (close == NULL) ||
             (d_internal_desc_elicit_slot(_form,
                                          name,
                                          _fill,
                                          part,
                                          sizeof(part)) != 0) )
        {
            return -1;
        }

        d_internal_desc_elicit_puts(made,
                                    sizeof(made),
                                    &at,
                                    part);
        i = (size_t)(close - _text.at);
    }

    // white space made one space, and none at either end
    at = 0u;

    // an empty text first
    if (_capacity != 0u)
    {
        _out[0] = '\0';
    }

    // each byte, runs of spaces made one
    for (const char* p = made; *p != '\0'; ++p)
    {
        // a space only between words
        if ( (*p != ' ') ||
             ( (at != 0u)     &&
               (p[1] != ' ')  &&
               (p[1] != '\0') ) )
        {
            d_internal_desc_elicit_put(_out,
                                       _capacity,
                                       &at,
                                       p,
                                       1u);
        }
    }

    return 0;
}

/**
 * @brief A choice's sentence: its own text, or its ask's pattern filled with
 *        its preposition and what follows it, the ask's pattern in the perfect
 *        where the preposition's phrase line says its sentences are in it
 *        (DS68 A): "you have pushed it since the start".
 *
 * @param[in,out] _form      the form.
 * @param[in]     _ask       the ask.
 * @param[in]     _choice    the choice, or NULL for a preposition's.
 * @param[in]     _prep      the preposition, for a pattern.
 * @param[in]     _blank     the form left blank, or
 *                           D_INTERNAL_DESC_ELICIT_FORMS.
 * @param[out]    _out       where to write.
 * @param[in]     _capacity  _out's size in bytes.
 * @return 0, or -1 for a sentence that names what the form does not know,
 *         or for neither a choice nor a preposition.
 */
static
int
d_internal_desc_elicit_sentence(
    struct dj_desc_elicit*              _form,
    const struct dj_internal_desc_pair* _ask,
    const struct dj_internal_desc_pair* _choice,
    const char*                         _prep,
    size_t                              _blank,
    char*                               _out,
    size_t                              _capacity
)
{
    struct dj_internal_desc_fill fill                       =
        { NULL, NULL, NULL, _blank };
    char                         phrase[D_DESC_ELICIT_TEXT] = { 0 };

    // a choice: its text, filled
    if (_choice != NULL)
    {
        return d_internal_desc_elicit_fill(_form,
                                           _choice->text,
                                           &fill,
                                           _out,
                                           _capacity);
    }

    // neither a choice nor a preposition: nothing to say
    if (_prep == NULL)
    {
        return -1;
    }

    const struct dj_internal_desc_pair* ph =
        d_internal_desc_elicit_named(_form,
                                     D_INTERNAL_DESC_ELICIT_PHRASE,
                                     _prep,
                                     strlen(_prep));

    // a phrase for the preposition, where there is one
    if (ph != NULL)
    {
        (void)snprintf(phrase,
                       sizeof(phrase),
                       "%.*s",
                       (int)ph->text.n,
                       ph->text.at);
    }

    fill.prep   = _prep;
    fill.phrase = phrase;

    return d_internal_desc_elicit_fill(_form,
                                       ( (ph != NULL)            &&
                                         (ph->in_perfect != 0u)  &&
                                         (_ask->perfect.n != 0u) )
                                           ? _ask->perfect
                                           : _ask->pattern,
                                       &fill,
                                       _out,
                                       _capacity);
}


//==============================================================================
// 7.  THE QUESTIONS, MADE
//==============================================================================

// 7.1    Choices
//------------------------------------------------------------------------------
/**
 * @brief Adds a choice to a question being made.
 *
 * @param[in,out] _q     the question.
 * @param[in]     _name  the choice's name.
 * @param[in]     _n     its size in bytes.
 * @param[in]     _text  its text.
 */
static
void
d_internal_desc_elicit_offer(
    struct dj_desc_elicit_question* _q,
    const char*                     _name,
    size_t                          _n,
    const char*                     _text
)
{
    // a choice, while there is room
    if (_q->count < D_DESC_ELICIT_CHOICES)
    {
        (void)snprintf(_q->choice_names[_q->count],
                       D_DESC_ELICIT_NAME,
                       "%.*s",
                       (int)_n,
                       _name);
        (void)snprintf(_q->choices[_q->count],
                       D_DESC_ELICIT_TEXT,
                       "%s",
                       _text);
        ++_q->count;
    }

    return;
}

/**
 * @brief Whether a preposition is in a group's list, one space apart.
 *
 * @param[in] _group  the group.
 * @param[in] _prep   the preposition.
 * @return 1 when it is, else 0.
 */
static
int
d_internal_desc_elicit_grouped(
    const struct dj_internal_desc_pair* _group,
    const char*                         _prep
)
{
    char list[D_DESC_ELICIT_TEXT] = { 0 };

    (void)snprintf(list,
                   sizeof(list),
                   "%.*s",
                   (int)_group->text.n,
                   _group->text.at);

    return d_internal_desc_elicit_has(list,
                                      _prep,
                                      strlen(_prep));
}

/**
 * @brief Whether a preposition of the phrases any verb may take is in any of
 *        the language's groups.
 *
 * @param[in] _form  the form.
 * @param[in] _prep  the preposition.
 * @return 1 when it is, else 0.
 */
static
int
d_internal_desc_elicit_in_group(
    const struct dj_desc_elicit* _form,
    const char*                  _prep
)
{
    // each group, for one that holds the preposition
    for (size_t g = 0; g < _form->q.counts[D_INTERNAL_DESC_ELICIT_GROUP]; ++g)
    {
        if (d_internal_desc_elicit_grouped(
            &_form->q.tables[D_INTERNAL_DESC_ELICIT_GROUP][g],
            _prep))
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief The choices of a question about prepositions: the verb's own
 *        (verb.preps), or the phrases any verb may take in a group of them
 *        (verb.adjuncts.GROUP; "other" those in no group), each a sentence.
 *
 * @param[in,out] _form   the form.
 * @param[in]     _ask    the ask.
 * @param[in]     _group  the group's name, or NULL for the verb's own.
 * @param[out]    _q      the question.
 * @return 0, or -1 for a sentence the form cannot make.
 */
static
int
d_internal_desc_elicit_preps(
    struct dj_desc_elicit*              _form,
    const struct dj_internal_desc_pair* _ask,
    const char*                         _group,
    struct dj_desc_elicit_question*     _q
)
{
    const int                           own   = (_group == NULL);
    const size_t                        count =
        own ? _form->prep_count : _form->free_count;
    const struct dj_internal_desc_pair* g     =
        own ? NULL
            : d_internal_desc_elicit_named(_form,
                                           D_INTERNAL_DESC_ELICIT_GROUP,
                                           _group,
                                           strlen(_group));

    // each preposition, a choice
    for (size_t i = 0; i < count; ++i)
    {
        const char* prep                     =
            own ? _form->preps[i] : _form->free_[i];
        char        text[D_DESC_ELICIT_TEXT] = { 0 };

        // one not of this group
        if ( (!own) &&
             ( (g != NULL) ? !d_internal_desc_elicit_grouped(g,
                                                             prep)
                           : d_internal_desc_elicit_in_group(_form,
                                                             prep) ) )
        {
            continue;
        }

        // a sentence that cannot be made
        if (d_internal_desc_elicit_sentence(_form,
                                            _ask,
                                            NULL,
                                            prep,
                                            D_INTERNAL_DESC_ELICIT_FORMS,
                                            text,
                                            sizeof(text)) != 0)
        {
            return -1;
        }

        d_internal_desc_elicit_offer(_q,
                                     prep,
                                     strlen(prep),
                                     text);
    }

    return 0;
}

/**
 * @brief The choices of a question about the role a preposition marks: its
 *        own role, then those its mark line gives, each said in plain words.
 *
 * @param[in]  _form  the form.
 * @param[in]  _prep  the preposition.
 * @param[out] _q     the question.
 */
static
void
d_internal_desc_elicit_roles(
    const struct dj_desc_elicit*    _form,
    const char*                     _prep,
    struct dj_desc_elicit_question* _q
)
{
    const struct dj_internal_desc_pair* m                        =
        d_internal_desc_elicit_named(_form,
                                     D_INTERNAL_DESC_ELICIT_MARK,
                                     _prep,
                                     strlen(_prep));
    char                                list[D_DESC_ELICIT_TEXT] = { 0 };

    (void)snprintf(list,
                   sizeof(list),
                   "%s %.*s",
                   _prep,
                   (m != NULL) ? (int)m->text.n : 0,
                   (m != NULL) ? m->text.at : "");

    // each role said
    for (const char* at = list; *at != '\0'; )
    {
        const char*                         space                    =
            strchr(at,
                   ' ');
        const size_t                        n                        =
            (space != NULL) ? (size_t)(space - at) : strlen(at);
        const struct dj_internal_desc_pair* r                        =
            d_internal_desc_elicit_named(_form,
                                         D_INTERNAL_DESC_ELICIT_ROLE,
                                         at,
                                         n);
        char                                text[D_DESC_ELICIT_TEXT] = { 0 };

        // a role: its text
        if (n != 0u)
        {
            (void)snprintf(text,
                           sizeof(text),
                           "%.*s",
                           (r != NULL) ? (int)r->text.n : (int)n,
                           (r != NULL) ? r->text.at : at);
            d_internal_desc_elicit_offer(_q,
                                         at,
                                         n,
                                         text);
        }

        at = (space != NULL) ? space + 1 : at + n;
    }

    return;
}

/**
 * @brief The choices of a question about which of the lexicons' nouns of its
 *        spelling the word is: each by its domain ("core" for the core's),
 *        said by its gloss, then "new", another.
 *
 * @param[in]  _form  the form.
 * @param[out] _q     the question.
 */
static
void
d_internal_desc_elicit_senses(
    const struct dj_desc_elicit*    _form,
    struct dj_desc_elicit_question* _q
)
{
    // each sense, a choice
    for (size_t i = 0; i < _form->sense_count; ++i)
    {
        const struct dj_desc_entry* e                        = _form->senses[i];
        const char*                 domain                   =
            (e->domain != NULL) ? e->domain : "core";
        char                        text[D_DESC_ELICIT_TEXT] = { 0 };

        (void)snprintf(text,
                       sizeof(text),
                       "%s: %s",
                       _form->lemma,
                       (e->gloss != NULL) ? e->gloss : domain);
        d_internal_desc_elicit_offer(_q,
                                     domain,
                                     strlen(domain),
                                     text);
    }

    d_internal_desc_elicit_offer(_q,
                                 "new",
                                 3u,
                                 "another meaning");

    return;
}

/**
 * @brief The question to ask about a form said wrong (CATEGORY.form.NAME): its
 *        prompt filled with the sentence of the forms question's choice for
 *        it, the form left blank.
 *
 * @param[in,out] _form  the form.
 * @param[in]     _f     the form's index in dj_internal_desc_elicit_forms.
 * @param[out]    _q     the question.
 * @return 0, or -1 for a sentence the form cannot make.
 */
static
int
d_internal_desc_elicit_blank(
    struct dj_desc_elicit*          _form,
    size_t                          _f,
    struct dj_desc_elicit_question* _q
)
{
    const struct dj_internal_desc_pair* forms                    =
        d_internal_desc_elicit_own(_form,
                                   "forms");
    const struct dj_internal_desc_pair* ask                      =
        d_internal_desc_elicit_own(_form,
                                   "form");
    struct dj_internal_desc_fill        fill                     =
        { NULL, NULL, NULL, D_INTERNAL_DESC_ELICIT_FORMS };
    char                                said[D_DESC_ELICIT_TEXT] = { 0 };
    size_t                              c                        = 0u;

    // the form left blank, among the choices
    while ( (c < forms->count) &&
            (!d_internal_desc_elicit_is(
                  d_internal_desc_elicit_choice(_form,
                                                forms,
                                                c)->name,
                  dj_internal_desc_elicit_forms[_f].name)) )
    {
        ++c;
    }

    // no such choice, or a sentence that cannot be made
    if ( (c == forms->count) ||
         (d_internal_desc_elicit_sentence(_form,
                                          forms,
                                          d_internal_desc_elicit_choice(_form,
                                                                        forms,
                                                                        c),
                                          NULL,
                                          _f,
                                          said,
                                          sizeof(said)) != 0) )
    {
        return -1;
    }

    fill.sentence = said;

    return d_internal_desc_elicit_fill(_form,
                                       ask->text,
                                       &fill,
                                       _q->prompt,
                                       sizeof(_q->prompt));
}

// 7.2    A question by its name
//------------------------------------------------------------------------------
/**
 * @brief Makes the prompt and choices of a verb's question about the role a
 *        phrase it takes marks (verb.role.PREP).
 *
 * @param[in,out] _form  the form.
 * @param[in]     _ask   verb.role's ask.
 * @param[in]     _prep  the phrase's preposition.
 * @param[out]    _q     the question.
 * @return 0, or -1 for a question the form cannot make.
 */
static
int
d_internal_desc_elicit_role_question(
    struct dj_desc_elicit*              _form,
    const struct dj_internal_desc_pair* _ask,
    const char*                         _prep,
    struct dj_desc_elicit_question*     _q
)
{
    const struct dj_internal_desc_pair* ph                           =
        d_internal_desc_elicit_named(_form,
                                     D_INTERNAL_DESC_ELICIT_PHRASE,
                                     _prep,
                                     strlen(_prep));
    struct dj_internal_desc_fill        fill                         =
        { NULL, NULL, NULL, D_INTERNAL_DESC_ELICIT_FORMS };
    char                                sentence[D_DESC_ELICIT_TEXT] = { 0 };
    char                                phrase[D_DESC_ELICIT_TEXT]   = { 0 };

    // a phrase for the preposition, where there is one
    if (ph != NULL)
    {
        (void)snprintf(phrase,
                       sizeof(phrase),
                       "%.*s",
                       (int)ph->text.n,
                       ph->text.at);
    }

    // a sentence that cannot be made
    if (d_internal_desc_elicit_sentence(
        _form,
        d_internal_desc_elicit_ask(_form,
                                   "verb.preps"),
        NULL,
        _prep,
        D_INTERNAL_DESC_ELICIT_FORMS,
        sentence,
        sizeof(sentence)) != 0)
    {
        return -1;
    }

    fill.sentence = sentence;
    fill.prep     = _prep;
    fill.phrase   = phrase;
    d_internal_desc_elicit_roles(_form,
                                 _prep,
                                 _q);

    return d_internal_desc_elicit_fill(_form,
                                       _ask->text,
                                       &fill,
                                       _q->prompt,
                                       sizeof(_q->prompt));
}

/**
 * @brief Makes the question about a form said wrong (CATEGORY.form.NAME), by
 *        the form's name (d_internal_desc_elicit_blank).
 *
 * @param[in,out] _form  the form.
 * @param[in]     _name  the form's name: "past".
 * @param[out]    _q     the question.
 * @return 0, or -1 for a form the category has none of, or a question the
 *         form cannot make.
 */
static
int
d_internal_desc_elicit_form_question(
    struct dj_desc_elicit*          _form,
    const char*                     _name,
    struct dj_desc_elicit_question* _q
)
{
    // each form of the category, for the one named
    for (size_t f = 0; f < D_INTERNAL_DESC_ELICIT_FORMS; ++f)
    {
        if ( (dj_internal_desc_elicit_forms[f].category ==
              _form->kind->category) &&
             (strcmp(_name,
                     dj_internal_desc_elicit_forms[f].name) == 0) )
        {
            return d_internal_desc_elicit_blank(_form,
                                                f,
                                                _q);
        }
    }

    return -1;
}

/**
 * @brief Makes a question's choices from its ask's choice lines, each its
 *        sentence filled.
 *
 * @param[in,out] _form  the form.
 * @param[in]     _ask   the ask.
 * @param[out]    _q     the question.
 * @return 0, or -1 for a sentence the form cannot make.
 */
static
int
d_internal_desc_elicit_choices(
    struct dj_desc_elicit*              _form,
    const struct dj_internal_desc_pair* _ask,
    struct dj_desc_elicit_question*     _q
)
{
    // each choice, its sentence
    for (size_t c = 0; c < _ask->count; ++c)
    {
        const struct dj_internal_desc_pair* ch                       =
            d_internal_desc_elicit_choice(_form,
                                          _ask,
                                          c);
        char                                text[D_DESC_ELICIT_TEXT] = { 0 };

        // a sentence that cannot be made
        if (d_internal_desc_elicit_sentence(_form,
                                            _ask,
                                            ch,
                                            NULL,
                                            D_INTERNAL_DESC_ELICIT_FORMS,
                                            text,
                                            sizeof(text)) != 0)
        {
            return -1;
        }

        d_internal_desc_elicit_offer(_q,
                                     ch->name.at,
                                     ch->name.n,
                                     text);
    }

    return 0;
}

/**
 * @brief Makes a question by its name: its kind, prompt and choices, from its
 *        ask: CATEGORY.form.NAME from CATEGORY.form, verb.role.PREP from
 *        verb.role, verb.adjuncts.GROUP from verb.adjuncts; noun.sense's
 *        choices from the lexicons; every other's from its choice lines.
 *
 * @param[in,out] _form  the form.
 * @param[in]     _name  the question's name.
 * @param[out]    _q     the question.
 * @return 0, or -1 for a question the form cannot make.
 */
static
int
d_internal_desc_elicit_make(
    struct dj_desc_elicit*          _form,
    const char*                     _name,
    struct dj_desc_elicit_question* _q
)
{
    char                                base[D_DESC_ELICIT_NAME] = { 0 };
    const char*                         dot                      = strchr(_name,
                                                                          '.');
    const char*                         arg                      = NULL;
    const struct dj_internal_desc_pair* ask                      = NULL;
    struct dj_internal_desc_fill        fill                     =
        { NULL, NULL, NULL, D_INTERNAL_DESC_ELICIT_FORMS };

    memset(_q,
           0,
           sizeof(*_q));
    (void)snprintf(_q->name,
                   sizeof(_q->name),
                   "%s",
                   _name);
    (void)snprintf(base,
                   sizeof(base),
                   "%s",
                   _name);

    // a question's name past its ask's: verb.form.past, verb.role.on
    if ( (dot != NULL) &&
         (strchr(dot + 1,
                 '.') != NULL) )
    {
        arg                    = strchr(dot + 1,
                                        '.') + 1;
        base[arg - 1u - _name] = '\0';
    }

    if ((ask = d_internal_desc_elicit_ask(_form,
                                          base)) == NULL)
    {
        return -1;
    }

    _q->kind = ask->kind;

    // a form question
    if ( (arg != NULL) &&
         (strcmp(strchr(base,
                        '.'),
                 ".form") == 0) )
    {
        return d_internal_desc_elicit_form_question(_form,
                                                    arg,
                                                    _q);
    }

    // a role question
    if ( (arg != NULL) &&
         (strcmp(base,
                 "verb.role") == 0) )
    {
        return d_internal_desc_elicit_role_question(_form,
                                                    ask,
                                                    arg,
                                                    _q);
    }

    // a prompt that cannot be filled
    if (d_internal_desc_elicit_fill(_form,
                                    ask->text,
                                    &fill,
                                    _q->prompt,
                                    sizeof(_q->prompt)) != 0)
    {
        return -1;
    }

    // the verb's phrases, or the phrases any verb may take of a group
    if ( (strcmp(base,
                 "verb.preps") == 0) ||
         (strcmp(base,
                 "verb.adjuncts") == 0) )
    {
        return d_internal_desc_elicit_preps(_form,
                                            ask,
                                            arg,
                                            _q);
    }

    if (strcmp(base,
               "noun.sense") == 0)
    {
        d_internal_desc_elicit_senses(_form,
                                      _q);

        return 0;
    }

    return d_internal_desc_elicit_choices(_form,
                                          ask,
                                          _q);
}


//==============================================================================
// 8.  WHICH QUESTION NEXT
//==============================================================================

// 8.1    The questions left
//------------------------------------------------------------------------------
// dj_internal_desc_left
//   struct: the names of the questions left to ask, as they are listed.
struct dj_internal_desc_left
{
    char   names[D_INTERNAL_DESC_ELICIT_ANSWERS][D_DESC_ELICIT_NAME];
    size_t count;
};

/**
 * @brief Lists a question of the form's category, by its name past the
 *        category's, when it has no answer yet.
 *
 * @param[in]     _form  the form.
 * @param[in]     _rest  the name past the category's.
 * @param[in,out] _left  the list.
 */
static
void
d_internal_desc_elicit_list_own(
    const struct dj_desc_elicit*  _form,
    const char*                   _rest,
    struct dj_internal_desc_left* _left
)
{
    char name[D_DESC_ELICIT_NAME] = { 0 };

    (void)d_internal_desc_elicit_name(_form,
                                      _rest,
                                      name);

    // a question not answered, while there is room
    if ( (_left->count < D_INTERNAL_DESC_ELICIT_ANSWERS) &&
         (d_internal_desc_elicit_said(_form,
                                      name) == NULL) )
    {
        (void)snprintf(_left->names[_left->count++],
                       D_DESC_ELICIT_NAME,
                       "%s",
                       name);
    }

    return;
}

/**
 * @brief Lists the forms question, once its waits are over, and a question
 *        for each of the category's forms it was answered without.
 *
 * @param[in]     _form  the form.
 * @param[in,out] _left  the list.
 */
static
void
d_internal_desc_elicit_left_forms(
    const struct dj_desc_elicit*  _form,
    struct dj_internal_desc_left* _left
)
{
    const char* forms = d_internal_desc_elicit_own_said(_form,
                                                        "forms");

    d_internal_desc_elicit_list_own(_form,
                                    "forms",
                                    _left);

    // each form of the category
    for (size_t f = 0;
         ( (forms != NULL) &&
           (f < D_INTERNAL_DESC_ELICIT_FORMS) );
         ++f)
    {
        const char* key                      =
            dj_internal_desc_elicit_forms[f].name;
        char        rest[D_DESC_ELICIT_NAME] = { 0 };

        // one not said yet: asked
        if ( (dj_internal_desc_elicit_forms[f].category ==
              _form->kind->category) &&
             (!d_internal_desc_elicit_has(forms,
                                          key,
                                          strlen(key))) )
        {
            (void)snprintf(rest,
                           sizeof(rest),
                           "form.%s",
                           key);
            d_internal_desc_elicit_list_own(_form,
                                            rest,
                                            _left);
        }
    }

    return;
}

/**
 * @brief The questions left about the phrases any verb may take: one for
 *        each group with a preposition on the session's list, and one
 *        ("other") for those on it in no group.
 *
 * @param[in]     _form  the form.
 * @param[in,out] _left  the list.
 */
static
void
d_internal_desc_elicit_left_adjuncts(
    const struct dj_desc_elicit*  _form,
    struct dj_internal_desc_left* _left
)
{
    const size_t groups = _form->q.counts[D_INTERNAL_DESC_ELICIT_GROUP];

    // each group, and then the prepositions in none
    for (size_t g = 0; g <= groups; ++g)
    {
        const struct dj_internal_desc_pair* group                    =
            (g < groups) ? &_form->q.tables[D_INTERNAL_DESC_ELICIT_GROUP][g]
                         : NULL;
        char                                rest[D_DESC_ELICIT_NAME] = { 0 };
        int                                 any                      = 0;

        // any free preposition in it, or, for the last, in no group
        for (size_t i = 0;
             ( (!any) &&
               (i < _form->free_count) );
             ++i)
        {
            any = (group != NULL)
                  ? d_internal_desc_elicit_grouped(group,
                                                   _form->free_[i])
                  : !d_internal_desc_elicit_in_group(_form,
                                                     _form->free_[i]);
        }

        // one: its adjuncts asked about
        if (any)
        {
            (void)snprintf(rest,
                           sizeof(rest),
                           "adjuncts.%.*s",
                           (group != NULL) ? (int)group->name.n : 5,
                           (group != NULL) ? group->name.at : "other");
            d_internal_desc_elicit_list_own(_form,
                                            rest,
                                            _left);
        }
    }

    return;
}

/**
 * @brief Lists the question about the role a phrase marks (verb.role.PREP),
 *        for a phrase the verb takes whose preposition may mark another role
 *        than its own (its mark line).
 *
 * @param[in]     _form   the form.
 * @param[in]     _prep   the phrase's preposition.
 * @param[in]     _taken  1 when the verb was said to take it.
 * @param[in,out] _left   the list.
 */
static
void
d_internal_desc_elicit_left_role(
    const struct dj_desc_elicit*  _form,
    const char*                   _prep,
    int                           _taken,
    struct dj_internal_desc_left* _left
)
{
    char rest[D_DESC_ELICIT_NAME] = { 0 };

    if ( (_taken) &&
         (d_internal_desc_elicit_named(_form,
                                       D_INTERNAL_DESC_ELICIT_MARK,
                                       _prep,
                                       strlen(_prep)) != NULL) )
    {
        (void)snprintf(rest,
                       sizeof(rest),
                       "role.%s",
                       _prep);
        d_internal_desc_elicit_list_own(_form,
                                        rest,
                                        _left);
    }

    return;
}

/**
 * @brief The questions left about a verb: its forms, and each said wrong;
 *        what it takes; then its phrases and the phrases any verb may take,
 *        and the role of each it takes that its preposition may mark
 *        otherwise (d_internal_desc_elicit_left_role);
 *        whether it is stative; whether it takes a passive and what its
 *        object can be, once it is said to take one; what its subject can
 *        be; and its gloss.
 *
 * @param[in]     _form  the form.
 * @param[in,out] _left  the list.
 */
static
void
d_internal_desc_elicit_left_verb(
    const struct dj_desc_elicit*  _form,
    struct dj_internal_desc_left* _left
)
{
    const char* takes = d_internal_desc_elicit_said(_form,
                                                    "verb.takes");
    const char* preps = d_internal_desc_elicit_said(_form,
                                                    "verb.preps");

    d_internal_desc_elicit_left_forms(_form,
                                      _left);
    d_internal_desc_elicit_list_own(_form,
                                    "takes",
                                    _left);

    // the complements
    if (takes != NULL)
    {
        d_internal_desc_elicit_list_own(_form,
                                        "preps",
                                        _left);
    }

    // each preposition's role
    for (size_t i = 0;
         ( (preps != NULL) &&
           (i < _form->prep_count) );
         ++i)
    {
        d_internal_desc_elicit_left_role(_form,
                                         _form->preps[i],
                                         d_internal_desc_elicit_has(
                                             preps,
                                             _form->preps[i],
                                             strlen(_form->preps[i])),
                                         _left);
    }

    // the adjuncts
    if (takes != NULL)
    {
        d_internal_desc_elicit_left_adjuncts(_form,
                                             _left);
    }

    // each free preposition's role
    for (size_t i = 0; i < _form->free_count; ++i)
    {
        d_internal_desc_elicit_left_role(_form,
                                         _form->free_[i],
                                         d_internal_desc_elicit_adjunct_taken(
                                             _form,
                                             _form->free_[i]),
                                         _left);
    }

    d_internal_desc_elicit_list_own(_form,
                                    "stative",
                                    _left);

    // with an object: whether it is said
    if ( (takes != NULL) &&
         (d_internal_desc_elicit_object(_form)) )
    {
        d_internal_desc_elicit_list_own(_form,
                                        "passive",
                                        _left);
        d_internal_desc_elicit_list_own(_form,
                                        "object",
                                        _left);
    }

    d_internal_desc_elicit_list_own(_form,
                                    "subject",
                                    _left);
    d_internal_desc_elicit_list_own(_form,
                                    "gloss",
                                    _left);

    return;
}

/**
 * @brief The questions left about a noun: the article before it, where the
 *        language has articles; whether it is counted, and then, unless only
 *        an amount of it is said, its plural and each form said wrong; which
 *        of the lexicons' nouns of its spelling it is, where they have more
 *        than one; what it can be; whether it can be a name; and its gloss.
 *
 * @param[in]     _form  the form.
 * @param[in,out] _left  the list.
 */
static
void
d_internal_desc_elicit_left_noun(
    const struct dj_desc_elicit*  _form,
    struct dj_internal_desc_left* _left
)
{
    const char*                    count =
        d_internal_desc_elicit_own_said(_form,
                                        "count");
    const struct dj_desc_language* lang  = d_desc_language(_form->session);
    const int                      one   = d_internal_desc_elicit_has(count,
                                                                      "one",
                                                                      3u);

    d_internal_desc_elicit_list_own(_form,
                                    "count",
                                    _left);

    // a count noun: its forms
    if ( (count != NULL) &&
         ( (one) ||
           (!d_internal_desc_elicit_has(count,
                                        "much",
                                        4u)) ) )
    {
        d_internal_desc_elicit_left_forms(_form,
                                          _left);
    }

    // an article, where the language has a rule
    if ( (lang != NULL) &&
         (lang->article != NULL) )
    {
        d_internal_desc_elicit_list_own(_form,
                                        "article",
                                        _left);
    }

    // more than one sense: which
    if (_form->sense_count > 1u)
    {
        d_internal_desc_elicit_list_own(_form,
                                        "sense",
                                        _left);
    }

    d_internal_desc_elicit_list_own(_form,
                                    "type",
                                    _left);
    d_internal_desc_elicit_list_own(_form,
                                    "name",
                                    _left);
    d_internal_desc_elicit_list_own(_form,
                                    "gloss",
                                    _left);

    return;
}

/**
 * @brief The questions left about an adjective or an adverb: an adjective's
 *        grading, its forms once it is said to grade
 *        (d_internal_desc_elicit_left_forms), and its complements; an
 *        adverb's position and kind; and the gloss.
 *
 * @param[in]     _form  the form.
 * @param[in,out] _left  the list.
 */
static
void
d_internal_desc_elicit_left_other(
    const struct dj_desc_elicit*  _form,
    struct dj_internal_desc_left* _left
)
{
    // an adjective: its grades
    if (_form->kind->category == D_DESC_CATEGORY_ADJ)
    {
        const char* grade = d_internal_desc_elicit_own_said(_form,
                                                            "grade");

        d_internal_desc_elicit_list_own(_form,
                                        "grade",
                                        _left);

        // graded where any of its sentences is said: its forms
        if ( (grade != NULL) &&
             (strcmp(grade,
                     "none") != 0) )
        {
            d_internal_desc_elicit_left_forms(_form,
                                              _left);
        }

        d_internal_desc_elicit_list_own(_form,
                                        "complements",
                                        _left);
    }
    else
    {
        d_internal_desc_elicit_list_own(_form,
                                        "position",
                                        _left);
        d_internal_desc_elicit_list_own(_form,
                                        "kind",
                                        _left);
    }

    d_internal_desc_elicit_list_own(_form,
                                    "gloss",
                                    _left);

    return;
}

/**
 * @brief The names of the questions left to ask, those that wait on another
 *        left out, by the form's category.
 *
 * @param[in]  _form  the form.
 * @param[out] _left  the list.
 */
static
void
d_internal_desc_elicit_left(
    const struct dj_desc_elicit*  _form,
    struct dj_internal_desc_left* _left
)
{
    _left->count = 0u;

    // the questions left, by category
    switch (_form->kind->category)
    {
        case D_DESC_CATEGORY_VERB:
            d_internal_desc_elicit_left_verb(_form,
                                             _left);
            break;

        case D_DESC_CATEGORY_NOUN:
            d_internal_desc_elicit_left_noun(_form,
                                             _left);
            break;

        default:
            d_internal_desc_elicit_left_other(_form,
                                              _left);
            break;
    }

    return;
}

// 8.2    What an answer is worth
//------------------------------------------------------------------------------
/**
 * @brief How many of a verb's frames' takers among the session's verbs with
 *        frames take what a takes choice says (a frame lets exactly its
 *        complements) or a preposition (a frame lists it).
 *
 * @param[in]  _e      the verb, with frames.
 * @param[in]  _bits   the complements, when _prep is NULL.
 * @param[in]  _prep   the preposition, or NULL.
 * @return 1 when it takes it, else 0.
 */
static
int
d_internal_desc_elicit_frame_takes(
    const struct dj_desc_entry* _e,
    unsigned                    _bits,
    const char*                 _prep
)
{
    int takes = 0;

    // each frame, until one takes the preposition
    for (const char* at = _e->frames;
         ( (at != NULL) &&
           (!takes) );
          )
    {
        const char*          bar = strchr(at,
                                          '|');
        const size_t         n   = (bar != NULL) ? (size_t)(bar - at)
                                                 : strlen(at);
        struct dj_desc_frame f;  // filled before it is read

        // a frame that reads: its markers
        if (d_desc_internal_frame_read(at,
                                       n,
                                       &f) == 0)
        {
            // each marker, for the preposition
            for (unsigned m = 0u;
                 ( (_prep != NULL) &&
                   (m < f.count) );
                 ++m)
            {
                takes |= ( (f.marks[m].marker_size == strlen(_prep)) &&
                           (memcmp(f.marks[m].marker,
                                   _prep,
                                   f.marks[m].marker_size) == 0) );
            }

            takes |= ( (_prep == NULL)            &&
                       ((f.need & ~_bits) == 0u)  &&
                       ((_bits & ~(unsigned)(f.need | f.may)) == 0u) );
        }

        at = (bar != NULL) ? bar + 1 : NULL;
    }

    return takes;
}

/**
 * @brief How many words like the form's the session's layers hold, and how
 *        many of them take a choice: for verb.takes and verb.preps, the verbs
 *        with frames (d_internal_desc_elicit_frame_takes); for noun.count, the
 *        nouns, of which those not mass and not plural-only are said one,
 *        and those mass an amount; 0 for any other question.
 *
 * @param[in]  _form    the form.
 * @param[in]  _q       the question, made.
 * @param[in]  _c       the choice.
 * @param[out] _taken   how many take it.
 * @return how many words are like the form's, 0 for no count.
 */
static
unsigned
d_internal_desc_elicit_known(
    const struct dj_desc_elicit*          _form,
    const struct dj_desc_elicit_question* _q,
    size_t                                _c,
    unsigned*                             _taken
)
{
    const struct dj_internal_desc_slice s     =
        { _q->choice_names[_c], strlen(_q->choice_names[_c]) };
    const int                           takes =
        (strcmp(_q->name,
                "verb.takes") == 0);
    const int                           preps =
        (strcmp(_q->name,
                "verb.preps") == 0);
    const int                           count =
        (strcmp(_q->name,
                "noun.count") == 0);
    unsigned                            bits  = 0u;
    unsigned                            like  = 0u;

    *_taken = 0u;

    // a question no count is kept for
    if ( (!((takes) &&
            (d_internal_desc_elicit_combo(s,
                                          &bits) == 0)))  &&
         (!preps)                                         &&
         (!count) )
    {
        return 0u;
    }

    // each lexicon
    for (size_t l = 0; l < _form->session->layer_count; ++l)
    {
        const struct dj_desc_lexicon* x = _form->session->layers[l];

        // each entry
        for (size_t i = 0; i < d_desc_lexicon_count(x); ++i)
        {
            const struct dj_desc_entry* e = d_desc_lexicon_entry(x,
                                                                 i);

            // no entry, another category, or a verb with no frames
            if ( (e == NULL)                             ||
                 (e->category != _form->kind->category)  ||
                 ( (!count) &&
                   (e->frames == NULL) ) )
            {
                continue;
            }

            ++like;
            *_taken += count
                ? ( d_internal_desc_elicit_is(s,
                                              "much")
                    ? ( (e->flags & D_DESC_FLAG_MASS) != 0u )
                    : ( (e->flags & (D_DESC_FLAG_MASS |
                                     D_DESC_FLAG_PLURAL_ONLY)) == 0u ) )
                : (unsigned)d_internal_desc_elicit_frame_takes(e,
                                                               bits,
                                                               preps ? s.at
                                                                     : NULL);
        }
    }

    return like;
}

/**
 * @brief The base-2 logarithm of a number above 0, worked out here so that the
 *        form links no maths library: the number taken to [0.5, 1) by halving
 *        or doubling, then 2 atanh((x - 1) / (x + 1)) by its series, to well
 *        past a double's precision there.
 *
 * @param[in] _x  the number, above 0.
 * @return its base-2 logarithm.
 */
static
double
d_internal_desc_elicit_log2(
    double _x
)
{
    double x     = _x;
    double e     = 0.0;
    double sum   = 0.0;

    // halved or doubled to [0.5, 1)
    while (x < 0.5)
    {
        x *= 2.0;
        e -= 1.0;
    }

    while (x >= 1.0)
    {
        x /= 2.0;
        e += 1.0;
    }

    double z    = (x - 1.0) / (x + 1.0);
    double z2   = z * z;
    double term = z;

    // the series of atanh
    for (int k = 1; k < 48; k += 2)
    {
        sum  += term / (double)k;
        term *= z2;
    }

    return e + (2.0 * sum / 0.69314718055994530942);
}

/**
 * @brief What a question's answer is worth: over its choices, the entropy of
 *        a yes, as many of the words like the form's take what each says,
 *        counted one more each way; a bit a choice where no count says, and
 *        a bit for a question with no choices.
 *
 * @param[in] _form  the form.
 * @param[in] _q     the question, made.
 * @return the bits.
 */
static
double
d_internal_desc_elicit_worth(
    const struct dj_desc_elicit*          _form,
    const struct dj_desc_elicit_question* _q
)
{
    double bits = (_q->count == 0u) ? 1.0 : 0.0;

    // each choice: how many words like it take it
    for (size_t c = 0; c < _q->count; ++c)
    {
        unsigned       taken = 0u;
        const unsigned like  = d_internal_desc_elicit_known(_form,
                                                            _q,
                                                            c,
                                                            &taken);

        // no count: a bit
        if (like == 0u)
        {
            bits += 1.0;

            continue;
        }

        double p = ((double)taken + 1.0) / ((double)like + 2.0);
        bits -= (p * d_internal_desc_elicit_log2(p)) +
                ((1.0 - p) * d_internal_desc_elicit_log2(1.0 - p));
    }

    return bits;
}

// 8.3    A verb's fewest frames
//------------------------------------------------------------------------------
/**
 * @brief Whether _k of the sets a frame may let, from _start on, together let
 *        exactly _target, with what those before them let; their indexes
 *        written into _pick from _depth on.
 *
 * @param[in]  _lets    what each frame lets, a bit a set.
 * @param[in]  _n       how many frames.
 * @param[in]  _target  what they must let.
 * @param[in]  _k       how many more to take.
 * @param[in]  _start   the first that may be taken.
 * @param[in]  _so_far  what those taken let.
 * @param[out] _pick    the indexes taken.
 * @param[in]  _depth   how many are taken.
 * @return 1 when they do, else 0.
 */
static
int
d_internal_desc_elicit_search(
    const unsigned* _lets,
    size_t          _n,
    unsigned        _target,
    size_t          _k,
    size_t          _start,
    unsigned        _so_far,
    size_t*         _pick,
    size_t          _depth
)
{
    // none more to take: whether they let it
    if (_k == 0u)
    {
        return _so_far == _target;
    }

    // each frame from _start, taken in turn
    for (size_t i = _start; i < _n; ++i)
    {
        _pick[_depth] = i;

        // these let it
        if (d_internal_desc_elicit_search(_lets,
                                          _n,
                                          _target,
                                          _k - 1u,
                                          i + 1u,
                                          _so_far | _lets[i],
                                          _pick,
                                          _depth + 1u))
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief Whether _k frames, among those no other lets more than, let exactly
 *        _target; their indexes into _pick.
 *
 * @param[in]  _lets    what each frame lets.
 * @param[in]  _n       how many frames: 81 at most.
 * @param[in]  _target  what they must let.
 * @param[in]  _k       how many to take: 16 at most.
 * @param[out] _pick    the indexes taken, into _lets.
 * @return 1 when they do, else 0.
 */
static
int
d_internal_desc_elicit_choose(
    const unsigned* _lets,
    size_t          _n,
    unsigned        _target,
    size_t          _k,
    size_t*         _pick
)
{
    unsigned most[81] = { 0 };
    size_t   from[81] = { 0 };
    size_t   at[16]   = { 0 };
    size_t   m        = 0u;

    // each frame no other lets more than
    for (size_t i = 0; i < _n; ++i)
    {
        int under = 0;

        // another that lets more
        for (size_t j = 0;
             ( (!under) &&
               (j < _n) );
             ++j)
        {
            under = ( (j != i)                        &&
                      ((_lets[i] & ~_lets[j]) == 0u)  &&
                      ( (_lets[i] != _lets[j]) ||
                        (j < i) ) );
        }

        // none: kept
        if (!under)
        {
            most[m] = _lets[i];
            from[m] = i;
            ++m;
        }
    }

    // too few, or none of _k let it
    if ( (_k > m) ||
         (!d_internal_desc_elicit_search(most,
                                         m,
                                         _target,
                                         _k,
                                         0u,
                                         0u,
                                         at,
                                         0u)) )
    {
        return 0;
    }

    // the indexes, into _lets
    for (size_t i = 0; i < _k; ++i)
    {
        _pick[i] = from[at[i]];
    }

    return 1;
}


//==============================================================================
// 9.  ANSWERS TAKEN
//==============================================================================

/**
 * @brief Whether a byte is a letter of a word: an ASCII letter, or a byte of
 *        a character past ASCII.
 *
 * @param[in] _c  the byte.
 * @return 1 when it is, else 0.
 */
static
int
d_internal_desc_elicit_letter(
    char _c
)
{
    const unsigned char c = (unsigned char)_c;

    return ( ( ((c | 0x20u) >= 'a') &&
               ((c | 0x20u) <= 'z') ) ||
             (c >= 0x80u) );
}

/**
 * @brief Whether a gloss's words are each one a lexicon of the session has, or
 *        one of its language's number words (L23 A); a possessive's 's left
 *        out.
 *
 * @param[in]  _session   the session.
 * @param[in]  _gloss     the gloss.
 * @param[out] _word      the first word that is not, when there is one.
 * @param[in]  _capacity  _word's size in bytes.
 * @return 1 when every word is, else 0.
 */
static
int
d_internal_desc_elicit_gloss_words(
    const struct dj_desc* _session,
    const char*           _gloss,
    char*                 _word,
    size_t                _capacity
)
{
    const struct dj_desc_language* lang    = d_desc_language(_session);
    const char* const*             numbers =
        (lang != NULL) ? lang->number_words : NULL;

    // each word of the gloss
    for (const char* p = _gloss; *p != '\0'; )
    {
        const char* start = p;

        // its letters
        while ( (*p != '\0') &&
                (d_internal_desc_elicit_letter(*p)) )
        {
            ++p;
        }

        size_t n = (size_t)(p - start);

        // a possessive 's
        if ( (*p == '\'') &&
             ((p[1] | 0x20) == 's') )
        {
            p += 2;
        }

        // the marks after it
        while ( (*p != '\0') &&
                (!d_internal_desc_elicit_letter(*p)) )
        {
            ++p;
        }

        // no letters
        if (n == 0u)
        {
            continue;
        }

        int known = d_desc_known(_session,
                                 start,
                                 n);

        // a number word
        for (size_t i = 0;
             ( (!known)           &&
               (numbers != NULL)  &&
               (numbers[i] != NULL) );
             ++i)
        {
            known = ( (strlen(numbers[i]) == n) &&
                      (strncmp(numbers[i],
                               start,
                               n) == 0) );
        }

        // a word no lexicon has
        if (!known)
        {
            (void)snprintf(_word,
                           _capacity,
                           "%.*s",
                           (int)n,
                           start);

            return 0;
        }
    }

    return 1;
}

/**
 * @brief Whether a text is one or more words of letters, "-" and "'", one
 *        space apart, and no more than _most of them.
 *
 * @param[in] _text  the text.
 * @param[in] _most  the most words.
 * @return 1 when it is, else 0.
 */
static
int
d_internal_desc_elicit_words(
    const char* _text,
    size_t      _most
)
{
    size_t words = 0u;

    // each word of the text
    for (const char* p = _text; *p != '\0'; )
    {
        const char* start = p;

        // its letters, hyphens and apostrophes
        while ( (d_internal_desc_elicit_letter(*p)) ||
                ( (p != start) &&
                  ( (*p == '-') ||
                    (*p == '\'') ) ) )
        {
            ++p;
        }

        // no word, or one that runs into a mark
        if ( (p == start) ||
             ( (*p != '\0') &&
               (*p != ' ') ) )
        {
            return 0;
        }

        ++words;

        if (*p == ' ')
        {
            ++p;

            // nothing after the space
            if (*p == '\0')
            {
                return 0;
            }
        }
    }

    return ( (words != 0u) &&
             (words <= _most) );
}

/**
 * @brief The choices a pick or one answer names, by name or number, kept as
 *        their names in the question's order, one space apart; "none" for no
 *        choice, a pick's only.
 *
 * @param[in]  _q         the question.
 * @param[in]  _answer    the answer.
 * @param[out] _kept      the names.
 * @param[in]  _capacity  _kept's size in bytes.
 * @return how many choices, or -1 for a word that names none.
 */
static
int
d_internal_desc_elicit_chosen(
    const struct dj_desc_elicit_question* _q,
    const char*                           _answer,
    char*                                 _kept,
    size_t                                _capacity
)
{
    unsigned char picked[D_DESC_ELICIT_CHOICES] = { 0 };
    int           count                         = 0;
    size_t        at                            = 0u;

    // each choice named in the answer
    for (const char* p = _answer; *p != '\0'; )
    {
        const char* start = p;
        size_t      c     = 0u;

        // up to a space or comma
        while ( (*p != '\0')  &&
                (*p != ' ')   &&
                (*p != ',') )
        {
            ++p;
        }

        size_t n = (size_t)(p - start);

        // the spaces and commas after
        while ( (*p == ' ') ||
                (*p == ',') )
        {
            ++p;
        }

        // none, where a pick may be empty
        if ( (n == 4u)           &&
             (strncmp(start,
                      "none",
                      4u) == 0)  &&
             (_q->kind == D_DESC_ELICIT_PICK) )
        {
            continue;
        }

        // a number: the choice by its place
        if ( (start[0] >= '0') &&
             (start[0] <= '9') )
        {
            char* end = NULL;

            // a number is the whole word, or it names no choice
            c = (size_t)strtoul(start,
                                &end,
                                10) - 1u;
            c = (end == start + n) ? c : _q->count;
        }
        else
        {
            // else by its name
            while ( (c < _q->count) &&
                    ( (strlen(_q->choice_names[c]) != n) ||
                      (strncmp(_q->choice_names[c],
                               start,
                               n) != 0) ) )
            {
                ++c;
            }
        }

        if (c >= _q->count)
        {
            return -1;
        }

        count    += picked[c] ? 0 : 1;
        picked[c] = 1u;
    }

    _kept[0] = '\0';

    // each choice picked, by name
    for (size_t c = 0; c < _q->count; ++c)
    {
        if (picked[c])
        {
            d_internal_desc_elicit_puts(_kept,
                                        _capacity,
                                        &at,
                                        (at != 0u) ? " " : "");
            d_internal_desc_elicit_puts(_kept,
                                        _capacity,
                                        &at,
                                        _q->choice_names[c]);
        }
    }

    if (count == 0)
    {
        (void)snprintf(_kept,
                       _capacity,
                       "none");
    }

    return count;
}

/**
 * @brief Whether a question is of the form's category and named so past it.
 *
 * @param[in] _form  the form.
 * @param[in] _q     the question.
 * @param[in] _rest  the name past the category's; with a final ".", any name
 *                   that starts so.
 * @return 1 when it is, else 0.
 */
static
int
d_internal_desc_elicit_asked_is(
    const struct dj_desc_elicit*          _form,
    const struct dj_desc_elicit_question* _q,
    const char*                           _rest
)
{
    char         name[D_DESC_ELICIT_NAME] = { 0 };
    const size_t n                        = strlen(_rest);

    (void)d_internal_desc_elicit_name(_form,
                                      _rest,
                                      name);

    return ( (n != 0u) &&
             (_rest[n - 1u] == '.') )
           ? (strncmp(_q->name,
                      name,
                      strlen(name)) == 0)
           : (strcmp(_q->name,
                     name) == 0);
}

/**
 * @brief Takes a form typed as more than one word where it is the form's word
 *        line and the lemma ("more real"; d_internal_desc_elicit_said_with),
 *        and refuses every other, saying what a form may be.
 *
 * @param[in]  _form          the form.
 * @param[in]  _q             the question: CATEGORY.form.NAME.
 * @param[in]  _kept          the words, their outer spaces off.
 * @param[out] _why           why they are not taken; may be NULL.
 * @param[in]  _why_capacity  _why's size in bytes.
 * @return 0 when taken, else 1.
 */
static
int
d_internal_desc_elicit_one_form(
    const struct dj_desc_elicit*          _form,
    const struct dj_desc_elicit_question* _q,
    const char*                           _kept,
    char*                                 _why,
    size_t                                _why_capacity
)
{
    char said[D_DESC_ELICIT_TEXT]       = { 0 };
    char text[D_DESC_ELICIT_TEXT + 32u] = { 0 };

    // the form asked about, said with its word line
    for (size_t f = 0; f < D_INTERNAL_DESC_ELICIT_FORMS; ++f)
    {
        char rest[D_DESC_ELICIT_NAME] = { 0 };

        (void)snprintf(rest,
                       sizeof(rest),
                       "form.%s",
                       dj_internal_desc_elicit_forms[f].name);

        if ( (dj_internal_desc_elicit_forms[f].category ==
              _form->kind->category)                  &&
             (d_internal_desc_elicit_asked_is(_form,
                                              _q,
                                              rest))  &&
             (d_internal_desc_elicit_said_with(_form,
                                               f,
                                               said,
                                               sizeof(said))) )
        {
            break;
        }
    }

    // its word line and the lemma: taken
    if ( (said[0] != '\0') &&
         (strcmp(_kept,
                 said) == 0) )
    {
        return 0;
    }

    (void)snprintf(text,
                   sizeof(text),
                   "a form is one word%s%s%s",
                   (said[0] != '\0') ? ", or \"" : "",
                   said,
                   (said[0] != '\0') ? "\"" : "");

    return d_internal_desc_elicit_why(_why,
                                      _why_capacity,
                                      text,
                                      _kept);
}

/**
 * @brief Takes the words typed to a type question: a form, one word, or its
 *        word line and the lemma where it has one ("more real";
 *        d_internal_desc_elicit_said_with); a gloss, in words a lexicon has.
 *
 * @param[in]  _form          the form.
 * @param[in]  _q             the question.
 * @param[in]  _kept          the words, their outer spaces off.
 * @param[out] _why           why they are not taken; may be NULL.
 * @param[in]  _why_capacity  _why's size in bytes.
 * @return 0 when taken, else 1.
 */
static
int
d_internal_desc_elicit_typed(
    const struct dj_desc_elicit*          _form,
    const struct dj_desc_elicit_question* _q,
    const char*                           _kept,
    char*                                 _why,
    size_t                                _why_capacity
)
{
    char word[D_INTERNAL_DESC_ELICIT_WORD] = { 0 };

    // nothing typed
    if (_kept[0] == '\0')
    {
        return d_internal_desc_elicit_why(_why,
                                          _why_capacity,
                                          "say something",
                                          NULL);
    }

    // a form that is no word, nor its word line and the lemma
    if ( (d_internal_desc_elicit_asked_is(_form,
                                          _q,
                                          "form.")) &&
         ( (!d_internal_desc_elicit_words(_kept,
                                          1u)) ||
           (strlen(_kept) >= D_INTERNAL_DESC_ELICIT_WORD) ) )
    {
        return d_internal_desc_elicit_one_form(_form,
                                               _q,
                                               _kept,
                                               _why,
                                               _why_capacity);
    }

    // a gloss of words no lexicon has
    if ( (d_internal_desc_elicit_asked_is(_form,
                                          _q,
                                          "gloss")) &&
         (!d_internal_desc_elicit_gloss_words(_form->session,
                                              _kept,
                                              word,
                                              sizeof(word))) )
    {
        return d_internal_desc_elicit_why(_why,
                                          _why_capacity,
                                          "say it in words the lexicon has; "
                                          "it lacks",
                                          word);
    }

    return 0;
}

/**
 * @brief Reads an answer to a question as the form keeps it: yes or no; the
 *        choices' names; the words typed (d_internal_desc_elicit_typed).
 *
 * @param[in]  _form          the form.
 * @param[in]  _q             the question.
 * @param[in]  _answer        the answer.
 * @param[out] _kept          what to keep.
 * @param[in]  _capacity      _kept's size in bytes.
 * @param[out] _why           why it is not taken; may be NULL.
 * @param[in]  _why_capacity  _why's size in bytes.
 * @return 0 when taken, else 1.
 */
static
int
d_internal_desc_elicit_take(
    const struct dj_desc_elicit*          _form,
    const struct dj_desc_elicit_question* _q,
    const char*                           _answer,
    char*                                 _kept,
    size_t                                _capacity,
    char*                                 _why,
    size_t                                _why_capacity
)
{
    int n = 0;

    // the spaces before the answer
    while (*_answer == ' ')
    {
        ++_answer;
    }

    (void)snprintf(_kept,
                   _capacity,
                   "%s",
                   _answer);

    // and after
    for (size_t k = strlen(_kept);
         ( (k > 0u) &&
           (_kept[k - 1u] == ' ') );
         --k)
    {
        _kept[k - 1u] = '\0';
    }

    // a judgement: yes or no
    if (_q->kind == D_DESC_ELICIT_JUDGE)
    {
        n = ( (strcmp(_kept,
                      "yes") == 0) ||
              (strcmp(_kept,
                      "y") == 0) ) ? 1
          : ( (strcmp(_kept,
                      "no") == 0) ||
              (strcmp(_kept,
                      "n") == 0) )  ? 0
                                                                          : -1;
        (void)snprintf(_kept,
                       _capacity,
                       "%s",
                       (n == 1) ? "yes" : "no");

        return (n < 0) ? d_internal_desc_elicit_why(_why,
                                                    _why_capacity,
                                                    "answer yes or no",
                                                    NULL)
                       : 0;
    }

    // a typed answer
    if (_q->kind == D_DESC_ELICIT_TYPE)
    {
        return d_internal_desc_elicit_typed(_form,
                                            _q,
                                            _kept,
                                            _why,
                                            _why_capacity);
    }

    n = d_internal_desc_elicit_chosen(_q,
                                      _answer,
                                      _kept,
                                      _capacity);

    // a pick refused, or a choice of other than one
    if ( (n < 0) ||
         ( (_q->kind == D_DESC_ELICIT_ONE) &&
           (n != 1) ) )
    {
        return d_internal_desc_elicit_why(_why,
                                          _why_capacity,
                                          (_q->kind == D_DESC_ELICIT_ONE)
                                          ? "pick one choice"
                                          : "pick choices by name or number, "
                                            "or none",
                                          NULL);
    }

    return ( (n == 0) &&
             (strcmp(_q->name,
                     "verb.takes") == 0) )
           ? d_internal_desc_elicit_why(_why,
                                        _why_capacity,
                                        "a verb is said some way: pick at "
                                        "least one",
                                        NULL)
           : 0;
}


//==============================================================================
// 10.  THE LINE
//==============================================================================

/**
 * @brief The complements of each takes choice accepted, as D_DESC_FRAME_*
 *        bits: bit N for complements N.
 *
 * @param[in] _form  the form.
 * @return the bits.
 */
static
unsigned
d_internal_desc_elicit_accepted(
    const struct dj_desc_elicit* _form
)
{
    const struct dj_internal_desc_pair* ask      =
        d_internal_desc_elicit_ask(_form,
                                   "verb.takes");
    const char*                         said     =
        d_internal_desc_elicit_said(_form,
                                    "verb.takes");
    unsigned                            accepted = 0u;

    // each takes choice said: the sets accepted
    for (size_t c = 0;
         ( (ask != NULL) &&
           (c < ask->count) );
         ++c)
    {
        const struct dj_internal_desc_pair* ch   =
            d_internal_desc_elicit_choice(_form,
                                          ask,
                                          c);
        unsigned                            bits = 0u;

        if ( (d_internal_desc_elicit_combo(ch->name,
                                           &bits) == 0) &&
             (d_internal_desc_elicit_has(said,
                                         ch->name.at,
                                         ch->name.n)) )
        {
            accepted |= 1u << bits;
        }
    }

    return accepted;
}

/**
 * @brief The fewest frames' complements that let exactly the sets accepted:
 *        each frame a need and a may, letting every set from its need to its
 *        need and may, and none it lets one not accepted.
 *
 * @param[in]  _accepted  a bit for each set accepted.
 * @param[out] _need      each frame's need.
 * @param[out] _may       each frame's may.
 * @return how many frames, 0 for none.
 */
static
size_t
d_internal_desc_elicit_cover(
    unsigned _accepted,
    unsigned _need[16],
    unsigned _may[16]
)
{
    unsigned lets[81] = { 0 };
    unsigned need[81] = { 0 };
    unsigned may[81]  = { 0 };
    size_t   n        = 0u;

    // each need and may
    for (unsigned r = 0u; r < 16u; ++r)
    {
        for (unsigned m = 0u; m < 16u; ++m)
        {
            unsigned set = 0u;

            // a complement both needed and may
            if ((r & m) != 0u)
            {
                continue;
            }

            // the sets it lets
            for (unsigned x = 0u; x < 16u; ++x)
            {
                set |= ( ((x & r) == r) &&
                         ((x & ~(r | m)) == 0u) )
                       ? (1u << x) : 0u;
            }

            // none it lets refused: a frame
            if ((set & ~_accepted) == 0u)
            {
                lets[n] = set;
                need[n] = r;
                may[n]  = m;
                ++n;
            }
        }
    }

    // the smallest number of frames, then the first such in order
    for (size_t k = 1u;
         ( (_accepted != 0u) &&
           (k <= 16u) );
         ++k)
    {
        size_t pick[16] = { 0 };

        // the fewest frames that let them
        if (d_internal_desc_elicit_choose(lets,
                                          n,
                                          _accepted,
                                          k,
                                          pick))
        {
            for (size_t i = 0; i < k; ++i)
            {
                _need[i] = need[pick[i]];
                _may[i]  = may[pick[i]];
            }

            return k;
        }
    }

    return 0u;
}

/**
 * @brief Writes one phrase of a frame, PREP>ROLE, "!" after it where the
 *        clause must have it (DS79 A), a space before it unless it is the
 *        frame's first item.
 *
 * @param[in]     _prep      the preposition.
 * @param[in]     _role      the role it marks.
 * @param[in]     _needed    1 where the clause must have it.
 * @param[out]    _out       where to write.
 * @param[in]     _capacity  _out's size in bytes.
 * @param[in,out] _at        the bytes asked for so far.
 * @param[in]     _start     where the frame starts.
 */
static
void
d_internal_desc_elicit_marked(
    const char* _prep,
    const char* _role,
    int         _needed,
    char*       _out,
    size_t      _capacity,
    size_t*     _at,
    size_t      _start
)
{
    d_internal_desc_elicit_puts(_out,
                                _capacity,
                                _at,
                                (*_at != _start) ? " " : "");
    d_internal_desc_elicit_puts(_out,
                                _capacity,
                                _at,
                                _prep);
    d_internal_desc_elicit_puts(_out,
                                _capacity,
                                _at,
                                ">");
    d_internal_desc_elicit_puts(_out,
                                _capacity,
                                _at,
                                _role);
    d_internal_desc_elicit_puts(_out,
                                _capacity,
                                _at,
                                _needed ? "!" : "");

    return;
}

/**
 * @brief Writes one frame: its complements, each "?" where it may be left
 *        out; then each phrase it takes, its preposition and the role said
 *        for it, "!" after the one it needs, if any; then each phrase any
 *        verb may take that it takes and that was said to mark another role
 *        than its own; one space apart.
 *
 * @param[in]     _form      the form.
 * @param[in]     _need      the complements it needs.
 * @param[in]     _may       those it may take.
 * @param[in]     _needed    the preposition whose phrase it needs, or NULL.
 * @param[out]    _out       where to write.
 * @param[in]     _capacity  _out's size in bytes.
 * @param[in,out] _at        the bytes asked for so far.
 */
static
void
d_internal_desc_elicit_frame(
    const struct dj_desc_elicit* _form,
    unsigned                     _need,
    unsigned                     _may,
    const char*                  _needed,
    char*                        _out,
    size_t                       _capacity,
    size_t*                      _at
)
{
    static const char* const items[] =
    {
        "obj",
        "that",
        "to",
        "as"
    };
    const char*              preps   =
        d_internal_desc_elicit_said(_form,
                                    "verb.preps");
    const size_t             start   = *_at;

    // each complement
    for (unsigned b = 0u; b < 4u; ++b)
    {
        if (((_need | _may) & (1u << b)) != 0u)
        {
            d_internal_desc_elicit_puts(_out,
                                        _capacity,
                                        _at,
                                        (*_at != start) ? " " : "");
            d_internal_desc_elicit_puts(_out,
                                        _capacity,
                                        _at,
                                        items[b]);
            d_internal_desc_elicit_puts(_out,
                                        _capacity,
                                        _at,
                                        ((_may & (1u << b)) != 0u) ? "?" : "");
        }
    }

    // each preposition the verb takes
    for (size_t i = 0; i < _form->prep_count; ++i)
    {
        const char* p                        = _form->preps[i];
        char        name[D_DESC_ELICIT_NAME] = { 0 };

        // one not said
        if (!d_internal_desc_elicit_has(preps,
                                        p,
                                        strlen(p)))
        {
            continue;
        }

        (void)snprintf(name,
                       sizeof(name),
                       "verb.role.%s",
                       p);
        const char* role = d_internal_desc_elicit_said(_form,
                                                       name);
        d_internal_desc_elicit_marked(p,
                                      (role != NULL) ? role : p,
                                      ( (_needed != NULL) &&
                                        (strcmp(_needed,
                                                p) == 0) ),
                                      _out,
                                      _capacity,
                                      _at,
                                      start);
    }

    // a phrase any verb may take, which marks another role after this verb
    for (size_t i = 0; i < _form->free_count; ++i)
    {
        const char* p                        = _form->free_[i];
        char        name[D_DESC_ELICIT_NAME] = { 0 };

        (void)snprintf(name,
                       sizeof(name),
                       "verb.role.%s",
                       p);
        const char* role = d_internal_desc_elicit_said(_form,
                                                       name);

        if ( (role != NULL)    &&
             (strcmp(role,
                     p) != 0)  &&
             (d_internal_desc_elicit_adjunct_taken(_form,
                                                   p)) )
        {
            d_internal_desc_elicit_marked(p,
                                          role,
                                          0,
                                          _out,
                                          _capacity,
                                          _at,
                                          start);
        }
    }

    return;
}

/**
 * @brief The verb's frames as a lexicon keeps them, "|" between: one for each
 *        frame of the cover (d_internal_desc_elicit_cover), each with the
 *        phrases taken (d_internal_desc_elicit_frame); then, where the
 *        phrases were asked after a sentence the verb was not said with ("you
 *        seem like the box", and not "you seem"), one more for each phrase
 *        said, needing it, its other phrases as the rest (DS79 A).
 *
 * @param[in]  _form      the form.
 * @param[out] _out       where to write, or NULL to count alone.
 * @param[in]  _capacity  _out's size in bytes.
 * @param[out] _size      the bytes the frames take, their end not counted.
 * @return how many frames, 0 for none.
 */
static
size_t
d_internal_desc_elicit_frames(
    const struct dj_desc_elicit* _form,
    char*                        _out,
    size_t                       _capacity,
    size_t*                      _size
)
{
    unsigned       need[16] = { 0 };
    unsigned       may[16]  = { 0 };
    size_t         at       = 0u;
    const unsigned accepted = d_internal_desc_elicit_accepted(_form);
    const unsigned base     = d_internal_desc_elicit_object(_form)
                              ? D_DESC_FRAME_OBJ : 0u;
    const char*    preps    = d_internal_desc_elicit_said(_form,
                                                          "verb.preps");
    size_t         n        = d_internal_desc_elicit_cover(accepted,
                                                           need,
                                                           may);

    // an empty text first, where there is a buffer
    if ( (_out != NULL) &&
         (_capacity != 0u) )
    {
        _out[0] = '\0';
    }

    // each frame, a field
    for (size_t f = 0; f < n; ++f)
    {
        d_internal_desc_elicit_puts(_out,
                                    _capacity,
                                    &at,
                                    (f != 0u) ? "|" : "");
        d_internal_desc_elicit_frame(_form,
                                     need[f],
                                     may[f],
                                     NULL,
                                     _out,
                                     _capacity,
                                     &at);
    }

    // each phrase said after a sentence the verb was not said with: a frame
    // of its own, which needs it (DS79 A)
    for (size_t i = 0;
         ( ((accepted & (1u << base)) == 0u) &&
           (i < _form->prep_count) );
         ++i)
    {
        const char* p = _form->preps[i];

        // a preposition not said
        if (!d_internal_desc_elicit_has(preps,
                                        p,
                                        strlen(p)))
        {
            continue;
        }

        d_internal_desc_elicit_puts(_out,
                                    _capacity,
                                    &at,
                                    (n != 0u) ? "|" : "");
        d_internal_desc_elicit_frame(_form,
                                     base,
                                     0u,
                                     p,
                                     _out,
                                     _capacity,
                                     &at);
        ++n;
    }

    *_size = at;

    return n;
}

/**
 * @brief The phrases any verb may take that the verb was not said with: those
 *        on the session's list that no adjunct question's answer picked, one
 *        space apart (DS37 A).
 *
 * @param[in]  _form      the form.
 * @param[out] _out       where to write.
 * @param[in]  _capacity  _out's size in bytes.
 */
static
void
d_internal_desc_elicit_refused(
    const struct dj_desc_elicit* _form,
    char*                        _out,
    size_t                       _capacity
)
{
    size_t at = 0u;

    _out[0] = '\0';

    // each free preposition
    for (size_t i = 0; i < _form->free_count; ++i)
    {
        const char* p = _form->free_[i];

        // one not taken as an adjunct
        if (!d_internal_desc_elicit_adjunct_taken(_form,
                                                  p))
        {
            d_internal_desc_elicit_puts(_out,
                                        _capacity,
                                        &at,
                                        (at != 0u) ? " " : "");
            d_internal_desc_elicit_puts(_out,
                                        _capacity,
                                        &at,
                                        p);
        }
    }

    return;
}

/**
 * @brief Writes the line the answers settle into a lexicon of one entry, and
 *        that lexicon's text into _out: the entry as settled
 *        (d_internal_desc_elicit_entry), a verb's frames and refuses=, and
 *        the gloss typed.
 *
 * @note A verb's frames are as long as the phrases it takes make them, held
 *       on the heap; the lexicon refuses frames past its limit (DS67 A).
 *
 * @param[in,out] _form      the form.
 * @param[out]    _out       where to write; NULL for none.
 * @param[in]     _capacity  _out's size in bytes.
 * @return the lexicon, the caller's to free, or NULL for no memory or frames
 *         the lexicon refuses.
 */
static
struct dj_desc_lexicon*
d_internal_desc_elicit_settle(
    struct dj_desc_elicit* _form,
    char*                  _out,
    size_t                 _capacity
)
{
    char*                       frames                         = NULL;
    size_t                      size                           = 0u;
    char                        refused[D_DESC_ELICIT_TEXT]    = { 0 };
    const struct dj_desc_entry* had                            =
        d_internal_desc_elicit_entry(_form);
    struct dj_desc_lexicon*     one                            =
        d_desc_lexicon_new(d_desc_language(_form->session),
                           "elicit");
    const char*                 gloss                          =
        d_internal_desc_elicit_own_said(_form,
                                        "gloss");
    struct dj_desc_entry        e                              = { 0 };

    // no memory for the lexicon
    if ( (had == NULL) ||
         (one == NULL) )
    {
        d_desc_lexicon_free(one);

        return NULL;
    }

    e = *had;

    size_t framed = (_form->kind->category == D_DESC_CATEGORY_VERB)
               ? d_internal_desc_elicit_frames(_form,
                                               NULL,
                                               0u,
                                               &size)
               : 0u;

    // a verb's frames, counted, then written as long as they are
    if (framed != 0u)
    {
        frames = (char*)malloc(size + 1u);

        // the frames written, where there is memory for them
        if (frames != NULL)
        {
            (void)d_internal_desc_elicit_frames(_form,
                                                frames,
                                                size + 1u,
                                                &size);
        }

        e.frames = frames;
    }

    // a verb: its refuses=
    if (_form->kind->category == D_DESC_CATEGORY_VERB)
    {
        d_internal_desc_elicit_refused(_form,
                                       refused,
                                       sizeof(refused));
        e.refuses = (refused[0] != '\0') ? refused : NULL;
    }

    e.gloss = (gloss != NULL) ? gloss : had->gloss;

    // no memory for the frames, or an entry the lexicon refused; the frames,
    // copied into the lexicon, freed either way
    if ( ( (framed != 0u) &&
           (frames == NULL) ) ||
         (d_desc_lexicon_add(one,
                             &e,
                             D_DESC_POLICY_REPLACE) < 0) )
    {
        free(frames);
        d_desc_lexicon_free(one);

        return NULL;
    }

    free(frames);

    // the line, where asked
    if (_out != NULL)
    {
        (void)d_desc_lexicon_write(one,
                                   _out,
                                   _capacity);
    }

    return one;
}


//==============================================================================
// 11.  THE CHECK
//==============================================================================

/**
 * @brief Whether a term holds a word desc does not know, one marked new (a *
 *        where it is written), at any depth.
 *
 * @param[in] _term   the term.
 * @param[in] _depth  how deep the search is; past
 *                    D_INTERNAL_DESC_ELICIT_DEPTH, taken as holding one.
 * @return 1 when it does, else 0.
 */
static
int
d_internal_desc_elicit_unknown(
    const struct dj_desc_term* _term,
    size_t                     _depth
)
{
    // too deep to say: as a word not known
    if (_depth > D_INTERNAL_DESC_ELICIT_DEPTH)
    {
        return 1;
    }

    // a word desc did not know
    if ( (_term != NULL) &&
         ((_term->flags & D_DESC_TERM_FLAG_NEW) != 0u) )
    {
        return 1;
    }

    // a list: each item
    for (size_t i = 0;
         ( (_term != NULL)                    &&
           (_term->kind == D_DESC_TERM_LIST)  &&
           (i < _term->count) );
         ++i)
    {
        // an item holding one
        if (d_internal_desc_elicit_unknown(_term->items[i],
                                           _depth + 1u))
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief Whether a term fits an item of a place that is no list: the same
 *        word, by its symbol, whatever senses it has in other domains, and
 *        one desc knows; anything else the same term (d_desc_term_equal).
 *
 * @param[in] _place  the place's item.
 * @param[in] _term   the term.
 * @return 1 when it fits, else 0.
 */
static
int
d_internal_desc_elicit_fits_atom(
    const struct dj_desc_term* _place,
    const struct dj_desc_term* _term
)
{
    // two symbols: one word, known
    if ( (_place->kind == D_DESC_TERM_SYMBOL)  &&
         (_term->kind == D_DESC_TERM_SYMBOL) )
    {
        return ( (_place->symbol == _term->symbol)                &&
                 ((_term->flags & D_DESC_TERM_FLAG_NEW) == 0u) ) ? 1 : 0;
    }

    return d_desc_term_equal(_place,
                             _term);
}

/**
 * @brief Whether a list's items, from one on, fit a place's items, from one
 *        on: each in its turn, a list's by its own items and anything else by
 *        d_internal_desc_elicit_fits_atom, the rest word standing for any run
 *        of items, as few as let the others fit.
 *
 * @param[in] _place  the place, a list.
 * @param[in] _i      its first item to fit.
 * @param[in] _term   the term, a list.
 * @param[in] _j      its first item to fit.
 * @param[in] _rest   the rest word's symbol.
 * @param[in] _depth  how deep the search is; past
 *                    D_INTERNAL_DESC_ELICIT_DEPTH, no fit.
 * @return 1 when they fit, else 0.
 */
static
int
d_internal_desc_elicit_fits_items(
    const struct dj_desc_term* _place,
    size_t                     _i,
    const struct dj_desc_term* _term,
    size_t                     _j,
    uint32_t                   _rest,
    size_t                     _depth
)
{
    // each of the place's items in its turn
    while (_i < _place->count)
    {
        const struct dj_desc_term* const p = _place->items[_i];

        // the rest word: any run of items, the fewest first
        if ( (p->kind == D_DESC_TERM_SYMBOL) &&
             (p->symbol == _rest) )
        {
            // each run, from none to every item left
            for (size_t k = _j; k <= _term->count; ++k)
            {
                // the place's other items fit after it
                if (d_internal_desc_elicit_fits_items(_place,
                                                      _i + 1u,
                                                      _term,
                                                      k,
                                                      _rest,
                                                      _depth))
                {
                    return 1;
                }
            }

            return 0;
        }

        const struct dj_desc_term* const t = (_j < _term->count)
                                                 ? _term->items[_j]
                                                 : NULL;

        // no item left; a list that is not one, too deep, or whose items do
        // not fit; or anything else that does not fit
        if ( (t == NULL)                                                ||
             ( (p->kind == D_DESC_TERM_LIST) &&
               ( (t->kind != D_DESC_TERM_LIST)             ||
                 (_depth >= D_INTERNAL_DESC_ELICIT_DEPTH)  ||
                 (!d_internal_desc_elicit_fits_items(p,
                                                     0u,
                                                     t,
                                                     0u,
                                                     _rest,
                                                     _depth + 1u)) ) )  ||
             ( (p->kind != D_DESC_TERM_LIST) &&
               (!d_internal_desc_elicit_fits_atom(p,
                                                  t)) ) )
        {
            return 0;
        }

        ++_i;
        ++_j;
    }

    return (_j == _term->count) ? 1 : 0;
}

/**
 * @brief Whether a term fits a place: a list by its items in order
 *        (d_internal_desc_elicit_fits_items), anything else as
 *        d_internal_desc_elicit_fits_atom says.
 *
 * @param[in] _place  the place.
 * @param[in] _term   the term.
 * @param[in] _rest   the rest word's symbol.
 * @param[in] _depth  how deep the search is.
 * @return 1 when it fits, else 0.
 */
static
int
d_internal_desc_elicit_fits(
    const struct dj_desc_term* _place,
    const struct dj_desc_term* _term,
    uint32_t                   _rest,
    size_t                     _depth
)
{
    // nothing, or too deep, fits nothing
    if ( (_place == NULL)  ||
         (_term == NULL)   ||
         (_depth > D_INTERNAL_DESC_ELICIT_DEPTH) )
    {
        return 0;
    }

    // a list: a list whose items fit
    if (_place->kind == D_DESC_TERM_LIST)
    {
        return (_term->kind == D_DESC_TERM_LIST)
                   ? d_internal_desc_elicit_fits_items(_place,
                                                       0u,
                                                       _term,
                                                       0u,
                                                       _rest,
                                                       _depth)
                   : 0;
    }

    return d_internal_desc_elicit_fits_atom(_place,
                                            _term);
}

/**
 * @brief Whether a term, or any term within it, fits a place
 *        (d_internal_desc_elicit_fits): where the word stands in a reading's
 *        meaning.
 *
 * @param[in] _place  the place.
 * @param[in] _term   the meaning.
 * @param[in] _rest   the rest word's symbol.
 * @param[in] _depth  how deep the search is.
 * @return 1 when one fits, else 0.
 */
static
int
d_internal_desc_elicit_holds(
    const struct dj_desc_term* _place,
    const struct dj_desc_term* _term,
    uint32_t                   _rest,
    size_t                     _depth
)
{
    // the term itself
    if (d_internal_desc_elicit_fits(_place,
                                    _term,
                                    _rest,
                                    _depth))
    {
        return 1;
    }

    // a list: each item, and within it
    for (size_t i = 0;
         ( (_term != NULL)                          &&
           (_term->kind == D_DESC_TERM_LIST)        &&
           (_depth < D_INTERNAL_DESC_ELICIT_DEPTH)  &&
           (i < _term->count) );
         ++i)
    {
        // an item that holds it
        if (d_internal_desc_elicit_holds(_place,
                                         _term->items[i],
                                         _rest,
                                         _depth + 1u))
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief Reads a sentence of the check through the session, the settled line
 *        loaded, as DS104 A says: read when its first reading's meaning holds
 *        the place (where the word stands; the word itself, anywhere, for a
 *        sentence whose choice says none) and no word desc does not know,
 *        whatever its cost, which is kept.
 *
 * @param[in,out] _form   the form.
 * @param[in]     _text   the sentence.
 * @param[in]     _place  where its word stands, filled, or NULL or "" for the
 *                        word anywhere.
 * @param[out]    _c      the check's record: reads, read and cost.
 */
static
void
d_internal_desc_elicit_check_read(
    struct dj_desc_elicit*         _form,
    const char*                    _text,
    const char*                    _place,
    struct dj_internal_desc_check* _c
)
{
    struct dj_desc_report* r     = (struct dj_desc_report*)calloc(1u,
                                                                  sizeof(*r));
    const char*            where = ( (_place != NULL) &&
                                     (_place[0] != '\0') )
                                       ? _place
                                       : _form->lemma;

    _c->reads = 0;
    _c->read  = ( (r != NULL) &&
                  (d_desc_read(_form->session,
                               _text,
                               strlen(_text),
                               r) == D_DESC_OK) );
    _c->cost  = (_c->read) ? (unsigned)r->readings[0].penalty : 0u;

    // read: its first reading's meaning holds the place, every word known
    if (_c->read)
    {
        const struct dj_desc_term* const place =
            d_desc_term_read(_form->session,
                             where,
                             strlen(where));
        const uint32_t                   rest  =
            d_desc_symbol(_form->session,
                          D_INTERNAL_DESC_ELICIT_REST,
                          strlen(D_INTERNAL_DESC_ELICIT_REST));

        // every word known, and the place held: a word of more than one
        // word, which is no one term, held anywhere
        _c->reads = ( (rest != 0u)  &&
                      (!d_internal_desc_elicit_unknown(
                           r->readings[0].meaning,
                           0u))     &&
                      ( ( (place == NULL) &&
                          (where == _form->lemma) )            ||
                        (d_internal_desc_elicit_holds(
                             place,
                             r->readings[0].meaning,
                             rest,
                             0u)) ) );
    }

    free(r);

    return;
}

/**
 * @brief Notes one finding of the check: a sentence accepted that desc does
 *        not read, or reads otherwise than it says; or one rejected that it
 *        reads, with that reading's cost where it has one (DS104 A).
 *
 * @param[in,out] _form  the form.
 * @param[in]     _c     the sentence, as checked.
 */
static
void
d_internal_desc_elicit_finding(
    struct dj_desc_elicit*               _form,
    const struct dj_internal_desc_check* _c
)
{
    char   cost[32] = { 0 };
    size_t at       = strlen(_form->findings);

    // read as judged: nothing to note
    if (_c->reads == _c->accepted)
    {
        return;
    }

    // a rejected one read at a cost: the cost said
    if ( (!_c->accepted) &&
         (_c->cost != 0u) )
    {
        (void)snprintf(cost,
                       sizeof(cost),
                       " (cost %u)",
                       _c->cost);
    }

    d_internal_desc_elicit_puts(_form->findings,
                                sizeof(_form->findings),
                                &at,
                                (!_c->accepted) ? "desc reads: "
                                : (_c->read)    ? "desc reads otherwise: "
                                                : "desc does not read: ");
    d_internal_desc_elicit_puts(_form->findings,
                                sizeof(_form->findings),
                                &at,
                                _c->text);
    d_internal_desc_elicit_puts(_form->findings,
                                sizeof(_form->findings),
                                &at,
                                cost);
    d_internal_desc_elicit_puts(_form->findings,
                                sizeof(_form->findings),
                                &at,
                                "; ");

    return;
}

/**
 * @brief Adds a sentence to the check, with whether it was accepted and the
 *        question it came from, once, and reads it through the session with
 *        the settled line loaded (d_internal_desc_elicit_check_read); one a
 *        question made is noted among the findings when it is not read as
 *        judged, one the language gives every word of the category when its
 *        answer is in (d_internal_desc_elicit_rechecked).
 *
 * @param[in,out] _form      the form.
 * @param[in]     _text      the sentence.
 * @param[in]     _place     where its word stands, filled, or NULL for the
 *                           word anywhere.
 * @param[in]     _from      the question it came from, or "".
 * @param[in]     _accepted  1 when people said it.
 */
static
void
d_internal_desc_elicit_check_one(
    struct dj_desc_elicit* _form,
    const char*            _text,
    const char*            _place,
    const char*            _from,
    int                    _accepted
)
{
    // no room for another sentence
    if (_form->check_count >= D_INTERNAL_DESC_ELICIT_CHECKS)
    {
        return;
    }

    // a sentence two questions make is checked once, as the first made it
    for (size_t i = 0; i < _form->check_count; ++i)
    {
        // a sentence two questions make is checked once
        if (strcmp(_form->checks[i].text,
                   _text) == 0)
        {
            return;
        }
    }

    struct dj_internal_desc_check* c = &_form->checks[_form->check_count++];
    (void)snprintf(c->text,
                   sizeof(c->text),
                   "%s",
                   _text);
    (void)snprintf(c->from,
                   sizeof(c->from),
                   "%s",
                   _from);
    c->accepted = _accepted;
    d_internal_desc_elicit_check_read(_form,
                                      _text,
                                      _place,
                                      c);

    // one a question made, read otherwise than people said: a finding
    if (_from[0] != '\0')
    {
        d_internal_desc_elicit_finding(_form,
                                       c);
    }

    return;
}

/**
 * @brief Adds to the check the sentences of one question the category's check
 *        reads, as it says: every choice, as judged; those picked; or every
 *        choice, accepted. A question not asked adds none.
 *
 * @param[in,out] _form  the form.
 * @param[in]     _seen  the question, and which of its sentences.
 */
static
void
d_internal_desc_elicit_check_seen(
    struct dj_desc_elicit*              _form,
    const struct dj_internal_desc_elicit_seen* _seen
)
{
    struct dj_desc_elicit_question q;  // filled before it is read
    char                           name[D_DESC_ELICIT_NAME] = { 0 };

    (void)d_internal_desc_elicit_name(_form,
                                      _seen->name,
                                      name);
    const char* said = d_internal_desc_elicit_said(_form,
                                                   name);

    // a question not asked, or not made
    if ( (said == NULL) ||
         (d_internal_desc_elicit_make(_form,
                                      name,
                                      &q) != 0) )
    {
        return;
    }

    // each choice: its sentence
    for (size_t c = 0; c < q.count; ++c)
    {
        const int yes = d_internal_desc_elicit_has(said,
                                                   q.choice_names[c],
                                                   strlen(q.choice_names[c]));

        // every choice, as judged
        if (_seen->which == D_INTERNAL_DESC_ELICIT_ALL)
        {
            d_internal_desc_elicit_check_one(_form,
                                             q.choices[c],
                                             NULL,
                                             name,
                                             yes);
        }
        else if ( (yes) ||
                  (_seen->which == D_INTERNAL_DESC_ELICIT_SETTLED) )
        {
            d_internal_desc_elicit_check_one(_form,
                                             q.choices[c],
                                             NULL,
                                             name,
                                             1);
        }
    }

    return;
}

/**
 * @brief Makes the check: the settled line loaded into a layer of the
 *        session's while the sentences of each question the category's check
 *        reads (d_internal_desc_elicit_check_seen), and those the check's own
 *        ask gives every word of the category, are read.
 *
 * @param[in,out] _form  the form.
 * @return 0, or -1 when the session could not take the layer.
 */
static
int
d_internal_desc_elicit_check(
    struct dj_desc_elicit* _form
)
{
    struct dj_desc_lexicon*             one   =
        d_internal_desc_elicit_settle(_form,
                                      NULL,
                                      0u);
    const struct dj_internal_desc_pair* ask   =
        d_internal_desc_elicit_own(_form,
                                   "check");

    _form->check_count = 0u;
    _form->findings[0] = '\0';

    // no memory, or a lexicon the session will not use
    if ( (one == NULL) ||
         (d_desc_use(_form->session,
                     one) != D_DESC_OK) )
    {
        d_desc_lexicon_free(one);

        return -1;
    }

    // each question the category's check reads
    for (size_t k = 0; _form->kind->seen[k].name != NULL; ++k)
    {
        d_internal_desc_elicit_check_seen(_form,
                                          &_form->kind->seen[k]);
    }

    // each sentence the language gives every word of it, with where its
    // word stands
    for (size_t c = 0; c < ask->count; ++c)
    {
        const struct dj_internal_desc_pair* choice                    =
            d_internal_desc_elicit_choice(_form,
                                          ask,
                                          c);
        const struct dj_internal_desc_fill  fill                      =
            { NULL, NULL, NULL, D_INTERNAL_DESC_ELICIT_FORMS };
        char                                text[D_DESC_ELICIT_TEXT]  = { 0 };
        char                                place[D_DESC_ELICIT_TEXT] = { 0 };

        // one made, its place filled: checked as said
        if ( (d_internal_desc_elicit_sentence(_form,
                                              ask,
                                              choice,
                                              NULL,
                                              D_INTERNAL_DESC_ELICIT_FORMS,
                                              text,
                                              sizeof(text)) == 0) &&
             (d_internal_desc_elicit_fill(_form,
                                          choice->place,
                                          &fill,
                                          place,
                                          sizeof(place)) == 0) )
        {
            d_internal_desc_elicit_check_one(_form,
                                             text,
                                             place,
                                             "",
                                             1);
        }
    }

    (void)d_desc_unuse(_form->session,
                       one);
    d_desc_lexicon_free(one);

    return 0;
}

/**
 * @brief Takes the check's answer: each sentence picked that had been
 *        rejected, or left that had been accepted, asks the question it came
 *        from again (d_internal_desc_elicit_forget); one the language gives
 *        every word of the category is judged by the answer alone, and noted
 *        among the findings where desc reads it otherwise (DS104 A), or,
 *        left and not read, as not said, which no question explains; with
 *        nothing to ask again, the word is settled.
 *
 * @param[in,out] _form  the form.
 * @param[in]     _kept  the sentences picked, by their names.
 */
static
void
d_internal_desc_elicit_rechecked(
    struct dj_desc_elicit* _form,
    const char*            _kept
)
{
    char   check[D_DESC_ELICIT_NAME] = { 0 };
    size_t at                        = strlen(_form->findings);
    int    again                     = 0;

    // each sentence checked
    for (size_t i = 0; i < _form->check_count; ++i)
    {
        struct dj_internal_desc_check* c        = &_form->checks[i];
        char                           name[24] = { 0 };

        (void)snprintf(name,
                       sizeof(name),
                       "s%lu",
                       (unsigned long)(i + 1u));
        const int picked = d_internal_desc_elicit_has(_kept,
                                                      name,
                                                      strlen(name));

        // one no question made: judged by the answer, its finding noted
        if (c->from[0] == '\0')
        {
            c->accepted = picked;
            d_internal_desc_elicit_finding(_form,
                                           c);
            at = strlen(_form->findings);

            // left and not read so: not said, which no question explains
            if ( (!picked) &&
                 (!c->reads) )
            {
                d_internal_desc_elicit_puts(_form->findings,
                                            sizeof(_form->findings),
                                            &at,
                                            "not said: ");
                d_internal_desc_elicit_puts(_form->findings,
                                            sizeof(_form->findings),
                                            &at,
                                            c->text);
                d_internal_desc_elicit_puts(_form->findings,
                                            sizeof(_form->findings),
                                            &at,
                                            "; ");
            }

            continue;
        }

        // picked as it was
        if (picked == c->accepted)
        {
            continue;
        }

        d_internal_desc_elicit_forget(_form,
                                      c->from);
        again = 1;
    }

    // a question to ask again: forgotten
    if (again)
    {
        d_internal_desc_elicit_forget(_form,
                                      d_internal_desc_elicit_name(_form,
                                                                  "check",
                                                                  check));
    }

    _form->checked = !again;

    return;
}

/**
 * @brief Makes the check's question: its sentences read first
 *        (d_internal_desc_elicit_check), each a choice named s1, s2, ....
 *
 * @param[in,out] _form  the form.
 * @param[out]    _q     the question.
 * @return 0, or -1 when the check could not be made.
 */
static
int
d_internal_desc_elicit_check_question(
    struct dj_desc_elicit*          _form,
    struct dj_desc_elicit_question* _q
)
{
    const struct dj_internal_desc_pair* ask  =
        d_internal_desc_elicit_own(_form,
                                   "check");
    struct dj_internal_desc_fill        fill =
        { NULL, NULL, NULL, D_INTERNAL_DESC_ELICIT_FORMS };

    // the check could not be made
    if (d_internal_desc_elicit_check(_form) != 0)
    {
        return -1;
    }

    memset(_q,
           0,
           sizeof(*_q));
    (void)d_internal_desc_elicit_name(_form,
                                      "check",
                                      _q->name);
    _q->kind = D_DESC_ELICIT_PICK;

    // a prompt that cannot be filled
    if (d_internal_desc_elicit_fill(_form,
                                    ask->text,
                                    &fill,
                                    _q->prompt,
                                    sizeof(_q->prompt)) != 0)
    {
        return -1;
    }

    // each sentence, a choice
    for (size_t i = 0; i < _form->check_count; ++i)
    {
        char name[24] = { 0 };

        (void)snprintf(name,
                       sizeof(name),
                       "s%lu",
                       (unsigned long)(i + 1u));
        d_internal_desc_elicit_offer(_q,
                                     name,
                                     strlen(name),
                                     _form->checks[i].text);
    }

    return 0;
}


//==============================================================================
// 12.  THE FORM
//==============================================================================

// 12.1   What it asks about
//------------------------------------------------------------------------------
/**
 * @brief Two prepositions in order of their spelling, for qsort.
 *
 * @param[in] _a  the one.
 * @param[in] _b  the other.
 * @return less than, equal to or more than 0, as strcmp's.
 */
static
int
d_internal_desc_elicit_spelled(
    const void* _a,
    const void* _b
)
{
    return strcmp((const char*)_a,
                  (const char*)_b);
}

/**
 * @brief Keeps a preposition once in a list of the form's, when it fits.
 *
 * @param[in,out] _list   the list.
 * @param[in,out] _count  how many it holds.
 * @param[in]     _prep   the preposition.
 */
static
void
d_internal_desc_elicit_add_prep(
    char        _list[][D_INTERNAL_DESC_ELICIT_WORD],
    size_t*     _count,
    const char* _prep
)
{
    // each preposition kept, for this one
    for (size_t i = 0; i < *_count; ++i)
    {
        if (strcmp(_list[i],
                   _prep) == 0)
        {
            return;
        }
    }

    // a new one, while there is room
    if ( (*_count < D_DESC_ELICIT_CHOICES) &&
         (strlen(_prep) < D_INTERNAL_DESC_ELICIT_WORD) )
    {
        (void)snprintf(_list[(*_count)++],
                       D_INTERNAL_DESC_ELICIT_WORD,
                       "%s",
                       _prep);
    }

    return;
}

/**
 * @brief The prepositions a verb's form asks about: those on the grammar's
 *        adjunct lines that are not a passive's (the phrases any verb may
 *        take), and the lexicons' other prepositions but "as", which is a
 *        complement, and those of more than one word, each once, in order of
 *        their spelling.
 *
 * @param[in,out] _form  the form.
 */
static
void
d_internal_desc_elicit_prepositions(
    struct dj_desc_elicit* _form
)
{
    const struct dj_desc_grammar* g = &_form->session->grammar;

    // each adjunct but a passive's: a free preposition
    for (size_t k = 0; k < g->adjunct_count; ++k)
    {
        if (!g->adjuncts[k].passive)
        {
            d_internal_desc_elicit_add_prep(_form->free_,
                                            &_form->free_count,
                                            d_desc_symbol_text(
                                                _form->session,
                                                g->adjuncts[k].marker));
        }
    }

    // each lexicon's verbs: their prepositions
    for (size_t l = 0; l < _form->session->layer_count; ++l)
    {
        const struct dj_desc_lexicon* x = _form->session->layers[l];

        // each entry
        for (size_t i = 0; i < d_desc_lexicon_count(x); ++i)
        {
            const struct dj_desc_entry* e    = d_desc_lexicon_entry(x,
                                                                    i);
            int                         seen =
                ( (e == NULL)                            ||
                  (e->category != D_DESC_CATEGORY_PREP)  ||
                  (strcmp(e->lemma,
                          "as") == 0)                    ||
                  (strchr(e->lemma,
                          ' ') != NULL) );

            // a free one already
            for (size_t j = 0;
                 ( (!seen) &&
                   (j < _form->free_count) );
                 ++j)
            {
                seen = (strcmp(_form->free_[j],
                               e->lemma) == 0);
            }

            // not: one the verb may take
            if (!seen)
            {
                d_internal_desc_elicit_add_prep(_form->preps,
                                                &_form->prep_count,
                                                e->lemma);
            }
        }
    }

    // in order of their spelling, so that every session asks alike
    qsort(_form->preps,
          _form->prep_count,
          D_INTERNAL_DESC_ELICIT_WORD,
          d_internal_desc_elicit_spelled);

    return;
}

/**
 * @brief The entry the form starts from: the one of the sense picked, or the
 *        first of the session's layers that has the word, or its lemma alone,
 *        its frames and refuses= left for the form to ask.
 *
 * @param[in,out] _form   the form.
 * @param[in]     _sense  the entry of the sense picked, or NULL for a new
 *                        one; ignored before a sense is asked.
 * @param[in]     _asked  1 once a sense was picked.
 */
static
void
d_internal_desc_elicit_start(
    struct dj_desc_elicit*      _form,
    const struct dj_desc_entry* _sense,
    int                         _asked
)
{
    const struct dj_desc_entry* e = _asked ? _sense
                                  : (_form->sense_count != 0u)
                                    ? _form->senses[0]
                                    : NULL;

    memset(&_form->had,
           0,
           sizeof(_form->had));

    // the word's entry, where it has one
    if (e != NULL)
    {
        _form->had = *e;
    }

    _form->had.lemma    = _form->lemma;
    _form->had.category = (uint16_t)_form->kind->category;
    _form->had.frames   = NULL;
    _form->had.refuses  = NULL;

    return;
}

/**
 * @brief Takes the sense picked for a noun (noun.sense): the entry of the
 *        domain picked, or a new one.
 *
 * @param[in,out] _form  the form.
 * @param[in]     _kept  the domain picked, or "new".
 */
static
void
d_internal_desc_elicit_sense(
    struct dj_desc_elicit* _form,
    const char*            _kept
)
{
    const struct dj_desc_entry* picked = NULL;

    // each sense, for the one picked
    for (size_t i = 0;
         ( (picked == NULL) &&
           (i < _form->sense_count) );
         ++i)
    {
        const char* domain = (_form->senses[i]->domain != NULL)
                             ? _form->senses[i]->domain
                             : "core";

        picked = (strcmp(domain,
                         _kept) == 0) ? _form->senses[i] : NULL;
    }

    d_internal_desc_elicit_start(_form,
                                 picked,
                                 1);

    return;
}

// 12.2   Making and freeing
//------------------------------------------------------------------------------
/**
 * @brief The form's scratch lexicon, of its session's language, and for an
 *        adjective, its forms as the rules make them kept
 *        (d_internal_desc_elicit_ruled).
 *
 * @param[in,out] _form  the form, its entry started.
 * @return the scratch, or NULL for no memory.
 */
static
struct dj_desc_lexicon*
d_internal_desc_elicit_scratch(
    struct dj_desc_elicit* _form
)
{
    _form->scratch = d_desc_lexicon_new(d_desc_language(_form->session),
                                        "elicit");

    // an adjective: its forms as the rules make them
    if ( (_form->scratch != NULL) &&
         (_form->kind->category == D_DESC_CATEGORY_ADJ) )
    {
        d_internal_desc_elicit_ruled(_form);
    }

    return _form->scratch;
}

/*
d_desc_elicit_new
  The category's record (dj_internal_desc_elicit_kinds), the form's zeroed;
its questions read (d_internal_desc_elicit_read_all) and held to what the
category asks (d_internal_desc_elicit_complete); the entries of the word's
spelling and category in the session's layers, its senses; the entry it
starts from (d_internal_desc_elicit_start); a scratch lexicon of the
session's language; an adjective's forms as the rules make them; a verb's
prepositions; and the entry made.
*/
struct dj_desc_elicit*
d_desc_elicit_new(
    struct dj_desc*    _session,
    const char* const* _elicit,
    unsigned           _category,
    const char*        _lemma,
    char*              _why,
    size_t             _why_capacity
)
{
    const struct dj_internal_desc_kind* kind = NULL;
    struct dj_desc_elicit*              form = NULL;
    const char*                         bad  = NULL;

    for (size_t k = 0; k < D_INTERNAL_DESC_ELICIT_KINDS; ++k)
    {
        kind = (dj_internal_desc_elicit_kinds[k].category == _category)
               ? &dj_internal_desc_elicit_kinds[k]
               : kind;
    }

    if ( (_session == NULL)                               ||
         (_elicit == NULL)                                ||
         (_lemma == NULL)                                 ||
         (_lemma[0] == '\0')                              ||
         (strlen(_lemma) >= D_INTERNAL_DESC_ELICIT_WORD)  ||
         (kind == NULL) )
    {
        (void)d_internal_desc_elicit_why(_why,
                                         _why_capacity,
                                         "the form asks about a verb, a noun, "
                                         "an adjective or an adverb, by a "
                                         "lemma of up to 47 bytes",
                                         NULL);

        return NULL;
    }

    if ((form = (struct dj_desc_elicit*)calloc(1u,
                                               sizeof(*form))) == NULL)
    {
        return NULL;
    }

    form->session = _session;
    form->kind    = kind;
    (void)snprintf(form->lemma,
                   sizeof(form->lemma),
                   "%s",
                   _lemma);

    // questions that do not read, or do not hold
    if ( (d_internal_desc_elicit_read_all(&form->q,
                                          _elicit,
                                          _why,
                                          _why_capacity) != 0) ||
         ((bad = d_internal_desc_elicit_complete(form)) != NULL) )
    {
        if (bad != NULL)
        {
            (void)d_internal_desc_elicit_why(_why,
                                             _why_capacity,
                                             bad,
                                             NULL);
        }

        free(form);

        return NULL;
    }

    // each lexicon: the word's senses
    for (size_t l = 0; l < _session->layer_count; ++l)
    {
        const struct dj_desc_entry* e =
            d_desc_internal_lexicon_find_own(_session->layers[l],
                                             form->lemma,
                                             _category);

        // a sense, while there is room
        if ( (e != NULL) &&
             (form->sense_count < D_INTERNAL_DESC_ELICIT_SENSES) )
        {
            form->senses[form->sense_count++] = e;
        }
    }

    d_internal_desc_elicit_start(form,
                                 NULL,
                                 0);
    form->scratch = d_internal_desc_elicit_scratch(form);

    // no memory for the scratch, or no entry made
    if ( (form->scratch == NULL) ||
         (d_internal_desc_elicit_entry(form) == NULL) )
    {
        d_desc_elicit_free(form);

        return NULL;
    }

    if (_category == D_DESC_CATEGORY_VERB)
    {
        d_internal_desc_elicit_prepositions(form);
    }

    return form;
}

/*
d_desc_elicit_free
  Its scratch lexicon, then the record.
*/
void
d_desc_elicit_free(
    struct dj_desc_elicit* _form
)
{
    // the scratch, where there is a form
    if (_form != NULL)
    {
        d_desc_lexicon_free(_form->scratch);
        free(_form);
    }

    return;
}

// 12.3   Asking and answering
//------------------------------------------------------------------------------
/*
d_desc_elicit_next
  The question given last, while it awaits its answer; else, the entry made
again from the answers (d_internal_desc_elicit_entry), and of the questions
left (d_internal_desc_elicit_left), the one worth the most
(d_internal_desc_elicit_worth), the first of those worth as much; when none is
left, the check, until it is answered as the answers before it said; a check
with no sentences settles the word.
*/
int
d_desc_elicit_next(
    struct dj_desc_elicit*          _form,
    struct dj_desc_elicit_question* _question
)
{
    struct dj_internal_desc_left left;  // filled before it is read
    double                       best = -1.0;

    // a form and a place for the question
    if ( (_form == NULL) ||
         (_question == NULL) )
    {
        return -1;
    }

    // nothing pending: the next question
    if (!_form->pending)
    {
        // no entry made
        if (d_internal_desc_elicit_entry(_form) == NULL)
        {
            return -1;
        }

        d_internal_desc_elicit_left(_form,
                                    &left);

        // each question left: its worth
        for (size_t i = 0; i < left.count; ++i)
        {
            struct dj_desc_elicit_question q;  // filled before it is read

            // a question not made
            if (d_internal_desc_elicit_make(_form,
                                            left.names[i],
                                            &q) != 0)
            {
                return -1;
            }

            double worth = d_internal_desc_elicit_worth(_form,
                                                        &q);

            // the most worth so far
            if (worth > best)
            {
                best         = worth;
                _form->asked = q;
            }
        }

        // none left: the check
        if (left.count == 0u)
        {
            // checked already: done
            if (_form->checked)
            {
                return 0;
            }

            // the check could not be made
            if (d_internal_desc_elicit_check_question(_form,
                                                      &_form->asked) != 0)
            {
                return -1;
            }

            // a check of no sentences: done
            if (_form->asked.count == 0u)
            {
                _form->checked = 1;

                return 0;
            }
        }

        _form->pending = 1;
    }

    *_question = _form->asked;

    return 1;
}

/*
d_desc_elicit_answer
  The answer read as d_internal_desc_elicit_take says, and kept under the
question's name; the check's is taken by d_internal_desc_elicit_rechecked, and
a noun's sense picked by d_internal_desc_elicit_sense.
*/
int
d_desc_elicit_answer(
    struct dj_desc_elicit* _form,
    const char*            _answer,
    char*                  _why,
    size_t                 _why_capacity
)
{
    char kept[D_DESC_ELICIT_TEXT] = { 0 };

    // a form, an answer, and a question pending
    if ( (_form == NULL)    ||
         (_answer == NULL)  ||
         (!_form->pending) )
    {
        return -1;
    }

    // an answer refused: why
    if (d_internal_desc_elicit_take(_form,
                                    &_form->asked,
                                    _answer,
                                    kept,
                                    sizeof(kept),
                                    _why,
                                    _why_capacity) != 0)
    {
        return 1;
    }

    // no room for the answer
    if (d_internal_desc_elicit_keep(_form,
                                    _form->asked.name,
                                    kept) != 0)
    {
        return -1;
    }

    // the check's answer
    if (d_internal_desc_elicit_asked_is(_form,
                                        &_form->asked,
                                        "check"))
    {
        d_internal_desc_elicit_rechecked(_form,
                                         kept);
    }
    else if (strcmp(_form->asked.name,
                    "noun.sense") == 0)
    {
        d_internal_desc_elicit_sense(_form,
                                     kept);
    }

    _form->pending = 0;

    return 0;
}

// 12.4   What it settled
//------------------------------------------------------------------------------
/*
d_desc_elicit_line
  The settled lexicon's text (d_internal_desc_elicit_settle), its line's end
left out, written whole however long it is: its length asked of the lexicon,
then the text written on the heap. Settling makes the entry again in the form's
scratch lexicon, which is the form's own cache, so the form is taken as not
const there.
*/
size_t
d_desc_elicit_line(
    const struct dj_desc_elicit* _form,
    char*                        _out,
    size_t                       _capacity
)
{
    size_t at = 0u;

    // an empty line first
    if ( (_out != NULL) &&
         (_capacity != 0u) )
    {
        _out[0] = '\0';
    }

    // no form
    if (_form == NULL)
    {
        return 0u;
    }

    struct dj_desc_lexicon* one  =
        d_internal_desc_elicit_settle((struct dj_desc_elicit*)_form,
                                      NULL,
                                      0u);
    size_t                  size = d_desc_lexicon_write(one,
                                                        NULL,
                                                        0u);
    char*                   text = (one != NULL) ? (char*)malloc(
                                                              size + 1u) : NULL;

    // the line, where it settled and there is memory for it
    if (text != NULL)
    {
        (void)d_desc_lexicon_write(one,
                                   text,
                                   size + 1u);
        d_internal_desc_elicit_put(_out,
                                   _capacity,
                                   &at,
                                   text,
                                   strcspn(text,
                                           "\n"));
    }

    free(text);
    d_desc_lexicon_free(one);

    return at;
}

/*
d_desc_elicit_corpus
  Each sentence checked that reads as it was judged: an accepted one as it is,
a rejected one after "x ", a line each.
*/
size_t
d_desc_elicit_corpus(
    const struct dj_desc_elicit* _form,
    char*                        _out,
    size_t                       _capacity
)
{
    size_t at = 0u;

    // an empty text first
    if ( (_out != NULL) &&
         (_capacity != 0u) )
    {
        _out[0] = '\0';
    }

    // each sentence checked
    for (size_t i = 0;
         ( (_form != NULL) &&
           (i < _form->check_count) );
         ++i)
    {
        const struct dj_internal_desc_check* c = &_form->checks[i];

        // read as said: a corpus line
        if (c->reads == c->accepted)
        {
            d_internal_desc_elicit_puts(_out,
                                        _capacity,
                                        &at,
                                        c->accepted ? "" : "x ");
            d_internal_desc_elicit_puts(_out,
                                        _capacity,
                                        &at,
                                        c->text);
            d_internal_desc_elicit_puts(_out,
                                        _capacity,
                                        &at,
                                        "\n");
        }
    }

    return at;
}

/*
d_desc_elicit_row
  Each answer, its question's name, a tab and the answer, a line each; then
the line (d_desc_elicit_line), and what the check found.
*/
size_t
d_desc_elicit_row(
    const struct dj_desc_elicit* _form,
    char*                        _out,
    size_t                       _capacity
)
{
    size_t at = 0u;

    // an empty row first
    if ( (_out != NULL) &&
         (_capacity != 0u) )
    {
        _out[0] = '\0';
    }

    // no form
    if (_form == NULL)
    {
        return 0u;
    }

    // each answer
    for (size_t i = 0; i < _form->answer_count; ++i)
    {
        d_internal_desc_elicit_puts(_out,
                                    _capacity,
                                    &at,
                                    _form->answers[i].name);
        d_internal_desc_elicit_puts(_out,
                                    _capacity,
                                    &at,
                                    "\t");
        d_internal_desc_elicit_puts(_out,
                                    _capacity,
                                    &at,
                                    _form->answers[i].text);
        d_internal_desc_elicit_puts(_out,
                                    _capacity,
                                    &at,
                                    "\n");
    }

    size_t length = d_desc_elicit_line(_form,
                                       NULL,
                                       0u);
    char*  line   = (char*)malloc(length + 1u);

    // the line, where there is memory for it
    if (line != NULL)
    {
        (void)d_desc_elicit_line(_form,
                                 line,
                                 length + 1u);
    }

    d_internal_desc_elicit_puts(_out,
                                _capacity,
                                &at,
                                "line\t");
    d_internal_desc_elicit_puts(_out,
                                _capacity,
                                &at,
                                (line != NULL) ? line : "");
    free(line);
    d_internal_desc_elicit_puts(_out,
                                _capacity,
                                &at,
                                "\n");

    // the findings
    if (_form->findings[0] != '\0')
    {
        d_internal_desc_elicit_puts(_out,
                                    _capacity,
                                    &at,
                                    "found\t");
        d_internal_desc_elicit_puts(_out,
                                    _capacity,
                                    &at,
                                    _form->findings);
        d_internal_desc_elicit_puts(_out,
                                    _capacity,
                                    &at,
                                    "\n");
    }

    return at;
}

// 12.5   The questions and glosses alone
//------------------------------------------------------------------------------
/*
d_desc_elicit_read
  The questions read into a record of their own, on the heap, as a form reads
them (d_internal_desc_elicit_read_all), and the record freed.
*/
int
d_desc_elicit_read(
    const char* const* _elicit,
    char*              _why,
    size_t             _why_capacity
)
{
    struct dj_internal_desc_questions* q      = NULL;
    int                                result = -1;

    // no questions
    if (_elicit == NULL)
    {
        (void)d_internal_desc_elicit_why(_why,
                                         _why_capacity,
                                         "no lines",
                                         NULL);

        return -1;
    }

    // no memory for them
    if ((q = (struct dj_internal_desc_questions*)calloc(1u,
                                                        sizeof(*q))) == NULL)
    {
        (void)d_internal_desc_elicit_why(_why,
                                         _why_capacity,
                                         "no memory",
                                         NULL);

        return -1;
    }

    result = d_internal_desc_elicit_read_all(q,
                                             _elicit,
                                             _why,
                                             _why_capacity);
    free(q);

    return result;
}

/*
d_desc_elicit_gloss
  The rule a form holds a gloss typed to (d_internal_desc_elicit_gloss_words),
for any gloss: 1 when it holds, else 0 with the first word it does not.
*/
int
d_desc_elicit_gloss(
    const struct dj_desc* _session,
    const char*           _gloss,
    char*                 _word,
    size_t                _capacity
)
{
    // an empty word first
    if ( (_word != NULL) &&
         (_capacity != 0u) )
    {
        _word[0] = '\0';
    }

    // a session, a gloss and a buffer
    if ( (_session == NULL)  ||
         (_gloss == NULL)    ||
         (_word == NULL)     ||
         (_capacity == 0u) )
    {
        return 0;
    }

    return d_internal_desc_elicit_gloss_words(_session,
                                              _gloss,
                                              _word,
                                              _capacity);
}

/**
 * @brief Adds a question's name to a list, once.
 *
 * @param[out]    _names     the list.
 * @param[in]     _capacity  its room.
 * @param[in,out] _count     how many it names; counted past the room.
 * @param[in]     _name      the name.
 */
static
void
d_internal_desc_elicit_list_name(
    char         (*_names)[D_DESC_ELICIT_NAME],
    size_t         _capacity,
    size_t*        _count,
    const char*    _name
)
{
    // each name kept, for this one
    for (size_t i = 0;
         ( (i < *_count) &&
           (i < _capacity) );
         ++i)
    {
        if (strcmp(_names[i],
                   _name) == 0)
        {
            return;
        }
    }

    // a new one, while there is room
    if (*_count < _capacity)
    {
        (void)snprintf(_names[*_count],
                       D_DESC_ELICIT_NAME,
                       "%s",
                       _name);
    }

    ++*_count;

    return;
}

/**
 * @brief The names CATEGORY.adjuncts asks: one a group, and
 *        CATEGORY.adjuncts.other where a free preposition is in no group.
 *
 * @param[in]     _form      the form.
 * @param[in]     _prefix    its category's prefix.
 * @param[in,out] _names     the names listed.
 * @param[in]     _capacity  how many names it has room for.
 * @param[in,out] _count     how many it holds.
 */
static
void
d_internal_desc_elicit_ask_adjuncts(
    const struct dj_desc_elicit* _form,
    const char*                  _prefix,
    char                       (*_names)[D_DESC_ELICIT_NAME],
    size_t                       _capacity,
    size_t*                      _count
)
{
    const size_t groups = _form->q.counts[D_INTERNAL_DESC_ELICIT_GROUP];
    char         name[D_DESC_ELICIT_NAME] = { 0 };
    int          other  = 0;

    // a question a group
    for (size_t g = 0; g < groups; ++g)
    {
        const struct dj_internal_desc_pair* const group =
            &_form->q.tables[D_INTERNAL_DESC_ELICIT_GROUP][g];

        (void)snprintf(name,
                       sizeof(name),
                       "%s.adjuncts.%.*s",
                       _prefix,
                       (int)group->name.n,
                       group->name.at);
        d_internal_desc_elicit_list_name(_names,
                                         _capacity,
                                         _count,
                                         name);
    }

    // and one for the free prepositions in none
    for (size_t i = 0; i < _form->free_count; ++i)
    {
        other = ( (other) ||
                  (!d_internal_desc_elicit_in_group(_form,
                                                    _form->free_[i])) );
    }

    if (other)
    {
        (void)snprintf(name,
                       sizeof(name),
                       "%s.adjuncts.other",
                       _prefix);
        d_internal_desc_elicit_list_name(_names,
                                         _capacity,
                                         _count,
                                         name);
    }

    return;
}

/**
 * @brief Adds an ask's questions to a list: CATEGORY.form's one a form,
 *        CATEGORY.role's one a preposition (the word's own, then those any
 *        verb may take), CATEGORY.adjuncts's one a group and "other" where a
 *        preposition is in none; any other ask, its own name.
 *
 * @param[in]     _form      the form.
 * @param[in]     _ask       the ask.
 * @param[out]    _names     the list.
 * @param[in]     _capacity  its room.
 * @param[in,out] _count     how many it names.
 */
static
void
d_internal_desc_elicit_ask_names(
    const struct dj_desc_elicit*        _form,
    const struct dj_internal_desc_pair* _ask,
    char                              (*_names)[D_DESC_ELICIT_NAME],
    size_t                              _capacity,
    size_t*                             _count
)
{
    const char* const prefix = _form->kind->prefix;
    const size_t      length = strlen(prefix);
    const char* const rest   = _ask->name.at + length + 1u;
    const size_t      n      = _ask->name.n - length - 1u;
    char              name[D_DESC_ELICIT_NAME] = { 0 };

    // CATEGORY.form: a question a form of the category
    if ( (n == 4u) &&
         (memcmp(rest,
                 "form",
                 4u) == 0) )
    {
        // each form of the category
        for (size_t f = 0; f < D_INTERNAL_DESC_ELICIT_FORMS; ++f)
        {
            if (dj_internal_desc_elicit_forms[f].category ==
                _form->kind->category)
            {
                (void)snprintf(name,
                               sizeof(name),
                               "%s.form.%s",
                               prefix,
                               dj_internal_desc_elicit_forms[f].name);
                d_internal_desc_elicit_list_name(_names,
                                                 _capacity,
                                                 _count,
                                                 name);
            }
        }
    }
    // CATEGORY.role: a question a preposition
    else if ( (n == 4u) &&
              (memcmp(rest,
                      "role",
                      4u) == 0) )
    {
        // each preposition's role
        for (size_t p = 0; p < _form->prep_count + _form->free_count; ++p)
        {
            (void)snprintf(name,
                           sizeof(name),
                           "%s.role.%s",
                           prefix,
                           (p < _form->prep_count)
                               ? _form->preps[p]
                               : _form->free_[p - _form->prep_count]);
            d_internal_desc_elicit_list_name(_names,
                                             _capacity,
                                             _count,
                                             name);
        }
    }
    // CATEGORY.adjuncts: a question a group, and one for those in none
    else if ( (n == 8u) &&
              (memcmp(rest,
                      "adjuncts",
                      8u) == 0) )
    {
        d_internal_desc_elicit_ask_adjuncts(_form,
                                            prefix,
                                            _names,
                                            _capacity,
                                            _count);
    }
    else
    {
        (void)snprintf(name,
                       sizeof(name),
                       "%.*s",
                       (int)_ask->name.n,
                       _ask->name.at);
        d_internal_desc_elicit_list_name(_names,
                                         _capacity,
                                         _count,
                                         name);
    }

    return;
}

/*
d_desc_elicit_names
  The category's asks in their lines' order, each by
d_internal_desc_elicit_ask_names.
*/
size_t
d_desc_elicit_names(
    const struct dj_desc_elicit* _form,
    char                       (*_names)[D_DESC_ELICIT_NAME],
    size_t                       _capacity
)
{
    size_t count = 0;

    // no form
    if (_form == NULL)
    {
        return 0;
    }

    for (size_t a = 0; a < _form->q.counts[D_INTERNAL_DESC_ELICIT_ASK]; ++a)
    {
        const struct dj_internal_desc_pair* const ask =
            &_form->q.tables[D_INTERNAL_DESC_ELICIT_ASK][a];
        const size_t length = strlen(_form->kind->prefix);

        // an ask of the form's category: "verb." and more
        if ( (ask->name.n > length + 1u)  &&
             (memcmp(ask->name.at,
                     _form->kind->prefix,
                     length) == 0)        &&
             (ask->name.at[length] == '.') )
        {
            d_internal_desc_elicit_ask_names(_form,
                                             ask,
                                             _names,
                                             _capacity,
                                             &count);
        }
    }

    return count;
}
