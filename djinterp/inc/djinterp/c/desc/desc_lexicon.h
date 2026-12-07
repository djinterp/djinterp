/*******************************************************************************
* djinterp [c][desc]                                              desc_lexicon.h
*
*   A lexicon: the words a language knows, each with its category, its forms
* and what it means. A lexicon belongs to one language, whose morphology makes
* the forms its entries do not list ("keeper", "keepers"), and every form an
* entry has is indexed when the entry is added: a text is read as a word exactly
* when that word would be written so, which is how what can be read and what can
* be written stay the same.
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
* and have the same d_desc_lexicon_hash.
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
* path:      /inc/djinterp/c/desc/desc_lexicon.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.12.07
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ENTRIES
    -------
    1.  D_DESC_CATEGORY_*
    2.  D_DESC_WORD_FORM_*
    3.  D_DESC_FEATURE_*, dj_desc_layout
    4.  D_DESC_FLAG_*
    5.  dj_desc_entry
    6.  dj_desc_analysis
2.  LEXICONS
    --------
    1.  D_DESC_POLICY_*
    2.  Making and freeing
    3.  Adding
    4.  Merging and splitting
    5.  Reading
    6.  Live words
    7.  Writing
3.  FEATURES
    --------
    1.  d_desc_features_agree, d_desc_features_merge
    2.  d_desc_features_read, d_desc_features_write
    3.  d_desc_dimension
*/

#ifndef DJINTERP_C_DESC_LEXICON_H
#define DJINTERP_C_DESC_LEXICON_H 1

// std
#include <stddef.h>  // size_t
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // uint16_t, uint32_t
// djinterp
#include "../djinterp.h"       // framework root
#include "./desc_layout.h"  // D_DESC_FEATURE_*, D_DESC_DIMENSION_*


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  ENTRIES
//==============================================================================

// 1.1
// D_DESC_CATEGORY_*
//   constants: a word's category. The names are the .lex format's. A slot
// that takes a word no lexicon has ({noun.new}) never takes a word the
// lexicon has as a determiner, preposition, conjunction, auxiliary, wh word,
// particle, pronoun, modal or filler, or one flagged function (DS7 A).
#define D_DESC_CATEGORY_NOUN        1u   // noun: keeper, box
#define D_DESC_CATEGORY_NAME        2u   // name: rk, SQLite
#define D_DESC_CATEGORY_PRONOUN     3u   // pronoun: it, they
#define D_DESC_CATEGORY_VERB        4u   // verb: play, strike
#define D_DESC_CATEGORY_AUX         5u   // aux: is, does, may
#define D_DESC_CATEGORY_ADJ         6u   // adj: spherical
#define D_DESC_CATEGORY_ADV         7u   // adv: anywhere
#define D_DESC_CATEGORY_DET         8u   // det: a, the, every
#define D_DESC_CATEGORY_PREP        9u   // prep: of, for
#define D_DESC_CATEGORY_CONJ       10u   // conj: and, or, either
#define D_DESC_CATEGORY_WH         11u   // wh: what, which
#define D_DESC_CATEGORY_FILLER     12u   // filler: please, just
#define D_DESC_CATEGORY_UNIT       13u   // unit: cm, m/s^2
#define D_DESC_CATEGORY_PARTICLE   14u   // particle: not, to
#define D_DESC_CATEGORY_MODAL      15u   // modal: may, can, must
#define D_DESC_CATEGORY_OP         16u   // op: plus, "divided by", "the sum
                                         // of": a word of a sum, its
                                         // operator its sense (desc_calc.c)
#define D_DESC_CATEGORIES          17u

// 1.2
// D_DESC_WORD_FORM_*
//   constants: an entry's forms, by number. Which forms a category has, what
// each is called in .lex text and what it is (its features) is the pack's
// (dj_desc_language's forms); form 0 is always the lemma, the form a
// dictionary lists. English's are named here: a noun has BASE and PLURAL; a
// verb BASE, S ("plays"), PAST, PARTICIPLE and ING.
#define D_DESC_WORD_FORM_BASE       0u
#define D_DESC_WORD_FORM_PLURAL     1u
#define D_DESC_WORD_FORM_S          1u
#define D_DESC_WORD_FORM_PAST       2u
#define D_DESC_WORD_FORM_PARTICIPLE 3u
#define D_DESC_WORD_FORM_ING        4u
#define D_DESC_FORMS                48u

