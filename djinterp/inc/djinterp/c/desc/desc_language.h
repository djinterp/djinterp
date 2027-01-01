/*******************************************************************************
* djinterp [desc]                                                desc_language.h
*
*   A language: what desc's engine asks of a language, and nothing it knows
* itself. The engine knows no words and no language. A language gives it a
* profile - the order of a clause's parts, where adjectives and adpositions go,
* its digit separators - its feature layout, its forms and the rules that make
* them (a noun's plural, the lemma an unknown form would have, a form's other
* spelling: French's "je paye" for "je paie", DS173 A), its orthography, its
* messages, and its core lexicon and grammar, as text. All of that is data:
* a language is made from res/desc/<tag>/ by desc_gen. What tables
* cannot hold, the language names as functions - its hooks: English's number
* words and its indefinite article. A hook is given the language it is called
* for, so a language made at run time (a C++ DLanguage's) can carry its own
* object.
*
*   A language is a const struct, so a build that never uses one links none of
* it. English is the first (desc_en.h). A module's words for a language come
* in a pack (desc_pack.h).
*
* HOW TO USE
* ----------
*   A session is made with its language: d_desc_new(&dj_desc_en). A lexicon is
* made for one: d_desc_lexicon_new(&dj_desc_en, "football"). A language is
* written as data and generated; its hooks are written as C.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/desc/desc_language.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2027.01.01
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE PROFILE
    -----------
    1.  Word order
    2.  The profile
    3.  Forms
    4.  Orthography
    5.  Messages
2.  THE LANGUAGE
    ------------
    1.  Rules of form
    2.  Hooks of form
    3.  Number hooks
    4.  The language
3.  THE RULES
    ---------
    1.  Forms and lemmas
    2.  The rules alone
*/

#ifndef DJINTERP_C_DESC_LANGUAGE_H
#define DJINTERP_C_DESC_LANGUAGE_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "./desc_lexicon.h"    // dj_desc_entry
#include "./desc_term.h"       // dj_desc_number
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // uint8_t, uint16_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE PROFILE
//==============================================================================

// 1.1    Word order
//------------------------------------------------------------------------------
//   the order of a clause's subject, verb and object.

// D_DESC_ORDER_SVO
//   constant: English, French: "rk plays the ball".
#define D_DESC_ORDER_SVO    0u

// D_DESC_ORDER_SOV
//   constant: Japanese, Turkish, Latin's habit.
#define D_DESC_ORDER_SOV    1u

// D_DESC_ORDER_VSO
//   constant: Irish, Classical Arabic.
#define D_DESC_ORDER_VSO    2u

// D_DESC_ORDER_VOS
//   constant: Malagasy.
#define D_DESC_ORDER_VOS    3u

// D_DESC_ORDER_OVS
//   constant: Hixkaryana.
#define D_DESC_ORDER_OVS    4u

// D_DESC_ORDER_OSV
//   constant: rare; Warao.
#define D_DESC_ORDER_OSV    5u

// D_DESC_ORDERS
//   constant: how many orders there are.
#define D_DESC_ORDERS       6u

// 1.2    The profile
//------------------------------------------------------------------------------
// dj_desc_profile
//   struct: a language's settled habits, which a grammar's ordered
// constructions (a pattern with S, V and O parts) and the writer read.
struct dj_desc_profile
{
    uint8_t     order;         // D_DESC_ORDER_*
    uint8_t     adjectives;    // 0 before the noun, 1 after it
    uint8_t     adpositions;   // 0 before their noun phrase, 1 after it
    uint8_t     articles;      // 1 when the language has articles
    uint8_t     serial_comma;  // 1 when its lists take one by convention
    uint8_t     reserved[3];
    const char* group;         // the digit group separator: "," (French's a
                               // narrow no-break space)
    const char* decimal;       // the decimal separator: "." ("," French)
};

