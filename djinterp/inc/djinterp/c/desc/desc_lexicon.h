/*******************************************************************************
* djinterp [desc]                                                 desc_lexicon.h
*
*   A lexicon: the words a language knows, each with its category, its forms
* and what it means. A lexicon belongs to one language, whose morphology makes
* the forms its entries do not list ("keeper", "keepers"), and every form an
* entry has is indexed when the entry is added, in each spelling its language
* has for it (French's "paie" and "paye", DS173 A): a text is read as a word
* exactly when that word would be written so, by one style or another, which is
* how what can be read and what can be written stay the same.
*
*   Lexicons are layers. A session reads through its own (the words its
* sentences defined), then those it was given to use, then its language's core;
* an entry of a higher layer hides one of a lower with its lemma and category.
* Lexicons merge (d_desc_lexicon_merge) and split by domain
* (d_desc_lexicon_split), so a module's words travel as a lexicon of their
* own: "rhombicosidodecahedron" is in math.solids, and a session that does not
* use that lexicon does not know it.
*
* HOW TO USE
* ----------
*   d_desc_lexicon_new makes an empty lexicon for a language;
* d_desc_lexicon_add adds an entry and d_desc_lexicon_load the entries of a
* .lex text, one per line: a category, the lemma (quoted when it has spaces),
* then flags and key=value fields - noun rhombicosidodecahedron
* plural=rhombicosidodecahedra; noun hour an; verb strike past=struck
* participle=struck; name SQLite an spelled. "@domain math.solids" sets the
* domain of the lines after it. d_desc_lexicon_write writes a lexicon back in
* that form, sorted, so two lexicons with the same entries write the same text
* and have the same d_desc_lexicon_hash. d_desc_lexicon_place puts one entry's
* line into a .lex text where a person would put it, keeping every other line
* as it was, comments and line breaks too: how a word the form settles joins
* a tree's lexicon (DS51 B).
*   A verb's frames (frame=) list the phrases it takes, and its refuses= the
* ones it does not; a phrase a frame's clause must have ends in "!"
* (like>like!: "you seem like the box", DS79 A). A lexicon takes as many in
* each as d_desc_lexicon_set_frame_phrases lets, D_CFG_DESC_FRAME_PHRASES by
* default, and refuses a line or an entry with more, saying how many it
* lists (DS67 A). A verb's to= is the word said before its infinitive,
* where its language says one: French's essayer to=de, commencer to=à
* (DS164 A); its se= says it is said with its subject's own pronoun,
* French's rappeler se=yes, "vous vous rappelez", or only where it has no
* object, préparer se=intr, "vous vous préparez", "vous préparez la pile"
* (DS170 A); and its obj=to that its object, where it has an infinitive too,
* is one given to, French's permettre, "vous lui permettez d'empiler 5",
* where aider's is not, "vous l'aidez à empiler 5" (DS168 A).
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. desc's djin sets
* desc.frame_phrases on the lexicons a program reads from files
* (desc_options.h).
*
* CONFIGURATION
* -------------
*   D_CFG_DESC_FRAME_PHRASES, the most phrases a frame may list and the most
* a lexicon may be set to take, and D_CFG_DESC_FRAME_TEXT, the longest a
* frame may be (cfg_desc_session.h).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/desc/desc_lexicon.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2027.01.01
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ENTRIES
    -------
    1.  Categories
    2.  Forms
    3.  Features
    4.  Flags
    5.  The entry
    6.  Analyses
2.  LEXICONS
    --------
    1.  Policies
    2.  Making and freeing
    3.  Adding
    4.  Merging and splitting
    5.  Reading
    6.  Live words
    7.  Writing
    8.  Placing a line
3.  FEATURES
    --------
    1.  Agreeing and merging
    2.  Names
    3.  Dimensions
*/

#ifndef DJINTERP_C_DESC_LEXICON_H
#define DJINTERP_C_DESC_LEXICON_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../djinterp.h"    // framework root
#include "./desc_layout.h"  // D_DESC_FEATURE_*, D_DESC_DIMENSION_*
#include "./desc_object.h"  // the root
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // uint16_t, uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  ENTRIES
//==============================================================================

// 1.1    Categories
//------------------------------------------------------------------------------
//   a word's category. The names are the .lex format's. A slot that takes a
// word no lexicon has ({noun.new}) never takes a word the lexicon has as a
// determiner, preposition, conjunction, auxiliary, wh word, particle, pronoun,
// modal or filler, or one flagged function (DS7 A).

// D_DESC_CATEGORY_NOUN
//   constant: noun: keeper, box.
#define D_DESC_CATEGORY_NOUN        1u

// D_DESC_CATEGORY_NAME
//   constant: name: rk, SQLite.
#define D_DESC_CATEGORY_NAME        2u