// D_DESC_LEMMA_WORDS, D_DESC_LEX_FIELDS
//   constants: the most words a lemma has ("no one" has two), since a reading
// looks a word up by keys of at most that many tokens; and the most fields a
// .lex line has, its category and lemma among them. d_desc_lexicon_load
// refuses a line that has more of either.
#define D_DESC_LEMMA_WORDS        ((unsigned)D_CFG_DESC_LEMMA_WORDS)
#define D_DESC_LEX_FIELDS         (D_DESC_FORMS + 16u)

// 1.3
// D_DESC_FEATURE_*, dj_desc_layout
//   constants and struct: grammatical features, each dimension a few bits of
// one uint32_t and its value 0 where it is not said. A form has them (Latin's
// acervum: masculine, singular, accusative), a word may have some of its own
// (a noun's gender, a pronoun's person), and a slot of a grammar may want
// them ({noun.acc}). Where each dimension sits is made from data
// (desc_layout.h, by scripts/gen_desc.py): one place for every language
// that has it, the commonest lowest, and a language's word the octets that
// hold its own. A language's layout says which bits are its fields, each
// field's high bit (hi) and the rest (lo), each dimension's bits (0 where it
// has none), and its values' names, which .lex and .gram use ("acc.pl"). Two
// sets of features agree when every dimension both say is the same
// (d_desc_features_agree).
struct dj_desc_feature_name
{
    const char*        name;   // "pl", "3", "acc"
    dj_desc_features   mask;   // its dimension's bits
    dj_desc_features value;    // its value in them
};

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

// D_DESC_SAID, D_DESC_AGREE
//   macros: every field at once. SAID is each field's high bit, set where
// the field is not 0 (adding lo to a field's low bits carries into its high
// bit when any is set, and never past it); two words AGREE when no field
// both say differs.
#define D_DESC_SAID(_v, _lo, _hi)                                           \
    ((((((_v) & (_lo)) + (_lo)) | (_v)) & (_hi)))

#define D_DESC_AGREE(_a, _b, _fields, _lo, _hi)                               \
    ( ( D_DESC_SAID(((_a) ^ (_b)) & (_fields), _lo, _hi) &                    \
        D_DESC_SAID((_a) & (_fields), _lo, _hi) &                             \
        D_DESC_SAID((_b) & (_fields), _lo, _hi) ) == 0u )

// 1.4
// D_DESC_FLAG_*
//   constants: an entry's flags. The .lex names are in the comments.
#define D_DESC_FLAG_AN            0x0001u  // an: "an hour"
#define D_DESC_FLAG_A             0x0002u  // a: "a one-off", "a unicorn"
#define D_DESC_FLAG_INVARIANT     0x0004u  // invariant: "sheep"
#define D_DESC_FLAG_PLURAL_ONLY   0x0008u  // plural-only: "scissors"
#define D_DESC_FLAG_MASS          0x0010u  // mass: "water"
#define D_DESC_FLAG_THE           0x0020u  // the: a name said with "the"
#define D_DESC_FLAG_DOUBLE        0x0040u  // double: "stop", "stopped"
#define D_DESC_FLAG_FUNCTION      0x0080u  // function: never a new word
#define D_DESC_FLAG_SPELLED       0x0100u  // spelled: said letter by letter
#define D_DESC_FLAG_ASPIRATE      0x0200u  // aspirate: a word before which
                                           // nothing elides ("le haricot")

// 1.5
// dj_desc_entry
//   struct: a word. Its texts are the lexicon's own copies once added.
struct dj_desc_entry
{
    const char*        lemma;                  // as a dictionary lists it
    const char*        forms[D_DESC_FORMS];    // forms the rule does not give;
                                               // NULL where it does
    const char*        sense;                  // what it names, or NULL
    const char*        domain;                 // "core", "math.solids"; NULL
                                               // core
    const char*        gloss;                  // what it means, in words, or
                                               // NULL
    uint16_t           category;               // D_DESC_CATEGORY_*
    uint16_t           flags;                  // D_DESC_FLAG_*
    uint32_t           rank;                   // how common: 1 the commonest; 0
                                               // not ranked
    dj_desc_features features;                 // its own D_DESC_FEATURE_*: a
                                               // noun's gender, a pronoun's
                                               // person and number; in .lex, by
                                               // name
    uint8_t            inflection;             // its class, the pack's: a Latin
                                               // noun's declension (class=2)
    uint8_t            reserved[3];
};