// 1.3    Forms
//------------------------------------------------------------------------------
// dj_desc_form_spec
//   struct: one form a category of the language has: its number (0 the
// lemma), its name in .lex text ("plural", "past", "acc.pl"), and what it is.
// A language lists them, ended by a category of 0.
struct dj_desc_form_spec
{
    uint16_t           category;  // D_DESC_CATEGORY_*
    uint16_t           form;      // its D_DESC_WORD_FORM_* place, below
                                  // D_DESC_FORMS
    dj_desc_features   features;  // D_DESC_FEATURE_*
    const char*        name;      // its name in .lex text
};

// 1.4    Orthography
//------------------------------------------------------------------------------
// dj_desc_inversion
//   struct: a question that puts its subject's pronoun after its verb and a
// hyphen, which reading takes back and writing puts there (DS193 A): "la pile
// n'est-elle pas vide ?" is "la pile n'est pas vide", asked. A grammar asks so
// by one line, an inverted question mark and a clause said .inverted.
struct dj_desc_inversion
{
    const char* const* before;  // the words that stay before the verb, as an
                                // object's pronouns do: "ne", "n'", "y", NULL
    const char* const* turned;  // by threes, NULL-ended: what a verb's word is
                                // written before a pronoun put so, the word and
                                // the pronoun: "puis", "peux", "je"; or NULL
    dj_desc_features   never;   // the form of a verb no pronoun is put after,
                                // French's "j'empile", so that one is asked
                                // another way; 0 for none
};

// dj_desc_orthography
//   struct: how the language's words meet on the page, which reading undoes
// and writing does. Each list is NULL-ended; the pair lists are a form and
// what it stands for, read whole and written together.
struct dj_desc_orthography
{
    const char* const* contractions;  // pairs: "au", "à le"; "du", "de le"
    const char* const* elisions;      // pairs: "l'", "le"; "j'", "je": the
                                      // form a word takes before a vowel
    const char* const* enclitics;     // "ne", "que": written onto the word
                                      // before; read off a word unknown
                                      // whole whose stem is known
    const char* const* ordinals;      // the suffixes of an ordinal in
                                      // digits: "st", "nd" (21st), "e" (2e)
    const char* const* vowels;        // the letters a word elides before,
                                      // besides a e i o u y: "é", "h"
    const char*        space_before;  // the marks a space comes before: ";:?!"
    const char*        space;         // that space: " ", or U+202F
    // contractions read and never written (L30 B): a form, each run of
    // words it is read as, NULL; then the next; a NULL form ends them:
    // "don't", "do not", NULL, "it's", "it is", "it has", NULL, NULL. One
    // read more than one way is read every way, and the grammar chooses
    const char* const* readings;
    // the words written otherwise where a style asks for -ize
    // (D_DESC_SPELLING_IZE, DS115 C), in pairs, NULL-ended: British
    // English's "initialise", "initialize", as Oxford's spelling has it; NULL
    // where it writes every word one way
    const char* const* ize;
    // what a hyphen is between a word that ends in a vowel and one of the
    // words after it here (DS189 A): "-t-", "il", "elle", "on", NULL, French's
    // "empile-t-il"; NULL where a hyphen is a hyphen
    const char* const* links;
    // how a question puts its subject's pronoun after its verb (DS193 A);
    // NULL where none does
    const struct dj_desc_inversion* inversion;
};

// 1.5    Messages
//------------------------------------------------------------------------------
//   the engine's own sentences, which a language gives in its own words
// (dj_desc_language's messages, in this order; English's are shown). A %s is
// a word or a name, a %lu a count.

// D_DESC_MESSAGE_UNKNOWN_WORD
//   constant: "I don't know the word '%s'.".
#define D_DESC_MESSAGE_UNKNOWN_WORD     0u

// D_DESC_MESSAGE_STOPPED
//   constant: "I could not read on from '%s'".
#define D_DESC_MESSAGE_STOPPED          1u

// D_DESC_MESSAGE_ENDED
//   constant: "The sentence ended too soon".
#define D_DESC_MESSAGE_ENDED            2u

// D_DESC_MESSAGE_EXPECTED
//   constant: ": I expected ".
#define D_DESC_MESSAGE_EXPECTED         3u

// D_DESC_MESSAGE_OR
//   constant: " or ", between the last two.
#define D_DESC_MESSAGE_OR               4u