// D_DESC_CATEGORY_PRONOUN
//   constant: pronoun: it, they.
#define D_DESC_CATEGORY_PRONOUN     3u

// D_DESC_CATEGORY_VERB
//   constant: verb: play, strike.
#define D_DESC_CATEGORY_VERB        4u

// D_DESC_CATEGORY_AUX
//   constant: aux: is, does, may.
#define D_DESC_CATEGORY_AUX         5u

// D_DESC_CATEGORY_ADJ
//   constant: adj: spherical.
#define D_DESC_CATEGORY_ADJ         6u

// D_DESC_CATEGORY_ADV
//   constant: adv: anywhere.
#define D_DESC_CATEGORY_ADV         7u

// D_DESC_CATEGORY_DET
//   constant: det: a, the, every.
#define D_DESC_CATEGORY_DET         8u

// D_DESC_CATEGORY_PREP
//   constant: prep: of, for.
#define D_DESC_CATEGORY_PREP        9u

// D_DESC_CATEGORY_CONJ
//   constant: conj: and, or, either.
#define D_DESC_CATEGORY_CONJ       10u

// D_DESC_CATEGORY_WH
//   constant: wh: what, which.
#define D_DESC_CATEGORY_WH         11u

// D_DESC_CATEGORY_FILLER
//   constant: filler: please, just.
#define D_DESC_CATEGORY_FILLER     12u

// D_DESC_CATEGORY_UNIT
//   constant: unit: cm, m/s^2.
#define D_DESC_CATEGORY_UNIT       13u

// D_DESC_CATEGORY_PARTICLE
//   constant: particle: not, to.
#define D_DESC_CATEGORY_PARTICLE   14u

// D_DESC_CATEGORY_MODAL
//   constant: modal: may, can, must.
#define D_DESC_CATEGORY_MODAL      15u

// D_DESC_CATEGORY_OP
//   constant: op: plus, "divided by", "the sum of": a word of a sum, its
// operator its sense (desc_calc.c).
#define D_DESC_CATEGORY_OP         16u

// D_DESC_CATEGORIES
//   constant: how many categories there are, with 0 for none.
#define D_DESC_CATEGORIES          17u

// 1.2    Forms
//------------------------------------------------------------------------------
//   an entry's forms, by number. Which forms a category has, what each is
// called in .lex text and what it is (its features) is the language's
// (dj_desc_language's forms); form 0 is always the lemma, the form a dictionary
// lists. English's are named here: a noun has BASE and PLURAL; a verb BASE, S
// ("plays"), PAST, PARTICIPLE and ING; an adjective BASE, COMPARATIVE and
// SUPERLATIVE (DS60 A).

// D_DESC_WORD_FORM_BASE
//   constant: the lemma: "box", "play".
#define D_DESC_WORD_FORM_BASE       0u

// D_DESC_WORD_FORM_PLURAL
//   constant: a noun's plural: "boxes".
#define D_DESC_WORD_FORM_PLURAL     1u

// D_DESC_WORD_FORM_S
//   constant: a verb's third person singular: "plays".
#define D_DESC_WORD_FORM_S          1u

// D_DESC_WORD_FORM_PAST
//   constant: a verb's past: "played", "struck".
#define D_DESC_WORD_FORM_PAST       2u

// D_DESC_WORD_FORM_PARTICIPLE
//   constant: a verb's past participle: "played", "struck".
#define D_DESC_WORD_FORM_PARTICIPLE 3u

// D_DESC_WORD_FORM_ING
//   constant: a verb's -ing form: "playing".
#define D_DESC_WORD_FORM_ING        4u

// D_DESC_WORD_FORM_COMPARATIVE
//   constant: an adjective's comparative: "bigger", "better".
#define D_DESC_WORD_FORM_COMPARATIVE 1u

// D_DESC_WORD_FORM_SUPERLATIVE
//   constant: an adjective's superlative: "biggest", "best".
#define D_DESC_WORD_FORM_SUPERLATIVE 2u

// D_DESC_FORMS
//   constant: how many forms an entry may have, by number; form 0 is its
// lemma.
#define D_DESC_FORMS                48u

// D_DESC_LEMMA_WORDS
//   constant: the most words a lemma has ("no one" has two), since a reading
// looks a word up by keys of at most that many tokens. d_desc_lexicon_load
// refuses a line whose lemma has more.
#define D_DESC_LEMMA_WORDS        ((unsigned)D_CFG_DESC_LEMMA_WORDS)

// D_DESC_LEX_FIELDS
//   constant: the most fields a .lex line has, its category and lemma among
// them. d_desc_lexicon_load refuses a line that has more.
#define D_DESC_LEX_FIELDS         (D_DESC_FORMS + 16u)