// 1.6
// dj_desc_analysis
//   struct: one way a text is a word: the entry and which of its forms.
struct dj_desc_analysis
{
    const struct dj_desc_entry*   entry;
    uint16_t                      form;   // D_DESC_WORD_FORM_*
    uint16_t                      words;  // the words the text spans
};


//==============================================================================
// 2.  LEXICONS
//==============================================================================

struct dj_desc_language;
struct dj_desc_lexicon;

// 2.1
// D_DESC_POLICY_*
//   constants: what an add or a merge does with an entry whose lemma and
// category a lexicon already has.
#define D_DESC_POLICY_KEEP       0u  // the one there stays
#define D_DESC_POLICY_REPLACE    1u  // the new one replaces it
#define D_DESC_POLICY_REFUSE     2u  // refused, and counted

// 2.2    Making and freeing
//------------------------------------------------------------------------------
struct dj_desc_lexicon* d_desc_lexicon_new(
    const struct dj_desc_language*   _language,
    const char*                      _name
);
void d_desc_lexicon_free(struct dj_desc_lexicon* _lexicon);

// 2.3    Adding
//------------------------------------------------------------------------------
// d_desc_lexicon_add
//   function: adds a copy of an entry. Returns 0 when added, 1 when kept or
// refused by the policy, and -1 for a bad entry or no memory.
int d_desc_lexicon_add(struct dj_desc_lexicon*         _lexicon,
                       const struct dj_desc_entry*     _entry,
                       unsigned                        _policy);

// d_desc_lexicon_load
//   function: adds a .lex text's entries, replacing what they name. Returns
// 0, or the first bad line's number, with what is wrong in _why (which may
// be NULL) when _why_capacity is not 0.
int d_desc_lexicon_load(struct dj_desc_lexicon*     _lexicon,
                        const char*                 _text,
                        size_t                      _size,
                        char*                       _why,
                        size_t                      _why_capacity);

// d_desc_lexicon_load_lines
//   function: d_desc_lexicon_load of lines (NULL-ended), each a line of the
// text: a lexicon compiled in, as gen_desc.py writes one, since C99
// promises no string literal longer than 4,095 characters. Returns as
// d_desc_lexicon_load does, or -1 for no memory.
int d_desc_lexicon_load_lines(struct dj_desc_lexicon*     _lexicon,
                              const char* const*          _lines,
                              char*                       _why,
                              size_t                      _why_capacity);

// 2.4    Merging and splitting
//------------------------------------------------------------------------------
// d_desc_lexicon_merge
//   function: adds every entry of _from to _into under the policy. Returns
// the number of entries the policy kept out, or -1 for no memory.
int d_desc_lexicon_merge(struct dj_desc_lexicon*           _into,
                         const struct dj_desc_lexicon*     _from,
                         unsigned                          _policy);

// d_desc_lexicon_split
//   function: adds to _into every entry of _from whose domain is _domain or
// within it ("math" holds "math.solids"); NULL for _domain takes the core's
// entries alone. Returns the number added, or -1.
int d_desc_lexicon_split(struct dj_desc_lexicon*           _into,
                         const struct dj_desc_lexicon*     _from,
                         const char*                       _domain);

// 2.5    Reading
//------------------------------------------------------------------------------
size_t      d_desc_lexicon_count(const struct dj_desc_lexicon* _lexicon);
const char* d_desc_lexicon_name(const struct dj_desc_lexicon* _lexicon);
const struct dj_desc_entry* d_desc_lexicon_entry(
    const struct dj_desc_lexicon*   _lexicon,
    size_t                          _index
);

// d_desc_lexicon_find
//   function: the entry with this lemma and category (0: any), or NULL.
const struct dj_desc_entry* d_desc_lexicon_find(
    const struct dj_desc_lexicon*   _lexicon,
    const char*                     _lemma,
    unsigned                        _category
);