// D_DESC_MESSAGE_DID_YOU_MEAN
//   constant: "Did you mean: ".
#define D_DESC_MESSAGE_DID_YOU_MEAN     5u

// D_DESC_MESSAGE_QUESTION
//   constant: "?", ending a suggestion.
#define D_DESC_MESSAGE_QUESTION         6u

// D_DESC_MESSAGE_AMBIGUOUS
//   constant: "This reads %lu ways that mean different things; say it
// another way.".
#define D_DESC_MESSAGE_AMBIGUOUS        7u

// D_DESC_MESSAGE_NOT_FOR
//   constant: "Nothing here is for the %s.".
#define D_DESC_MESSAGE_NOT_FOR          8u

// D_DESC_MESSAGE_NO_RECEIVER
//   constant: "There is no receiver to offer it to.".
#define D_DESC_MESSAGE_NO_RECEIVER      9u

// D_DESC_MESSAGE_COULD_NOT
//   constant: "The receiver could not do it.".
#define D_DESC_MESSAGE_COULD_NOT       10u

// D_DESC_MESSAGE_FAILED
//   constant: "The receiver stopped on an error." (a C++ receiver's).
#define D_DESC_MESSAGE_FAILED          11u

// D_DESC_MESSAGE_NOUN
//   constant: what reading expected: "a noun".
#define D_DESC_MESSAGE_NOUN            12u

// D_DESC_MESSAGE_NAME
//   constant: "a name".
#define D_DESC_MESSAGE_NAME            13u

// D_DESC_MESSAGE_PRONOUN
//   constant: "a pronoun".
#define D_DESC_MESSAGE_PRONOUN         14u

// D_DESC_MESSAGE_VERB
//   constant: "a verb".
#define D_DESC_MESSAGE_VERB            15u

// D_DESC_MESSAGE_AUX
//   constant: "an auxiliary".
#define D_DESC_MESSAGE_AUX             16u

// D_DESC_MESSAGE_ADJ
//   constant: "an adjective".
#define D_DESC_MESSAGE_ADJ             17u

// D_DESC_MESSAGE_ADV
//   constant: "an adverb".
#define D_DESC_MESSAGE_ADV             18u

// D_DESC_MESSAGE_DET
//   constant: "a determiner".
#define D_DESC_MESSAGE_DET             19u

// D_DESC_MESSAGE_PREP
//   constant: "a preposition".
#define D_DESC_MESSAGE_PREP            20u

// D_DESC_MESSAGE_CONJ
//   constant: "a conjunction".
#define D_DESC_MESSAGE_CONJ            21u

// D_DESC_MESSAGE_WH
//   constant: "a question word".
#define D_DESC_MESSAGE_WH              22u

// D_DESC_MESSAGE_FILLER
//   constant: "a filler".
#define D_DESC_MESSAGE_FILLER          23u

// D_DESC_MESSAGE_UNIT
//   constant: "a unit".
#define D_DESC_MESSAGE_UNIT            24u

// D_DESC_MESSAGE_PARTICLE
//   constant: "a particle".
#define D_DESC_MESSAGE_PARTICLE        25u

// D_DESC_MESSAGE_MODAL
//   constant: "a modal".
#define D_DESC_MESSAGE_MODAL           26u

// D_DESC_MESSAGE_NUMBER
//   constant: "a number".
#define D_DESC_MESSAGE_NUMBER          27u

// D_DESC_MESSAGE_TEXT
//   constant: "a text".
#define D_DESC_MESSAGE_TEXT            28u

// D_DESC_MESSAGE_WORD
//   constant: a word expected, quoted: "'%s'", French's "« %s »".
#define D_DESC_MESSAGE_WORD            29u

// D_DESC_MESSAGE_READ_AS
//   constant: a reading said back as it would be written (L22 A): "(I read
// that as: %s)".
#define D_DESC_MESSAGE_READ_AS         30u