// 1.3    Features
//------------------------------------------------------------------------------
//   grammatical features, each dimension a few bits of one uint32_t and its
// value 0 where it is not said. A form has them (Latin's acervum: masculine,
// singular, accusative), a word may have some of its own (a noun's gender, a
// pronoun's person), and a slot of a grammar may want them ({noun.acc}). Where
// each dimension sits is made from data (desc_layout.h, by
// desc_gen): one place for every language that has it, the commonest
// lowest, and a language's word the octets that hold its own. A language's
// layout says which bits are its fields, each field's high bit (hi) and the
// rest (lo), each dimension's bits (0 where it has none), and its values'
// names, which .lex and .gram use ("acc.pl"). Two sets of features agree when
// every dimension both say is the same (d_desc_features_agree).

// dj_desc_feature_name
//   struct: a feature value's name, as .lex and .gram write it.
struct dj_desc_feature_name
{
    const char*      name;   // "pl", "3", "acc"
    dj_desc_features mask;   // its dimension's bits
    dj_desc_features value;  // its value in them
};

// dj_desc_layout
//   struct: a language's layout of features in a word.
struct dj_desc_layout
{
    dj_desc_features                     fields;  // every bit its word holds
    dj_desc_features                     hi;      // each field's high bit
    dj_desc_features                     lo;      // each field's other bits
    // each dimension's bits, by D_DESC_DIMENSION_*; 0 where it has none
    dj_desc_features                     dims[D_DESC_DIMENSIONS];
    const struct dj_desc_feature_name*   names;   // NULL-ended
    uint8_t                              octets;  // the octets its word takes
};

// D_DESC_SAID
//   macro: every field at once: each field's high bit, set where the field is
// not 0 (adding lo to a field's low bits carries into its high bit when any
// is set, and never past it).
// A macro, so that it is a constant expression on features of any language's
// width.
#define D_DESC_SAID(_v, _lo, _hi)                                           \
    ((((((_v) & (_lo)) + (_lo)) | (_v)) & (_hi)))

// D_DESC_AGREE
//   macro: 1 when two words of features agree: no field both say differs.
// A macro, so that it is a constant expression on features of any language's
// width.
#define D_DESC_AGREE(_a, _b, _fields, _lo, _hi)                               \
    ( ( D_DESC_SAID(((_a) ^ (_b)) & (_fields), _lo, _hi) &                    \
        D_DESC_SAID((_a) & (_fields), _lo, _hi) &                             \
        D_DESC_SAID((_b) & (_fields), _lo, _hi) ) == 0u )

// 1.4    Flags
//------------------------------------------------------------------------------
//   an entry's flags. The .lex names are in the comments.

// D_DESC_FLAG_AN
//   constant: an: "an hour".
#define D_DESC_FLAG_AN            0x0001u

// D_DESC_FLAG_A
//   constant: a: "a one-off", "a unicorn".
#define D_DESC_FLAG_A             0x0002u

// D_DESC_FLAG_INVARIANT
//   constant: invariant: "sheep".
#define D_DESC_FLAG_INVARIANT     0x0004u

// D_DESC_FLAG_PLURAL_ONLY
//   constant: plural-only: "scissors".
#define D_DESC_FLAG_PLURAL_ONLY   0x0008u

// D_DESC_FLAG_MASS
//   constant: mass: "water".
#define D_DESC_FLAG_MASS          0x0010u

// D_DESC_FLAG_THE
//   constant: the: a name said with "the".
#define D_DESC_FLAG_THE           0x0020u

// D_DESC_FLAG_DOUBLE
//   constant: double: "stop", "stopped".
#define D_DESC_FLAG_DOUBLE        0x0040u

// D_DESC_FLAG_FUNCTION
//   constant: function: never a new word.
#define D_DESC_FLAG_FUNCTION      0x0080u

// D_DESC_FLAG_SPELLED
//   constant: spelled: said letter by letter.
#define D_DESC_FLAG_SPELLED       0x0100u

// D_DESC_FLAG_ASPIRATE
//   constant: aspirate: a word before which nothing elides ("le haricot").
#define D_DESC_FLAG_ASPIRATE      0x0200u

// D_DESC_FLAG_UNGRADED
//   constant: ungraded: an adjective with no comparative or superlative, said
// with neither -er nor "more" ("same", "first"; DS61 A).
#define D_DESC_FLAG_UNGRADED      0x0400u

// D_DESC_FLAG_MORE
//   constant: more: an adjective said with "more" and "most" where the rules
// would give it -er and -est ("more real", not "realer"; DS61 A).
#define D_DESC_FLAG_MORE          0x0800u

