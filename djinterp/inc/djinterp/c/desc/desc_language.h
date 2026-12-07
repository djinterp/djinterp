/*******************************************************************************
* djinterp [c][desc]                                             desc_language.h
*
*   A language pack: what desc's engine asks of a language, and nothing it
* knows itself. The engine knows no words and no language. A pack gives it a
* profile - the order of a clause's parts, where adjectives and adpositions go,
* its digit separators - its feature layout, its forms and the rules that make
* them (a noun's plural, the lemma an unknown form would have), its orthography,
* its messages, and its core lexicon and grammar, as text. All of that is data:
* a pack is made from res/desc/<tag>/ by scripts/gen_desc.py. What tables
* cannot hold, the pack names as functions - its hooks: English's number words
* and its indefinite article. A hook is given the pack it is called for, so a
* pack made at run time (a C++ DLanguage's) can carry its own object.
*
*   A pack is a const struct, so a build that never uses a language links none
* of it. English is the first (desc_en.h).
*
* HOW TO USE
* ----------
*   A session is made with its pack: d_desc_new(&d_desc_en). A lexicon is
* made for one: d_desc_lexicon_new(&d_desc_en, "football"). A pack is
* written as data and generated; its hooks are written as C.
*
* OPTIONS
* -------
*   None.
*
* CONFIGURATION
* -------------
*   None.
*
*
* path:      /inc/djinterp/c/desc/desc_language.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.12.06
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE PROFILE
    -----------
    1.  D_DESC_ORDER_*
    2.  dj_desc_profile
    3.  dj_desc_form_spec
    4.  dj_desc_orthography
    5.  D_DESC_MESSAGE_*
2.  THE PACK
    --------
    1.  D_DESC_TEST_*, D_DESC_STEP_*, dj_desc_morphology
    2.  fn_desc_inflect, fn_desc_lemma, fn_desc_article
    3.  fn_desc_number_read, fn_desc_number_write
    4.  dj_desc_language
3.  THE RULES
    ---------
    1.  d_desc_inflect, d_desc_lemma
    2.  d_desc_rules_form, d_desc_rules_lemma
*/

#ifndef DJINTERP_C_DESC_LANGUAGE_H
#define DJINTERP_C_DESC_LANGUAGE_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "./desc_lexicon.h"    // dj_desc_entry
#include "./desc_term.h"       // dj_desc_number


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE PROFILE
//==============================================================================

// 1.1
// D_DESC_ORDER_*
//   constants: the order of a clause's subject, verb and object.
#define D_DESC_ORDER_SVO    0u  // English, French: "rk plays the ball"
#define D_DESC_ORDER_SOV    1u  // Japanese, Turkish, Latin's habit
#define D_DESC_ORDER_VSO    2u  // Irish, Classical Arabic
#define D_DESC_ORDER_VOS    3u  // Malagasy
#define D_DESC_ORDER_OVS    4u  // Hixkaryana
#define D_DESC_ORDER_OSV    5u  // rare; Warao
#define D_DESC_ORDERS       6u

// 1.2
// dj_desc_profile
//   struct: a language's settled habits, which a grammar's ordered
// constructions (a pattern with S, V and O parts) and the writer read.
struct dj_desc_profile
{
    uint8_t order;         // D_DESC_ORDER_*
    uint8_t adjectives;    // 0 before the noun, 1 after it
    uint8_t adpositions;   // 0 before their noun phrase, 1 after it
    uint8_t articles;      // 1 when the language has articles
    uint8_t     serial_comma;  // 1 when its lists take one by convention
    uint8_t     reserved[3];
    const char* group;         // the digit group separator: "," (French's a
                               // narrow no-break space)
    const char* decimal;       // the decimal separator: "." ("," French)
};