// D_DESC_MESSAGE_FRAME_NOT to D_DESC_MESSAGE_FRAME_AS
//   constants: why a verb's frames let nothing read (DS26 A): the verb, then
// the phrase or the complement it does not take or needs, and the phrases it
// takes: "'push' does not take 'from'; it takes 'onto', 'on', 'to', or
// 'into'."

// D_DESC_MESSAGE_FRAME_NOT
//   constant: what a verb does not take, its lemma first: "'%s' does not take
// ", a part to follow.
#define D_DESC_MESSAGE_FRAME_NOT       31u

// D_DESC_MESSAGE_FRAME_NEEDS
//   constant: what a verb needs and was not said: "'%s' needs ", a part to
// follow.
#define D_DESC_MESSAGE_FRAME_NEEDS     32u

// D_DESC_MESSAGE_FRAME_TAKES
//   constant: before the phrases a verb takes: "; it takes ".
#define D_DESC_MESSAGE_FRAME_TAKES     33u

// D_DESC_MESSAGE_FRAME_OBJ
//   constant: an object, as a part: "an object".
#define D_DESC_MESSAGE_FRAME_OBJ       34u

// D_DESC_MESSAGE_FRAME_THAT
//   constant: a clause said or known, as a part: "a clause with 'that'".
#define D_DESC_MESSAGE_FRAME_THAT      35u

// D_DESC_MESSAGE_FRAME_TO
//   constant: a clause wanted or tried, as a part: "'to' and a verb".
#define D_DESC_MESSAGE_FRAME_TO        36u

// D_DESC_MESSAGE_FRAME_AS
//   constant: what a thing is called, as a part: "a name with 'as'".
#define D_DESC_MESSAGE_FRAME_AS        37u

// D_DESC_MESSAGE_ABOUT_ONES
//   constant: a sentence offered to a group that could be about more than one
// of them, where the session does not ask (DS92 A): "That could be about %s;
// say which.", the ones it could be about joined.
#define D_DESC_MESSAGE_ABOUT_ONES      38u

// D_DESC_MESSAGE_SAY_WHICH
//   constant: "both" or "all" said to a question about a command (DS93 A):
// "I do that to one at a time; say which."
#define D_DESC_MESSAGE_SAY_WHICH       39u

// D_DESC_MESSAGE_FRAME_TWO
//   constant: a receiver said first, as an object, where the verb's frames
// let none (DS109 C): "two objects", as a part ("'push' does not take two
// objects."). It follows the four parts above in what a frame refuses, but
// is numbered last, so that the constants before it keep their values.
#define D_DESC_MESSAGE_FRAME_TWO       40u

// D_DESC_MESSAGE_FRAME_COMP
//   constant: an adjective after the object, as a part (DS207 A): "an
// adjective" ("'push' does not take an adjective."). The fifth of the parts
// FRAME_OBJ begins, numbered last for FRAME_TWO's reason.
#define D_DESC_MESSAGE_FRAME_COMP      41u

// D_DESC_MESSAGE_FRAME_ING
//   constant: another verb's -ing form, as a part (DS206 A): "a verb in
// -ing" ("'push' does not take a verb in -ing."). The sixth of the parts
// FRAME_OBJ begins, after FRAME_COMP.
#define D_DESC_MESSAGE_FRAME_ING       42u

// D_DESC_MESSAGES
//   constant: how many messages a language gives.
#define D_DESC_MESSAGES                43u

// D_DESC_ADDRESSES
//   constant: how many ways a command addresses (desc_style.h's
// D_DESC_ADDRESS_*): a message may have a line for each (DS140 B).
#define D_DESC_ADDRESSES               3u


//==============================================================================
// 2.  THE LANGUAGE
//==============================================================================

// 2.1    Rules of form
//------------------------------------------------------------------------------
//   a language's rules of form, as tables (morphology.rules, made C by
// desc_gen; desc_rules.c applies them). A form of a category has rules,
// tried in order: the first whose tests all hold is applied, its steps made
// in turn; a form none holds for has no such form. The same tables go the
// other way, from a form to the lemma it would come from ("keepers":
// keeper). A pattern is letters, case ignored, and classes: a byte k below 32
// is the morphology's class k, one letter of it.