// D_DESC_FLAG_STATE
//   constant: state: a verb that says a state, not a doing, whose past a
// language may say otherwise: French's imparfait, "la pile contenait 5",
// where a doing takes the passé composé (a .state slot; DS121 B).
#define D_DESC_FLAG_STATE         0x1000u

// D_DESC_FLAG_FAMILIAR
//   constant: familiar: the word a style that addresses its hearer
// familiarly writes for its sense, where the lexicon has another for it:
// French's "tu" for you, where "vous" is the formal word (DS123 B).
#define D_DESC_FLAG_FAMILIAR      0x2000u

// D_DESC_FLAG_UNACCUSATIVE
//   constant: unaccusative: a verb whose compound past a language makes with
// "be": French's aller, venir, partir and their kin, "5 est allé sur la
// pile" (an .unaccusative slot; DS128 A).
#define D_DESC_FLAG_UNACCUSATIVE  0x4000u

// D_DESC_FLAG_READ
//   constant: read: a word read and never written, as a construction may be
// (DS148 A): the writer says another entry of its sense and category where
// a lexicon has one, "the referee" for "referee".
#define D_DESC_FLAG_READ          0x8000u

// D_DESC_FLAG_SAY
//   constant: say: a word written and never read, read's other side (DS191 A):
// French writes he "il" and she "elle", and reads both as it.
#define D_DESC_FLAG_SAY           0x10000u

// D_DESC_FLAG_CLITIC
//   constant: clitic: a pronoun a question can put after its verb and a hyphen,
// French's il of "empile-t-il ?", which quelqu'un is not (DS189 A).
#define D_DESC_FLAG_CLITIC        0x20000u

// D_DESC_FLAG_PERSON
//   constant: person: a noun or a pronoun that says a person, where a language
// says something else of one: French's "chez l'utilisateur" and "chez moi",
// at one, where at a thing is "à la fin" (a .person slot; DS221 A).
#define D_DESC_FLAG_PERSON        0x40000u

// 1.5    The entry
//------------------------------------------------------------------------------
// D_DESC_SE_NONE
//   constant: a verb's se= (DS170 A), its line saying none: said without
// its subject's own pronoun.
#define D_DESC_SE_NONE            0u

// D_DESC_SE_YES
//   constant: se=yes: said with its subject's own pronoun always, French's
// "vous vous rappelez d'empiler 5", "je me rappelle le fichier".
#define D_DESC_SE_YES             1u

// D_DESC_SE_INTR
//   constant: se=intr: said with it where it has no object: "vous vous
// préparez à empiler 5", but "vous préparez la pile".
#define D_DESC_SE_INTR            2u

// D_DESC_OBJ_DIRECT
//   constant: a verb's obj= (DS168 A), its line saying none: its object is
// its object, the pronoun's that case: "vous l'aidez à empiler 5".
#define D_DESC_OBJ_DIRECT         0u

// D_DESC_OBJ_TO
//   constant: obj=to: its object, where it has an infinitive too, is one
// given to, the pronoun's of that case where its language has one: French's
// lui and leur, "vous lui permettez d'empiler 5".
#define D_DESC_OBJ_TO             1u

// dj_desc_entry
//   struct: a word. Its texts are the lexicon's own copies once added. Its
// features are its own D_DESC_FEATURE_* (a noun's gender, a pronoun's person
// and number), named in .lex; its inflection is its class, the language's (a
// Latin noun's declension, class=2).
struct dj_desc_entry
{
    const char*      lemma;                // as a dictionary lists it
    const char*      forms[D_DESC_FORMS];  // forms the rules do not give;
                                           // NULL where they do
    const char*      sense;                // what it names, or NULL
    const char*      domain;               // "core", "math.solids"; NULL
                                           // core
    const char*      gloss;                // what it means, in words, or
                                           // NULL
    const char*      frames;               // a verb's frames, its frame=
                                           // fields' values, "|" between
                                           // them; NULL for none (DS26 A)
    const char*      refuses;              // the phrases any verb may
                                           // take that this verb does not,
                                           // their prepositions one space
                                           // apart; NULL for none (DS37 A)
    const char*      to;                   // a verb's: the word said
                                           // before its infinitive, "de" or
                                           // "à"; NULL for none, a bare
                                           // infinitive (DS164 A)
    uint16_t         category;             // D_DESC_CATEGORY_*
    uint32_t         flags;                // D_DESC_FLAG_*
    uint32_t         rank;                 // how common: 1 the commonest; 0
                                           // not ranked
    dj_desc_features features;             // its own features
    uint8_t          inflection;           // its class
    uint8_t          se;                   // a verb's: D_DESC_SE_*, said
                                           // with its subject's own
                                           // pronoun (DS170 A)
    uint8_t          obj;                  // a verb's: D_DESC_OBJ_*, how
                                           // its object is said with an
                                           // infinitive (DS168 A)
    uint8_t          reserved[1];
};