// 1.3
// dj_desc_form_spec
//   struct: one form a category of the language has: its number (0 the
// lemma), its name in .lex text ("plural", "past", "acc.pl"), and what it is.
// A pack lists them, ended by a category of 0.
struct dj_desc_form_spec
{
    uint16_t           category;  // D_DESC_CATEGORY_*
    uint16_t           form;      // its D_DESC_WORD_FORM_* place, below
                                  // D_DESC_FORMS
    dj_desc_features   features;  // D_DESC_FEATURE_*
    const char*        name;
};

// 1.4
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
};

// 1.5
// D_DESC_MESSAGE_*
//   constants: the engine's own sentences, which a pack gives in its
// language (dj_desc_language's messages, in this order). A %s is a word
// or a name, a %lu a count.
#define D_DESC_MESSAGE_UNKNOWN_WORD     0u   // "I don't know the word '%s'."
#define D_DESC_MESSAGE_STOPPED          1u   // "I could not read on from '%s'"
#define D_DESC_MESSAGE_ENDED            2u   // "The sentence ended too soon"
#define D_DESC_MESSAGE_EXPECTED         3u   // ": I expected "
#define D_DESC_MESSAGE_OR               4u   // " or ", between the last two
#define D_DESC_MESSAGE_DID_YOU_MEAN     5u   // "Did you mean: "
#define D_DESC_MESSAGE_QUESTION         6u   // "?", ending a suggestion
#define D_DESC_MESSAGE_AMBIGUOUS        7u   // "This reads %lu ways ..."
#define D_DESC_MESSAGE_NOT_FOR          8u   // "Nothing here is for the %s."
#define D_DESC_MESSAGE_NO_RECEIVER      9u   // "There is no receiver ..."
#define D_DESC_MESSAGE_COULD_NOT       10u   // "The receiver could not do it."
#define D_DESC_MESSAGE_FAILED          11u   // "The receiver stopped on an
                                             // error." (a C++ receiver's)
#define D_DESC_MESSAGE_NOUN            12u   // what reading expected: "a noun"
#define D_DESC_MESSAGE_NAME            13u   // "a name"
#define D_DESC_MESSAGE_PRONOUN         14u
#define D_DESC_MESSAGE_VERB            15u
#define D_DESC_MESSAGE_AUX             16u
#define D_DESC_MESSAGE_ADJ             17u
#define D_DESC_MESSAGE_ADV             18u
#define D_DESC_MESSAGE_DET             19u
#define D_DESC_MESSAGE_PREP            20u
#define D_DESC_MESSAGE_CONJ            21u
#define D_DESC_MESSAGE_WH              22u
#define D_DESC_MESSAGE_FILLER          23u
#define D_DESC_MESSAGE_UNIT            24u
#define D_DESC_MESSAGE_PARTICLE        25u
#define D_DESC_MESSAGE_MODAL           26u
#define D_DESC_MESSAGE_NUMBER          27u   // "a number"
#define D_DESC_MESSAGE_TEXT            28u   // "a text"
#define D_DESC_MESSAGE_WORD            29u   // a word expected, quoted:
                                             // "'%s'", French's "« %s »"
#define D_DESC_MESSAGE_READ_AS         30u   // a reading said back as it
                                             // would be written (L22 A):
                                             // "(I read that as: %s)"
#define D_DESC_MESSAGES              31u


//==============================================================================
// 2.  THE PACK
//==============================================================================

// 2.1
// D_DESC_TEST_*, D_DESC_STEP_*, dj_desc_morphology
//   constants and structs: a language's rules of form, as tables
// (morphology.rules, made C by gen_desc.py; desc_rules.c applies them).
// A form of a category has rules, tried in order: the first whose tests all
// hold is applied, its steps made in turn; a form none holds for has no such
// form. The same tables go the other way, from a form to the lemma it would
// come from ("keepers": keeper). A pattern is letters, case ignored, and
// classes: a byte k below 32 is the morphology's class k, one letter of it.
#define D_DESC_TEST_ENDS       1u  // ends with one of texts
#define D_DESC_TEST_IN         2u  // is one of texts, whole
#define D_DESC_TEST_SIZE_GT    3u  // is longer than number letters
#define D_DESC_TEST_SIZE_GE    4u  // is number letters or longer
#define D_DESC_TEST_SIZE_LT    5u  // is shorter than number letters
#define D_DESC_TEST_FLAG       6u  // its entry has one of the flags number
#define D_DESC_TEST_LISTED     7u  // its entry lists form number
#define D_DESC_TEST_CAPITAL    8u  // begins with a capital, A to Z
#define D_DESC_TEST_GROUPS     9u  // holds number runs of class klass