// D_DESC_TEST_ENDS
//   constant: ends with one of texts.
#define D_DESC_TEST_ENDS       1u

// D_DESC_TEST_IN
//   constant: is one of texts, whole.
#define D_DESC_TEST_IN         2u

// D_DESC_TEST_SIZE_GT
//   constant: is longer than number letters.
#define D_DESC_TEST_SIZE_GT    3u

// D_DESC_TEST_SIZE_GE
//   constant: is number letters or longer.
#define D_DESC_TEST_SIZE_GE    4u

// D_DESC_TEST_SIZE_LT
//   constant: is shorter than number letters.
#define D_DESC_TEST_SIZE_LT    5u

// D_DESC_TEST_FLAG
//   constant: its entry has one of the flags number.
#define D_DESC_TEST_FLAG       6u

// D_DESC_TEST_LISTED
//   constant: its entry lists form number.
#define D_DESC_TEST_LISTED     7u

// D_DESC_TEST_CAPITAL
//   constant: begins with a capital, A to Z.
#define D_DESC_TEST_CAPITAL    8u

// D_DESC_TEST_GROUPS
//   constant: holds number runs of class klass.
#define D_DESC_TEST_GROUPS     9u

// D_DESC_STEP_KEEP
//   constant: the word, as it is.
#define D_DESC_STEP_KEEP       1u

// D_DESC_STEP_NONE
//   constant: no such form.
#define D_DESC_STEP_NONE       2u

// D_DESC_STEP_DROP
//   constant: drop its last number letters.
#define D_DESC_STEP_DROP       3u

// D_DESC_STEP_ADD
//   constant: add text.
#define D_DESC_STEP_ADD        4u

// D_DESC_STEP_DOUBLE
//   constant: add its last letter again.
#define D_DESC_STEP_DOUBLE     5u

// D_DESC_STEP_LISTED
//   constant: the entry's listed form number, whole.
#define D_DESC_STEP_LISTED     6u

// D_DESC_STEP_AS
//   constant: form number's rules, on the word.
#define D_DESC_STEP_AS         7u

// D_DESC_RULES_TO_FORM
//   constant: a rule set's way (dj_desc_rule_set's reverse): from a lemma to
// its form.
#define D_DESC_RULES_TO_FORM   0u

// D_DESC_RULES_TO_LEMMA
//   constant: from a form back to the lemma it would come from ("keepers":
// keeper).
#define D_DESC_RULES_TO_LEMMA  1u

// D_DESC_RULES_TO_OTHER
//   constant: from a lemma to its form's other spelling, where the language
// spells the form two ways (DS173 A): French's y in "je paye", where its own
// is "je paie". A form whose other set has no rule that holds, or none, is
// made by its own, and as=FORM finds the other's set first.
#define D_DESC_RULES_TO_OTHER  2u

// dj_desc_letter_class
//   struct: a class of letters, which a pattern names by its number.
struct dj_desc_letter_class
{
    const char* letters;     // UTF-8
    uint8_t     complement;  // 1: every letter but these
};

// dj_desc_head
//   struct: the word of a category's lemma of more than one word that
// inflects: the one before "before" (" of ": "points of view"), else the last
// ("goal boxes").
struct dj_desc_head
{
    uint16_t    category;  // D_DESC_CATEGORY_*
    const char* before;    // the text the word comes before, or NULL
};

// dj_desc_rule_test
//   struct: one of a rule's tests.
struct dj_desc_rule_test
{
    uint8_t            kind;    // D_DESC_TEST_*
    uint8_t            negate;  // 1: the test holds when it would not
    uint16_t           number;  // a size, a count, flags or a form
    uint8_t            klass;   // GROUPS: the class counted, 1 the first
    const char* const* texts;   // ENDS, IN: NULL-ended
};

// dj_desc_rule_step
//   struct: one of a rule's steps.
struct dj_desc_rule_step
{
    uint8_t     kind;    // D_DESC_STEP_*
    uint8_t     number;  // a count or a form
    const char* text;    // ADD's
};