// 1.6    Analyses
//------------------------------------------------------------------------------
// dj_desc_analysis
//   struct: one way a text is a word: the entry and which of its forms.
struct dj_desc_analysis
{
    const struct dj_desc_entry*   entry;  // the entry
    uint16_t                      form;   // D_DESC_WORD_FORM_*
    uint16_t                      words;  // the words the text spans
};


//==============================================================================
// 2.  LEXICONS
//==============================================================================

struct dj_desc_language;
struct dj_desc_lexicon;

// 2.1    Policies
//------------------------------------------------------------------------------
//   what an add or a merge does with an entry whose lemma and category a
// lexicon already has.

// D_DESC_POLICY_KEEP
//   constant: the one there stays.
#define D_DESC_POLICY_KEEP       0u

// D_DESC_POLICY_REPLACE
//   constant: the new one replaces it.
#define D_DESC_POLICY_REPLACE    1u

// D_DESC_POLICY_REFUSE
//   constant: refused, and counted.
#define D_DESC_POLICY_REFUSE     2u

// D_DESC_POLICY_SENSE
//   constant: the new one replaces one of its lemma, category, sense and to=;
// one of another sense stays, and the new one is another entry beside it, a
// word of two senses (French's dire, say and tell: DS181 A), and so does one
// of another to=, a verb that says two things by the word before its
// infinitive (arrêter de, s'arrêter pour: DS206 A). A .lex text is read so,
// and a split made so.
#define D_DESC_POLICY_SENSE      3u

// 2.2    Making and freeing
//------------------------------------------------------------------------------
/**
 * @brief Makes an empty lexicon for a language.
 *
 * @param[in] _language  the language, whose morphology makes the forms its
 *                       entries do not list.
 * @param[in] _name      its name, copied: "football"; `NULL` for "".
 * @return the lexicon, or `NULL` for no language or no memory.
 */
struct dj_desc_lexicon*
d_desc_lexicon_new(
    const struct dj_desc_language* _language,
    const char*                    _name
);

/**
 * @brief Frees a lexicon, its entries and their texts.
 *
 * @param[in,out] _lexicon  the lexicon; `NULL` does nothing.
 */
void
d_desc_lexicon_free(
    struct dj_desc_lexicon* _lexicon
);

// 2.3    Adding
//------------------------------------------------------------------------------
/**
 * @brief Adds a copy of an entry.
 *
 * @param[in,out] _lexicon  the lexicon.
 * @param[in]     _entry    the entry, copied.
 * @param[in]     _policy   what to do when the lexicon has its lemma and
 *                          category, or for D_DESC_POLICY_SENSE its lemma,
 *                          category and sense: D_DESC_POLICY_*.
 * @return 0 when added; 1 when kept out or refused by the policy; -1 for a bad
 *         entry (no lemma, no category, frames that do not read, or frames or
 *         a refuses= past the lexicon's limit), no lexicon or no memory.
 */
int
d_desc_lexicon_add(
    struct dj_desc_lexicon*     _lexicon,
    const struct dj_desc_entry* _entry,
    unsigned                    _policy
);

/**
 * @brief Adds a .lex text's entries, replacing what they name.
 *
 * @param[in,out] _lexicon       the lexicon.
 * @param[in]     _text          the text.
 * @param[in]     _size          its size, in bytes.
 * @param[out]    _why           what is wrong with the first bad line, when
 *                               _why_capacity is not 0; may be `NULL`.
 * @param[in]     _why_capacity  _why's size, in bytes.
 * @return 0, or the first bad line's number.
 */
int
d_desc_lexicon_load(
    struct dj_desc_lexicon* _lexicon,
    const char*             _text,
    size_t                  _size,
    char*                   _why,
    size_t                  _why_capacity
);

/**
 * @brief d_desc_lexicon_load of lines, each a line of the text: a lexicon
 *        compiled in, as desc_gen writes one, since C99 promises no string
 *        literal longer than 4,095 characters.
 *
 * @param[in,out] _lexicon       the lexicon.
 * @param[in]     _lines         the lines, `NULL`-ended.
 * @param[out]    _why           as d_desc_lexicon_load's; may be `NULL`.
 * @param[in]     _why_capacity  _why's size, in bytes.
 * @return as d_desc_lexicon_load, or -1 for no lexicon, no lines or no memory.
 */
int
d_desc_lexicon_load_lines(
    struct dj_desc_lexicon* _lexicon,
    const char* const*      _lines,
    char*                   _why,
    size_t                  _why_capacity
);