// d_desc_lexicon_analyse
//   function: every way the text, of one or more words, is a form of an
// entry, up to _capacity; returns how many there are. Case is ignored.
size_t d_desc_lexicon_analyse(const struct dj_desc_lexicon*     _lexicon,
                              const char*                       _text,
                              size_t                            _size,
                              struct dj_desc_analysis*          _out,
                              size_t                            _capacity);

// d_desc_lexicon_form
//   function: writes an entry's form, by its language's rules where the
// entry lists none; returns its length (as d_desc_term_write does).
size_t d_desc_lexicon_form(const struct dj_desc_lexicon*     _lexicon,
                           const struct dj_desc_entry*       _entry,
                           unsigned                          _form,
                           char*                             _out,
                           size_t                            _capacity);

// 2.6    Live words
//------------------------------------------------------------------------------
// fn_desc_source_entry, dj_desc_source
//   function type and struct: words a lexicon reads from something else, as
// it stands when asked: a module's live vocabulary (a stack's name, a
// folder's files, a program's variables). entry gives the source's entries
// by index, NULL past the last; an entry is the source's to keep, and lasts
// until the source next changes. The lexicon makes their forms by its
// language's rules, as it does its own entries'.
typedef const struct dj_desc_entry* (*fn_desc_source_entry)(
    void*  _context,
    size_t _index
);

struct dj_desc_source
{
    void*                  context;
    fn_desc_source_entry   entry;
};

// d_desc_lexicon_source
//   function: has a lexicon read through a source after its own entries, in
// every way it is read (analysed, found, counted, listed, suggested from);
// NULL for none. The source must outlive the lexicon's use of it.
void d_desc_lexicon_source(struct dj_desc_lexicon*          _lexicon,
                           const struct dj_desc_source*     _source);

// 2.7    Writing
//------------------------------------------------------------------------------
// d_desc_lexicon_write
//   function: the lexicon's own entries (not a source's) as a .lex text,
// its lines sorted, so equal lexicons write equal texts. Returns the
// whole's length.
size_t d_desc_lexicon_write(const struct dj_desc_lexicon*     _lexicon,
                            char*                             _out,
                            size_t                            _capacity);

// d_desc_lexicon_hash
//   function: FNV-1a 64 of the text d_desc_lexicon_write gives.
uint64_t d_desc_lexicon_hash(const struct dj_desc_lexicon* _lexicon);


//==============================================================================
// 3.  FEATURES
//==============================================================================

// 3.1
// d_desc_features_agree, d_desc_features_merge
//   functions: 1 when every dimension both sets say is the same (a
// masculine singular agrees with a singular, not with a plural), in the
// language's layout, all its fields at once; and a set with _a's dimensions,
// and _b's where _a says nothing. Bits outside the language's fields are
// neither compared nor kept.
int      d_desc_features_agree(const struct dj_desc_language*     _language,
                               dj_desc_features                   _a,
                               dj_desc_features                   _b);
dj_desc_features
d_desc_features_merge(const struct dj_desc_language*     _language,
                      dj_desc_features                   _a,
                      dj_desc_features                   _b);

// 3.2
// d_desc_features_read, d_desc_features_write
//   functions: the features of names joined by '.' ("acc.pl"), the
// language's own (English's: sg, pl, 1, 2, 3, pres, past, part, ger), into
// _out, returning 0, or -1 at a name that is none of them; and the names of
// a set's features, as d_desc_term_write returns.
int    d_desc_features_read(const struct dj_desc_language*     _language,
                            const char*                        _names,
                            size_t                             _size,
                            dj_desc_features*                  _out);
size_t d_desc_features_write(const struct dj_desc_language*     _language,
                             dj_desc_features                   _features,
                             char*                              _out,
                             size_t                             _capacity);

// 3.3
// d_desc_dimension
//   function: a dimension's bits in the language's words, by its
// D_DESC_DIMENSION_* number; 0 where the language has none.
dj_desc_features
d_desc_dimension(const struct dj_desc_language*     _language,
                 unsigned                           _dimension);


D_EXTERN_C_END


#endif  // DJINTERP_C_DESC_LEXICON_H