// dj_desc_rule
//   struct: a rule: its span of the morphology's tests and its span of its
// steps.
struct dj_desc_rule
{
    uint16_t first_test;  // its first test
    uint8_t  tests;       // how many
    uint16_t first_step;  // its first step
    uint8_t  steps;       // how many
};

// dj_desc_rule_set
//   struct: a form's rules: its category, its form, the way they go, and its
// span of the morphology's rules.
struct dj_desc_rule_set
{
    uint16_t category;  // D_DESC_CATEGORY_*
    uint8_t  form;      // the form
    uint8_t  reverse;   // D_DESC_RULES_TO_*: 0 to the form, 1 back to the
                        // lemma, 2 to the form's other spelling
    uint16_t first;     // its first rule
    uint16_t count;     // how many
};

// dj_desc_morphology
//   struct: a language's rules of form: its letter classes, its heads, its
// rule sets, and the rules, tests and steps they span.
struct dj_desc_morphology
{
    const struct dj_desc_letter_class*   classes;  // NULL-ended
    const struct dj_desc_head*           heads;    // category 0-ended
    const struct dj_desc_rule_set*       sets;     // category 0-ended
    const struct dj_desc_rule*           rules;
    const struct dj_desc_rule_test*      tests;
    const struct dj_desc_rule_step*      steps;
};

// 2.2    Hooks of form
//------------------------------------------------------------------------------
//   a language's hooks for what its tables cannot hold, each given the
// language it is called for. Inflect and lemma are for a language whose forms
// its rules cannot say; a language whose rules can leaves them NULL.

struct dj_desc_language;

// fn_desc_inflect
//   function pointer: writes an entry's form (the lexicon has already used a
// form the entry lists), returning the length the whole would have, as
// d_desc_term_write does, or 0 for no such form.
typedef size_t (*fn_desc_inflect)(
    const struct dj_desc_language*   _language,
    const struct dj_desc_entry*      _entry,
    unsigned                         _form,
    char*                            _out,
    size_t                           _capacity
);

// fn_desc_lemma
//   function pointer: writes the lemma an unknown word would have if it were
// this form of a word of this category, returning its length as
// fn_desc_inflect does, or 0 when it cannot be.
typedef size_t (*fn_desc_lemma)(
    const struct dj_desc_language*   _language,
    const char*                      _word,
    size_t                           _size,
    unsigned                         _category,
    unsigned                         _form,
    char*                            _out,
    size_t                           _capacity
);

// fn_desc_article
//   function pointer: the indefinite article before a word as written, with
// its entry's flags (D_DESC_FLAG_AN, _A, _SPELLED) or 0: "an" before "hour",
// "8-slot" and "SQLite"; "a" before "unicorn" and "one".
typedef const char* (*fn_desc_article)(
    const struct dj_desc_language*   _language,
    const char*                      _word,
    size_t                           _size,
    unsigned                         _flags
);

// 2.3    Number hooks
//------------------------------------------------------------------------------
// fn_desc_number_read
//   function pointer: takes a number in words from the start of _words (each
// a word as written, in lower case; "-" a hyphen of its own) and returns how
// many words it took, 0 for none.
typedef size_t (*fn_desc_number_read)(
    const struct dj_desc_language*   _language,
    const char* const*               _words,
    const size_t*                    _sizes,
    size_t                           _count,
    struct dj_desc_number*           _out
);

// fn_desc_number_write
//   function pointer: says a number in words, its cardinal or its ordinal as
// the number says, agreeing with _features where the language's numbers do
// (French's une, Latin's duos). _flags are the language's own (desc_en.h:
// hyphens, commas, "and"). It returns the length, as d_desc_term_write does;
// 0 for a number it cannot say.
typedef size_t (*fn_desc_number_write)(
    const struct dj_desc_language*   _language,
    const struct dj_desc_number*     _value,
    unsigned                         _flags,
    dj_desc_features                 _features,
    char*                            _out,
    size_t                           _capacity
);