#define D_DESC_STEP_KEEP       1u  // the word, as it is
#define D_DESC_STEP_NONE       2u  // no such form
#define D_DESC_STEP_DROP       3u  // drop its last number letters
#define D_DESC_STEP_ADD        4u  // add text
#define D_DESC_STEP_DOUBLE     5u  // add its last letter again
#define D_DESC_STEP_LISTED     6u  // the entry's listed form number, whole
#define D_DESC_STEP_AS         7u  // form number's rules, on the word

struct dj_desc_letter_class
{
    const char* letters;     // UTF-8
    uint8_t     complement;  // 1: every letter but these
};

// the word of a lemma of more than one word that inflects: the one before
// "before" (" of ": "points of view"), else the last ("goal boxes")
struct dj_desc_head
{
    uint16_t    category;
    const char* before;
};

struct dj_desc_rule_test
{
    uint8_t            kind;    // D_DESC_TEST_*
    uint8_t            negate;  // 1: the test holds when it would not
    uint16_t           number;  // a size, a count, flags or a form
    uint8_t            klass;   // GROUPS: the class counted, 1 the first
    const char* const* texts;   // ENDS, IN: NULL-ended
};

struct dj_desc_rule_step
{
    uint8_t     kind;    // D_DESC_STEP_*
    uint8_t     number;  // a count or a form
    const char* text;    // ADD's
};

struct dj_desc_rule
{
    uint16_t first_test;
    uint8_t  tests;
    uint16_t first_step;
    uint8_t  steps;
};

// a form's rules: its category, its form, the way they go (0 to the form,
// 1 back to the lemma), and its span of the rules
struct dj_desc_rule_set
{
    uint16_t category;
    uint8_t  form;
    uint8_t  reverse;
    uint16_t first;
    uint16_t count;
};

struct dj_desc_morphology
{
    const struct dj_desc_letter_class*   classes;  // NULL-ended
    const struct dj_desc_head*           heads;    // category 0-ended
    const struct dj_desc_rule_set*       sets;     // category 0-ended
    const struct dj_desc_rule*           rules;
    const struct dj_desc_rule_test*      tests;
    const struct dj_desc_rule_step*      steps;
};

// 2.2
// fn_desc_inflect, fn_desc_lemma, fn_desc_article
//   function types: a pack's hooks for what its tables cannot hold, each
// given the pack it is called for. inflect writes an entry's form (the
// lexicon has already used a form the entry lists), returning the length the
// whole would have, as d_desc_term_write does, 0 for no such form; lemma
// writes the lemma an unknown word would have if it were this form of a word
// of this category, 0 when it cannot be; both are for a language whose forms
// rules cannot say, and a pack whose rules can leaves them NULL. article
// gives the indefinite article before a word as written, with its entry's
// flags (D_DESC_FLAG_AN, _A, _SPELLED) or 0: "an" before "hour", "8-slot"
// and "SQLite"; "a" before "unicorn" and "one".
struct dj_desc_language;

typedef size_t (*fn_desc_inflect)(
    const struct dj_desc_language*   _language,
    const struct dj_desc_entry*      _entry,
    unsigned                         _form,
    char*                            _out,
    size_t                           _capacity
);