/**
 * @brief Sets the most phrases a frame the lexicon holds may list, and the
 *        most words its refuses= may name (DS67 A): a line or an entry with
 *        more is refused as it is read or added from then on.
 *
 * @param[in,out] _lexicon  the lexicon.
 * @param[in]     _phrases  1 to D_CFG_DESC_FRAME_PHRASES; 0 for
 *                          D_CFG_DESC_FRAME_PHRASES, a new lexicon's.
 * @return 0; -1 for no lexicon, a limit past D_CFG_DESC_FRAME_PHRASES, or one
 *         that an entry the lexicon holds is past, the limit left as it was.
 */
int
d_desc_lexicon_set_frame_phrases(
    struct dj_desc_lexicon* _lexicon,
    unsigned                _phrases
);

/**
 * @brief The most phrases a frame the lexicon holds may list.
 *
 * @param[in] _lexicon  the lexicon.
 * @return the limit; 0 for no lexicon.
 */
unsigned
d_desc_lexicon_frame_phrases(
    const struct dj_desc_lexicon* _lexicon
);

// 2.4    Merging and splitting
//------------------------------------------------------------------------------
/**
 * @brief Adds every entry of one lexicon to another under a policy.
 *
 * @param[in,out] _into    the lexicon added to.
 * @param[in]     _from    the lexicon added from.
 * @param[in]     _policy  D_DESC_POLICY_*.
 * @return how many entries the policy kept out, or -1 for a missing lexicon,
 *         lexicons of two languages, an entry _into refuses (frames past its
 *         limit: d_desc_lexicon_add), or no memory.
 */
int
d_desc_lexicon_merge(
    struct dj_desc_lexicon*       _into,
    const struct dj_desc_lexicon* _from,
    unsigned                      _policy
);

/**
 * @brief Adds to a lexicon every entry of another whose domain is a domain or
 *        within it ("math" holds "math.solids").
 *
 * @param[in,out] _into    the lexicon added to.
 * @param[in]     _from    the lexicon added from.
 * @param[in]     _domain  the domain, or `NULL` for the core's entries alone.
 * @return how many were added, or -1 for a missing lexicon, lexicons of two
 *         languages, an entry _into refuses (frames past its limit:
 *         d_desc_lexicon_add), or no memory.
 */
int
d_desc_lexicon_split(
    struct dj_desc_lexicon*       _into,
    const struct dj_desc_lexicon* _from,
    const char*                   _domain
);

// 2.5    Reading
//------------------------------------------------------------------------------
/**
 * @brief How many entries a lexicon has: its own, and its source's as it
 *        stands.
 *
 * @param[in] _lexicon  the lexicon.
 * @return the count, or 0 for no lexicon.
 */
size_t
d_desc_lexicon_count(
    const struct dj_desc_lexicon* _lexicon
);

/**
 * @brief A lexicon's name.
 *
 * @param[in] _lexicon  the lexicon.
 * @return its name, or "" for no lexicon.
 */
const char*
d_desc_lexicon_name(
    const struct dj_desc_lexicon* _lexicon
);

/**
 * @brief A lexicon's entry by index: its own first, then its source's.
 *
 * @param[in] _lexicon  the lexicon.
 * @param[in] _index    the index.
 * @return the entry, or `NULL` past the last or for no lexicon.
 */
const struct dj_desc_entry*
d_desc_lexicon_entry(
    const struct dj_desc_lexicon* _lexicon,
    size_t                        _index
);

/**
 * @brief The entry with a lemma and a category: its own first, then its
 *        source's.
 *
 * @param[in] _lexicon   the lexicon.
 * @param[in] _lemma     the lemma.
 * @param[in] _category  D_DESC_CATEGORY_*, or 0 for any.
 * @return the entry, or `NULL` for none.
 */
const struct dj_desc_entry*
d_desc_lexicon_find(
    const struct dj_desc_lexicon* _lexicon,
    const char*                   _lemma,
    unsigned                      _category
);

/**
 * @brief Every way a text, of one word or more, is a form of an entry; case is
 *        ignored.
 *
 * @param[in]  _lexicon   the lexicon.
 * @param[in]  _text      the text's bytes.
 * @param[in]  _size      how many bytes.
 * @param[out] _out       the ways, as many as _capacity takes.
 * @param[in]  _capacity  how many _out takes.
 * @return how many ways there are, or 0 for none.
 */
size_t
d_desc_lexicon_analyse(
    const struct dj_desc_lexicon* _lexicon,
    const char*                   _text,
    size_t                        _size,
    struct dj_desc_analysis*      _out,
    size_t                        _capacity
);