// 2.4    The language
//------------------------------------------------------------------------------
// dj_desc_language
//   struct: a language: what desc's engine asks of it; its root first
// (desc_object.h), its class its own, based on dj_desc_language_meta
// (dj_desc_en_meta).
struct dj_desc_language
{
    struct dj_desc_object              object;        // its root
    const char*                        tag;           // BCP 47: "en"
    const char*                        name;          // "English"
    struct dj_desc_profile             profile;       // its habits
    const struct dj_desc_layout*       layout;        // its features
    const struct dj_desc_morphology*   morphology;    // its rules of form,
                                                      // or NULL
    fn_desc_inflect                    inflect;       // NULL: the rules
    fn_desc_lemma                      lemma;         // NULL: the rules
    fn_desc_article                    article;       // NULL: none
    fn_desc_number_read                number_read;   // its numbers' reader
    fn_desc_number_write               number_write;  // and writer
    unsigned                           number_flags;  // number_write's
                                                      // defaults
    const struct dj_desc_form_spec*    forms;         // its forms, by
                                                      // category
    struct dj_desc_orthography         orthography;   // its writing
    const char* const*                 messages;      // D_DESC_MESSAGES
                                                      // sentences
    const char* const*                 number_words;  // its numbers' words,
                                                      // NULL-ended: for
                                                      // suggestions
    const char* const*                 lexicon;       // the core lexicon's
                                                      // lines, .lex,
                                                      // NULL-ended
    const char* const*                 grammar;       // the core grammar's
                                                      // lines, .gram,
                                                      // NULL-ended
    const void*                        context;       // NULL for a C
                                                      // language; the object
                                                      // of one made at run
                                                      // time
    const char* const*                 message_ways;  // a message's line for
                                                      // each address
                                                      // (DS140 B), one row of
                                                      // D_DESC_MESSAGES for
                                                      // each D_DESC_ADDRESS_*,
                                                      // NULL where the plain
                                                      // line is said; NULL
                                                      // for none
};


//==============================================================================
// 3.  THE RULES
//==============================================================================

// 3.1    Forms and lemmas
//------------------------------------------------------------------------------
/**
 * @brief Writes an entry's form that it does not list: by the language's
 *        inflect hook where it has one, by its rules where it has none.
 *
 * @param[in]  _language  the language; `NULL` gives 0.
 * @param[in]  _entry     the entry.
 * @param[in]  _form      the form: D_DESC_WORD_FORM_*, or a form the language
 *                        names.
 * @param[out] _out       where to write; always terminated when _capacity is
 *                        not 0.
 * @param[in]  _capacity  _out's size, in bytes.
 * @return the length the whole form has, as d_desc_term_write gives it, or 0
 *         for no such form.
 */
size_t
d_desc_inflect(
    const struct dj_desc_language* _language,
    const struct dj_desc_entry*    _entry,
    unsigned                       _form,
    char*                          _out,
    size_t                         _capacity
);

/**
 * @brief Writes an entry's form, that it does not list, in its language's
 *        other spelling, where the language spells the form two ways (DS173
 *        A): by its rules' other sets, d_desc_rules_form_other.
 *
 * @note The other spelling is the rules': a language with an inflect hook
 *       has it only where the hook writes the form as the rules do (a C++
 *       DLanguage's does, by default). A style asking for the other
 *       spelling (D_DESC_SPELLING_OTHER) writes it; a session reads it
 *       whatever its style.
 *
 * @param[in]  _language  the language; `NULL` gives 0.
 * @param[in]  _entry     the entry.
 * @param[in]  _form      the form: D_DESC_WORD_FORM_*, or a form the language
 *                        names.
 * @param[out] _out       where to write; always terminated when _capacity is
 *                        not 0.
 * @param[in]  _capacity  _out's size, in bytes.
 * @return the length the whole form has, or 0 where the language spells the
 *         form one way, or has no such form.
 */
size_t
d_desc_inflect_other(
    const struct dj_desc_language* _language,
    const struct dj_desc_entry*    _entry,
    unsigned                       _form,
    char*                          _out,
    size_t                         _capacity
);