typedef size_t (*fn_desc_lemma)(
    const struct dj_desc_language*   _language,
    const char*                      _word,
    size_t                           _size,
    unsigned                         _category,
    unsigned                         _form,
    char*                            _out,
    size_t                           _capacity
);

typedef const char* (*fn_desc_article)(
    const struct dj_desc_language*   _language,
    const char*                      _word,
    size_t                           _size,
    unsigned                         _flags
);

// 2.3
// fn_desc_number_read, fn_desc_number_write
//   function types: the number hooks. read takes a number in words from the
// start of _words (each a word as written, lower case; "-" a hyphen of its
// own) and returns how many words it took, 0 for none; write says a number
// in words, its cardinal or ordinal as the number says, agreeing with
// _features where the language's numbers do (French's une, Latin's duos).
// _flags are the pack's own (desc_en.h: hyphens, commas, "and"). It
// returns the length, as d_desc_term_write does; 0 for a number it cannot
// say.
typedef size_t (*fn_desc_number_read)(
    const struct dj_desc_language*   _language,
    const char* const*               _words,
    const size_t*                    _sizes,
    size_t                           _count,
    struct dj_desc_number*           _out
);

typedef size_t (*fn_desc_number_write)(
    const struct dj_desc_language*   _language,
    const struct dj_desc_number*     _value,
    unsigned                         _flags,
    dj_desc_features                 _features,
    char*                            _out,
    size_t                           _capacity
);

// 2.4
// dj_desc_language
//   struct: a language pack.
struct dj_desc_language
{
    const char*                        tag;           // BCP 47: "en"
    const char*                        name;          // "English"
    struct dj_desc_profile             profile;
    const struct dj_desc_layout*       layout;        // its features
    const struct dj_desc_morphology*   morphology;    // its rules of form,
                                                      // or NULL
    fn_desc_inflect                    inflect;       // NULL: the rules
    fn_desc_lemma                      lemma;         // NULL: the rules
    fn_desc_article                    article;       // NULL: none
    fn_desc_number_read                number_read;
    fn_desc_number_write               number_write;
    unsigned                           number_flags;  // number_write's
                                                      // defaults
    const struct dj_desc_form_spec*  forms;           // its forms, by
                                                      // category
    struct dj_desc_orthography         orthography;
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
    const void*                        context;       // NULL for a C pack;
                                                      // the object of a pack
                                                      // made at run time
};


//==============================================================================
// 3.  THE RULES
//==============================================================================

// 3.1
// d_desc_inflect, d_desc_lemma
//   functions: what the engine calls for a form an entry does not list, and
// for the lemma an unknown form would have: the pack's hook where it has
// one, its rules where it has none. Return as the hooks do.
size_t d_desc_inflect(const struct dj_desc_language*     _language,
                      const struct dj_desc_entry*        _entry,
                      unsigned                           _form,
                      char*                              _out,
                      size_t                             _capacity);
size_t d_desc_lemma(const struct dj_desc_language*     _language,
                    const char*                        _word,
                    size_t                             _size,
                    unsigned                           _category,
                    unsigned                           _form,
                    char*                              _out,
                    size_t                             _capacity);

// 3.2
// d_desc_rules_form, d_desc_rules_lemma
//   functions: a morphology's rules applied, as d_desc_inflect and
// d_desc_lemma apply them for a pack without hooks: an entry's form (its
// lemma for form 0), and the lemma a word would have as a form.
size_t d_desc_rules_form(const struct dj_desc_morphology*     _rules,
                         const struct dj_desc_entry*          _entry,
                         unsigned                             _form,
                         char*                                _out,
                         size_t                               _capacity);
size_t d_desc_rules_lemma(const struct dj_desc_morphology*     _rules,
                          const char*                          _word,
                          size_t                               _size,
                          unsigned                             _category,
                          unsigned                             _form,
                          char*                                _out,
                          size_t                               _capacity);


D_EXTERN_C_END


#endif  // DJINTERP_C_DESC_LANGUAGE_H