/**
 * @brief Writes an entry's form: the form it lists, else its language's rules'
 *        form.
 *
 * @param[in]  _lexicon   the lexicon, whose language's rules apply.
 * @param[in]  _entry     the entry.
 * @param[in]  _form      the form: D_DESC_WORD_FORM_*, or a form the language
 *                        names.
 * @param[out] _out       where to write; always terminated when _capacity is
 *                        not 0.
 * @param[in]  _capacity  _out's size, in bytes.
 * @return the length the whole form has, as d_desc_term_write gives it, or 0
 *         for no such form or no lexicon.
 */
size_t
d_desc_lexicon_form(
    const struct dj_desc_lexicon* _lexicon,
    const struct dj_desc_entry*   _entry,
    unsigned                      _form,
    char*                         _out,
    size_t                        _capacity
);

/**
 * @brief Writes an entry's form in its language's other spelling, where the
 *        language spells the form two ways (DS173 A): French's "paye" for
 *        "paie". A form the entry lists is spelled one way, as it lists it.
 *
 * @param[in]  _lexicon   the lexicon, whose language's rules apply.
 * @param[in]  _entry     the entry.
 * @param[in]  _form      the form: D_DESC_WORD_FORM_*, or a form the language
 *                        names.
 * @param[out] _out       where to write; always terminated when _capacity is
 *                        not 0.
 * @param[in]  _capacity  _out's size, in bytes.
 * @return the length the whole form has, or 0 where it is spelled one way,
 *         for no such form, or no lexicon.
 */
size_t
d_desc_lexicon_form_other(
    const struct dj_desc_lexicon* _lexicon,
    const struct dj_desc_entry*   _entry,
    unsigned                      _form,
    char*                         _out,
    size_t                        _capacity
);

// 2.6    Live words
//------------------------------------------------------------------------------
//   words a lexicon reads from something else, as it stands when asked: a
// module's live vocabulary (a stack's name, a folder's files, a program's
// variables). The lexicon makes their forms by its language's rules, as it
// does its own entries'.

// fn_desc_source_entry
//   function pointer: a source's entry by index, `NULL` past the last. The
// entry is the source's to keep, and lasts until the source next changes.
typedef const struct dj_desc_entry* (*fn_desc_source_entry)(
    void*  _context,
    size_t _index
);

// dj_desc_source
//   struct: a source of words; its root first (desc_object.h), its class
// dj_desc_source_meta.
struct dj_desc_source
{
    struct dj_desc_object  object;   // its root
    void*                  context;  // the source's own
    fn_desc_source_entry   entry;    // its entries
};

// D_DESC_SOURCE_INIT
//   macro: a source's initialiser: its root of dj_desc_source_meta, its
// context and its entries' function.
// A macro, so that it can initialise a static object.
#define D_DESC_SOURCE_INIT(_context, _entry)                                   \
    { D_DESC_OBJECT_INIT(&dj_desc_source_meta), (_context), (_entry) }

/**
 * @brief Has a lexicon read through a source after its own entries, in every
 *        way it is read: analysed, found, counted, listed, suggested from.
 *
 * @param[in,out] _lexicon  the lexicon; `NULL` does nothing.
 * @param[in]     _source   the source, which must outlive the lexicon's use of
 *                          it; `NULL` for none.
 */
void
d_desc_lexicon_source(
    struct dj_desc_lexicon*      _lexicon,
    const struct dj_desc_source* _source
);

// 2.7    Writing
//------------------------------------------------------------------------------
/**
 * @brief Writes a lexicon's own entries (not a source's) as a .lex text, its
 *        lines sorted, so equal lexicons write equal texts.
 *
 * @param[in]  _lexicon   the lexicon.
 * @param[out] _out       where to write; always terminated when _capacity is
 *                        not 0.
 * @param[in]  _capacity  _out's size, in bytes.
 * @return the length the whole text has, or 0 for no lexicon or no memory.
 */
size_t
d_desc_lexicon_write(
    const struct dj_desc_lexicon* _lexicon,
    char*                         _out,
    size_t                        _capacity
);

/**
 * @brief The hash of the text d_desc_lexicon_write gives: FNV-1a, 64 bits.
 *
 * @param[in] _lexicon  the lexicon.
 * @return the hash, or 0 for no memory.
 */
uint64_t
d_desc_lexicon_hash(
    const struct dj_desc_lexicon* _lexicon
);

// 2.8    Placing a line
//------------------------------------------------------------------------------
//   how d_desc_lexicon_place treats a text that has the line's word already:
// its lemma, as the index keys it, and its category.

// D_DESC_PLACE_ADD
//   constant: the line is added; a text that has its word refuses it.
#define D_DESC_PLACE_ADD      0u

// D_DESC_PLACE_REPLACE
//   constant: the line takes the place of its word's line, where the text has
// one; else it is added.
#define D_DESC_PLACE_REPLACE  1u