/**
 * @brief Writes the lemma an unknown word would have if it were this form of a
 *        word of this category: by the language's lemma hook where it has one,
 *        by its rules where it has none.
 *
 * @param[in]  _language  the language; `NULL` gives 0.
 * @param[in]  _word      the word's bytes.
 * @param[in]  _size      how many bytes.
 * @param[in]  _category  the category: D_DESC_CATEGORY_*.
 * @param[in]  _form      the form the word would be.
 * @param[out] _out       where to write; always terminated when _capacity is
 *                        not 0.
 * @param[in]  _capacity  _out's size, in bytes.
 * @return the length the whole lemma has, or 0 when the word cannot be that
 *         form.
 */
size_t
d_desc_lemma(
    const struct dj_desc_language* _language,
    const char*                    _word,
    size_t                         _size,
    unsigned                       _category,
    unsigned                       _form,
    char*                          _out,
    size_t                         _capacity
);

// 3.2    The rules alone
//------------------------------------------------------------------------------
/**
 * @brief Writes an entry's form by a morphology's rules alone, as
 *        d_desc_inflect does for a language without hooks.
 *
 * @note Form 0 is the lemma. A lemma of more than one word inflects its head
 *       (dj_desc_head), between the words before it and the words after:
 *       "points of view", "goal boxes".
 *
 * @param[in]  _rules     the morphology; `NULL` gives only form 0.
 * @param[in]  _entry     the entry; one without a lemma gives 0.
 * @param[in]  _form      the form.
 * @param[out] _out       where to write; always terminated when _capacity is
 *                        not 0.
 * @param[in]  _capacity  _out's size, in bytes.
 * @return the length the whole form has, or 0 for no such form.
 */
size_t
d_desc_rules_form(
    const struct dj_desc_morphology* _rules,
    const struct dj_desc_entry*      _entry,
    unsigned                         _form,
    char*                            _out,
    size_t                           _capacity
);

/**
 * @brief Writes an entry's form in its morphology's other spelling (DS173
 *        A), as d_desc_inflect_other does for a language without hooks: its
 *        rules with each form's other set first (D_DESC_RULES_TO_OTHER),
 *        where one holds, and as=FORM finding it too; "paye", "payeras",
 *        where the own rules make "paie", "paieras".
 *
 * @note Form 0 is the lemma, spelled one way. A head inflects as in
 *       d_desc_rules_form.
 *
 * @param[in]  _rules     the morphology; `NULL` gives 0.
 * @param[in]  _entry     the entry; one without a lemma gives 0.
 * @param[in]  _form      the form.
 * @param[out] _out       where to write; always terminated when _capacity is
 *                        not 0.
 * @param[in]  _capacity  _out's size, in bytes.
 * @return the length the whole form has, or 0 where it is d_desc_rules_form's
 *         spelling, or there is no such form.
 */
size_t
d_desc_rules_form_other(
    const struct dj_desc_morphology* _rules,
    const struct dj_desc_entry*      _entry,
    unsigned                         _form,
    char*                            _out,
    size_t                           _capacity
);

/**
 * @brief Writes the lemma a word would have as a form of a word of a category,
 *        by a morphology's rules taken back ("keepers", a noun's plural:
 *        keeper), as d_desc_lemma does for a language without hooks.
 *
 * @param[in]  _rules     the morphology; `NULL` gives 0.
 * @param[in]  _word      the word's bytes; `NULL` gives 0.
 * @param[in]  _size      how many bytes.
 * @param[in]  _category  the category: D_DESC_CATEGORY_*.
 * @param[in]  _form      the form the word would be.
 * @param[out] _out       where to write; always terminated when _capacity is
 *                        not 0.
 * @param[in]  _capacity  _out's size, in bytes.
 * @return the length the whole lemma has, or 0 when the word cannot be that
 *         form.
 */
size_t
d_desc_rules_lemma(
    const struct dj_desc_morphology* _rules,
    const char*                      _word,
    size_t                           _size,
    unsigned                         _category,
    unsigned                         _form,
    char*                            _out,
    size_t                           _capacity
);

D_EXTERN_C_END


#endif  // DJINTERP_C_DESC_LANGUAGE_H