/**
 * @brief Places an entry's line in a .lex text where a person would put it:
 *        among the entries of its category in a part of the text, before the
 *        first whose lemma comes after its own (keyed as the index keys it),
 *        else after the last of them, else at the part's end; or in place of
 *        its word's line. Every other line is kept as it was, and the line
 *        takes the text's own line break.
 *
 * @note A part is the lines under a heading "# ==== NAME ====", to the next
 *       such heading. The line is not read as an entry here: load the text to
 *       check it.
 *
 * @param[in]  _text          the text; `NULL` only when _size is 0.
 * @param[in]  _size          its size, in bytes.
 * @param[in]  _line          the entry's line, a category and a lemma first,
 *                            with no line break.
 * @param[in]  _part          the NAME of the part to place it in ("the common
 *                            core"); `NULL`, or a NAME the text has no
 *                            heading for, for the whole text.
 * @param[in]  _how           D_DESC_PLACE_ADD or D_DESC_PLACE_REPLACE.
 * @param[out] _out           the new text, ended by a NUL its size does not
 *                            count, for the caller to free.
 * @param[out] _out_size      its size, in bytes.
 * @param[out] _at            the line, from 1, the entry's line is on: in the
 *                            new text, or, when refused, in _text.
 * @param[out] _why           why the line is not placed; may be `NULL`.
 * @param[in]  _why_capacity  _why's size, in bytes.
 * @return 0 when placed; 1 when the text has the word and _how is
 *         D_DESC_PLACE_ADD; -1 for a missing argument, a line that does not
 *         begin with a category and a lemma or has a line break, or no
 *         memory.
 */
int
d_desc_lexicon_place(
    const char* _text,
    size_t      _size,
    const char* _line,
    const char* _part,
    unsigned    _how,
    char**      _out,
    size_t*     _out_size,
    size_t*     _at,
    char*       _why,
    size_t      _why_capacity
);


//==============================================================================
// 3.  FEATURES
//==============================================================================

// 3.1    Agreeing and merging
//------------------------------------------------------------------------------
/**
 * @brief Whether two sets of features agree in a language: every dimension both
 *        say is the same, all its fields at once.
 *
 * @note A masculine singular agrees with a singular, not with a plural. Bits
 *       outside the language's fields are not compared.
 *
 * @param[in] _language  the language, whose layout applies; `NULL` has no
 *                       fields.
 * @param[in] _a         one set.
 * @param[in] _b         the other.
 * @return 1 when they agree, else 0.
 */
int
d_desc_features_agree(
    const struct dj_desc_language* _language,
    dj_desc_features               _a,
    dj_desc_features               _b
);

/**
 * @brief A set of features with one set's dimensions, and the other's where the
 *        first says nothing.
 *
 * @note Bits outside the language's fields are not kept.
 *
 * @param[in] _language  the language, whose layout applies; `NULL` has no
 *                       fields.
 * @param[in] _a         the set that comes first.
 * @param[in] _b         the set that fills in.
 * @return the set.
 */
dj_desc_features
d_desc_features_merge(
    const struct dj_desc_language* _language,
    dj_desc_features               _a,
    dj_desc_features               _b
);

// 3.2    Names
//------------------------------------------------------------------------------
/**
 * @brief Reads features from their names joined by '.', the language's own:
 *        "acc.pl" (English's: sg, pl, 1, 2, 3, pres, past, part, ger).
 *
 * @param[in]  _language  the language.
 * @param[in]  _names     the names' bytes.
 * @param[in]  _size      how many bytes.
 * @param[out] _out       the features; may be `NULL`.
 * @return 0, or -1 at a name that is none of the language's.
 */
int
d_desc_features_read(
    const struct dj_desc_language* _language,
    const char*                    _names,
    size_t                         _size,
    dj_desc_features*              _out
);

/**
 * @brief Writes the names of a set's features, joined by '.'.
 *
 * @param[in]  _language  the language.
 * @param[in]  _features  the set.
 * @param[out] _out       where to write; always terminated when _capacity is
 *                        not 0.
 * @param[in]  _capacity  _out's size, in bytes.
 * @return the length the whole has, as d_desc_term_write gives it.
 */
size_t
d_desc_features_write(
    const struct dj_desc_language* _language,
    dj_desc_features               _features,
    char*                          _out,
    size_t                         _capacity
);

// 3.3    Dimensions
//------------------------------------------------------------------------------
/**
 * @brief A dimension's bits in a language's words.
 *
 * @param[in] _language   the language.
 * @param[in] _dimension  D_DESC_DIMENSION_*.
 * @return the bits, or 0 where the language has none.
 */
dj_desc_features
d_desc_dimension(
    const struct dj_desc_language* _language,
    unsigned                       _dimension
);

D_EXTERN_C_END


#endif  // DJINTERP_C_DESC_LEXICON_H
