/*******************************************************************************
* djinterp [desc]                                           desc_session_tests.c
*
*   desc's engine, tested: tokens, text that is not UTF-8, capitals past
* ASCII, messages cut between characters, numbers in digits read and written
* exactly, lexicons (forms, analyses, merging and splitting by hash), English
* (plurals, verb forms, articles, numbers in words against djinterp's own
* writer), the grammar (loaded, and refused when bad), lines the readers
* refuse rather than misread, reading, and ties: readings of one penalty
* parted by a session's rules (DS5 A), each rule on a tie made for it.
*
*
* requires:  C17
* path:      /tests/djinterp/c/desc/desc_session_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "./desc_session_tests.h"  // corresponding header
// std
#include <stddef.h>  // NULL, size_t
#include <stdlib.h>  // free
#include <string.h>  // memcmp, memcpy, memset, strcmp, strlen, strstr
// djinterp
#include "../../../../inc/djinterp/c/desc/desc_session.h"          // the engine
#include "../../../../inc/djinterp/c/desc/desc_en.h"               // English
#include "../../../../inc/djinterp/c/desc/desc_fr.h"               // French
#include "../../../../inc/djinterp/c/string_fn.h"  // d_strcat_s, d_strcpy_s
#include "../../../../inc/djinterp/c/text/numeric/number_to_string_en.h"  // nts_*
#include "../../../../inc/djinterp/modules/parse/c/source/source_reader.h"  // decoding
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t, uint8_t,
                                                       // uint32_t


//==============================================================================
// 1.  HELPERS
//==============================================================================

/**
 * @brief A sentence's first reading: its meaning as its s-expression.
 *
 * @param[in,out] _session   the session that reads it.
 * @param[in]     _sentence  the sentence.
 * @return the meaning, in a static buffer the next call writes over; "" when
 *         nothing reads.
 */
static const char*
d_internal_tests_desc_meaning(
    struct dj_desc* _session,
    const char*     _sentence
)
{
    static char             text[1024] = { 0 };
    struct dj_desc_report   report = { 0 };

    text[0] = '\0';

    // a reading: its meaning, written
    if ( (d_desc_read(_session,
                      _sentence,
                      strlen(_sentence),
                      &report) ==
          D_DESC_OK) &&
         (report.count != 0u) )
    {
        (void)d_desc_term_write(_session,
                                report.readings[0].meaning,
                                text,
                                sizeof(text));
    }

    return text;
}

static const char* const dj_internal_tests_desc_stack_words =
    "noun stack\nnoun number\nnoun top\nverb push\nverb pop\nverb hold "
    "past=held\nadj empty\n";


//==============================================================================
// 2.  TEXT AND NUMBERS
//==============================================================================

// dj_tests_desc_no_term
//   struct: a text that is no term, with its size, since one holds a zero byte.
struct dj_tests_desc_no_term
{
    const char*   text;  // the text
    size_t        size;  // its size in bytes
};

// texts desc_term.abnf does not have: a control character in a symbol and in
// a text, and slots past the last, one of which is 1 past 32 bits
static const struct dj_tests_desc_no_term dj_internal_tests_desc_no_terms[] =
{
    { "(push\0ed 5)",  11u },
    { "(push\x01 5)",   9u },
    { "\x7F",           1u },
    { "(say \"a\0b\")", 11u },
    { "$0",              2u },
    { "$4294967297",    11u },
    { "$4294967297...", 14u }
};

/*
d_tests_desc_terms
  Terms read from texts.
  Tests the following:
  - a term's white space and escapes, read and written back
  - a text with a control character, or a slot past the last, is no term
*/
static void
d_tests_desc_terms(
    struct dj_test_suite* _suite
)
{
    static const char spaced[] = "(say\t\"a \\\"b\\\"\tc\"\r\n $1...)\n";
    struct dj_desc*   session  = d_desc_new(&dj_desc_en);
    char              text[64] = { 0 };

    (void)d_test_suite_test(_suite,
                            "a term's white space and escapes, read and "
                            "written back");
    D_TEST_CHECK(_suite,
                 session != NULL);
    (void)d_desc_term_write(session,
                            d_desc_term_read(session,
                                             spaced,
                                             sizeof(spaced) - 1u),
                            text,
                            sizeof(text));
    D_TEST_CHECK_TEXT(_suite,
                      "the term",
                      d_test_text_cstr(text),
                      d_test_text_cstr("(say \"a \\\"b\\\"\tc\" $1...)"));

    (void)d_test_suite_test(_suite,
                            "a text with a control character, or a slot "
                            "past the last, is no term");

    // each text that is none
    for (size_t i = 0;
         i < sizeof(dj_internal_tests_desc_no_terms) /
             sizeof(dj_internal_tests_desc_no_terms[0]);
         ++i)
    {
        D_TEST_CHECK(_suite,
                     d_desc_term_read(session,
                                      dj_internal_tests_desc_no_terms[i].text,
                                      dj_internal_tests_desc_no_terms[i].size)
                     == NULL);
    }

    d_desc_free(session);

    return;
}

/*
d_tests_desc_numbers
  Numbers: exact, in words and in digits.
  Tests the following:
  - an exact number, read and written back
  - numbers in words agree with d_nts_cardinal_i64, -1,000 to 100,000, all flags
  - numbers in words and digits as written
*/
static void
d_tests_desc_numbers(
    struct dj_test_suite* _suite
)
{
    const struct dj_desc_term*   term = NULL;
    struct dj_desc_number        value = { 0 };
    char                         text[256] = { 0 };
    char                         nts[256] = { 0 };
    int                     same = 1;

    (void)d_test_suite_test(_suite,
                            "an exact number, read and written back");

    struct dj_desc* session = d_desc_new(&dj_desc_en);
    D_TEST_CHECK(_suite,
                 session != NULL);

    // a session: the number read back
    if (session != NULL)
    {
        term = d_desc_term_read(session,
                                "(22.692 -3 0.1 2.50)",
                                20);
        (void)d_desc_term_write(session,
                                term,
                                text,
                                sizeof(text));
        D_TEST_CHECK_TEXT(_suite,
                          "exact",
                          d_test_text_cstr(text),
                          d_test_text_cstr("(22.692 -3 0.1 2.50)"));
        D_TEST_CHECK(_suite,
                     ( (term != NULL)                            &&
                       (term->count == 4u)                       &&
                       (term->items[0]->number.digits == 22692)  &&
                       (term->items[0]->number.exponent == -3) ));
        d_desc_free(session);
    }

    (void)d_test_suite_test(_suite,
                            "numbers in words agree with "
                            "d_nts_cardinal_i64, -1,000 to 100,000, all flags");

    // each set of flags
    for (unsigned flags = 0; flags < 8u; ++flags)
    {
        // each number, while all agree
        for (int64_t i = -1000;
             (i <= 100000) &&
             same;
             ++i)
        {
            (void)d_desc_en_cardinal(i,
                                     flags,
                                     text,
                                     sizeof(text));
            (void)d_nts_cardinal_i64(nts,
                                     sizeof(nts),
                                     i,
                                     flags);
            same = (strcmp(text,
                           nts) == 0);
        }
    }

    D_TEST_CHECK(_suite,
                 same);

    (void)d_test_suite_test(_suite,
                            "numbers in words and digits as written");

    (void)d_desc_en_ordinal(21,
                            D_DESC_EN_HYPHENS,
                            text,
                            sizeof(text));
    D_TEST_CHECK_TEXT(_suite,
                      "21st",
                      d_test_text_cstr(text),
                      d_test_text_cstr("twenty-first"));
    value.digits   = 22692;
    value.exponent = -3;
    value.ordinal  = 0;
    value.form     = 0;
    (void)dj_desc_en.number_write(&dj_desc_en,
                                  &value,
                                  D_DESC_EN_HYPHENS,
                                  0u,
                                  text,
                                  sizeof(text));
    D_TEST_CHECK_TEXT(_suite,
                      "22.692",
                      d_test_text_cstr(text),
                      d_test_text_cstr("twenty-two point six nine two"));

    return;
}

/*
d_tests_desc_articles
  The indefinite article, by sound.
  Tests the following:
  - a or an, by how the next word is said
*/
static void
d_tests_desc_articles(
    struct dj_test_suite* _suite
)
{
    static const char* const an[] =
    {
        "hour", "honest", "unusual", "umbrella", "SQLite", "SQL", "X-ray",
        "8-slot", "11", "18th", "80", "800", "error", NULL
    };
    static const char* const a[] =
    {
        "unicorn", "university", "one", "European", "user", "utility",
        "uranium", "UTF-8", "1", "keeper", "rhombicosidodecahedron", NULL
    };
    size_t i = 0u;
    int    all = 1;

    (void)d_test_suite_test(_suite,
                            "a or an, by how the next word is said");

    // each word said with a vowel first: an
    for (i = 0; an[i] != NULL; ++i)
    {
        all = ( (all) &&
                (strcmp(d_desc_en_article(an[i],
                                          strlen(an[i]),
                                          0),
                        "an") == 0) );
    }

    // each word said with a consonant first: a
    for (i = 0; a[i] != NULL; ++i)
    {
        all = ( (all) &&
                (strcmp(d_desc_en_article(a[i],
                                          strlen(a[i]),
                                          0),
                        "a") == 0) );
    }

    D_TEST_CHECK(_suite,
                 all);
    D_TEST_CHECK(_suite,
                 strcmp(d_desc_en_article("one",
                                          3,
                                          D_DESC_FLAG_AN),
                        "an") == 0);

    return;
}

/**
 * @brief Whether a text is UTF-8 throughout, by djinterp's own reading of it.
 *
 * @param[in] _text  the text, NUL-ended.
 * @return 1 when every character in it decodes; else 0.
 */
static int
d_internal_tests_desc_utf8(
    const char* _text
)
{
    size_t   size = strlen(_text);
    size_t   at   = 0;
    size_t   n = 0u;
    uint32_t code = 0u;

    // each character of the text
    for (; at < size; at += n)
    {
        n = d_source_utf8_decode(_text + at,
                                 size - at,
                                 &code);

        // a byte that is no UTF-8
        if (n == 0u)
        {
            return 0;
        }
    }

    return 1;
}

// sentences with a byte that is not UTF-8 in them: each such byte a mark of
// its own, where reading stops, quoted as U+FFFD
static const char* const dj_internal_tests_desc_not_utf8[] =
{
    "pop 2 \x80",                 // a stray continuation byte
    "pop \xC0\xAF 2",             // an overlong '/'
    "pop 2 \xED\xA0\x80",         // a surrogate, U+D800
    "pop \xE2\x80 2",             // a sequence cut short
    "pop \xF4\x90\x80\x80 2",     // past U+10FFFF
    NULL
};

/*
d_tests_desc_characters
  Text that is not ASCII, or not UTF-8.
  Tests the following:
  - a byte that is not UTF-8 is a mark of its own, quoted as U+FFFD
  - capitals past ASCII are read as their small letters
  - a message cut short is cut between characters
*/
static void
d_tests_desc_characters(
    struct dj_test_suite* _suite
)
{
    // a word whose first letter is the ligature oe
    static const char     oeuvre[] = "noun \xC5\x93uvre\n";
    struct dj_desc_report report = { 0 };
    char                  upper[64] = { 0 };
    char                  message[64] = { 0 };
    size_t                i = 0u;
    int                   all = 1;

    struct dj_desc* session = d_desc_new(&dj_desc_en);
    D_TEST_CHECK(_suite,
                 session != NULL);

    // no session: nothing to check
    if (session == NULL)
    {
        return;
    }

    (void)d_test_suite_test(_suite,
                            "a byte that is not UTF-8 is a mark of "
                            "its own, quoted as U+FFFD");

    // each text that is no UTF-8
    for (i = 0; dj_internal_tests_desc_not_utf8[i] != NULL; ++i)
    {
        all = ( (all)                                        &&
                (d_desc_read(session,
                             dj_internal_tests_desc_not_utf8[i],
                             strlen(dj_internal_tests_desc_not_utf8[i]),
                             &report) == D_DESC_NO_READING)  &&
                (strstr(report.message,
                        "\xEF\xBF\xBD") != NULL)             &&
                (d_internal_tests_desc_utf8(report.message)) );
    }

    D_TEST_CHECK(_suite,
                 all);

    (void)d_test_suite_test(_suite,
                            "capitals past ASCII are read as their "
                            "small letters");

    D_TEST_CHECK(_suite,
                 d_desc_lexicon_load(d_desc_words(session),
                                     oeuvre,
                                     sizeof(oeuvre) - 1u,
                                     NULL,
                                     0u) == 0);
    memcpy(upper,
           "\xC5\x92UVRE",
           7u);  // capital OE, then UVRE
    D_TEST_CHECK(_suite,
                 d_desc_known(session,
                              upper,
                              6u) == 1);
    memcpy(upper,
           "\xC3\x97uvre",
           7u);  // the sign x is not a letter's case
    D_TEST_CHECK(_suite,
                 d_desc_known(session,
                              upper,
                              6u) == 0);

    (void)d_test_suite_test(_suite,
                            "a message cut short is cut between "
                            "characters");

    // room for "I don't know the word 'caf" and one byte of the e acute
    d_desc_message_fill(session,
                        D_DESC_MESSAGE_UNKNOWN_WORD,
                        "caf\xC3\xA9",
                        5u,
                        message,
                        28u);
    D_TEST_CHECK_TEXT(_suite,
                      "cut",
                      d_test_text_cstr(message),
                      d_test_text_cstr("I don't know the word 'caf"));
    d_desc_message_fill(session,
                        D_DESC_MESSAGE_UNKNOWN_WORD,
                        "caf\x80",
                        4u,
                        message,
                        sizeof(message));
    D_TEST_CHECK_TEXT(_suite,
                      "not UTF-8",
                      d_test_text_cstr(message),
                      d_test_text_cstr("I don't know the word "
                                       "'caf\xEF\xBF\xBD'."));

    d_desc_free(session);

    return;
}


//==============================================================================
// 3.  LEXICONS
//==============================================================================

/*
d_tests_desc_lexicons
  A lexicon's forms, and lexicons merged and split.
  Tests the following:
  - every form indexed, by rule or listed
  - merged, then split back, by hash
*/
static void
d_tests_desc_lexicons(
    struct dj_test_suite* _suite
)
{
    static const char* const solids_text =
        "@domain math.solids\n"
        "noun rhombicosidodecahedron plural=rhombicosidodecahedra\n"
        "noun polyhedron plural=polyhedra\nadj spherical\n"
        "@domain math\nnoun vertex plural=vertices\n";
    static const char* const core_text =
        "noun box\nnoun party\nnoun leaf\nnoun sheep invariant\n"
        "noun \"goal box\"\nverb stop\nverb go s=goes past=went "
        "participle=gone\n";
    struct dj_desc_analysis found[4] = { 0 };
    char                      form[64] = { 0 };

    struct dj_desc_lexicon* core   = d_desc_lexicon_new(&dj_desc_en,
                                                        "core");
    struct dj_desc_lexicon* solids = d_desc_lexicon_new(&dj_desc_en,
                                                        "math.solids");
    struct dj_desc_lexicon* both   = d_desc_lexicon_new(&dj_desc_en,
                                                        "both");
    struct dj_desc_lexicon* back   = d_desc_lexicon_new(&dj_desc_en,
                                                        "back");

    (void)d_test_suite_test(_suite,
                            "every form indexed, by rule or listed");

    D_TEST_CHECK(_suite,
                 d_desc_lexicon_load(core,
                                     core_text,
                                     strlen(core_text),
                                     NULL,
                                     0) == 0);
    D_TEST_CHECK(_suite,
                 d_desc_lexicon_analyse(core,
                                        "parties",
                                        7,
                                        found,
                                        4) == 1u);
    D_TEST_CHECK(_suite,
                 d_desc_lexicon_analyse(core,
                                        "Goal Boxes",
                                        10,
                                        found,
                                        4) == 1u);
    D_TEST_CHECK(_suite,
                 found[0].form == D_DESC_WORD_FORM_PLURAL);
    D_TEST_CHECK(_suite,
                 d_desc_lexicon_analyse(core,
                                        "went",
                                        4,
                                        found,
                                        4) == 1u);
    D_TEST_CHECK(_suite,
                 d_desc_lexicon_analyse(core,
                                        "sheep",
                                        5,
                                        found,
                                        4) == 2u);
    const struct dj_desc_entry* entry =
        d_desc_lexicon_find(core,
                            "stop",
                            D_DESC_CATEGORY_VERB);
    (void)d_desc_lexicon_form(core,
                              entry,
                              D_DESC_WORD_FORM_ING,
                              form,
                              sizeof(form));
    D_TEST_CHECK_TEXT(_suite,
                      "stopping",
                      d_test_text_cstr(form),
                      d_test_text_cstr("stopping"));
    entry = d_desc_lexicon_find(core,
                                "leaf",
                                D_DESC_CATEGORY_NOUN);
    (void)d_desc_lexicon_form(core,
                              entry,
                              D_DESC_WORD_FORM_PLURAL,
                              form,
                              sizeof(form));
    D_TEST_CHECK_TEXT(_suite,
                      "leaves",
                      d_test_text_cstr(form),
                      d_test_text_cstr("leaves"));

    (void)d_test_suite_test(_suite,
                            "merged, then split back, by hash");

    D_TEST_CHECK(_suite,
                 d_desc_lexicon_load(solids,
                                     solids_text,
                                     strlen(solids_text),
                                     NULL,
                                     0) == 0);
    D_TEST_CHECK(_suite,
                 d_desc_lexicon_analyse(core,
                                        "rhombicosidodecahedra",
                                        21,
                                        found,
                                        4) == 0u);
    D_TEST_CHECK(_suite,
                 d_desc_lexicon_merge(both,
                                      solids,
                                      D_DESC_POLICY_KEEP) == 0);
    D_TEST_CHECK(_suite,
                 d_desc_lexicon_merge(both,
                                      core,
                                      D_DESC_POLICY_KEEP) == 0);
    D_TEST_CHECK(_suite,
                 d_desc_lexicon_split(back,
                                      both,
                                      "math") == 4);
    D_TEST_CHECK(_suite,
                 d_desc_lexicon_hash(back) ==
                 d_desc_lexicon_hash(solids));

    d_desc_lexicon_free(core);
    d_desc_lexicon_free(solids);
    d_desc_lexicon_free(both);
    d_desc_lexicon_free(back);

    return;
}

/*
d_tests_desc_root
  desc's root in C (desc_object.h, T1, DS50 C).
  Tests the following:
  - each class's base, to the root's
  - each object desc makes, its class and its casts
  - a receiver and a source a program makes; one left zero has no class
*/
static
void
d_tests_desc_root(
    struct dj_test_suite* _suite
)
{
    struct dj_desc* const          session  = d_desc_new(&dj_desc_en);
    struct dj_desc_lexicon* const  words    = d_desc_lexicon_new(&dj_desc_en,
                                                                 "words");
    const struct dj_desc_receiver  receiver = D_DESC_RECEIVER_INIT("root",
                                                                   NULL,
                                                                   NULL,
                                                                   NULL);
    const struct dj_desc_source    source   = D_DESC_SOURCE_INIT(NULL,
                                                                 NULL);
    const struct dj_desc_receiver  zero     = { 0 };

    (void)d_test_suite_test(_suite,
                            "each class's base, to the root's");
    D_TEST_CHECK(_suite,
                 ( (d_desc_meta_inherits(&dj_desc_en_meta,
                                         &dj_desc_language_meta) == 1)  &&
                   (d_desc_meta_inherits(&dj_desc_en_meta,
                                         &dj_desc_object_meta) == 1)    &&
                   (d_desc_meta_inherits(&dj_desc_language_meta,
                                         &dj_desc_en_meta) == 0)        &&
                   (d_desc_meta_inherits(&dj_desc_session_meta,
                                         &dj_desc_lexicon_meta) == 0)   &&
                   (d_desc_meta_inherits(NULL,
                                         &dj_desc_object_meta) == 0)    &&
                   (dj_desc_object_meta.base == NULL) ));

    (void)d_test_suite_test(_suite,
                            "each object desc makes: its class, and cast");
    D_TEST_CHECK(_suite,
                 ( (session != NULL)                 &&
                   (words != NULL)                   &&
                   (strcmp(d_desc_object_name(D_DESC_ROOT(session)),
                           "dj_desc") == 0)          &&
                   (strcmp(d_desc_object_name(D_DESC_ROOT(words)),
                           "dj_desc_lexicon") == 0)  &&
                   (strcmp(d_desc_object_name(D_DESC_ROOT(&dj_desc_en)),
                           "dj_desc_en") == 0) ));
    D_TEST_CHECK(_suite,
                 ( (d_desc_object_is(D_DESC_ROOT(&dj_desc_en),
                                     &dj_desc_language_meta))           &&
                   (d_desc_object_is(D_DESC_ROOT(session),
                                     &dj_desc_object_meta))             &&
                   (!d_desc_object_is(D_DESC_ROOT(session),
                                      &dj_desc_language_meta))          &&
                   (d_desc_object_cast(D_DESC_ROOT(session),
                                       &dj_desc_session_meta) ==
                    (void*)session)                                     &&
                   (d_desc_object_cast(D_DESC_ROOT(words),
                                       &dj_desc_session_meta) == NULL)  &&
                   (d_desc_object_cast(NULL,
                                       &dj_desc_object_meta) == NULL) ));

    (void)d_test_suite_test(_suite,
                            "a receiver and a source a program makes");
    D_TEST_CHECK(_suite,
                 ( (d_desc_object_is(D_DESC_ROOT(&receiver),
                                     &dj_desc_receiver_meta))        &&
                   (d_desc_object_is(D_DESC_ROOT(&source),
                                     &dj_desc_source_meta))          &&
                   (d_desc_object_meta(D_DESC_ROOT(&zero)) == NULL)  &&
                   (strcmp(d_desc_object_name(D_DESC_ROOT(&zero)),
                           "") == 0)                                 &&
                   (!d_desc_object_is(D_DESC_ROOT(&zero),
                                      &dj_desc_object_meta)) ));

    d_desc_lexicon_free(words);
    d_desc_free(session);

    return;
}

/*
d_tests_desc_british
  British English, English's variant (L34 B).
  Tests the following:
  - its tag, name and class, based on English's; English's grammar
  - each reads the other's spelling, meaning alike
  - each writes its own spelling
  (the stack, spoken to in British English, is desc_session_tests_min_stack's)
*/
static void
d_tests_desc_british(
    struct dj_test_suite* _suite
)
{
    static const char* const both[] =
    {
        "the box is in the centre",  "the box is in the center",
        "the colour is red",         "the color is red",
        "initialise the stack",      "initialize the stack",
        "the server cancelled it",   "the server canceled it",
        NULL
    };
    struct dj_desc* const        gb   = d_desc_new(&dj_desc_en_gb);
    struct dj_desc* const        us   = d_desc_new(&dj_desc_en);
    struct dj_desc_report        report = { 0 };
    char                         meant[1024] = { 0 };
    char                         said[256] = { 0 };
    int                          alike = 1;
    int                          own   = 1;

    (void)d_test_suite_test(_suite,
                            "its tag, name and class, based on English's; "
                            "English's grammar");
    D_TEST_CHECK(_suite,
                 ( (gb != NULL)                                   &&
                   (us != NULL)                                   &&
                   (strcmp(dj_desc_en_gb.tag,
                           "en-GB") == 0)                         &&
                   (strcmp(dj_desc_en_gb.name,
                           "British English") == 0)               &&
                   (d_desc_meta_inherits(&dj_desc_en_gb_meta,
                                         &dj_desc_en_meta) == 1)  &&
                   (dj_desc_en_gb.grammar == dj_desc_en.grammar)  &&
                   ((dj_desc_en_gb.number_flags & D_DESC_EN_AND) != 0u) ));

    (void)d_test_suite_test(_suite,
                            "each reads the other's spelling, meaning alike");

    // each pair: both sessions read both alike
    for (size_t i = 0;
         ( (gb != NULL)  &&
           (us != NULL)  &&
           (both[i] != NULL) );
         i += 2u)
    {
        (void)snprintf(meant,
                       sizeof(meant),
                       "%s",
                       d_internal_tests_desc_meaning(gb,
                                                     both[i]));
        alike = alike                                                       &&
                (meant[0] != '\0')                                          &&
                (strcmp(meant,
                        d_internal_tests_desc_meaning(gb,
                                                      both[i + 1u])) == 0)  &&
                (strcmp(meant,
                        d_internal_tests_desc_meaning(us,
                                                      both[i])) == 0)       &&
                (strcmp(meant,
                        d_internal_tests_desc_meaning(us,
                                                      both[i + 1u])) == 0);
    }

    D_TEST_CHECK(_suite,
                 alike);

    (void)d_test_suite_test(_suite,
                            "each writes its own spelling");

    // each pair: the British session writes the first, English the second
    for (size_t i = 0;
         ( (gb != NULL)  &&
           (us != NULL)  &&
           (both[i] != NULL) );
         i += 2u)
    {
        for (int k = 0; k < 2; ++k)
        {
            struct dj_desc* const session = (k == 0) ? gb : us;
            const char* const     want    = both[i + (size_t)k];

            own = own                                  &&
                  (d_desc_read(session,
                               want,
                               strlen(want),
                               &report) == D_DESC_OK)  &&
                  (report.count != 0u)                 &&
                  (d_desc_say(session,
                              report.readings[0].meaning,
                              NULL,
                              said,
                              sizeof(said)) > 0u)      &&
                  (strncmp(said + 1,
                           want + 1,
                           strlen(want) - 1u) == 0);
        }
    }

    D_TEST_CHECK(_suite,
                 own);

    d_desc_free(us);
    d_desc_free(gb);

    return;
}

/*
d_tests_desc_british_ize
  British English written with Oxford's -ize where a style asks for it
  (DS115 C).
  Tests the following:
  - a style's spelling is the knob's, its own by default
  - asked for -ize, British English writes "initialize", its other words as
    its own; English writes as it does
  - either way, each reads both
*/
static void
d_tests_desc_british_ize(
    struct dj_test_suite* _suite
)
{
    static const char* const said_so[] =
    {
        // read, by British English with -ize, then by English, written so
        "initialise the stack",   "Initialize the stack.",
                                  "Initialize the stack.",
        "initialize the stack",   "Initialize the stack.",
                                  "Initialize the stack.",
        "the colour is red",      "The colour is red.",
                                  "The color is red.",
        NULL
    };
    struct dj_desc* const        gb    = d_desc_new(&dj_desc_en_gb);
    struct dj_desc* const        us    = d_desc_new(&dj_desc_en);
    struct dj_desc_style         style;
    struct dj_desc_report        report = { 0 };
    char                         said[256] = { 0 };
    int                          own   = 1;

    d_desc_style_init(&style);

    (void)d_test_suite_test(_suite,
                            "a style's spelling is the knob's, its own by "
                            "default");
    D_TEST_CHECK(_suite,
                 ( (style.spelling == (uint8_t)D_CFG_DESC_STYLE_SPELLING)  &&
                   (D_DESC_SPELLING_OWN == 0u)                             &&
                   (dj_desc_en.orthography.ize == NULL)                    &&
                   (dj_desc_en_gb.orthography.ize != NULL) ));

    style.spelling = (uint8_t)D_DESC_SPELLING_IZE;
    (void)d_test_suite_test(_suite,
                            "asked for -ize, British English writes "
                            "\"initialize\", its other words as its own; "
                            "English writes as it does");

    // each sentence: read by each, written with -ize
    for (size_t i = 0;
         ( (gb != NULL)  &&
           (us != NULL)  &&
           (said_so[i] != NULL) );
         i += 3u)
    {
        for (int k = 0; k < 2; ++k)
        {
            struct dj_desc* const session = (k == 0) ? gb : us;
            const char* const     want    = said_so[i + 1u + (size_t)k];

            own = own                                  &&
                  (d_desc_read(session,
                               said_so[i],
                               strlen(said_so[i]),
                               &report) == D_DESC_OK)  &&
                  (report.count != 0u)                 &&
                  (d_desc_say(session,
                              report.readings[0].meaning,
                              &style,
                              said,
                              sizeof(said)) > 0u)      &&
                  (strcmp(said,
                          want) == 0);
        }
    }

    D_TEST_CHECK(_suite,
                 own);

    d_desc_free(us);
    d_desc_free(gb);

    return;
}

/*
d_tests_desc_french
  French, desc's second language (DS120).
  Tests the following:
  - its tag and name; a session; its grammar loads
  - numbers in words, cardinal and ordinal, either gender, read back alike
  - a French sentence and its English means the same
  - it writes as French does: elided and joined words, a narrow no-break
    space before a question's mark, its forms in each tense and mood, a
    participle agreeing with its subject
*/
static void
d_tests_desc_french(
    struct dj_test_suite* _suite
)
{
    static const struct
    {
        long long   value;
        int         feminine;
        const char* cardinal;
        const char* ordinal;
    }
    numbers[] =
    {
        { 0,       0, "zéro",                 "zéroième" },
        { 1,       1, "une",                  "première" },
        { 17,      0, "dix-sept",             "dix-septième" },
        { 21,      1, "vingt et une",         "vingt et unième" },
        { 71,      0, "soixante et onze",     "soixante et onzième" },
        { 80,      0, "quatre-vingts",        "quatre-vingtième" },
        { 81,      1, "quatre-vingt-une",     "quatre-vingt-unième" },
        { 99,      0, "quatre-vingt-dix-neuf", "quatre-vingt-dix-neuvième" },
        { 200,     0, "deux cents",           "deux centième" },
        { 201,     0, "deux cent un",         "deux cent unième" },
        { 1000,    0, "mille",                "millième" },
        { 2000000, 0, "deux millions",        "deux millionième" },
        { -5,      0, "moins cinq",           "moins cinquième" },
        { 0,       0, NULL,                   NULL }
    };
    static const char* const both[] =
    {
        "la pile est vide",                  "the stack is empty",
        "est-ce que la pile est vide ?",     "is the stack empty?",
        "il y a trois nombres sur la pile",  "there are three numbers on "
                                             "the stack",
        "la pile n'est pas vide",            "the stack is not empty",
        NULL
    };
    static const char* const own[] =
    {
        "L'élément est au sommet.",
        "Cet élément est vide.",
        "Mon idée est bonne.",
        "Le sommet du fichier est vide.",
        "Le sommet des piles est vide.",
        "J'ai empilé 5.",
        "La pile n'est pas vide.",
        "Est-ce que la pile est vide ?",
        "Qu'est-ce qui est au sommet ?",
        "Empilez 1,5.",
        "La pile était vide.",
        "La pile contenait 5.",
        "Je ne voulais pas de nombre.",
        "Je l'aimais.",
        "Insérez 5 dans la pile.",
        "La pile sera pleine.",
        "Vous empileriez 5.",
        "Nous empilerons 5.",
        "La pile a été vidée.",
        "Les nombres sont empilés.",
        NULL
    };
    struct dj_desc* const  fr     = d_desc_new(&dj_desc_fr);
    struct dj_desc* const  en     = d_desc_new(&dj_desc_en);
    struct dj_desc_report  report = { 0 };
    char                   meant[1024] = { 0 };
    char                   said[256] = { 0 };
    int                    words  = 1;
    int                    alike  = 1;
    int                    writes = 1;

    (void)d_test_suite_test(_suite,
                            "its tag and name; a session; its grammar loads");
    D_TEST_CHECK(_suite,
                 ( (fr != NULL)             &&
                   (en != NULL)             &&
                   (strcmp(dj_desc_fr.tag,
                           "fr") == 0)      &&
                   (strcmp(dj_desc_fr.name,
                           "French") == 0)  &&
                   (dj_desc_fr.grammar != dj_desc_en.grammar) ));

    (void)d_test_suite_test(_suite,
                            "numbers in words, cardinal and ordinal, either "
                            "gender, read back alike");

    // each number: its words, and its cardinal read back
    for (size_t i = 0; numbers[i].cardinal != NULL; ++i)
    {
        char                  card[128] = { 0 };
        char                  ord[128] = { 0 };
        char                  copy[128] = { 0 };
        const char*           token[32] = { NULL };
        size_t                size[32] = { 0u };
        size_t                n = 0u;
        struct dj_desc_number back = { 0 };

        (void)d_desc_fr_cardinal((int64_t)numbers[i].value,
                                 numbers[i].feminine,
                                 card,
                                 sizeof(card));
        (void)d_desc_fr_ordinal((int64_t)numbers[i].value,
                                numbers[i].feminine,
                                ord,
                                sizeof(ord));
        words = words                                         &&
                (strcmp(card,
                        numbers[i].cardinal) == 0)            &&
                ( (numbers[i].value == 0) ||
                  (strcmp(ord,
                          numbers[i].ordinal) == 0) );

        // the cardinal's words, a hyphen one of its own, read back
        (void)snprintf(copy,
                       sizeof(copy),
                       "%s",
                       card);

        for (char* at = copy; ( (*at != '\0') && (n < 32u) ); )
        {
            if (*at == ' ')
            {
                *at++ = '\0';

                continue;
            }

            if (*at == '-')
            {
                token[n]  = "-";
                size[n++] = 1u;
                *at++     = '\0';

                continue;
            }

            token[n] = at;

            while ( (*at != '\0')  &&
                    (*at != ' ')   &&
                    (*at != '-') )
            {
                ++at;
            }

            size[n] = (size_t)(at - token[n]);
            ++n;
        }

        words = words                                         &&
                (d_internal_desc_fr_number_read(&dj_desc_fr,
                                                token,
                                                size,
                                                n,
                                                &back) == n)  &&
                (back.digits == (int64_t)numbers[i].value);
    }

    D_TEST_CHECK(_suite,
                 words);

    (void)d_test_suite_test(_suite,
                            "a French sentence and its English means the "
                            "same");

    // each pair: the same meaning, read in each language
    for (size_t i = 0;
         ( (fr != NULL)  &&
           (en != NULL)  &&
           (both[i] != NULL) );
         i += 2u)
    {
        (void)snprintf(meant,
                       sizeof(meant),
                       "%s",
                       d_internal_tests_desc_meaning(fr,
                                                     both[i]));
        alike = alike               &&
                (meant[0] != '\0')  &&
                (strcmp(meant,
                        d_internal_tests_desc_meaning(en,
                                                      both[i + 1u])) == 0);
    }

    D_TEST_CHECK(_suite,
                 alike);

    (void)d_test_suite_test(_suite,
                            "it writes as French does: elided and joined "
                            "words, a question's mark, its forms, a "
                            "participle's agreement");

    // each sentence: read, and written back as it was
    for (size_t i = 0;
         ( (fr != NULL) &&
           (own[i] != NULL) );
         ++i)
    {
        writes = writes                               &&
                 (d_desc_read(fr,
                              own[i],
                              strlen(own[i]),
                              &report) == D_DESC_OK)  &&
                 (report.count != 0u)                 &&
                 (d_desc_say(fr,
                             report.readings[0].meaning,
                             NULL,
                             said,
                             sizeof(said)) > 0u)      &&
                 (strcmp(said,
                         own[i]) == 0);
    }

    D_TEST_CHECK(_suite,
                 writes);

    d_desc_free(en);
    d_desc_free(fr);

    return;
}

/**
 * @brief Whether each sentence, read in English, has its meaning written in
 *        French as the pair's second says, asked as a style asks.
 *
 * @param[in,out] _en      an English session.
 * @param[in,out] _fr      a French session.
 * @param[in]     _asking  how a question is asked, D_DESC_ASKING_*.
 * @param[in]     _pairs   an English sentence and its French, by twos, ended
 *                         by NULL.
 * @return 1 when every one is, else 0.
 */
static int
d_internal_tests_desc_french_asked(
    struct dj_desc*          _en,
    struct dj_desc*          _fr,
    unsigned                 _asking,
    const char* const*       _pairs
)
{
    struct dj_desc_style style;  // filled before it is read
    char                 meant[1024] = { 0 };
    char                 said[256] = { 0 };
    int                  writes = ( (_fr != NULL) &&
                                    (_en != NULL) );

    d_desc_style_init(&style);
    style.asking = (uint8_t)_asking;

    // each pair: read in English, its meaning written in French
    for (size_t i = 0;
         ( (writes != 0) &&
           (_pairs[i] != NULL) );
         i += 2u)
    {
        const struct dj_desc_term* term = NULL;

        (void)snprintf(meant,
                       sizeof(meant),
                       "%s",
                       d_internal_tests_desc_meaning(_en,
                                                     _pairs[i]));
        term   = d_desc_term_read(_fr,
                                  meant,
                                  strlen(meant));
        writes = (term != NULL)                   &&
                 (d_desc_say(_fr,
                             term,
                             &style,
                             said,
                             sizeof(said)) > 0u)  &&
                 (strcmp(said,
                         _pairs[i + 1u]) == 0);
    }

    return writes;
}

/**
 * @brief Whether each sentence, read in English, has its meaning written in
 *        French as the pair's second says (d_internal_tests_desc_french_asked,
 *        a question asked marked).
 *
 * @param[in,out] _en     an English session.
 * @param[in,out] _fr     a French session.
 * @param[in]     _pairs  an English sentence and its French, by twos, ended
 *                        by NULL.
 * @return 1 when every one is, else 0.
 */
static int
d_internal_tests_desc_french_from(
    struct dj_desc*    _en,
    struct dj_desc*    _fr,
    const char* const* _pairs
)
{
    return d_internal_tests_desc_french_asked(_en,
                                              _fr,
                                              D_DESC_ASKING_MARKED,
                                              _pairs);
}

/**
 * @brief Whether each French sentence reads as its English one does: the same
 *        meaning.
 *
 * @param[in,out] _fr     a French session.
 * @param[in,out] _en     an English session.
 * @param[in]     _pairs  a French sentence and its English, by twos, ended by
 *                        NULL.
 * @return 1 when every one does, else 0.
 */
static int
d_internal_tests_desc_french_reads_as(
    struct dj_desc*    _fr,
    struct dj_desc*    _en,
    const char* const* _pairs
)
{
    char meant[1024] = { 0 };
    int  reads = ( (_fr != NULL) &&
                   (_en != NULL) );

    // each pair: the French's meaning, then the English's against it
    for (size_t i = 0;
         ( (reads != 0) &&
           (_pairs[i] != NULL) );
         i += 2u)
    {
        (void)snprintf(meant,
                       sizeof(meant),
                       "%s",
                       d_internal_tests_desc_meaning(_fr,
                                                     _pairs[i]));
        reads = (meant[0] != '\0')  &&
                (strcmp(meant,
                        d_internal_tests_desc_meaning(_en,
                                                      _pairs[i + 1u])) == 0);
    }

    return reads;
}

/*
d_tests_desc_french_writes
  English's this, that, these and those, written in French (DS125 A), and
  its past, by the verb (DS121 B).
  Tests the following:
  - each read in English and its meaning written in French with ce, cet,
    cette or ces, in the noun's gender and number, French having no other
  - a state's past, read in English, written in the imparfait, a doing's in
    the passé composé, negated or not
  - a role a French verb's own frames mark ("dans", into), written so, and
    d_desc_word_of naming English's prepositions in French (DS129 B)
*/
static void
d_tests_desc_french_writes(
    struct dj_test_suite* _suite
)
{
    static const char* const these[] =
    {
        "this stack is empty",              "Cette pile est vide.",
        "that stack is empty",              "Cette pile est vide.",
        "these stacks are empty",           "Ces piles sont vides.",
        "those stacks are empty",           "Ces piles sont vides.",
        "that item is empty",               "Cet article est vide.",
        "those items are empty",            "Ces articles sont vides.",
        "these numbers are on the stack",   "Ces nombres sont sur la pile.",
        "that idea is good",                "Cette idée est bonne.",
        NULL
    };
    static const char* const past[] =
    {
        "I wanted a number",                "Je voulais un nombre.",
        "I did not want a number",          "Je ne voulais pas de nombre.",
        "I had three numbers",              "J'avais trois nombres.",
        "the stack held 5",                 "La pile tenait 5.",
        "I liked it",                       "Je l'aimais.",
        "I moved the stack",                "J'ai déplacé la pile.",
        "I did not see the stack",          "Je n'ai pas vu la pile.",
        NULL
    };
    static const char* const frames[] =
    {
        "insert 5 into the stack",          "Insérez 5 dans la pile.",
        "put 5 into the stack",             "Mettez 5 dans la pile.",
        "move the stack onto the table",    "Déplacez la pile sur la table.",
        NULL
    };
    struct dj_desc* const fr = d_desc_new(&dj_desc_fr);
    struct dj_desc* const en = d_desc_new(&dj_desc_en);

    (void)d_test_suite_test(_suite,
                            "this, that, these and those, read in English, "
                            "written with ce, cet, cette or ces");
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_french_from(en,
                                                   fr,
                                                   these));

    (void)d_test_suite_test(_suite,
                            "a state's past written in the imparfait, a "
                            "doing's in the passé composé");
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_french_from(en,
                                                   fr,
                                                   past));

    (void)d_test_suite_test(_suite,
                            "a role a French verb's frames mark, written so; "
                            "English's prepositions named in French");
    D_TEST_CHECK(_suite,
                 ( (d_internal_tests_desc_french_from(en,
                                                      fr,
                                                      frames))  &&
                   (strcmp(d_desc_word_of(fr,
                                          "through",
                                          D_DESC_CATEGORY_PREP),
                           "à travers") == 0)                   &&
                   (strcmp(d_desc_word_of(fr,
                                          "on",
                                          D_DESC_CATEGORY_PREP),
                           "sur") == 0)                         &&
                   (strcmp(d_desc_word_of(en,
                                          "on",
                                          D_DESC_CATEGORY_PREP),
                           "on") == 0)                          &&
                   (strcmp(d_desc_word_of(fr,
                                          "into",
                                          D_DESC_CATEGORY_PREP),
                           "into") == 0) ));

    d_desc_free(en);
    d_desc_free(fr);

    return;
}

/*
d_tests_desc_french_allowed
  French's words for "each of" and "allowed to" (DS155 A).
  Tests the following:
  - "vous êtes autorisé à empiler 5" and "vous avez le droit de dépiler"
    read as may, as English's "allowed to" is; "vous pouvez" as can still
  - English's may and each of, written in French: "Vous pouvez empiler 5.",
    "Chacune des piles est vide.", chacun in the gender of what it is of
*/
static void
d_tests_desc_french_allowed(
    struct dj_test_suite* _suite
)
{
    static const char* const read[] =
    {
        "vous êtes autorisé à empiler 5",
            "(statement (clause push (subj (pronoun you)) (obj 5) (modal "
            "may)))",
        "vous avez le droit de dépiler",
            "(statement (clause pop (subj (pronoun you)) (modal may)))",
        "vous pouvez empiler 5",
            "(statement (clause push (subj (pronoun you)) (obj 5) (modal "
            "can)))",
        "chacune des piles est vide",
            "(statement (clause be (subj (np one (det each) (of (np stack "
            "(det the) (plural))))) (comp (adj empty))))",
        NULL
    };
    static const char* const written[] =
    {
        "you may push 5",                    "Vous pouvez empiler 5.",
        "each of the stacks is empty",       "Chacune des piles est vide.",
        "each of the numbers is 5",          "Chacun des nombres est 5.",
        NULL
    };
    struct dj_desc* const en    = d_desc_new(&dj_desc_en);
    struct dj_desc* const fr    = d_desc_new(&dj_desc_fr);
    int                   reads = (fr != NULL);

    // each sentence, read as meant
    for (size_t i = 0;
         ( (reads) &&
           (read[i] != NULL) );
         i += 2u)
    {
        reads = (strcmp(d_internal_tests_desc_meaning(fr,
                                                      read[i]),
                        read[i + 1u]) == 0);
    }

    (void)d_test_suite_test(_suite,
                            "French's \"autorisé à\" and \"le droit de\" "
                            "read as may, \"chacune des\" as each of (DS155 "
                            "A)");
    D_TEST_CHECK(_suite,
                 reads);

    (void)d_test_suite_test(_suite,
                            "English's may and each of written in French");
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_french_from(en,
                                                   fr,
                                                   written));
    d_desc_free(en);
    d_desc_free(fr);

    return;
}

/*
d_tests_desc_french_each
  French's "each" before a noun (DS158 A): English's each written chaque, as
its every is, French's one word for both; read, chaque is every still.
  Tests the following:
  - "each stack is empty", "push 5 onto each stack" and "clear each stack",
    written in French with chaque, as "every stack is empty" is
  - "chaque pile est vide" read as every
*/
static void
d_tests_desc_french_each(
    struct dj_test_suite* _suite
)
{
    static const char* const written[] =
    {
        "each stack is empty",        "Chaque pile est vide.",
        "every stack is empty",       "Chaque pile est vide.",
        "push 5 onto each stack",     "Empilez 5 sur chaque pile.",
        "clear each stack",           "Videz chaque pile.",
        NULL
    };
    struct dj_desc* const en = d_desc_new(&dj_desc_en);
    struct dj_desc* const fr = d_desc_new(&dj_desc_fr);

    (void)d_test_suite_test(_suite,
                            "English's each written chaque in French (DS158 "
                            "A)");
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_french_from(en,
                                                   fr,
                                                   written));

    (void)d_test_suite_test(_suite,
                            "\"chaque pile est vide\" read as every still");
    D_TEST_CHECK(_suite,
                 ( (fr != NULL) &&
                   (strcmp(d_internal_tests_desc_meaning(
                               fr,
                               "chaque pile est vide"),
                           "(statement (clause be (subj (np stack (det "
                           "every))) (comp (adj empty))))") == 0) ));

    d_desc_free(en);
    d_desc_free(fr);

    return;
}

/*
d_tests_desc_french_subjunctive
  French's subjunctive and the four clauses that take it (DS124 A): avant
que, jusqu'à ce que, à moins que and bien que.
  Tests the following:
  - English's before, until, unless and although written in French, the
    clause they take in the subjunctive: "Empilez 5 avant que vous
    dépiliez.", "Dépilez jusqu'à ce que la pile soit vide.", "Bien que la
    pile soit vide, la pile est petite."
  - its forms, regular and irregular: puissiez, contienne, prenne, tienne
  - each read either way round, and "à moins que la pile ne soit vide",
    whose "ne" says nothing
*/
static void
d_tests_desc_french_subjunctive(
    struct dj_test_suite* _suite
)
{
    static const char* const written[] =
    {
        "push 5 before you pop",           "Empilez 5 avant que vous dépiliez.",
        "pop until the stack is empty",
            "Dépilez jusqu'à ce que la pile soit vide.",
        "pop unless the stack is empty",
            "Dépilez à moins que la pile soit vide.",
        "although the stack is empty, the stack is small",
            "Bien que la pile soit vide, la pile est petite.",
        "push 5 unless you can pop",
            "Empilez 5 à moins que vous puissiez dépiler.",
        "pop unless the stack contains 5",
            "Dépilez à moins que la pile contienne 5.",
        "pop before I pick 5",             "Dépilez avant que je prenne 5.",
        "push 5 before the stack holds 5",
            "Empilez 5 avant que la pile tienne 5.",
        NULL
    };
    static const char* const read[] =
    {
        "à moins que la pile soit vide, dépilez",
            "(command (unless (clause be (subj (np stack (det the))) (comp "
            "(adj empty))) (clause pop)))",
        "dépilez à moins que la pile ne soit vide",
            "(command (unless (clause be (subj (np stack (det the))) (comp "
            "(adj empty))) (clause pop)))",
        "jusqu'à ce que la pile soit vide, dépilez",
            "(command (until (clause be (subj (np stack (det the))) (comp "
            "(adj empty))) (clause pop)))",
        "la pile est petite bien que la pile soit vide",
            "(statement (although (clause be (subj (np stack (det the))) "
            "(comp (adj empty))) (clause be (subj (np stack (det the))) (comp "
            "(adj small)))))",
        "avant que vous dépiliez, empilez 5",
            "(command (before (clause pop (subj (pronoun you))) (clause push "
            "(obj 5))))",
        NULL
    };
    struct dj_desc* const en    = d_desc_new(&dj_desc_en);
    struct dj_desc* const fr    = d_desc_new(&dj_desc_fr);
    int                   reads = (fr != NULL);

    (void)d_test_suite_test(_suite,
                            "English's before, until, unless and although "
                            "written in French, in the subjunctive (DS124 "
                            "A)");
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_french_from(en,
                                                   fr,
                                                   written));

    // each sentence, read as meant
    for (size_t i = 0;
         ( (reads) &&
           (read[i] != NULL) );
         i += 2u)
    {
        reads = (strcmp(d_internal_tests_desc_meaning(fr,
                                                      read[i]),
                        read[i + 1u]) == 0);
    }

    (void)d_test_suite_test(_suite,
                            "the four read either way round, and the \"ne\" "
                            "with no \"pas\"");
    D_TEST_CHECK(_suite,
                 reads);
    d_desc_free(en);
    d_desc_free(fr);

    return;
}

/*
d_tests_desc_french_none
  French's where, what and none (DS163 A): "où est la boîte ?", "qu'est-ce
que la boîte ?" read, "aucune boîte n'est ici" and its kin with "ne", and a
singular after "pas de".
  Tests the following:
  - each read: where a noun or a pronoun is, what a thing is with "est-ce
    que", none as the subject and as the object, "il n'y a pas de pile", not
    a stack (DS193 A)
  - English's where and none written in French, "ne" before the verb: "Où
    est la boîte ?", "Aucune boîte n'est ici.", "Vous ne voyez aucune
    pile.", for "you see no stacks" too, "Il n'y a aucun temps."
*/
static void
d_tests_desc_french_none(
    struct dj_test_suite* _suite
)
{
    static const char* const read[] =
    {
        "où est la boîte ?",
        "(question (clause be (subj (np box (det the))) (wh where)))",
        "où est-elle ?",
        "(question (clause be (subj (pronoun it)) (wh where)))",
        "qu'est-ce que la boîte ?",
        "(question (clause be (subj (np box (det the))) (comp (wh "
        "what))))",
        "aucune boîte n'est ici",
        "(statement (clause be (subj (np box (det no))) (adv here)))",
        "aucune pile ne contient 5",
        "(statement (clause contain (subj (np stack (det no))) (obj 5)))",
        "vous ne voyez aucune pile",
        "(statement (clause see (subj (pronoun you)) (obj (np stack (det "
        "no)))))",
        "il n'y a pas de pile",
        "(statement (clause exist (subj (np stack (det a))) (not)))",
        NULL
    };
    static const char* const written[] =
    {
        "where is the box?",        "Où est la boîte ?",
        "where is it?",             "Où est-il ?",
        "no box is here",           "Aucune boîte n'est ici.",
        "no stack holds 5",         "Aucune pile ne tient 5.",
        "you see no stacks",        "Vous ne voyez aucune pile.",
        "there is no time",         "Il n'y a aucun temps.",
        NULL
    };
    struct dj_desc* const en    = d_desc_new(&dj_desc_en);
    struct dj_desc* const fr    = d_desc_new(&dj_desc_fr);
    int                   reads = (fr != NULL);

    // each sentence, read as it means
    for (size_t i = 0;
         ( (reads) &&
           (read[i] != NULL) );
         i += 2u)
    {
        reads = (strcmp(d_internal_tests_desc_meaning(fr,
                                                      read[i]),
                        read[i + 1u]) == 0);
    }

    (void)d_test_suite_test(_suite,
                            "French's where, what and none read (DS163 A)");
    D_TEST_CHECK(_suite,
                 reads);

    (void)d_test_suite_test(_suite,
                            "English's where and none written in French, "
                            "\"ne\" before the verb");
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_french_from(en,
                                                   fr,
                                                   written));
    d_desc_free(en);
    d_desc_free(fr);

    return;
}

/*
d_tests_desc_french_plural
  A plural costs French nothing it should not (DS163 A): a determiner
spelled alike in each gender, "les", "ces", read in each; a word of no
number of its own, "plusieurs", "au moins", plural; "chacun des" one; and a
form spelled alike in two persons, "je peux", read in each.
  Tests the following:
  - each read at no cost, as it means: "les fichiers sont ici", "ces
    fichiers sont vides", "vous voyez les temps" (its plural, the singular
    a worse reading), "plusieurs nombres sont sur la pile", "la pile
    contient au moins 2 nombres", "chacun des nombres est 5", "je peux
    ajouter 5"
*/
static void
d_tests_desc_french_plural(
    struct dj_test_suite* _suite
)
{
    static const char* const read[] =
    {
        "les fichiers sont ici",
        "(statement (clause be (subj (np file (det the) (plural))) (adv "
        "here)))",
        "ces fichiers sont vides",
        "(statement (clause be (subj (np file (det this) (plural))) (comp "
        "(adj empty))))",
        "vous voyez les temps",
        "(statement (clause see (subj (pronoun you)) (obj (np time (det "
        "the) (plural)))))",
        "plusieurs nombres sont sur la pile",
        "(statement (clause be (subj (np number (det several) (plural))) "
        "(on (np stack (det the)))))",
        "la pile contient au moins 2 nombres",
        "(statement (clause contain (subj (np stack (det the))) (obj (np "
        "number (num (rel >= 2)) (plural)))))",
        "chacun des nombres est 5",
        "(statement (clause be (subj (np one (det each) (of (np number "
        "(det the) (plural))))) (comp 5)))",
        "je peux ajouter 5",
        "(statement (clause add (subj (pronoun I)) (obj 5) (modal can)))",
        NULL
    };
    static struct dj_desc_report report;
    struct dj_desc* const        fr      = d_desc_new(&dj_desc_fr);
    int                          no_cost = (fr != NULL);

    // each sentence: its first reading costs nothing, and means it
    for (size_t i = 0;
         ( (no_cost) &&
           (read[i] != NULL) );
         i += 2u)
    {
        no_cost = (d_desc_read(fr,
                               read[i],
                               strlen(read[i]),
                               &report) == D_DESC_OK)  &&
                  (report.count > 0u)                  &&
                  (report.readings[0].penalty == 0u)   &&
                  (strcmp(d_internal_tests_desc_meaning(fr,
                                                        read[i]),
                          read[i + 1u]) == 0);
    }

    (void)d_test_suite_test(_suite,
                            "a plural, a word spelled alike in two genders "
                            "or persons, read at no cost (DS163 A)");
    D_TEST_CHECK(_suite,
                 no_cost);
    d_desc_free(fr);

    return;
}

/*
d_tests_desc_french_participle
  A French participle agrees with its subject by its own form (DS166 A):
the passive and the past with être read at no cost where the participle
agrees, and at 2 where it does not.
  Tests the following:
  - "la pile est vidée", "les piles sont vidées", "la pile a été vidée",
    "ils sont venus" and "la pile peut être dépilée" read at no cost
  - "la pile est vidé" and "elle est venu", participles that do not agree,
    cost 2
*/
static void
d_tests_desc_french_participle(
    struct dj_test_suite* _suite
)
{
    static const struct
    {
        const char* said;
        unsigned    penalty;
    } read[] =
    {
        { "la pile est vidée",         0u },
        { "les piles sont vidées",     0u },
        { "la pile a été vidée",       0u },
        { "ils sont venus",            0u },
        { "la pile peut être dépilée", 0u },
        { "la pile est vidé",          2u },
        { "elle est venu",             2u }
    };
    static struct dj_desc_report report;
    struct dj_desc* const        fr   = d_desc_new(&dj_desc_fr);
    int                          cost = (fr != NULL);

    // each sentence: its first reading costs what its participle's
    // agreement says
    for (size_t i = 0;
         ( (cost) &&
           (i < sizeof(read) / sizeof(read[0])) );
         ++i)
    {
        cost = (d_desc_read(fr,
                            read[i].said,
                            strlen(read[i].said),
                            &report) == D_DESC_OK)  &&
               (report.count > 0u)                  &&
               (report.readings[0].penalty == read[i].penalty);
    }

    (void)d_test_suite_test(_suite,
                            "a French participle agrees by its own form "
                            "(DS166 A)");
    D_TEST_CHECK(_suite,
                 cost);
    d_desc_free(fr);

    return;
}

/*
d_tests_desc_french_none_many
  English's plural none as a subject, written as French says it, one (DS167
A): in writing, what agrees with a slot a line fills takes the line's
number=.
  Tests the following:
  - "no stacks are empty", "no boxes are full", "no numbers are on the
    stack" and "no stacks hold 5" written "Aucune pile n'est vide.",
    "Aucune boîte n'est pleine.", "Aucun nombre n'est sur la pile." and
    "Aucune pile ne tient 5."
*/
static void
d_tests_desc_french_none_many(
    struct dj_test_suite* _suite
)
{
    static const char* const written[] =
    {
        "no stacks are empty",         "Aucune pile n'est vide.",
        "no boxes are full",           "Aucune boîte n'est pleine.",
        "no numbers are on the stack", "Aucun nombre n'est sur la pile.",
        "no stacks hold 5",            "Aucune pile ne tient 5.",
        NULL
    };
    struct dj_desc* const en = d_desc_new(&dj_desc_en);
    struct dj_desc* const fr = d_desc_new(&dj_desc_fr);

    (void)d_test_suite_test(_suite,
                            "English's plural none written in French as "
                            "one, by its line's number (DS167 A)");
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_french_from(en,
                                                   fr,
                                                   written));
    d_desc_free(en);
    d_desc_free(fr);

    return;
}

/*
d_tests_desc_french_to
  French's infinitive after a verb, by the word its lexicon line says before
it (DS164 A): to=de, to=à, or none, read and written by a verb slot's .to=.
  Tests the following:
  - English's "you try to push 5", "you begin to pop", "you like to push
    5", "try to push 5", "you try to pop it", "you help me to push 5", "you
    allow me to push 5" and "you agree to push 5" written "Vous essayez
    d'empiler 5.", "Vous commencez à dépiler.", "Vous aimez empiler 5.",
    "Essayez d'empiler 5.", "Vous essayez de le dépiler.", "Vous m'aidez à
    empiler 5.", "Vous me permettez d'empiler 5." and "Vous convenez
    d'empiler 5."; and "you are popping it", "Vous êtes en train de le
    dépiler.", no contraction taking in an object pronoun; "you allow it to
    push 5", "you ask them to pop" and "you help it to push 5" in the third
    person, "Vous lui permettez d'empiler 5.", "Vous leur demandez de
    dépiler." and "Vous l'aidez à empiler 5.", by each verb's obj= (DS168 A)
  - "I want you to push 2" written with que and the subjunctive, "Je veux
    que vous empiliez 2." (DS187 A): vouloir takes no object before its
    infinitive
  - "vous essayez d'empiler 5", "vous commencez à dépiler", "vous aimez
    empiler 5", "vous l'aidez à empiler 5", "essayez d'empiler 5",
    "commencez à le dépiler", "vous lui permettez d'empiler 5" and "vous
    leur demandez de dépiler" read at no cost; "vous essayez empiler 5",
    "vous aimez d'empiler 5" and "essayez d'empilez 5" not read; and "je
    vous veux empiler 2", which French does not say, read at a cost of 2,
    vouloir taking one wanted to do with que (DS187 A)
  - .to= on a slot that is no verb's, on a lemma's, and twice, refused; and
    .obj= on a slot that is no verb's, twice, and other than to or none
*/
static void
d_tests_desc_french_to(
    struct dj_test_suite* _suite
)
{
    static const char* const written[] =
    {
        "you try to push 5",      "Vous essayez d'empiler 5.",
        "you begin to pop",       "Vous commencez à dépiler.",
        "you like to push 5",     "Vous aimez empiler 5.",
        "try to push 5",          "Essayez d'empiler 5.",
        "you try to pop it",      "Vous essayez de le dépiler.",
        "you help me to push 5",  "Vous m'aidez à empiler 5.",
        "you allow me to push 5", "Vous me permettez d'empiler 5.",
        "you agree to push 5",    "Vous convenez d'empiler 5.",
        "you are popping it",     "Vous êtes en train de le dépiler.",
        "you allow it to push 5", "Vous lui permettez d'empiler 5.",
        "you ask them to pop",    "Vous leur demandez de dépiler.",
        "you help it to push 5",  "Vous l'aidez à empiler 5.",
        "I want you to push 2",   "Je veux que vous empiliez 2.",
        NULL
    };
    static const char* const free_read[] =
    {
        "vous essayez d'empiler 5",
        "vous commencez à dépiler",
        "vous aimez empiler 5",
        "vous l'aidez à empiler 5",
        "essayez d'empiler 5",
        "commencez à le dépiler",
        "vous lui permettez d'empiler 5",
        "vous leur demandez de dépiler"
    };
    static const char* const unread[] =
    {
        "vous essayez empiler 5",
        "vous aimez d'empiler 5",
        "essayez d'empilez 5"
    };
    // each line, then a part of why it is refused
    static const char* const refused[] =
    {
        "CL x : {SUBJ} {noun.to=de} => (x $1 $2)\n",
        "to= is a verb slot's",
        "CL x : {SUBJ} {=vouloir.to=de@1} {verb.inf} => (x $1 $2)\n",
        "to= is a verb slot's",
        "CL x : {SUBJ} {verb.to=de.to=à@1} => (x $1 $2)\n",
        "to= is a verb slot's",
        "CL x : {SUBJ} {noun.obj=to} => (x $1 $2)\n",
        "obj= is a verb slot's",
        "CL x : {SUBJ} {verb.obj=to.obj=@1} => (x $1 $2)\n",
        "obj= is a verb slot's",
        "CL x : {SUBJ} {verb.obj=from@1} => (x $1 $2)\n",
        "obj= is to or none"
    };
    static struct dj_desc_report report;
    struct dj_desc* const        en        = d_desc_new(&dj_desc_en);
    struct dj_desc* const        fr        = d_desc_new(&dj_desc_fr);
    char                         why[256]  = { 0 };
    int                          none      = ( (en != NULL) &&
                                               (fr != NULL) );
    int                          no_cost   = none;
    int                          not_read  = none;
    int                          refuses   = none;

    (void)d_test_suite_test(_suite,
                            "English's infinitives written in French, by "
                            "each verb's to= (DS164 A)");
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_french_from(en,
                                                   fr,
                                                   written));

    // each read at no cost
    for (size_t i = 0;
         ( (no_cost) &&
           (i < sizeof(free_read) / sizeof(free_read[0])) );
         ++i)
    {
        no_cost = (d_desc_read(fr,
                               free_read[i],
                               strlen(free_read[i]),
                               &report) == D_DESC_OK)  &&
                  (report.count > 0u)                  &&
                  (report.readings[0].penalty == 0u);
    }

    // each not read at all
    for (size_t i = 0;
         ( (not_read) &&
           (i < sizeof(unread) / sizeof(unread[0])) );
         ++i)
    {
        not_read = (d_desc_read(fr,
                                unread[i],
                                strlen(unread[i]),
                                &report) != D_DESC_OK)  ||
                   (report.count == 0u);
    }

    (void)d_test_suite_test(_suite,
                            "French's infinitive read by its verb's to=, "
                            "and not by another's; \"je vous veux empiler "
                            "2\" at a cost (DS187 A)");
    D_TEST_CHECK(_suite,
                 ( (no_cost)                            &&
                   (not_read)                           &&
                   (d_desc_read(fr,
                                "je vous veux empiler 2",
                                strlen("je vous veux empiler 2"),
                                &report) == D_DESC_OK)  &&
                   (report.count > 0u)                  &&
                   (report.readings[0].penalty == 2u) ));

    // each grammar line refused for its .to= or .obj=
    for (size_t i = 0;
         ( (refuses) &&
           (i < sizeof(refused) / sizeof(refused[0])) );
         i += 2u)
    {
        why[0]  = '\0';
        refuses = (d_desc_grammar(fr,
                                  refused[i],
                                  strlen(refused[i]),
                                  why,
                                  sizeof(why)) == 1)  &&
                  (strstr(why,
                          refused[i + 1u]) != NULL);
    }

    (void)d_test_suite_test(_suite,
                            ".to= on a slot that is no verb's, on a "
                            "lemma's, and twice, refused; .obj= on one "
                            "that is no verb's, twice, and not to");
    D_TEST_CHECK(_suite,
                 refuses);
    d_desc_free(en);
    d_desc_free(fr);

    return;
}

/**
 * @brief Each meaning written in French's five ways, checked against what
 *        each should be: formal and marked, familiar, the infinitive; formal
 *        and inverted, familiar and inverted.
 *
 * @param[in,out] _suite  the suite, for each check.
 * @param[in,out] _fr     a French session.
 * @param[in,out] _en     an English session, whose reading of each first is
 *                        its meaning; `NULL` where each first is a meaning.
 * @param[in]     _ways   each meaning and its five, by sixes, ended by NULL.
 */
static void
d_internal_tests_desc_french_ways_are(
    struct dj_test_suite* _suite,
    struct dj_desc*       _fr,
    struct dj_desc*       _en,
    const char* const*    _ways
)
{
    char                  meant[1024] = { 0 };
    static const unsigned styles[5][2] =
    {
        { D_DESC_ADDRESS_FORMAL,     D_DESC_ASKING_MARKED   },
        { D_DESC_ADDRESS_FAMILIAR,   D_DESC_ASKING_MARKED   },
        { D_DESC_ADDRESS_INFINITIVE, D_DESC_ASKING_MARKED   },
        { D_DESC_ADDRESS_FORMAL,     D_DESC_ASKING_INVERTED },
        { D_DESC_ADDRESS_FAMILIAR,   D_DESC_ASKING_INVERTED }
    };
    struct dj_desc_style  style = { 0 };
    char                  said[256] = { 0 };

    // each meaning, written in each way
    for (size_t i = 0;
         ( (_fr != NULL) &&
           (_ways[i] != NULL) );
         i += 6u)
    {
        const struct dj_desc_term* term = NULL;

        (void)snprintf(meant,
                       sizeof(meant),
                       "%s",
                       (_en != NULL)
                           ? d_internal_tests_desc_meaning(_en,
                                                           _ways[i])
                           : _ways[i]);
        term = d_desc_term_read(_fr,
                                meant,
                                strlen(meant));

        // in each way
        for (size_t k = 0; k < 5u; ++k)
        {
            d_desc_style_init(&style);
            style.address = (uint8_t)styles[k][0];
            style.asking  = (uint8_t)styles[k][1];
            said[0]       = '\0';
            (void)d_desc_say(_fr,
                             term,
                             &style,
                             said,
                             sizeof(said));
            D_TEST_CHECK_TEXT(_suite,
                              _ways[i],
                              d_test_text_cstr(said),
                              d_test_text_cstr(_ways[i + 1u + k]));
        }
    }

    return;
}

/*
d_tests_desc_french_ways
  How French writes a command and a question, as a style asks (DS123 B), and
  French's gaps built (DS128 A).
  Tests the following:
  - each meaning written formally, familiarly and in the infinitive, asked
    marked; formally and familiarly, asked inverted: "empilez 5", "empile
    5", "empiler 5"; "ne pas le dépiler"; "montrez-les-moi", "me les
    montrer"; "la pile est-elle vide ?", "les nombres sont-ils grands ?",
    "voulez-vous dire", "veux-tu dire"
  - "it" with no noun before it written cela, "cela est vide", "cela
    est-il vide ?"; an unaccusative verb's past with être, its participle
    agreeing: "5 est allé sur la pile", "la pile est tombée"
  - a command's me after its verb written moi, "aidez-moi", "aide-moi",
    and nous as it is, "aidez-nous" (DS172 A)
  - a word after a hyphen not elided, "empilez-le et dépilez" (DS128 A)
  - a pronoun subject asked inverted as itself, "avez-vous 5 ?", "as-tu
    5 ?", with a t after "a", "a-t-il 5 ?"; pouvoir's first person
    "puis", "puis-je empiler 5 ?"; cela, "cela est-il sur la pile ?"
    (DS123 B)
  - English written the same whatever the address and asking
*/
static void
d_tests_desc_french_ways(
    struct dj_test_suite* _suite
)
{
    // each meaning, then as written: formal and marked, familiar, the
    // infinitive; formal and inverted, familiar and inverted
    static const char* const ways[] =
    {
        "(command (clause push (obj 5)))",
            "Empilez 5.",
            "Empile 5.",
            "Empiler 5.",
            "Empilez 5.",
            "Empile 5.",
        "(command (not (clause pop (obj (pronoun it)))))",
            "Ne le dépilez pas.",
            "Ne le dépile pas.",
            "Ne pas le dépiler.",
            "Ne le dépilez pas.",
            "Ne le dépile pas.",
        "(command (clause show (obj (pronoun they)) (to (pronoun I))))",
            "Montrez-les-moi.",
            "Montre-les-moi.",
            "Me les montrer.",
            "Montrez-les-moi.",
            "Montre-les-moi.",
        "(command (clause show (obj (np number (det the) (plural))) (to "
        "(pronoun I))))",
            "Montrez-moi les nombres.",
            "Montre-moi les nombres.",
            "Me montrer les nombres.",
            "Montrez-moi les nombres.",
            "Montre-moi les nombres.",
        "(question (clause be (subj (np stack (det the))) (comp (adj "
        "empty))))",
            "Est-ce que la pile est vide ?",
            "Est-ce que la pile est vide ?",
            "Est-ce que la pile est vide ?",
            "La pile est-elle vide ?",
            "La pile est-elle vide ?",
        "(question (clause be (subj (np number (det the) (plural))) (comp "
        "(adj big))))",
            "Est-ce que les nombres sont grands ?",
            "Est-ce que les nombres sont grands ?",
            "Est-ce que les nombres sont grands ?",
            "Les nombres sont-ils grands ?",
            "Les nombres sont-ils grands ?",
        "(question (clause be (subj (pronoun it)) (comp (adj empty))))",
            "Est-ce que cela est vide ?",
            "Est-ce que cela est vide ?",
            "Est-ce que cela est vide ?",
            "Cela est-il vide ?",
            "Cela est-il vide ?",
        "(question (clause mean (subj (pronoun you)) (obj (or (np stack (det "
        "the) (adj first)) (np stack (det the) (adj second))))))",
            "Est-ce que vous voulez dire la première pile ou la seconde "
            "pile ?",
            "Est-ce que tu veux dire la première pile ou la seconde pile ?",
            "Est-ce que vous voulez dire la première pile ou la seconde "
            "pile ?",
            "Voulez-vous dire la première pile ou la seconde pile ?",
            "Veux-tu dire la première pile ou la seconde pile ?",
        "(statement (clause go (subj 5) (tense past) (onto (np stack (det "
        "the)))))",
            "5 est allé sur la pile.",
            "5 est allé sur la pile.",
            "5 est allé sur la pile.",
            "5 est allé sur la pile.",
            "5 est allé sur la pile.",
        "(statement (clause fall (subj (np stack (det the))) (tense past)))",
            "La pile est tombée.",
            "La pile est tombée.",
            "La pile est tombée.",
            "La pile est tombée.",
            "La pile est tombée.",
        "(statement (clause be (subj (pronoun it)) (comp (adj empty))))",
            "Cela est vide.",
            "Cela est vide.",
            "Cela est vide.",
            "Cela est vide.",
            "Cela est vide.",
        "(command (clause help (obj (pronoun I))))",
            "Aidez-moi.",
            "Aide-moi.",
            "M'aider.",
            "Aidez-moi.",
            "Aide-moi.",
        "(command (clause help (obj (pronoun we))))",
            "Aidez-nous.",
            "Aide-nous.",
            "Nous aider.",
            "Aidez-nous.",
            "Aide-nous.",
        "(command (and (clause push (obj (pronoun it))) (clause pop)))",
            "Empilez-le et dépilez.",
            "Empile-le et dépile.",
            "L'empiler et dépiler.",
            "Empilez-le et dépilez.",
            "Empile-le et dépile.",
        "(question (clause have (subj (pronoun you)) (obj 5)))",
            "Est-ce que vous avez 5 ?",
            "Est-ce que tu as 5 ?",
            "Est-ce que vous avez 5 ?",
            "Avez-vous 5 ?",
            "As-tu 5 ?",
        "(question (clause have (subj (pronoun it)) (obj 5)))",
            "Est-ce qu'il a 5 ?",
            "Est-ce qu'il a 5 ?",
            "Est-ce qu'il a 5 ?",
            "A-t-il 5 ?",
            "A-t-il 5 ?",
        "(question (clause push (subj (pronoun I)) (obj 5) (modal can)))",
            "Est-ce que je peux empiler 5 ?",
            "Est-ce que je peux empiler 5 ?",
            "Est-ce que je peux empiler 5 ?",
            "Puis-je empiler 5 ?",
            "Puis-je empiler 5 ?",
        "(question (clause be (subj (pronoun it)) (on (np stack (det the)))))",
            "Est-ce que cela est sur la pile ?",
            "Est-ce que cela est sur la pile ?",
            "Est-ce que cela est sur la pile ?",
            "Cela est-il sur la pile ?",
            "Cela est-il sur la pile ?",
        NULL
    };
    struct dj_desc_style  style = { 0 };
    char                  said[256] = { 0 };
    struct dj_desc* const fr = d_desc_new(&dj_desc_fr);
    struct dj_desc* const en = d_desc_new(&dj_desc_en);

    (void)d_test_suite_test(_suite,
                            "French written as a style addresses and asks "
                            "(DS123 B); its gaps built (DS128 A)");
    D_TEST_CHECK(_suite,
                 ( (fr != NULL) &&
                   (en != NULL) ));
    d_internal_tests_desc_french_ways_are(_suite,
                                          fr,
                                          NULL,
                                          ways);

    // English the same whatever the address and asking
    const struct dj_desc_term* push = d_desc_term_read(
                                          en,
                                          "(command (clause push (obj 5)))",
                                          31u);
    d_desc_style_init(&style);
    style.address = (uint8_t)D_DESC_ADDRESS_FAMILIAR;
    style.asking  = (uint8_t)D_DESC_ASKING_INVERTED;
    said[0]       = '\0';
    (void)d_desc_say(en,
                     push,
                     &style,
                     said,
                     sizeof(said));
    D_TEST_CHECK_TEXT(_suite,
                      "push 5",
                      d_test_text_cstr(said),
                      d_test_text_cstr("Push 5."));

    d_desc_free(en);
    d_desc_free(fr);

    return;
}

/**
 * @brief A term read, folded (d_desc_fact) and written, against what it should
 *        be.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _term     the term, an s-expression.
 * @param[in]     _want     its fact, written.
 * @return 1 when it is, else 0.
 */
static int
d_internal_tests_desc_fact_is(
    struct dj_desc* _session,
    const char*     _term,
    const char*     _want
)
{
    char                       out[512] = { 0 };
    const struct dj_desc_term* term = d_desc_term_read(_session,
                                                       _term,
                                                       strlen(_term));

    // no term
    if (term == NULL)
    {
        return 0;
    }

    (void)d_desc_term_write(_session,
                            d_desc_fact(_session,
                                        term),
                            out,
                            sizeof(out));

    return (strcmp(out,
                   _want) == 0);
}

/**
 * @brief A sentence read, its meaning written, against what it should be.
 *
 * @param[in,out] _session   the session.
 * @param[in]     _sentence  the sentence.
 * @param[in]     _want      its meaning, written.
 * @return 1 when it is, else 0.
 */
static int
d_internal_tests_desc_reads(
    struct dj_desc* _session,
    const char*     _sentence,
    const char*     _want
)
{
    return (strcmp(d_internal_tests_desc_meaning(_session,
                                                 _sentence),
                   _want) == 0);
}

/**
 * @brief A term read and said, against what it should be.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _term     the term, an s-expression.
 * @param[in]     _want     what it says.
 * @return 1 when it is, else 0.
 */
static int
d_internal_tests_desc_says(
    struct dj_desc* _session,
    const char*     _term,
    const char*     _want
)
{
    char                       said[256] = { 0 };
    const struct dj_desc_term* term = d_desc_term_read(_session,
                                                       _term,
                                                       strlen(_term));

    return ( (term != NULL)                   &&
             (d_desc_say(_session,
                         term,
                         NULL,
                         said,
                         sizeof(said)) > 0u)  &&
             (strcmp(said,
                     _want) == 0) );
}

/**
 * @brief Whether each sentence of a list reads first with a part of its
 *        meaning and is written back as given (DS184 A's form).
 *
 * @param[in] _suite    the suite: a sentence read or written wrong noted.
 * @param[in] _session  the session.
 * @param[in] _said     triples, NULL-ended: a sentence, a part its first
 *                      reading's meaning holds, how the session writes it.
 * @return 1 when each is, else 0.
 */
static int
d_internal_tests_desc_said_back(
    struct dj_test_suite* _suite,
    struct dj_desc*       _session,
    const char* const*    _said
)
{
    int  all       = (_session != NULL);
    char was[1024] = { 0 };

    // each sentence: its first reading's part, and written back
    for (size_t i = 0;
         ( (_session != NULL) &&
           (_said[i] != NULL) );
         i += 3u)
    {
        int right = 0;

        (void)d_strcpy_s(was,
                         sizeof(was),
                         d_internal_tests_desc_meaning(_session,
                                                       _said[i]));
        right = (strstr(was,
                        _said[i + 1u]) != NULL) &&
                (d_internal_tests_desc_says(_session,
                                            was,
                                            _said[i + 2u]));

        // a sentence read or written wrong
        if (!right)
        {
            (void)d_test_suite_note(_suite,
                                    "%s: %s",
                                    _said[i],
                                    was);
        }

        all = all && right;
    }

    return all;
}

/*
d_tests_desc_french_need
  Need's infinitive in French, "avoir besoin de" (DS171 A).
  Tests the following:
  - English's "you need to push 5" written "Vous avez besoin d'empiler 5.",
    and asked with it; a thing's need, "you need the stack", "I need a
    file", "you needed the file", "do you need the stack?", written with
    avoir besoin de too, the thing as de takes it, "Vous avez besoin de la
    pile.", "J'ai besoin d'un fichier.", "Vous aviez besoin du fichier."
    (DS178 A)
  - "vous avez besoin d'empiler 5", "j'ai besoin de le dépiler" and "vous
    nécessitez d'empiler 5" read as need's infinitive; "vous avez besoin de
    la pile" and "vous nécessitez la pile" as a thing's need
*/
static void
d_tests_desc_french_need(
    struct dj_test_suite* _suite
)
{
    static const char* const written[] =
    {
        "you need to push 5",
            "Vous avez besoin d'empiler 5.",
        "do you need to push 5?",
            "Est-ce que vous avez besoin d'empiler 5 ?",
        "you need the stack",
            "Vous avez besoin de la pile.",
        "I need a file",
            "J'ai besoin d'un fichier.",
        "you needed the file",
            "Vous aviez besoin du fichier.",
        "do you need the stack?",
            "Est-ce que vous avez besoin de la pile ?",
        NULL
    };
    struct dj_desc* const en = d_desc_new(&dj_desc_en);
    struct dj_desc* const fr = d_desc_new(&dj_desc_fr);

    (void)d_test_suite_test(_suite,
                            "English's need to written in French with "
                            "avoir besoin de (DS171 A)");
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_french_from(en,
                                                   fr,
                                                   written));
    (void)d_test_suite_test(_suite,
                            "avoir besoin de and nécessiter read as need's "
                            "infinitive and a thing's need (DS178 A)");
    D_TEST_CHECK(_suite,
                 ( (fr != NULL)                                 &&
                   (d_internal_tests_desc_reads(
                        fr,
                        "vous avez besoin d'empiler 5",
                        "(statement (clause need (subj (pronoun you)) (to "
                        "(clause push (obj 5)))))"))            &&
                   (d_internal_tests_desc_reads(
                        fr,
                        "j'ai besoin de le dépiler",
                        "(statement (clause need (subj (pronoun I)) (to "
                        "(clause pop (obj (pronoun it))))))"))  &&
                   (d_internal_tests_desc_reads(
                        fr,
                        "vous nécessitez d'empiler 5",
                        "(statement (clause need (subj (pronoun you)) (to "
                        "(clause push (obj 5)))))"))            &&
                   (d_internal_tests_desc_reads(
                        fr,
                        "vous avez besoin de la pile",
                        "(statement (clause need (subj (pronoun you)) (obj "
                        "(np stack (det the)))))"))             &&
                   (d_internal_tests_desc_reads(
                        fr,
                        "vous nécessitez la pile",
                        "(statement (clause need (subj (pronoun you)) (obj "
                        "(np stack (det the)))))")) ));
    d_desc_free(en);
    d_desc_free(fr);

    return;
}

/*
d_tests_desc_french_to_forms
  French's infinitive after a verb in each of its forms (DS169 A).
  Tests the following:
  - English's "I will try to read the file", "did you try to open the
    file?", "can you try to stop?", "I wanted to save the file", "I do not
    want to delete the file" and "I would like to clear the stack", of its
    corpus, written in French: "J'essaierai de lire le fichier.", "Est-ce
    que vous avez essayé d'ouvrir le fichier ?", "Est-ce que vous pouvez
    essayer d'arrêter ?", a state's past in the imparfait, "Je voulais
    sauvegarder le fichier.", "Je ne veux pas supprimer le fichier.",
    "J'aimerais vider la pile."; a verb of moving's past with être, "Vous
    êtes venus empiler 5."; a modal's, "Vous devez commencer à dépiler.";
    a command's, "N'essayez pas d'empiler 5."
  - need's with avoir besoin in each, not nécessiter: "Vous aviez besoin
    d'empiler 5.", "Vous n'avez pas besoin d'empiler 5.", "Vous aurez
    besoin d'empiler 5."
  - "vous avez essayé d'empiler 5", "vous n'essayez pas d'empiler 5",
    "essayez-vous d'empiler 5 ?", "vous essaierez d'empiler 5", "vous
    pouvez essayer d'empiler 5", "vous êtes venus empiler 5", "aidez-moi à
    empiler 5", "permettez-moi d'empiler 5" and "ne lui permettez pas
    d'empiler 5" read as English's are; aller and an infinitive read first
    as the near future, English's be going to (DS204 A), "vous allez
    empiler 5", "vous n'allez pas empiler 5", before going to
*/
static void
d_tests_desc_french_to_forms(
    struct dj_test_suite* _suite
)
{
    static const char* const written[] =
    {
        "I will try to read the file",
            "J'essaierai de lire le fichier.",
        "did you try to open the file?",
            "Est-ce que vous avez essayé d'ouvrir le fichier ?",
        "can you try to stop?",
            "Est-ce que vous pouvez essayer d'arrêter ?",
        "I wanted to save the file",
            "Je voulais sauvegarder le fichier.",
        "I do not want to delete the file",
            "Je ne veux pas supprimer le fichier.",
        "I would like to clear the stack",
            "J'aimerais vider la pile.",
        "you came to push 5",
            "Vous êtes venus empiler 5.",
        "you must begin to pop",
            "Vous devez commencer à dépiler.",
        "do not try to push 5",
            "N'essayez pas d'empiler 5.",
        "you needed to push 5",
            "Vous aviez besoin d'empiler 5.",
        "you do not need to push 5",
            "Vous n'avez pas besoin d'empiler 5.",
        "you will need to push 5",
            "Vous aurez besoin d'empiler 5.",
        NULL
    };
    static const char* const read_as[] =
    {
        "vous avez essayé d'empiler 5",     "you tried to push 5",
        "vous n'essayez pas d'empiler 5",   "you do not try to push 5",
        "essayez-vous d'empiler 5 ?",       "do you try to push 5?",
        "vous essaierez d'empiler 5",       "you will try to push 5",
        "vous pouvez essayer d'empiler 5",  "you can try to push 5",
        "vous êtes venus empiler 5",        "you came to push 5",
        "aidez-moi à empiler 5",            "help me to push 5",
        "permettez-moi d'empiler 5",        "allow me to push 5",
        "ne lui permettez pas d'empiler 5", "do not allow it to push 5",
        "vous allez empiler 5",             "you are going to push 5",
        "vous n'allez pas empiler 5",       "you are not going to push 5",
        NULL
    };
    struct dj_desc* const en = d_desc_new(&dj_desc_en);
    struct dj_desc* const fr = d_desc_new(&dj_desc_fr);

    (void)d_test_suite_test(_suite,
                            "English's infinitive after a verb in each form "
                            "written in French (DS169 A)");
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_french_from(en,
                                                   fr,
                                                   written));
    (void)d_test_suite_test(_suite,
                            "French's infinitive in each form read as "
                            "English's is");
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_french_reads_as(fr,
                                                       en,
                                                       read_as));
    d_desc_free(en);
    d_desc_free(fr);

    return;
}

/*
d_tests_desc_french_to_ways
  French's commands with an infinitive and an object pronoun, and its
  questions with an infinitive asked inverted, in each way (DS169 A).
  Tests the following:
  - a command's object pronoun after the hyphen, me as moi, the pronoun of
    one given to for a verb whose line says obj=to: "Aidez-moi à
    dépiler.", "Aide-moi à dépiler.", "M'aider à dépiler."; "Permettez-lui
    de dépiler.", "Permets-lui de dépiler.", "Lui permettre de dépiler."
  - negated, the pronoun before the verb: "Ne m'aidez pas à dépiler.", "Ne
    pas m'aider à dépiler."
  - asked inverted by the person: "Essayez-vous de dépiler ?", "Essaies-tu
    de dépiler ?"; with a t where the verb ends in a vowel, "Essaie-t-il"
    (DS189 A), "A-t-il essayé", "Essaiera-t-il"; "Puis-je essayer
    d'arrêter ?"; need's with avoir besoin, "Avez-vous besoin de dépiler ?"
*/
static void
d_tests_desc_french_to_ways(
    struct dj_test_suite* _suite
)
{
    // each English sentence, then its meaning as written: formal and
    // marked, familiar, the infinitive; formal and inverted, familiar and
    // inverted
    static const char* const ways[] =
    {
        "help me to pop",
            "Aidez-moi à dépiler.",
            "Aide-moi à dépiler.",
            "M'aider à dépiler.",
            "Aidez-moi à dépiler.",
            "Aide-moi à dépiler.",
        "allow it to pop",
            "Permettez-lui de dépiler.",
            "Permets-lui de dépiler.",
            "Lui permettre de dépiler.",
            "Permettez-lui de dépiler.",
            "Permets-lui de dépiler.",
        "do not help me to pop",
            "Ne m'aidez pas à dépiler.",
            "Ne m'aide pas à dépiler.",
            "Ne pas m'aider à dépiler.",
            "Ne m'aidez pas à dépiler.",
            "Ne m'aide pas à dépiler.",
        "do you try to pop?",
            "Est-ce que vous essayez de dépiler ?",
            "Est-ce que tu essaies de dépiler ?",
            "Est-ce que vous essayez de dépiler ?",
            "Essayez-vous de dépiler ?",
            "Essaies-tu de dépiler ?",
        "does it try to pop?",
            "Est-ce qu'il essaie de dépiler ?",
            "Est-ce qu'il essaie de dépiler ?",
            "Est-ce qu'il essaie de dépiler ?",
            "Essaie-t-il de dépiler ?",
            "Essaie-t-il de dépiler ?",
        "did it try to pop?",
            "Est-ce qu'il a essayé de dépiler ?",
            "Est-ce qu'il a essayé de dépiler ?",
            "Est-ce qu'il a essayé de dépiler ?",
            "A-t-il essayé de dépiler ?",
            "A-t-il essayé de dépiler ?",
        "will it try to pop?",
            "Est-ce qu'il essaiera de dépiler ?",
            "Est-ce qu'il essaiera de dépiler ?",
            "Est-ce qu'il essaiera de dépiler ?",
            "Essaiera-t-il de dépiler ?",
            "Essaiera-t-il de dépiler ?",
        "can I try to stop?",
            "Est-ce que je peux essayer d'arrêter ?",
            "Est-ce que je peux essayer d'arrêter ?",
            "Est-ce que je peux essayer d'arrêter ?",
            "Puis-je essayer d'arrêter ?",
            "Puis-je essayer d'arrêter ?",
        "do you need to pop?",
            "Est-ce que vous avez besoin de dépiler ?",
            "Est-ce que tu as besoin de dépiler ?",
            "Est-ce que vous avez besoin de dépiler ?",
            "Avez-vous besoin de dépiler ?",
            "As-tu besoin de dépiler ?",
        NULL
    };
    struct dj_desc* const fr = d_desc_new(&dj_desc_fr);
    struct dj_desc* const en = d_desc_new(&dj_desc_en);

    (void)d_test_suite_test(_suite,
                            "French's commands with an infinitive and an "
                            "object pronoun, and its questions asked "
                            "inverted (DS169 A)");
    D_TEST_CHECK(_suite,
                 ( (fr != NULL) &&
                   (en != NULL) ));
    d_internal_tests_desc_french_ways_are(_suite,
                                          fr,
                                          en,
                                          ways);
    d_desc_free(en);
    d_desc_free(fr);

    return;
}

/**
 * @brief A French verb's form, by its .lex name.
 *
 * @param[in] _name  the name: "je", "fje", "participle".
 * @return the form; D_DESC_FORMS where French names none so.
 */
static unsigned
d_internal_tests_desc_fr_verb_form(
    const char* _name
)
{
    // each of French's forms, for the verb's of that name
    for (const struct dj_desc_form_spec* f = dj_desc_fr.forms;
         ( (f != NULL) &&
           (f->category != 0u) );
         ++f)
    {
        if ( (f->category == D_DESC_CATEGORY_VERB) &&
             (strcmp(f->name,
                     _name) == 0) )
        {
            return f->form;
        }
    }

    return D_DESC_FORMS;
}

/**
 * @brief A verb's form in each spelling, against what each should be.
 *
 * @param[in] _words  the lexicon.
 * @param[in] _verb   the verb's lemma.
 * @param[in] _form   the form's .lex name.
 * @param[in] _own    its own spelling.
 * @param[in] _other  its other; "" for none.
 * @return 1 when they are, else 0.
 */
static int
d_internal_tests_desc_spelled(
    const struct dj_desc_lexicon* _words,
    const char*                   _verb,
    const char*                   _form,
    const char*                   _own,
    const char*                   _other
)
{
    char                              own[64] = { 0 };
    char                              other[64] = { 0 };
    const int                         base = (strcmp(_form,
                                                     "base") == 0);
    const unsigned                    form =
        (base) ? D_DESC_WORD_FORM_BASE
               : d_internal_tests_desc_fr_verb_form(_form);
    const struct dj_desc_entry* const entry =
        d_desc_lexicon_find(_words,
                            _verb,
                            D_DESC_CATEGORY_VERB);

    (void)d_desc_lexicon_form(_words,
                              entry,
                              form,
                              own,
                              sizeof(own));

    return ( (entry != NULL)      &&
             (strcmp(own,
                     _own) == 0)  &&
             (d_desc_lexicon_form_other(_words,
                                        entry,
                                        form,
                                        other,
                                        sizeof(other)) ==
              strlen(_other))     &&
             (strcmp(other,
                     _other) == 0) );
}

/*
d_tests_desc_french_spelling
  French's -ayer verbs in both their spellings (DS173 A).
  Tests the following:
  - payer's forms in its own spelling, i before a mute e, and its other, y:
    "paie" and "paye", "paient" and "payent", "paierai" and "payerai", its
    subjunctive's "paie" and "paye"; none other where it spells a form one
    way: its nous, its imparfait, its participle, its lemma, an -er verb's
    je, envoyer's je that it lists; none for no lexicon, language or rules;
    D_DESC_SPELLING_OTHER is D_DESC_SPELLING_IZE
  - both spellings read, each to the same one meaning
  - its own written by default, its other where a style asks for it, in
    either address
*/
static void
d_tests_desc_french_spelling(
    struct dj_test_suite* _suite
)
{
    static const char words_text[] =
        "verb payer sense=pay\n"
        "verb empiler sense=push\n"
        "verb envoyer je=envoie sense=send\n";
    // each verb's form: its own spelling, then its other ("" for none)
    static const char* const spelled[] =
    {
        "payer",   "je",         "paie",     "paye",
        "payer",   "il",         "paie",     "paye",
        "payer",   "tu",         "paies",    "payes",
        "payer",   "ils",        "paient",   "payent",
        "payer",   "fje",        "paierai",  "payerai",
        "payer",   "fnous",      "paierons", "payerons",
        "payer",   "cil",        "paierait", "payerait",
        "payer",   "sje",        "paie",     "paye",
        "payer",   "imptu",      "paie",     "paye",
        "payer",   "nous",       "payons",   "",
        "payer",   "ije",        "payais",   "",
        "payer",   "participle", "payé",     "",
        "payer",   "base",       "payer",    "",
        "empiler", "je",         "empile",   "",
        "envoyer", "je",         "envoie",   "",
        NULL
    };
    // read in each spelling; its meaning; its address; written with its own
    // spelling and with its other
    static const char* const said_so[] =
    {
        "je paie 5",                "je paye 5",
            "(statement (clause pay (subj (pronoun I)) (obj 5)))",
            "vous",  "Je paie 5.",                "Je paye 5.",
        "ils essaient d'empiler 5", "ils essayent d'empiler 5",
            "(statement (clause try (subj (pronoun they)) (to (clause push "
            "(obj 5)))))",
            "vous",  "Ils essaient d'empiler 5.", "Ils essayent d'empiler 5.",
        "tu paieras 5",             "tu payeras 5",
            "(statement (clause pay (subj (pronoun you)) (obj 5) (tense "
            "future)))",
            "tu",    "Tu paieras 5.",             "Tu payeras 5.",
        "paie 5",                   "paye 5",
            "(command (clause pay (obj 5)))",
            "tu",    "Paie 5.",                   "Paye 5.",
        "paie 5",                   "paye 5",
            "(command (clause pay (obj 5)))",
            "vous",  "Payez 5.",                  "Payez 5.",
        "je réessaie",              "je réessaye",
            "(statement (clause retry (subj (pronoun I))))",
            "vous",  "Je réessaie.",              "Je réessaye.",
        NULL
    };
    struct dj_desc_lexicon* const words = d_desc_lexicon_new(&dj_desc_fr,
                                                             "spelling");
    struct dj_desc* const         fr    = d_desc_new(&dj_desc_fr);
    struct dj_desc_style          style;
    struct dj_desc_report         report = { 0 };
    struct dj_desc_entry          entry = { 0 };
    char                          said[256] = { 0 };
    int                           all = 1;

    (void)d_test_suite_test(_suite,
                            "payer's forms in its own spelling and its "
                            "other (DS173 A)");
    D_TEST_CHECK(_suite,
                 ( (words != NULL) &&
                   (d_desc_lexicon_load(words,
                                        words_text,
                                        strlen(words_text),
                                        NULL,
                                        0) == 0) ));

    // each verb's form, in each spelling
    for (size_t i = 0;
         ( (words != NULL) &&
           (spelled[i] != NULL) );
         i += 4u)
    {
        const int right = d_internal_tests_desc_spelled(words,
                                                        spelled[i],
                                                        spelled[i + 1u],
                                                        spelled[i + 2u],
                                                        spelled[i + 3u]);

        // a form spelled wrong
        if (!right)
        {
            (void)d_test_suite_note(_suite,
                                    "%s %s: not %s and %s",
                                    spelled[i],
                                    spelled[i + 1u],
                                    spelled[i + 2u],
                                    spelled[i + 3u]);
        }

        all = all && right;
    }

    D_TEST_CHECK(_suite,
                 all);
    entry.lemma    = "payer";
    entry.category = D_DESC_CATEGORY_VERB;
    D_TEST_CHECK(_suite,
                 ( (d_desc_lexicon_form_other(NULL,
                                              &entry,
                                              1u,
                                              said,
                                              sizeof(said)) == 0u)  &&
                   (d_desc_inflect_other(NULL,
                                         &entry,
                                         1u,
                                         said,
                                         sizeof(said)) == 0u)       &&
                   (d_desc_rules_form_other(NULL,
                                            &entry,
                                            1u,
                                            said,
                                            sizeof(said)) == 0u)    &&
                   (d_desc_inflect_other(&dj_desc_fr,
                                         &entry,
                                         d_internal_tests_desc_fr_verb_form(
                                             "je"),
                                         said,
                                         sizeof(said)) == 4u)       &&
                   (strcmp(said,
                           "paye") == 0)                            &&
                   (D_DESC_SPELLING_OTHER == D_DESC_SPELLING_IZE) ));

    (void)d_test_suite_test(_suite,
                            "both spellings read, each to the same one "
                            "meaning; its own written by default, its other "
                            "where a style asks for it");
    all = 1;

    // each sentence: read in each spelling, written in each
    for (size_t i = 0;
         ( (fr != NULL) &&
           (said_so[i] != NULL) );
         i += 6u)
    {
        for (int k = 0; k < 4; ++k)
        {
            const char* const read  = said_so[i + ((k < 2) ? 0u : 1u)];
            const int         other = ((k % 2) == 1);

            d_desc_style_init(&style);
            style.spelling = (uint8_t)(other ? D_DESC_SPELLING_OTHER
                                             : D_DESC_SPELLING_OWN);
            style.address  = (uint8_t)( (strcmp(said_so[i + 3u],
                                                "tu") == 0)
                                            ? D_DESC_ADDRESS_FAMILIAR
                                            : D_DESC_ADDRESS_FORMAL );
            // its meaning first: a report lasts until the session reads
            // again
            const int right = (d_internal_tests_desc_reads(
                                   fr,
                                   read,
                                   said_so[i + 2u]))               &&
                              (d_desc_read(fr,
                                           read,
                                           strlen(read),
                                           &report) == D_DESC_OK)  &&
                              (report.count == 1u)                 &&
                              (d_desc_say(fr,
                                          report.readings[0].meaning,
                                          &style,
                                          said,
                                          sizeof(said)) > 0u)      &&
                              (strcmp(said,
                                      said_so[i + (other ? 5u : 4u)]) ==
                               0);

            // a sentence read or written wrong
            if (!right)
            {
                (void)d_test_suite_note(_suite,
                                        "%s, %s spelling: %s",
                                        read,
                                        other ? "other" : "own",
                                        said);
            }

            all = all && right;
        }
    }

    D_TEST_CHECK(_suite,
                 all);
    d_desc_lexicon_free(words);
    d_desc_free(fr);

    return;
}

/*
d_tests_desc_french_stems
  French's -é?er, -oyer and -uyer verbs' stems, as French's rules make them
(DS176 A).
  Tests the following:
  - an é before its last syllable's consonants is è where a mute e follows,
    in the present, the imperative and the subjunctive ("gère", "gères",
    "gèrent", "suggère", "règlent", "protège", "pénètre"), and é where none
    does ("gérons", "gérez", "gérais", "géré"), the future's too ("gérerai")
  - -oyer's and -uyer's y is i there and in the future ("renvoie",
    "renvoient", "nettoie", "nettoierai", "nettoierait", "essuie"), y where
    no mute e follows ("renvoyons", "nettoyais"), and a future of its own
    where the line lists one ("renverrai")
  - the core's gérer, suggérer and renvoyer, whose lines list no forms, read
    and written so: "je gère la pile", "il suggère 5", "je renvoie le
    fichier"
*/
static void
d_tests_desc_french_stems(
    struct dj_test_suite* _suite
)
{
    static const char words_text[] =
        "verb gérer sense=handle\n"
        "verb suggérer sense=suggest\n"
        "verb régler sense=set\n"
        "verb protéger sense=protect\n"
        "verb pénétrer sense=enter\n"
        "verb renvoyer fje=renverrai sense=refer\n"
        "verb nettoyer sense=clean\n"
        "verb essuyer sense=wipe\n";
    // each verb's form, as the rules make it
    static const char* const made[] =
    {
        "gérer",    "je",         "gère",
        "gérer",    "tu",         "gères",
        "gérer",    "il",         "gère",
        "gérer",    "ils",        "gèrent",
        "gérer",    "imptu",      "gère",
        "gérer",    "sje",        "gère",
        "gérer",    "sils",       "gèrent",
        "gérer",    "nous",       "gérons",
        "gérer",    "vous",       "gérez",
        "gérer",    "ije",        "gérais",
        "gérer",    "fje",        "gérerai",
        "gérer",    "participle", "géré",
        "suggérer", "je",         "suggère",
        "régler",   "ils",        "règlent",
        "protéger", "je",         "protège",
        "protéger", "nous",       "protégeons",
        "pénétrer", "il",         "pénètre",
        "renvoyer", "je",         "renvoie",
        "renvoyer", "ils",        "renvoient",
        "renvoyer", "nous",       "renvoyons",
        "renvoyer", "fje",        "renverrai",
        "renvoyer", "sje",        "renvoie",
        "nettoyer", "je",         "nettoie",
        "nettoyer", "fje",        "nettoierai",
        "nettoyer", "cil",        "nettoierait",
        "nettoyer", "ije",        "nettoyais",
        "essuyer",  "je",         "essuie",
        NULL
    };
    // read, its meaning, and written back
    static const char* const said_so[] =
    {
        "je gère la pile",
            "(statement (clause handle (subj (pronoun I)) (obj (np stack "
            "(det the)))))",
            "Je gère la pile.",
        "il suggère 5",
            "(statement (clause suggest (subj (pronoun it)) (obj 5)))",
            "Il suggère 5.",
        "je renvoie le fichier",
            "(statement (clause refer (subj (pronoun I)) (obj (np file (det "
            "the)))))",
            "Je renvoie le fichier.",
        NULL
    };
    struct dj_desc_lexicon* const words = d_desc_lexicon_new(&dj_desc_fr,
                                                             "stems");
    struct dj_desc* const         fr    = d_desc_new(&dj_desc_fr);
    int                           all   = 1;

    (void)d_test_suite_test(_suite,
                            "an -é?er, -oyer or -uyer verb's stem, as the "
                            "rules make it (DS176 A)");
    D_TEST_CHECK(_suite,
                 ( (words != NULL) &&
                   (d_desc_lexicon_load(words,
                                        words_text,
                                        strlen(words_text),
                                        NULL,
                                        0) == 0) ));

    // each verb's form
    for (size_t i = 0;
         ( (words != NULL) &&
           (made[i] != NULL) );
         i += 3u)
    {
        const int right = d_internal_tests_desc_spelled(words,
                                                        made[i],
                                                        made[i + 1u],
                                                        made[i + 2u],
                                                        "");

        // a form made wrong
        if (!right)
        {
            (void)d_test_suite_note(_suite,
                                    "%s %s: not %s",
                                    made[i],
                                    made[i + 1u],
                                    made[i + 2u]);
        }

        all = all && right;
    }

    D_TEST_CHECK(_suite,
                 all);

    (void)d_test_suite_test(_suite,
                            "the core's gérer, suggérer and renvoyer read "
                            "and written so");
    all = 1;

    // each sentence: its meaning, and written back
    for (size_t i = 0;
         ( (fr != NULL) &&
           (said_so[i] != NULL) );
         i += 3u)
    {
        const int right = (d_internal_tests_desc_reads(fr,
                                                       said_so[i],
                                                       said_so[i + 1u])) &&
                          (d_internal_tests_desc_says(fr,
                                                      said_so[i + 1u],
                                                      said_so[i + 2u]));

        // a sentence read or written wrong
        if (!right)
        {
            (void)d_test_suite_note(_suite,
                                    "%s: not %s",
                                    said_so[i],
                                    said_so[i + 2u]);
        }

        all = all && right;
    }

    D_TEST_CHECK(_suite,
                 ( (fr != NULL) &&
                   (all) ));
    d_desc_lexicon_free(words);
    d_desc_free(fr);

    return;
}

/*
d_tests_desc_french_future_not
  French's future and conditional negated, and être's (DS177 A).
  Tests the following:
  - English's "you will not push 5", "you would not push 5", "you will push
    it", "you would not clear it", "the stack will not be empty", "the
    stack would be empty", "5 was on the stack" and "5 was not on the
    stack" written in French: "Vous n'empilerez pas 5.", "Vous
    n'empileriez pas 5.", "Vous l'empilerez.", "Vous ne le videriez pas.",
    "La pile ne sera pas vide.", "La pile serait vide.", "5 était sur la
    pile." and "5 n'était pas sur la pile."
  - "vous ne dépilerez pas", "vous ne le viderez pas" and "5 sera sur la
    pile" read as English's are
*/
static void
d_tests_desc_french_future_not(
    struct dj_test_suite* _suite
)
{
    static const char* const written[] =
    {
        "you will not push 5",          "Vous n'empilerez pas 5.",
        "you would not push 5",         "Vous n'empileriez pas 5.",
        "you will push it",             "Vous l'empilerez.",
        "you would not clear it",       "Vous ne le videriez pas.",
        "the stack will not be empty",  "La pile ne sera pas vide.",
        "the stack would be empty",     "La pile serait vide.",
        "5 was on the stack",           "5 était sur la pile.",
        "5 was not on the stack",       "5 n'était pas sur la pile.",
        NULL
    };
    static const char* const read_as[] =
    {
        "vous ne dépilerez pas",          "you will not pop",
        "vous ne le viderez pas",         "you will not clear it",
        "5 sera sur la pile",             "5 will be on the stack",
        NULL
    };
    struct dj_desc* const en = d_desc_new(&dj_desc_en);
    struct dj_desc* const fr = d_desc_new(&dj_desc_fr);

    (void)d_test_suite_test(_suite,
                            "English's future and conditional negated "
                            "written in French, and être's (DS177 A)");
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_french_from(en,
                                                   fr,
                                                   written));
    (void)d_test_suite_test(_suite,
                            "French's read as English's are");
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_french_reads_as(fr,
                                                       en,
                                                       read_as));
    d_desc_free(en);
    d_desc_free(fr);

    return;
}

/*
d_tests_desc_french_to_to
  An infinitive after an infinitive, by its verb's to= (DS182 A).
  Tests the following:
  - English's "I want to try to push 5" written "Je veux essayer d'empiler
    5."; "je veux essayer d'empiler 5" and "vous pouvez commencer à
    dépiler" read as English's want and can are
*/
static void
d_tests_desc_french_to_to(
    struct dj_test_suite* _suite
)
{
    static const char* const written[] =
    {
        "I want to try to push 5", "Je veux essayer d'empiler 5.",
        NULL
    };
    static const char* const read_as[] =
    {
        "je veux essayer d'empiler 5",     "I want to try to push 5",
        "vous pouvez commencer à dépiler", "you can begin to pop",
        NULL
    };
    struct dj_desc* const en = d_desc_new(&dj_desc_en);
    struct dj_desc* const fr = d_desc_new(&dj_desc_fr);

    (void)d_test_suite_test(_suite,
                            "an infinitive after an infinitive, written and "
                            "read (DS182 A)");
    D_TEST_CHECK(_suite,
                 ( (d_internal_tests_desc_french_from(en,
                                                      fr,
                                                      written)) &&
                   (d_internal_tests_desc_french_reads_as(fr,
                                                          en,
                                                          read_as)) ));
    d_desc_free(en);
    d_desc_free(fr);

    return;
}

// dj_tests_desc_french_card
//   struct: what one ruled card has French write and read: English's sentences
// and French's of their meanings, and French's and English's of the same.
struct dj_tests_desc_french_card
{
    const char*        what;      // the card, as a test's name
    const char* const* written;   // English, French, ..., NULL; or NULL
    const char* const* read_as;   // French, English, ..., NULL; or NULL
    const char* const* asked;     // English, French asked inverted, ...,
                                  // NULL; or NULL
};

// dj_internal_tests_desc_fr_se_written
//   constant: a verb said with its subject's own pronoun, before a vowel.
static const char* const dj_internal_tests_desc_fr_se_written[] =
{
    "the program stops",              "Le programme s'arrête.",
    "you do not want the program to stop",
    "Vous ne voulez pas que le programme s'arrête.",
    "the program stopped",            "Le programme s'est arrêté.",
    "the programs did not stop",      "Les programmes ne se sont pas arrêtés.",
    "the program will stop",          "Le programme s'arrêtera.",
    "you stopped the program",        "Vous avez arrêté le programme.",
    NULL
};

// dj_internal_tests_desc_fr_se_read
//   constant: the same, read.
static const char* const dj_internal_tests_desc_fr_se_read[] =
{
    "je m'arrête",                    "I stop",
    "les programmes s'arrêtent",      "the programs stop",
    "le programme ne s'arrêtera pas", "the program will not stop",
    NULL
};

// dj_internal_tests_desc_fr_he_written
//   constant: he and she, written il and elle in each form.
static const char* const dj_internal_tests_desc_fr_he_written[] =
{
    "he pops",                        "Il dépile.",
    "she pushes 5",                   "Elle empile 5.",
    "you see him",                    "Vous le voyez.",
    "you see her",                    "Vous la voyez.",
    "she is ready",                   "Elle est prête.",
    "she stops",                      "Elle s'arrête.",
    "you help him to push 5",         "Vous l'aidez à empiler 5.",
    NULL
};

// dj_internal_tests_desc_fr_he_read
//   constant: il and elle, read as it.
static const char* const dj_internal_tests_desc_fr_he_read[] =
{
    "il empile 5",                    "it pushes 5",
    "elle empile 5",                  "it pushes 5",
    "je la vois",                     "I see it",
    NULL
};

// dj_internal_tests_desc_fr_de_written
//   constant: a plural after de, with no des.
static const char* const dj_internal_tests_desc_fr_de_written[] =
{
    "you need numbers",               "Vous avez besoin de nombres.",
    "you do not need new numbers",
    "Vous n'avez pas besoin de nouveaux nombres.",
    "you need numbers and files",
    "Vous avez besoin de nombres et de fichiers.",
    "the files come from programs",   "Les fichiers viennent de programmes.",
    NULL
};

// dj_internal_tests_desc_fr_sum_written
//   constant: a sum's grouped part, by its operation's noun.
static const char* const dj_internal_tests_desc_fr_sum_written[] =
{
    "push 2 plus 3 times 4",          "Empilez 2 plus le produit de 3 et 4.",
    "push 10 minus 2 times 3",        "Empilez 10 moins le produit de 2 et 3.",
    "push 2 times the sum of 3 and 4",
    "Empilez 2 fois la somme de 3 et 4.",
    NULL
};

// dj_internal_tests_desc_fr_that_written
//   constant: what is said or thought, in each form.
static const char* const dj_internal_tests_desc_fr_that_written[] =
{
    "you said that the stack was empty",
    "Vous avez dit que la pile était vide.",
    "you did not say that the stack was empty",
    "Vous n'avez pas dit que la pile était vide.",
    "you knew that the stack was empty",
    "Vous saviez que la pile était vide.",
    "you will say that the stack is empty",
    "Vous direz que la pile est vide.",
    "you can say that the stack is empty",
    "Vous pouvez dire que la pile est vide.",
    "I do not think that the stack is empty",
    "Je ne pense pas que la pile est vide.",
    NULL
};

// dj_internal_tests_desc_fr_that_read
//   constant: the same, read.
static const char* const dj_internal_tests_desc_fr_that_read[] =
{
    "il pensait que la pile était vide",
    "it thought that the stack was empty",
    "vous diriez que la pile est vide",
    "you would say that the stack is empty",
    NULL
};

// dj_internal_tests_desc_fr_inverted_asked
//   constant: a present asked inverted, its t where the verb ends in a vowel.
static const char* const dj_internal_tests_desc_fr_inverted_asked[] =
{
    "does it push 5?",                "Empile-t-il 5 ?",
    "does it hold 5?",                "Tient-il 5 ?",
    "does the stack hold 5?",         "La pile tient-elle 5 ?",
    "does the program push it?",      "Le programme l'empile-t-il ?",
    "does the program begin to pop?", "Le programme commence-t-il à dépiler ?",
    "does it help you to push 5?",    "Vous aide-t-il à empiler 5 ?",
    "does the program help me to push 5?",
    "Le programme m'aide-t-il à empiler 5 ?",
    "does someone push 5?",           "Quelqu'un empile-t-il 5 ?",
    "does everyone stop?",            "Tout le monde s'arrête-t-il ?",
    "do you stop?",                   "Vous arrêtez-vous ?",
    "do you remember that the stack is empty?",
    "Vous rappelez-vous que la pile est vide ?",
    "does it have the file?",         "A-t-il le fichier ?",
    "what does it push?",             "Qu'empile-t-il ?",
    "do I push 5?",                   "Est-ce que j'empile 5 ?",
    NULL
};

// dj_internal_tests_desc_fr_inverted_read
//   constant: the same, read, the t left out or put where French has none too.
static const char* const dj_internal_tests_desc_fr_inverted_read[] =
{
    "contient-t-il 5 ?",              "does it contain 5?",
    "empile-il 5 ?",                  "does it push 5?",
    "la pile contient-elle 5 ?",      "does the stack contain 5?",
    "le programme commence-t-il à dépiler ?",
    "does the program begin to pop?",
    "vous rappelez-vous le fichier ?","do you remember the file?",
    "y a-t-il un fichier ?",          "is there a file?",
    NULL
};

// dj_internal_tests_desc_fr_turned_asked
//   constant: every clause asked inverted, its pronoun after its verb.
static const char* const dj_internal_tests_desc_fr_turned_asked[] =
{
    "was the stack empty?",           "La pile était-elle vide ?",
    "will it be empty?",              "Sera-t-il vide ?",
    "was 5 on the stack?",            "5 était-il sur la pile ?",
    "is the stack not empty?",        "La pile n'est-elle pas vide ?",
    "is it not empty?",               "Cela n'est-il pas vide ?",
    "did you not see the file?",      "N'avez-vous pas vu le fichier ?",
    "do you not see it?",             "Ne le voyez-vous pas ?",
    "does the program not stop?",     "Le programme ne s'arrête-t-il pas ?",
    "did the program stop?",          "Le programme s'est-il arrêté ?",
    "was the file deleted?",          "Le fichier a-t-il été supprimé ?",
    "do you think that the stack is empty?",
    "Pensez-vous que la pile est vide ?",
    "did you know that the stack was empty?",
    "Saviez-vous que la pile était vide ?",
    "can the stack hold 5?",          "La pile peut-elle tenir 5 ?",
    "can you push it?",               "Pouvez-vous l'empiler ?",
    "must the stack be empty?",       "La pile doit-elle être vide ?",
    "can I push 5?",                  "Puis-je empiler 5 ?",
    "can I not push it?",             "Ne puis-je pas l'empiler ?",
    "was there a file?",              "Y avait-il un fichier ?",
    "is there not a file?",           "N'y a-t-il pas de fichier ?",
    "did the program try to push 5?",
    "Le programme a-t-il essayé d'empiler 5 ?",
    "do you not need the file?",      "N'avez-vous pas besoin du fichier ?",
    "do you want the stack to be empty?",
    "Voulez-vous que la pile soit vide ?",
    "do I not push 5?",               "Est-ce que je n'empile pas 5 ?",
    NULL
};

// dj_internal_tests_desc_fr_turned_written
//   constant: the clauses French lacked: an object pronoun with not or after a
// modal, être after one, a passive negated or to come, and there is, each way.
static const char* const dj_internal_tests_desc_fr_turned_written[] =
{
    "you do not see it",              "Vous ne le voyez pas.",
    "you did not see it",             "Vous ne l'avez pas vu.",
    "you can push it",                "Vous pouvez l'empiler.",
    "you cannot push it",             "Vous ne pouvez pas l'empiler.",
    "the stack can be empty",         "La pile peut être vide.",
    "5 can be on the stack",          "5 peut être sur la pile.",
    "the file is not deleted",        "Le fichier n'est pas supprimé.",
    "the file will be deleted",       "Le fichier sera supprimé.",
    "there is not a file",            "Il n'y a pas de fichier.",
    "there was not a file",           "Il n'y avait pas de fichier.",
    "there will be a file",           "Il y aura un fichier.",
    "there can be a file",            "Il peut y avoir un fichier.",
    "you are not reading the file",
    "Vous n'êtes pas en train de lire le fichier.",
    NULL
};

// dj_internal_tests_desc_fr_turned_read
//   constant: a question asked inverted, read, with its mark or none; and a
// command said with the same words.
static const char* const dj_internal_tests_desc_fr_turned_read[] =
{
    "la pile n'était-elle pas vide ?","was the stack not empty?",
    "5 était-il sur la pile ?",       "was 5 on the stack?",
    "n'y avait-il pas de fichier ?",  "was there not a file?",
    "puis-je empiler 5 ?",            "can I push 5?",
    "le programme vous a-t-il aidé à empiler 5 ?",
    "did the program help you to push 5?",
    "vous voit-il ?",                 "does it see you?",
    "la pile le contient-elle ?",     "does the stack contain it?",
    "empile-t-il 5",                  "does it push 5?",
    "demain, empilerez-vous 5 ?",     "will you push 5 tomorrow?",
    "rappelez-vous le fichier",       "remember the file",
    NULL
};

// dj_internal_tests_desc_fr_own_written
//   constant: a noun in a phrase of another, its gender its own.
static const char* const dj_internal_tests_desc_fr_own_written[] =
{
    "the file on the stacks is empty", "Le fichier sur les piles est vide.",
    "the program on the stacks stops", "Le programme sur les piles s'arrête.",
    NULL
};

// dj_internal_tests_desc_fr_words_written
//   constant: a verb written with the word of its sense whose frames take
// what it has.
static const char* const dj_internal_tests_desc_fr_words_written[] =
{
    "you start to pop",               "Vous commencez à dépiler.",
    "start to pop",                   "Commencez à dépiler.",
    "I started to push 5",            "J'ai commencé à empiler 5.",
    "make me a box",                  "Fabriquez une boîte pour moi.",
    "you start the program",          "Vous démarrez le programme.",
    "the file was deleted by the program",
    "Le fichier a été supprimé par le programme.",
    NULL
};

// dj_internal_tests_desc_fr_words_read
//   constant: a passive with who does it, which any verb takes.
static const char* const dj_internal_tests_desc_fr_words_read[] =
{
    "le fichier a été supprimé par le programme",
    "the file was deleted by the program",
    "5 a été empilé sur la pile par le programme",
    "5 was pushed onto the stack by the program",
    NULL
};

// dj_internal_tests_desc_fr_other_written
//   constant: what one has another do, or tells it, the other a noun.
static const char* const dj_internal_tests_desc_fr_other_written[] =
{
    "you help the program to push 5", "Vous aidez le programme à empiler 5.",
    "I told the program to stop",     "J'ai dit au programme d'arrêter.",
    "you did not allow the program to push 5",
    "Vous n'avez pas permis au programme d'empiler 5.",
    "you will ask the program to pop",
    "Vous demanderez au programme de dépiler.",
    "you can teach the program to pop",
    "Vous pouvez enseigner au programme à dépiler.",
    "you would not help the program to pop",
    "Vous n'aideriez pas le programme à dépiler.",
    "tell the program to stop",       "Dites au programme d'arrêter.",
    "do not help the program to push 5",
    "N'aidez pas le programme à empiler 5.",
    "you want to help the program to push 5",
    "Vous voulez aider le programme à empiler 5.",
    "you want to help it to push 5",  "Vous voulez l'aider à empiler 5.",
    "you told the program that the stack is empty",
    "Vous avez dit au programme que la pile est vide.",
    "do not tell it that the stack is empty",
    "Ne lui dites pas que la pile est vide.",
    "you tried to push 5",            "Vous avez essayé d'empiler 5.",
    NULL
};

// dj_internal_tests_desc_fr_other_read
//   constant: the same read, in the imparfait and inverted too.
static const char* const dj_internal_tests_desc_fr_other_read[] =
{
    "vous disiez au programme d'arrêter", "you told the program to stop",
    "ne dites pas au programme d'arrêter", "do not tell the program to stop",
    "vous voulez dire au programme que la pile est vide",
    "you want to tell the program that the stack is empty",
    "l'avez-vous aidé à empiler 5 ?", "did you help it to push 5?",
    NULL
};

// dj_internal_tests_desc_fr_other_asked
//   constant: the same asked inverted.
static const char* const dj_internal_tests_desc_fr_other_asked[] =
{
    "did you help the program to push 5?",
    "Avez-vous aidé le programme à empiler 5 ?",
    "did you not tell the program to stop?",
    "N'avez-vous pas dit au programme d'arrêter ?",
    "can the program help it to push 5?",
    "Le programme peut-il l'aider à empiler 5 ?",
    NULL
};

// dj_internal_tests_desc_fr_give_written
//   constant: one given to, a pronoun before the verb, and the thing.
static const char* const dj_internal_tests_desc_fr_give_written[] =
{
    "you show me the stack",          "Vous me montrez la pile.",
    "you gave him 5",                 "Vous lui avez donné 5.",
    "I gave you the file",            "Je vous ai donné le fichier.",
    "I want to show you the stack",   "Je veux vous montrer la pile.",
    "show me the stack",              "Montrez-moi la pile.",
    "show them the stack",            "Montrez-leur la pile.",
    "do not give him the file",       "Ne lui donnez pas le fichier.",
    "show it to them",                "Montrez-le-leur.",
    "give it to me",                  "Donnez-le-moi.",
    "you show the program the stack", "Vous montrez la pile au programme.",
    NULL
};

// dj_internal_tests_desc_fr_give_read
//   constant: the same read, and after the thing.
static const char* const dj_internal_tests_desc_fr_give_read[] =
{
    "vous me montrez la pile",        "you show me the stack",
    "vous leur montrerez la pile",    "you will show the stack to them",
    "ne me montrez pas la pile",      "do not show me the stack",
    "montrez-eux la pile",            "show them the stack",
    "vous lui avez donné 5",          "you gave it 5",
    "vous montrez la pile à moi",     "you show me the stack",
    NULL
};

// dj_internal_tests_desc_fr_give_asked
//   constant: the same asked inverted.
static const char* const dj_internal_tests_desc_fr_give_asked[] =
{
    "can you show me the stack?",     "Pouvez-vous me montrer la pile ?",
    NULL
};

// dj_internal_tests_desc_fr_make_written
//   constant: what one makes, lets or sees another do, and what one makes,
// leaves, keeps or finds a thing.
static const char* const dj_internal_tests_desc_fr_make_written[] =
{
    "make the program stop",          "Faites arrêter le programme.",
    "you made the program push 5",    "Vous avez fait empiler 5 au programme.",
    "you do not make it stop",        "Vous ne le faites pas arrêter.",
    "make it push 5",                 "Faites-lui empiler 5.",
    "I want to make the program stop", "Je veux faire arrêter le programme.",
    "you let the program push 5",     "Vous laissez le programme empiler 5.",
    "do not let it pop",              "Ne le laissez pas dépiler.",
    "you see the program push 5",     "Vous voyez le programme empiler 5.",
    "I heard it stop",                "Je l'ai entendu arrêter.",
    "make the stack empty",           "Rendez la pile vide.",
    "you left it empty",              "Vous l'avez laissé vide.",
    "keep the stack empty",           "Gardez la pile vide.",
    "I found the stack empty",        "J'ai trouvé la pile vide.",
    "you will not keep the stack empty", "Vous ne garderez pas la pile vide.",
    "I want to keep the stack empty", "Je veux garder la pile vide.",
    NULL
};

// dj_internal_tests_desc_fr_make_read
//   constant: the same read.
static const char* const dj_internal_tests_desc_fr_make_read[] =
{
    "faites empiler 5 au programme",  "make the program push 5",
    "vous le faites arrêter",         "you make it stop",
    "laissez la pile vide",           "leave the stack empty",
    "vous rendez la pile vide",       "you make the stack empty",
    "rendez la pile",                 "return the stack",
    "vous laissez la pile",           "you leave the stack",
    "faites-le empiler 5",            "make it push 5",
    NULL
};

// dj_internal_tests_desc_fr_make_asked
//   constant: the same asked inverted.
static const char* const dj_internal_tests_desc_fr_make_asked[] =
{
    "did the program make it push 5?",
    "Le programme lui a-t-il fait empiler 5 ?",
    "did you leave the stack empty?", "Avez-vous laissé la pile vide ?",
    NULL
};

// dj_internal_tests_desc_fr_new_written
//   constant: three words English took last, in French.
static const char* const dj_internal_tests_desc_fr_new_written[] =
{
    "I am sorry",                     "Je suis désolé.",
    "did you enjoy the test?",
    "Est-ce que vous avez apprécié le test ?",
    "you wonder",                     "Vous vous demandez.",
    "I wonder about the test",        "Je m'interroge sur le test.",
    NULL
};

// dj_internal_tests_desc_fr_new_read
//   constant: the same read.
static const char* const dj_internal_tests_desc_fr_new_read[] =
{
    "nous sommes désolés",            "we are sorry",
    "vous appréciez le test",         "you enjoy the test",
    "je m'interroge sur la pile",     "I wonder about the stack",
    NULL
};

// dj_internal_tests_desc_fr_ing_written
//   constant: what English says with an -ing form, after the verb's word; what
// one keeps doing, one goes on doing; and what one stops to do, apart.
static const char* const dj_internal_tests_desc_fr_ing_written[] =
{
    "stop pushing 5",                 "Arrêtez d'empiler 5.",
    "stop to push 5",                 "Arrêtez-vous pour empiler 5.",
    "continue pushing 5",             "Continuez à empiler 5.",
    "keep pushing 5",                 "Continuez à empiler 5.",
    "start popping",                  "Commencez à dépiler.",
    "you finished pushing 5",         "Vous avez fini d'empiler 5.",
    "I like pushing 5",               "J'aime empiler 5.",
    "I love popping",                 "J'adore dépiler.",
    "I hate popping",                 "Je déteste dépiler.",
    "do not stop pushing 5",          "N'arrêtez pas d'empiler 5.",
    "it will stop pushing 5",         "Il arrêtera d'empiler 5.",
    "I want to stop pushing 5",       "Je veux arrêter d'empiler 5.",
    "stop trying to push 5",          "Arrêtez d'essayer d'empiler 5.",
    "stop the program",               "Arrêtez le programme.",
    NULL
};

// dj_internal_tests_desc_fr_ing_read
//   constant: the same read: as English's -ing form where the verb takes that
// alone, and as its infinitive where it takes either.
static const char* const dj_internal_tests_desc_fr_ing_read[] =
{
    "arrêtez d'empiler 5",            "stop pushing 5",
    "arrêtez-vous pour empiler 5",    "stop to push 5",
    "vous avez arrêté d'empiler 5",   "you stopped pushing 5",
    "finissez d'empiler 5",           "finish pushing 5",
    "continuez à empiler 5",          "continue to push 5",
    "j'adore dépiler",                "I love to pop",
    NULL
};

// dj_internal_tests_desc_fr_ing_asked
//   constant: the same asked inverted.
static const char* const dj_internal_tests_desc_fr_ing_asked[] =
{
    "did you stop pushing 5?",        "Avez-vous arrêté d'empiler 5 ?",
    NULL
};

// dj_internal_tests_desc_fr_phrase_written
//   constant: the phrases any verb may take, at a thing à and at a person
// chez (DS221 A).
static const char* const dj_internal_tests_desc_fr_phrase_written[] =
{
    "you stop at the end",            "Vous vous arrêtez à la fin.",
    "5 is at the end",                "5 est à la fin.",
    "the file is at the top of the list",
    "Le fichier est au sommet de la liste.",
    "you stop at the user",           "Vous vous arrêtez chez l'utilisateur.",
    "you stop at me",                 "Vous vous arrêtez chez moi.",
    "push 5 with the program",        "Empilez 5 avec le programme.",
    "push 5 for me",                  "Empilez 5 pour moi.",
    "wait until the test",            "Attendez jusqu'au test.",
    "it stops near the box",          "Il s'arrête près de la boîte.",
    "the file stops in the folder",   "Le fichier s'arrête dans le dossier.",
    "push 5 at the end",              "Empilez 5 à la fin.",
    NULL
};

// dj_internal_tests_desc_fr_phrase_read
//   constant: the same read.
static const char* const dj_internal_tests_desc_fr_phrase_read[] =
{
    "empilez 5 pendant le test",      "push 5 during the test",
    "vous arrêtez à la fin",          "you stop at the end",
    "empilez 5 sans le programme",    "push 5 without the program",
    "attendez jusqu'aux tests",       "wait until the tests",
    "il y a 5 à la fin",              "there is 5 at the end",
    NULL
};

// dj_internal_tests_desc_fr_asked_written
//   constant: who, what, which, how many, when and where, and a clause about
// a noun, in each form (DS222 A).
static const char* const dj_internal_tests_desc_fr_asked_written[] =
{
    "who wrote the file?",            "Qui a écrit le fichier ?",
    "what was on the stack?",         "Qu'est-ce qui était sur la pile ?",
    "who is the owner?",              "Qui est le propriétaire ?",
    "which test fails?",              "Quel test échoue ?",
    "which files did you open?",
    "Quels fichiers est-ce que vous avez ouverts ?",
    "how many files did you open?",
    "Combien de fichiers est-ce que vous avez ouverts ?",
    "how many tests failed?",         "Combien de tests ont échoué ?",
    "what had you pushed?",           "Qu'est-ce que vous aviez empilé ?",
    "what was deleted?",              "Qu'est-ce qui a été supprimé ?",
    "who did not push 5?",            "Qui n'a pas empilé 5 ?",
    "what size is it?",               "De quelle taille est-elle ?",
    "how full is the stack?", "À quel point est-ce que la pile est pleine ?",
    "when was the file saved?",
    "Quand est-ce que le fichier a été sauvegardé ?",
    "why is the stack empty?",        "Pourquoi est-ce que la pile est vide ?",
    "where was the file?",            "Où était le fichier ?",
    "what was the top?",              "Quel était le sommet ?",
    "whose stack is empty?",          "La pile de qui est vide ?",
    "the files that were saved are big",
    "Les fichiers qui ont été sauvegardés sont grands.",
    "the boxes that do not hold 5",   "Les boîtes qui ne tiennent pas 5.",
    "the numbers that you pushed onto the stack",
    "Les nombres que vous avez empilés sur la pile.",
    "the stack whose top is 5 is empty",
    "La pile dont le sommet est 5 est vide.",
    "the place where I pushed 5 is here", "L'endroit où j'ai empilé 5 est ici.",
    "the number on top of the stack is 5",
    "Le nombre au sommet de la pile est 5.",
    "which one?",                     "Lequel ?",
    NULL
};

// dj_internal_tests_desc_fr_asked_read
//   constant: the same read.
static const char* const dj_internal_tests_desc_fr_asked_read[] =
{
    "qui a empilé 5 ?",               "who pushed 5?",
    "qui êtes-vous ?",                "who are you?",
    "quels fichiers avez-vous ouverts ?", "which files did you open?",
    "combien de nombres contient la pile ?",
    "how many numbers does the stack contain?",
    "quelle taille a la pile ?",      "what size is the stack?",
    "quand avez-vous empilé 5 ?",     "when did you push 5?",
    "combien y en a-t-il ?",          "how many are there?",
    "qu'est-ce qui n'a pas été supprimé ?", "what was not deleted?",
    "quel est le nombre au sommet ?", "what is the number on top?",
    NULL
};

// dj_internal_tests_desc_fr_asked_asked
//   constant: the same asked inverted.
static const char* const dj_internal_tests_desc_fr_asked_asked[] =
{
    "which file did you open?",       "Quel fichier avez-vous ouvert ?",
    "why did the test fail?",         "Pourquoi le test a-t-il échoué ?",
    "what do you hold?",              "Que tenez-vous ?",
    NULL
};

// dj_internal_tests_desc_fr_perfect_written
//   constant: the perfect and the progressive, in each tense and after a
// modal (DS222 A).
static const char* const dj_internal_tests_desc_fr_perfect_written[] =
{
    "you have pushed 5",              "Vous avez empilé 5.",
    "you had not pushed 5",           "Vous n'aviez pas empilé 5.",
    "had it stopped?",                "Est-ce qu'il s'était arrêté ?",
    "you would have pushed 5",        "Vous auriez empilé 5.",
    "you must have pushed 5",         "Vous devez avoir empilé 5.",
    "if the stack had been empty, I would have pushed 5",
    "Si la pile avait été vide, j'aurais empilé 5.",
    "the stack has been empty",       "La pile a été vide.",
    "5 had been pushed",              "5 avait été empilé.",
    "5 is being pushed",              "5 est en train d'être empilé.",
    "you were not pushing 5",         "Vous n'étiez pas en train d'empiler 5.",
    "you will be pushing 5",          "Vous serez en train d'empiler 5.",
    "you have been pushing 5",        "Vous avez été en train d'empiler 5.",
    "I am trying to push 5",          "Je suis en train d'essayer d'empiler 5.",
    "had you finished pushing 5?", "Est-ce que vous aviez fini d'empiler 5 ?",
    "who has pushed 5?",              "Qui a empilé 5 ?",
    "which numbers have been pushed?", "Quels nombres ont été empilés ?",
    "the numbers that I have not pushed",
    "Les nombres que je n'ai pas empilés.",
    "you might pop",                  "Vous pourriez dépiler.",
    "the stack used to be empty",     "La pile était vide.",
    NULL
};

// dj_internal_tests_desc_fr_perfect_read
//   constant: the same read.
static const char* const dj_internal_tests_desc_fr_perfect_read[] =
{
    "j'avais empilé 5",               "I had pushed 5",
    "la pile a été vide",             "the stack has been empty",
    "vous étiez en train d'empiler 5", "you were pushing 5",
    "vous l'aviez empilé",            "you had pushed it",
    NULL
};

// dj_internal_tests_desc_fr_perfect_asked
//   constant: the same asked inverted.
static const char* const dj_internal_tests_desc_fr_perfect_asked[] =
{
    "had you pushed 5?",              "Aviez-vous empilé 5 ?",
    "had the stack been empty?",      "La pile avait-elle été vide ?",
    "is 5 being pushed?",             "5 est-il en train d'être empilé ?",
    NULL
};

// dj_internal_tests_desc_fr_when_written
//   constant: when and how often, in its place beside the verb (DS222 A).
static const char* const dj_internal_tests_desc_fr_when_written[] =
{
    "the stack is always empty",      "La pile est toujours vide.",
    "the stack is never empty",       "La pile n'est jamais vide.",
    "I never push 5",                 "Je n'empile jamais 5.",
    "I have never pushed 5",          "Je n'ai jamais empilé 5.",
    "I have already pushed 5",        "J'ai déjà empilé 5.",
    "you have not pushed 5 yet",      "Vous n'avez pas encore empilé 5.",
    "the stack is still empty",       "La pile est encore vide.",
    "is the stack still empty?",      "Est-ce que la pile est encore vide ?",
    "the file must still be saved",   "Le fichier doit encore être sauvegardé.",
    "the test often fails",           "Le test échoue souvent.",
    "you usually push 5",             "Vous empilez habituellement 5.",
    "you now push 5",                 "Vous empilez maintenant 5.",
    "you also pushed 5",              "Vous avez aussi empilé 5.",
    "first push 5",                   "Empilez 5 d'abord.",
    "the stack has never been empty", "La pile n'a jamais été vide.",
    "I do not delete files",          "Je ne supprime pas de fichiers.",
    "I never delete files",           "Je ne supprime jamais de fichiers.",
    "do not delete a file",           "Ne supprimez pas de fichier.",
    "it is not a file",               "Cela n'est pas un fichier.",
    NULL
};

// dj_internal_tests_desc_fr_when_read
//   constant: the same read.
static const char* const dj_internal_tests_desc_fr_when_read[] =
{
    "la pile n'est plus vide",        "the stack is no longer empty",
    "la pile est-elle toujours vide ?", "is the stack still empty?",
    "la pile est-elle vide maintenant ?", "is the stack empty now?",
    "vous avez toujours empilé 5",    "you always pushed 5",
    "maintenant, la pile est vide",   "now the stack is empty",
    "vous empilez toujours 5",        "you always push 5",
    "la pile contient-elle encore 5 ?", "does the stack still contain 5?",
    "je n'ai pas de fichier",         "I do not have a file",
    "la pile ne tient pas de nombres", "the stack does not hold numbers",
    NULL
};

// dj_internal_tests_desc_fr_counts_written
//   constant: quantities, none and all, what one has, and numbers (DS222 A).
static const char* const dj_internal_tests_desc_fr_counts_written[] =
{
    "most of the numbers are 5",      "La plupart des nombres sont 5.",
    "both files are open",            "Les deux fichiers sont ouverts.",
    "either file is open",            "L'un ou l'autre fichier est ouvert.",
    "neither file is open",           "Aucun des deux fichiers n'est ouvert.",
    "none of the numbers is 5",       "Aucun des nombres n'est 5.",
    "each of them is empty",          "Chacun d'entre eux est vide.",
    "few numbers are on the stack",   "Peu de nombres sont sur la pile.",
    "much memory is free",            "Beaucoup de mémoire est libre.",
    "some user opens the file",       "Quelque utilisateur ouvre le fichier.",
    "is any file open?",              "Est-ce qu'un fichier est ouvert ?",
    "there are not any numbers on the stack",
    "Il n'y a pas de nombres sur la pile.",
    "not all files are open",
    "Ce ne sont pas tous les fichiers qui sont ouverts.",
    "everything is ready",            "Tout est prêt.",
    "I saved everything",             "J'ai tout sauvegardé.",
    "nothing is on the stack",        "Rien n'est sur la pile.",
    "nobody pushed 5",                "Personne n'a empilé 5.",
    "I pushed nothing",               "Je n'ai rien empilé.",
    "I see nobody",                   "Je ne vois personne.",
    "there isn't anything on the stack", "Il n'y a rien sur la pile.",
    "do not push anything",           "N'empilez rien.",
    "only a user may open the file",
    "Seul un utilisateur peut ouvrir le fichier.",
    "only users open the file", "Seuls des utilisateurs ouvrent le fichier.",
    "push only 5",                    "Empilez seulement 5.",
    "the stack's top is 5",           "Le sommet de la pile est 5.",
    "no function's body is empty",    "Le corps d'aucune fonction n'est vide.",
    "the top of it is 5",             "Son sommet est 5.",
    "she pushed her number",          "Elle a empilé son nombre.",
    "whose stack did you pop?", "La pile de qui est-ce que vous avez dépilée ?",
    "whose stack is empty?",          "La pile de qui est vide ?",
    "the biggest box is here",        "La boîte la plus grande est ici.",
    "the box is the biggest of the files",
    "La boîte est la plus grande des fichiers.",
    "the box holds at least one number", "La boîte tient au moins un nombre.",
    "the box holds between 3 and 5 numbers",
    "La boîte tient entre 3 et 5 nombres.",
    "the box holds more than 5",      "La boîte tient plus de 5.",
    "2 copies of the file are open",  "Deux copies du fichier sont ouvertes.",
    "names of files are short",       "Des noms de fichiers sont courts.",
    "is there a 5 on the stack?",     "Est-ce qu'il y a un 5 sur la pile ?",
    "is 5 one of the numbers?",       "Est-ce que 5 est l'un des nombres ?",
    "push 5 three times",             "Empilez 5 trois fois.",
    "pop one time",                   "Dépilez une fois.",
    "push 1 to 5",                    "Empilez de 1 à 5.",
    "push the top plus 1",            "Empilez le sommet plus 1.",
    "pop the top element",            "Dépilez l'élément du sommet.",
    NULL
};

// dj_internal_tests_desc_fr_counts_read
//   constant: the same read.
static const char* const dj_internal_tests_desc_fr_counts_read[] =
{
    "aucune des piles n'est vide",    "none of the stacks is empty",
    "l'une des piles est vide",       "one of the stacks is empty",
    "n'importe quel utilisateur ouvre le fichier", "any user opens the file",
    "la boîte ne contient que des nombres", "the box contains only numbers",
    "le plus grand nombre est 5",     "the biggest number is 5",
    "la pile ne contient rien",       "the stack contains nothing",
    "qui n'a rien empilé ?",          "who pushed nothing?",
    "je n'ai empilé aucun nombre",    "I pushed no number",
    "la ligne 5 est vide",            "the line 5 is empty",
    "la pile de qui avez-vous dépilée ?", "whose stack did you pop?",
    NULL
};

// dj_internal_tests_desc_fr_something_written
//   constant: a pronoun after its verb as a noun is, something, everyone (DS222
// A).
static const char* const dj_internal_tests_desc_fr_something_written[] =
{
    "I pushed something",             "J'ai empilé quelque chose.",
    "have you pushed anything?", "Est-ce que vous avez empilé quelque chose ?",
    "I see someone",                  "Je vois quelqu'un.",
    "I see everyone",                 "Je vois tout le monde.",
    "I pushed this",                  "J'ai empilé ceci.",
    "I did not see anyone",           "Je n'ai vu personne.",
    NULL
};

// dj_internal_tests_desc_fr_something_read
//   constant: the same read.
static const char* const dj_internal_tests_desc_fr_something_read[] =
{
    "la pile contient-elle quelque chose ?",
    "does the stack contain something?",
    NULL
};

// dj_internal_tests_desc_fr_under_written
//   constant: a question said under a verb, in each of its words (DS222 A).
static const char* const dj_internal_tests_desc_fr_under_written[] =
{
    "tell me whether the stack is empty", "Dites-moi si la pile est vide.",
    "tell me what is on top",         "Dites-moi ce qui est au sommet.",
    "tell me what you pushed",        "Dites-moi ce que vous avez empilé.",
    "tell me which number you pushed",
    "Dites-moi quel nombre vous avez empilé.",
    "tell me how many numbers are on the stack",
    "Dites-moi combien de nombres sont sur la pile.",
    "tell me who opened the file",    "Dites-moi qui a ouvert le fichier.",
    "tell me where it is",            "Dites-moi où il est.",
    "tell me why it failed",          "Dites-moi pourquoi il a échoué.",
    "tell me how it works",           "Dites-moi comment il travaille.",
    "tell me how big the stack is",
    "Dites-moi à quel point la pile est grande.",
    "do you know what the stack holds?",
    "Est-ce que vous savez ce que la pile tient ?",
    "I want to know whether the stack is empty",
    "Je veux savoir si la pile est vide.",
    "we wondered what the stack holds",
    "Nous nous sommes demandé ce que la pile tient.",
    "I was told that the stack is empty", "On m'a dit que la pile est vide.",
    "you are told to stop",           "On vous dit d'arrêter.",
    "I want you to show me the stack",
    "Je veux que vous me montriez la pile.",
    NULL
};

// dj_internal_tests_desc_fr_under_read
//   constant: the same read.
static const char* const dj_internal_tests_desc_fr_under_read[] =
{
    "savez-vous ce que contient la pile ?",
    "do you know what the stack contains?",
    "dites-moi où est le fichier",    "tell me where the file is",
    "je me demande ce qui est au sommet", "I wonder what is on top",
    NULL
};

// dj_internal_tests_desc_fr_joined_written
//   constant: clauses and complements joined, what is called and taken as,
// two pronouns, and a reflexive verb in each tense (DS222 A).
static const char* const dj_internal_tests_desc_fr_joined_written[] =
{
    "the file is open or saved",      "Le fichier est ouvert ou sauvegardé.",
    "the box is full but not saved",
    "La boîte est pleine mais pas sauvegardée.",
    "the file is neither open nor saved",
    "Le fichier n'est ni ouvert ni sauvegardé.",
    "it can push and pop",            "Il peut empiler et dépiler.",
    "the box must be open or hold 9 numbers",
    "La boîte doit être ouverte ou tenir neuf nombres.",
    "when the stack is empty or it holds 5, pop",
    "Quand la pile est vide ou elle tient 5, dépilez.",
    "stop unless it is full or it holds 9 numbers",
    "Arrêtez-vous à moins qu'il soit plein ou qu'il tienne neuf nombres.",
    "push 6 and what is on top?", "Empilez 6 ; qu'est-ce qui est au sommet ?",
    "is the file saved as text?",
    "Est-ce que le fichier est sauvegardé comme texte ?",
    "save it as a file",              "Sauvegardez-le comme un fichier.",
    "arrange the files by name",      "Arrangez les fichiers par nom.",
    "it was called the top",          "Il a été nommé le sommet.",
    "the file has to be saved",       "Le fichier doit être sauvegardé.",
    "stop being empty",               "Arrêtez d'être vide.",
    "want the program to stop",       "Veuillez que le programme s'arrête.",
    "get me a number",                "Obtenez un nombre pour moi.",
    "take the top off",               "Enlevez le sommet.",
    "put the box down",               "Posez la boîte.",
    "I give it to you",               "Je vous le donne.",
    "you can give it to me",          "Vous pouvez me le donner.",
    "he shows me to them",            "Il me montre à eux.",
    "I remembered to push 5",         "Je me suis rappelé d'empiler 5.",
    "we prepared to push 5",          "Nous nous sommes préparés à empiler 5.",
    "I must remember to push 5",      "Je dois me rappeler d'empiler 5.",
    NULL
};

// dj_internal_tests_desc_fr_joined_read
//   constant: the same read.
static const char* const dj_internal_tests_desc_fr_joined_read[] =
{
    "je veux m'arrêter",              "I want to stop",
    "vous empilez 5 depuis hier",     "you push 5 since yesterday",
    "parlez de nombres",              "speak about numbers",
    "s'il vous plaît, empilez 5",     "push 5",
    "et la pile est-elle vide ?",     "is the stack empty?",
    "vous nous les montrez",          "you show them to us",
    "il s'appelle le sommet",         "it is called the top",
    NULL
};

// dj_internal_tests_desc_french_cards
//   constant: the cards, in the order they were built.
static const struct dj_tests_desc_french_card
    dj_internal_tests_desc_french_cards[] =
{
    { "French's own-subject pronoun before a vowel (DS190 A)",
      dj_internal_tests_desc_fr_se_written,
      dj_internal_tests_desc_fr_se_read,
      NULL },
    { "a plural after de, with no des (DS194 A)",
      dj_internal_tests_desc_fr_de_written,
      NULL,
      NULL },
    { "a sum's grouped part by its operation's noun (DS198 A)",
      dj_internal_tests_desc_fr_sum_written,
      NULL,
      NULL },
    { "he and she written il and elle, and read as it (DS191 A)",
      dj_internal_tests_desc_fr_he_written,
      dj_internal_tests_desc_fr_he_read,
      NULL },
    { "what is said or thought in each form (DS192 A)",
      dj_internal_tests_desc_fr_that_written,
      dj_internal_tests_desc_fr_that_read,
      NULL },
    { "each present asked inverted, its t the orthography's (DS189 A)",
      NULL,
      dj_internal_tests_desc_fr_inverted_read,
      dj_internal_tests_desc_fr_inverted_asked },
    { "every clause asked inverted, by one line (DS193 A)",
      dj_internal_tests_desc_fr_turned_written,
      dj_internal_tests_desc_fr_turned_read,
      dj_internal_tests_desc_fr_turned_asked },
    { "a noun's own gender in another's phrase",
      dj_internal_tests_desc_fr_own_written,
      NULL,
      NULL },
    { "a verb's word by what it takes (DS195 A)",
      dj_internal_tests_desc_fr_words_written,
      dj_internal_tests_desc_fr_words_read,
      NULL },
    { "what one has another do, a noun (DS196 A)",
      dj_internal_tests_desc_fr_other_written,
      dj_internal_tests_desc_fr_other_read,
      dj_internal_tests_desc_fr_other_asked },
    { "one given to as a pronoun, and the thing (DS197 A)",
      dj_internal_tests_desc_fr_give_written,
      dj_internal_tests_desc_fr_give_read,
      dj_internal_tests_desc_fr_give_asked },
    { "make, let, leave, keep and find (DS207 A)",
      dj_internal_tests_desc_fr_make_written,
      dj_internal_tests_desc_fr_make_read,
      dj_internal_tests_desc_fr_make_asked },
    { "sorry, enjoy and wonder (DS127 A)",
      dj_internal_tests_desc_fr_new_written,
      dj_internal_tests_desc_fr_new_read,
      NULL },
    { "what English says with an -ing form (DS206 A)",
      dj_internal_tests_desc_fr_ing_written,
      dj_internal_tests_desc_fr_ing_read,
      dj_internal_tests_desc_fr_ing_asked },
    { "the phrases any verb may take, at a thing à and at a person chez "
      "(DS221 A)",
      dj_internal_tests_desc_fr_phrase_written,
      dj_internal_tests_desc_fr_phrase_read,
      NULL },
    { "who, what, which, how many, when and where, and a clause about a "
      "noun, in each form (DS222 A)",
      dj_internal_tests_desc_fr_asked_written,
      dj_internal_tests_desc_fr_asked_read,
      dj_internal_tests_desc_fr_asked_asked },
    { "the perfect and the progressive, in each tense and after a modal "
      "(DS222 A)",
      dj_internal_tests_desc_fr_perfect_written,
      dj_internal_tests_desc_fr_perfect_read,
      dj_internal_tests_desc_fr_perfect_asked },
    { "when and how often, in its place beside the verb (DS222 A)",
      dj_internal_tests_desc_fr_when_written,
      dj_internal_tests_desc_fr_when_read,
      NULL },
    { "quantities, none and all, what one has, and numbers (DS222 A)",
      dj_internal_tests_desc_fr_counts_written,
      dj_internal_tests_desc_fr_counts_read,
      NULL },
    { "a pronoun after its verb as a noun is, something, everyone (DS222 A)",
      dj_internal_tests_desc_fr_something_written,
      dj_internal_tests_desc_fr_something_read,
      NULL },
    { "a question said under a verb, in each of its words (DS222 A)",
      dj_internal_tests_desc_fr_under_written,
      dj_internal_tests_desc_fr_under_read,
      NULL },
    { "clauses and complements joined, what is called and taken as, two "
      "pronouns, and a reflexive verb in each tense (DS222 A)",
      dj_internal_tests_desc_fr_joined_written,
      dj_internal_tests_desc_fr_joined_read,
      NULL }
};

/*
d_tests_desc_french_cards
  What French writes of English's sentences, and reads, by each card.
  Tests the following:
  - each card's sentences written, its sentences read as English's are, and
    its questions asked inverted
*/
static void
d_tests_desc_french_cards(
    struct dj_test_suite* _suite
)
{
    struct dj_desc* const en = d_desc_new(&dj_desc_en);
    struct dj_desc* const fr = d_desc_new(&dj_desc_fr);

    // each card
    for (size_t i = 0;
         i < sizeof(dj_internal_tests_desc_french_cards) /
                 sizeof(dj_internal_tests_desc_french_cards[0]);
         ++i)
    {
        const struct dj_tests_desc_french_card* const card =
            &dj_internal_tests_desc_french_cards[i];

        (void)d_test_suite_test(_suite,
                                card->what);
        D_TEST_CHECK(_suite,
                     ( ( (card->written == NULL) ||
                         (d_internal_tests_desc_french_from(
                              en,
                              fr,
                              card->written)) )  &&
                       ( (card->read_as == NULL) ||
                         (d_internal_tests_desc_french_reads_as(
                              fr,
                              en,
                              card->read_as)) )  &&
                       ( (card->asked == NULL) ||
                         (d_internal_tests_desc_french_asked(
                              en,
                              fr,
                              D_DESC_ASKING_INVERTED,
                              card->asked)) ) ));
    }

    d_desc_free(en);
    d_desc_free(fr);

    return;
}

/*
d_tests_desc_french_led_astray
  An infinitive said after another word than its verb's is not read, and why is
said (DS196 A).
  Tests the following:
  - a verb whose word is another, or that says one and was said none, or says
    none, and one with an object before it
*/
static void
d_tests_desc_french_led_astray(
    struct dj_test_suite* _suite
)
{
    static const char* const said[] =
    {
        "vous essayez à empiler 5",
        "« essayer » ne prend pas « à » ; il prend « de ».",
        "vous avez commencé dépiler",
        "« commencer » demande « à ».",
        "vous aimez d'empiler 5",
        "« aimer » ne prend pas « de ».",
        "vous aidez le programme d'empiler 5",
        "« aider » ne prend pas « de » ; il prend « à ».",
        "vous finissez à empiler 5",
        "« finir » ne prend pas « à » ; il prend « de ».",
        NULL
    };
    static struct dj_desc_report report;
    struct dj_desc* const        fr = d_desc_new(&dj_desc_fr);

    (void)d_test_suite_test(_suite,
                            "an infinitive after another word than its "
                            "verb's, refused, saying which (DS196 A)");

    // each sentence, and its message
    for (size_t i = 0;
         ( (fr != NULL) &&
           (said[i] != NULL) );
         i += 2u)
    {
        (void)d_desc_read(fr,
                          said[i],
                          strlen(said[i]),
                          &report);
        D_TEST_CHECK_TEXT(_suite,
                          said[i],
                          d_test_text_cstr(report.message),
                          d_test_text_cstr(said[i + 1u]));
    }

    d_desc_free(fr);

    return;
}

/*
d_tests_desc_french_bare_command
  A command whose verb takes its infinitive bare, and veuillez (DS183 A).
  Tests the following:
  - "venez empiler 5" read as a command to come to push 5
  - "veuillez empiler 5" and "veuillez ne pas dépiler" read as the command
    itself, as English's please is read, first
*/
static void
d_tests_desc_french_bare_command(
    struct dj_test_suite* _suite
)
{
    static const char* const read_as[] =
    {
        "veuillez empiler 5",      "please push 5",
        "veuillez ne pas dépiler", "please do not pop",
        NULL
    };
    struct dj_desc* const en = d_desc_new(&dj_desc_en);
    struct dj_desc* const fr = d_desc_new(&dj_desc_fr);

    (void)d_test_suite_test(_suite,
                            "a bare infinitive's command, and veuillez "
                            "(DS183 A)");
    D_TEST_CHECK(_suite,
                 ( (d_internal_tests_desc_french_reads_as(fr,
                                                          en,
                                                          read_as)) &&
                   (d_internal_tests_desc_reads(
                        fr,
                        "venez empiler 5",
                        "(command (clause come (to (clause push (obj "
                        "5)))))")) ));
    d_desc_free(en);
    d_desc_free(fr);

    return;
}

/*
d_tests_desc_french_case_cost
  A pronoun read in a form of another case than its slot asks costs as a form
that disagrees does (DS185 A).
  Tests the following:
  - "vous lui aidez à empiler 5" and "vous le permettez d'empiler 5" read,
    each first at a cost of 2; "vous l'aidez à empiler 5" and "vous lui
    permettez d'empiler 5" at none
  - a reflexive pronoun agrees with its subject in person and number, not
    in case: "je me rappelle d'empiler 5" at no cost; "ils se préparent à
    empiler 5" read first as the verb said with its own pronoun, at no
    cost, "se" read as its object costing 2
  - English's pronouns at no cost where their form is their slot's: "give
    it to me", "push it"
*/
static void
d_tests_desc_french_case_cost(
    struct dj_test_suite* _suite
)
{
    static const struct
    {
        const char* said;
        unsigned    penalty;
    } read[] =
    {
        { "vous lui aidez à empiler 5",     2u },
        { "vous le permettez d'empiler 5",  2u },
        { "vous l'aidez à empiler 5",       0u },
        { "vous lui permettez d'empiler 5", 0u },
        { "je me rappelle d'empiler 5",     0u },
        { "ils se préparent à empiler 5",   0u }
    };
    static const char* const english[] =
    {
        "give it to me",
        "push it"
    };
    static struct dj_desc_report report;
    struct dj_desc* const        en   = d_desc_new(&dj_desc_en);
    struct dj_desc* const        fr   = d_desc_new(&dj_desc_fr);
    int                          cost = ( (en != NULL) &&
                                          (fr != NULL) );

    // each sentence: its first reading's cost
    for (size_t i = 0;
         ( (cost) &&
           (i < sizeof(read) / sizeof(read[0])) );
         ++i)
    {
        cost = (d_desc_read(fr,
                            read[i].said,
                            strlen(read[i].said),
                            &report) == D_DESC_OK)  &&
               (report.count > 0u)                  &&
               (report.readings[0].penalty == read[i].penalty);
    }

    // each English one at no cost
    for (size_t i = 0;
         ( (cost) &&
           (i < sizeof(english) / sizeof(english[0])) );
         ++i)
    {
        cost = (d_desc_read(en,
                            english[i],
                            strlen(english[i]),
                            &report) == D_DESC_OK)  &&
               (report.count > 0u)                  &&
               (report.readings[0].penalty == 0u);
    }

    (void)d_test_suite_test(_suite,
                            "a pronoun in another case's form costs 2 "
                            "(DS185 A)");
    D_TEST_CHECK(_suite,
                 ( (cost) &&
                   (d_internal_tests_desc_reads(
                        fr,
                        "ils se préparent à empiler 5",
                        "(statement (clause prepare (subj (pronoun they)) "
                        "(to (clause push (obj 5)))))")) ));
    d_desc_free(en);
    d_desc_free(fr);

    return;
}

/*
d_tests_desc_french_want_que
  What one wants another to do: vouloir que and the subjunctive (DS187 A).
  Tests the following:
  - English's "you do not want the program to stop", "do you want the
    program to stop?" and "I want the stack to be empty" written in French:
    "Vous ne voulez pas que le programme s'arrête.", "Est-ce que vous
    voulez que le programme s'arrête ?" and "Je veux que la pile soit vide."
  - "je veux que vous empiliez 2", "je ne veux pas que vous le dépiliez"
    and "voulez-vous que la pile soit vide ?" read as English's are
*/
static void
d_tests_desc_french_want_que(
    struct dj_test_suite* _suite
)
{
    static const char* const written[] =
    {
        "you do not want the program to stop",
            "Vous ne voulez pas que le programme s'arrête.",
        "do you want the program to stop?",
            "Est-ce que vous voulez que le programme s'arrête ?",
        "I want the stack to be empty",
            "Je veux que la pile soit vide.",
        NULL
    };
    static const char* const read_as[] =
    {
        "je veux que vous empiliez 2",
            "I want you to push 2",
        "je ne veux pas que vous le dépiliez",
            "I do not want you to pop it",
        "voulez-vous que la pile soit vide ?",
            "do you want the stack to be empty?",
        NULL
    };
    struct dj_desc* const en = d_desc_new(&dj_desc_en);
    struct dj_desc* const fr = d_desc_new(&dj_desc_fr);

    (void)d_test_suite_test(_suite,
                            "English's want with one who is to do it written "
                            "in French with que (DS187 A)");
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_french_from(en,
                                                   fr,
                                                   written));
    (void)d_test_suite_test(_suite,
                            "vouloir que read as English's want is");
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_french_reads_as(fr,
                                                       en,
                                                       read_as));
    d_desc_free(en);
    d_desc_free(fr);

    return;
}

/*
d_tests_desc_french_inverted
  A plain verb's question asked inverted, and what is asked of an object
  (DS179 A).
  Tests the following:
  - a pronoun subject after its verb and a hyphen, in the present,
    "Empilez-vous 5 ?", with a t where the verb ends in a vowel, "Empile-t-il
    5 ?" (DS189 A), "a" and the future's among them,
    "A-t-il empilé 5 ?", "Empilera-t-il 5 ?"; the conditional, an object
    pronoun before it, être's past, a doing in progress and a modal's
    infinitive with no object
  - a noun subject said again as its pronoun, "Les tests échouent-ils ?",
    "Le programme a-t-il couru ?", "Le fichier contenait-il 5 ?"
  - what is asked of an object with "qu'est-ce que" where the style asks
    marked, and inverted where it asks inverted: "Qu'avez-vous empilé ?",
    "Que voulez-vous dire ?", "Qu'ai-je ?", "Que contient le fichier ?"
  - each read as English's is, with a t, an object pronoun's participle
    agreeing or not, and a noun's what after its verb
*/
static void
d_tests_desc_french_inverted(
    struct dj_test_suite* _suite
)
{
    // each English sentence, then its meaning as written: formal and
    // marked, familiar, the infinitive; formal and inverted, familiar and
    // inverted
    static const char* const ways[] =
    {
        "do you push 5?",
            "Est-ce que vous empilez 5 ?",
            "Est-ce que tu empiles 5 ?",
            "Est-ce que vous empilez 5 ?",
            "Empilez-vous 5 ?",
            "Empiles-tu 5 ?",
        "does it push 5?",
            "Est-ce qu'il empile 5 ?",
            "Est-ce qu'il empile 5 ?",
            "Est-ce qu'il empile 5 ?",
            "Empile-t-il 5 ?",
            "Empile-t-il 5 ?",
        "did it push 5?",
            "Est-ce qu'il a empilé 5 ?",
            "Est-ce qu'il a empilé 5 ?",
            "Est-ce qu'il a empilé 5 ?",
            "A-t-il empilé 5 ?",
            "A-t-il empilé 5 ?",
        "will it push 5?",
            "Est-ce qu'il empilera 5 ?",
            "Est-ce qu'il empilera 5 ?",
            "Est-ce qu'il empilera 5 ?",
            "Empilera-t-il 5 ?",
            "Empilera-t-il 5 ?",
        "would you push 5?",
            "Est-ce que vous empileriez 5 ?",
            "Est-ce que tu empilerais 5 ?",
            "Est-ce que vous empileriez 5 ?",
            "Empileriez-vous 5 ?",
            "Empilerais-tu 5 ?",
        "did you clear it?",
            "Est-ce que vous l'avez vidé ?",
            "Est-ce que tu l'as vidé ?",
            "Est-ce que vous l'avez vidé ?",
            "L'avez-vous vidé ?",
            "L'as-tu vidé ?",
        "did you come?",
            "Est-ce que vous êtes venus ?",
            "Est-ce que tu es venu ?",
            "Est-ce que vous êtes venus ?",
            "Êtes-vous venus ?",
            "Es-tu venu ?",
        "are you reading the file?",
            "Est-ce que vous êtes en train de lire le fichier ?",
            "Est-ce que tu es en train de lire le fichier ?",
            "Est-ce que vous êtes en train de lire le fichier ?",
            "Êtes-vous en train de lire le fichier ?",
            "Es-tu en train de lire le fichier ?",
        "could you pop?",
            "Est-ce que vous pourriez dépiler ?",
            "Est-ce que tu pourrais dépiler ?",
            "Est-ce que vous pourriez dépiler ?",
            "Pourriez-vous dépiler ?",
            "Pourrais-tu dépiler ?",
        "do the tests fail?",
            "Est-ce que les tests échouent ?",
            "Est-ce que les tests échouent ?",
            "Est-ce que les tests échouent ?",
            "Les tests échouent-ils ?",
            "Les tests échouent-ils ?",
        "did the program run?",
            "Est-ce que le programme a couru ?",
            "Est-ce que le programme a couru ?",
            "Est-ce que le programme a couru ?",
            "Le programme a-t-il couru ?",
            "Le programme a-t-il couru ?",
        "did the file contain 5?",
            "Est-ce que le fichier contenait 5 ?",
            "Est-ce que le fichier contenait 5 ?",
            "Est-ce que le fichier contenait 5 ?",
            "Le fichier contenait-il 5 ?",
            "Le fichier contenait-il 5 ?",
        "what did you push?",
            "Qu'est-ce que vous avez empilé ?",
            "Qu'est-ce que tu as empilé ?",
            "Qu'est-ce que vous avez empilé ?",
            "Qu'avez-vous empilé ?",
            "Qu'as-tu empilé ?",
        "what do you push?",
            "Qu'est-ce que vous empilez ?",
            "Qu'est-ce que tu empiles ?",
            "Qu'est-ce que vous empilez ?",
            "Qu'empilez-vous ?",
            "Qu'empiles-tu ?",
        "what do you mean?",
            "Qu'est-ce que vous voulez dire ?",
            "Qu'est-ce que tu veux dire ?",
            "Qu'est-ce que vous voulez dire ?",
            "Que voulez-vous dire ?",
            "Que veux-tu dire ?",
        "what do I have?",
            "Qu'est-ce que j'ai ?",
            "Qu'est-ce que j'ai ?",
            "Qu'est-ce que j'ai ?",
            "Qu'ai-je ?",
            "Qu'ai-je ?",
        "what does the file contain?",
            "Qu'est-ce que le fichier contient ?",
            "Qu'est-ce que le fichier contient ?",
            "Qu'est-ce que le fichier contient ?",
            "Que contient le fichier ?",
            "Que contient le fichier ?",
        NULL
    };
    static const char* const read_as[] =
    {
        "empile-t-il 5 ?",
            "does it push 5?",
        "la videz-vous ?",
            "do you clear it?",
        "l'avez-vous vidée ?",
            "did you clear it?",
        "contenait-il 5 ?",
            "did it contain 5?",
        "le serveur redémarrera-t-il ?",
            "will the server restart?",
        "qu'avez-vous ?",
            "what do you have?",
        "qu'empile-t-il ?",
            "what does it push?",
        "que voulez-vous dire ?",
            "what do you mean?",
        "que contient le fichier ?",
            "what does the file contain?",
        NULL
    };
    struct dj_desc* const fr = d_desc_new(&dj_desc_fr);
    struct dj_desc* const en = d_desc_new(&dj_desc_en);

    (void)d_test_suite_test(_suite,
                            "a plain verb's question asked inverted, and "
                            "what is asked of an object (DS179 A)");
    D_TEST_CHECK(_suite,
                 ( (fr != NULL) &&
                   (en != NULL) ));
    d_internal_tests_desc_french_ways_are(_suite,
                                          fr,
                                          en,
                                          ways);
    (void)d_test_suite_test(_suite,
                            "each read as English's is");
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_french_reads_as(fr,
                                                       en,
                                                       read_as));
    d_desc_free(en);
    d_desc_free(fr);

    return;
}

/*
d_tests_desc_french_object_to
  An object pronoun before a verb with an infinitive in each tense and
  mood (DS180 A).
  Tests the following:
  - the pronoun before the auxiliary in the passé composé, "Vous lui avez
    permis d'empiler 5.", "Vous l'avez aidé à empiler 5."; before the verb
    in the future and the conditional; around ne ... pas, "Vous ne lui
    permettez pas d'empiler 5.", "Vous ne lui avez pas permis"; before the
    infinitive after a modal, "Vous pouvez lui permettre d'empiler 5.",
    "Vous ne pouvez pas l'aider"; asked inverted, "Lui avez-vous permis
    d'empiler 5 ?", "Pouvez-vous l'aider à empiler 5 ?"
  - each read as English's is, an object's participle agreeing or not,
    "puis-je" too
*/
static void
d_tests_desc_french_object_to(
    struct dj_test_suite* _suite
)
{
    // each English sentence, then its meaning as written in the five ways
    static const char* const ways[] =
    {
        "you allowed it to push 5",
            "Vous lui avez permis d'empiler 5.",
            "Tu lui as permis d'empiler 5.",
            "Vous lui avez permis d'empiler 5.",
            "Vous lui avez permis d'empiler 5.",
            "Tu lui as permis d'empiler 5.",
        "you helped it to push 5",
            "Vous l'avez aidé à empiler 5.",
            "Tu l'as aidé à empiler 5.",
            "Vous l'avez aidé à empiler 5.",
            "Vous l'avez aidé à empiler 5.",
            "Tu l'as aidé à empiler 5.",
        "you will allow it to push 5",
            "Vous lui permettrez d'empiler 5.",
            "Tu lui permettras d'empiler 5.",
            "Vous lui permettrez d'empiler 5.",
            "Vous lui permettrez d'empiler 5.",
            "Tu lui permettras d'empiler 5.",
        "you would allow it to push 5",
            "Vous lui permettriez d'empiler 5.",
            "Tu lui permettrais d'empiler 5.",
            "Vous lui permettriez d'empiler 5.",
            "Vous lui permettriez d'empiler 5.",
            "Tu lui permettrais d'empiler 5.",
        "you do not allow it to push 5",
            "Vous ne lui permettez pas d'empiler 5.",
            "Tu ne lui permets pas d'empiler 5.",
            "Vous ne lui permettez pas d'empiler 5.",
            "Vous ne lui permettez pas d'empiler 5.",
            "Tu ne lui permets pas d'empiler 5.",
        "you can allow it to push 5",
            "Vous pouvez lui permettre d'empiler 5.",
            "Tu peux lui permettre d'empiler 5.",
            "Vous pouvez lui permettre d'empiler 5.",
            "Vous pouvez lui permettre d'empiler 5.",
            "Tu peux lui permettre d'empiler 5.",
        "did you allow it to push 5?",
            "Est-ce que vous lui avez permis d'empiler 5 ?",
            "Est-ce que tu lui as permis d'empiler 5 ?",
            "Est-ce que vous lui avez permis d'empiler 5 ?",
            "Lui avez-vous permis d'empiler 5 ?",
            "Lui as-tu permis d'empiler 5 ?",
        "can you help it to push 5?",
            "Est-ce que vous pouvez l'aider à empiler 5 ?",
            "Est-ce que tu peux l'aider à empiler 5 ?",
            "Est-ce que vous pouvez l'aider à empiler 5 ?",
            "Pouvez-vous l'aider à empiler 5 ?",
            "Peux-tu l'aider à empiler 5 ?",
        NULL
    };
    // each French sentence English does not read so, then the same, its
    // meaning French's own reading
    static const char* const own[] =
    {
        "vous ne lui avez pas permis d'empiler 5",
            "Vous ne lui avez pas permis d'empiler 5.",
            "Tu ne lui as pas permis d'empiler 5.",
            "Vous ne lui avez pas permis d'empiler 5.",
            "Vous ne lui avez pas permis d'empiler 5.",
            "Tu ne lui as pas permis d'empiler 5.",
        "vous ne pouvez pas l'aider à empiler 5",
            "Vous ne pouvez pas l'aider à empiler 5.",
            "Tu ne peux pas l'aider à empiler 5.",
            "Vous ne pouvez pas l'aider à empiler 5.",
            "Vous ne pouvez pas l'aider à empiler 5.",
            "Tu ne peux pas l'aider à empiler 5.",
        "lui permettrez-vous d'empiler 5 ?",
            "Est-ce que vous lui permettrez d'empiler 5 ?",
            "Est-ce que tu lui permettras d'empiler 5 ?",
            "Est-ce que vous lui permettrez d'empiler 5 ?",
            "Lui permettrez-vous d'empiler 5 ?",
            "Lui permettras-tu d'empiler 5 ?",
        NULL
    };

    static const char* const read_as[] =
    {
        "vous l'avez aidée à empiler 5",
            "you helped it to push 5",
        "l'avez-vous aidé à empiler 5 ?",
            "did you help it to push 5?",
        "lui permettez-vous d'empiler 5 ?",
            "do you allow it to push 5?",
        "puis-je lui permettre d'empiler 5 ?",
            "can I allow it to push 5?",
        NULL
    };
    struct dj_desc* const fr = d_desc_new(&dj_desc_fr);
    struct dj_desc* const en = d_desc_new(&dj_desc_en);

    (void)d_test_suite_test(_suite,
                            "an object pronoun before a verb with an "
                            "infinitive in each tense and mood (DS180 A)");
    D_TEST_CHECK(_suite,
                 ( (fr != NULL) &&
                   (en != NULL) ));
    d_internal_tests_desc_french_ways_are(_suite,
                                          fr,
                                          en,
                                          ways);
    d_internal_tests_desc_french_ways_are(_suite,
                                          fr,
                                          fr,
                                          own);
    (void)d_test_suite_test(_suite,
                            "each read as English's is");
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_french_reads_as(fr,
                                                       en,
                                                       read_as));
    d_desc_free(en);
    d_desc_free(fr);

    return;
}

/*
d_tests_desc_french_tell
  Tell in French: dire, a second line of its lemma beside say's, its object
one told (DS181 A).
  Tests the following:
  - a lexicon's text of two lines of one lemma and category, each of its own
    sense, holds both, and a third of one of their senses replaces that
    one's; an entry added of another sense under D_DESC_POLICY_KEEP is kept
    out, as before, and under D_DESC_POLICY_SENSE added beside them, as is
    another of that sense with another to= (DS206 A)
  - English's "tell it to stop", "tell it that the stack is empty", "I told
    you that the stack was empty", "you told me the answer" and "tell me the
    size of the stack" written in French with dire, "Dites-lui d'arrêter.",
    "Dites-lui que la pile est vide.", "Je vous ai dit que la pile était
    vide.", "Vous m'avez dit la réponse." and "Dites-moi la taille de la
    pile."; say's still dire's, "Vous dites que la pile est vide."
  - "dites-lui d'arrêter", "vous lui dites que la pile est vide" and "vous
    dites 5" read as English's tell and say are, the first a command at no
    cost
*/
static void
d_tests_desc_french_tell(
    struct dj_test_suite* _suite
)
{
    static const char words_text[] =
        "verb dire sense=say frame=obj\n"
        "verb dire sense=tell frame=\"obj that\" obj=to\n"
        "verb dire sense=say frame=that\n";
    static const char* const written[] =
    {
        "tell it to stop",                   "Dites-lui d'arrêter.",
        "tell it that the stack is empty",   "Dites-lui que la pile est vide.",
        "I told you that the stack was empty",
            "Je vous ai dit que la pile était vide.",
        "you told me the answer",            "Vous m'avez dit la réponse.",
        "tell me the size of the stack",     "Dites-moi la taille de la pile.",
        "you say that the stack is empty",   "Vous dites que la pile est vide.",
        NULL
    };
    static const char* const read_as[] =
    {
        "dites-lui d'arrêter",                 "tell it to stop",
        "vous lui dites que la pile est vide",
            "you tell it that the stack is empty",
        "vous dites 5",                        "you say 5",
        NULL
    };
    static struct dj_desc_report  report;
    struct dj_desc_lexicon* const words = d_desc_lexicon_new(&dj_desc_fr,
                                                             "tell");
    struct dj_desc* const         en    = d_desc_new(&dj_desc_en);
    struct dj_desc* const         fr    = d_desc_new(&dj_desc_fr);
    struct dj_desc_entry          entry = { 0 };
    struct dj_desc_entry          other = { 0 };

    entry.lemma    = "dire";
    entry.category = D_DESC_CATEGORY_VERB;
    entry.sense    = "speak";
    other          = entry;
    other.to       = "de";

    (void)d_test_suite_test(_suite,
                            "a word of two senses: two entries of one lemma "
                            "and category (DS181 A)");
    D_TEST_CHECK(_suite,
                 ( (words != NULL)                                 &&
                   (d_desc_lexicon_load(words,
                                        words_text,
                                        strlen(words_text),
                                        NULL,
                                        0) == 0)                   &&
                   (d_desc_lexicon_count(words) == 2u)             &&
                   (strcmp(d_desc_lexicon_entry(words,
                                                0u)->sense,
                           "tell") == 0)                           &&
                   (strcmp(d_desc_lexicon_entry(words,
                                                1u)->frames,
                           "that") == 0)                           &&
                   (d_desc_lexicon_add(words,
                                       &entry,
                                       D_DESC_POLICY_KEEP) == 1)   &&
                   (d_desc_lexicon_add(words,
                                       &entry,
                                       D_DESC_POLICY_SENSE) == 0)  &&
                   (d_desc_lexicon_count(words) == 3u)             &&
                   (d_desc_lexicon_add(words,
                                       &other,
                                       D_DESC_POLICY_SENSE) == 0)  &&
                   (d_desc_lexicon_count(words) == 4u)             &&
                   (d_desc_lexicon_add(words,
                                       &other,
                                       D_DESC_POLICY_SENSE) == 0)  &&
                   (d_desc_lexicon_count(words) == 4u) ));

    (void)d_test_suite_test(_suite,
                            "English's tell written in French with dire, "
                            "and say's still");
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_french_from(en,
                                                   fr,
                                                   written));
    (void)d_test_suite_test(_suite,
                            "dire read as English's tell and say are");
    D_TEST_CHECK(_suite,
                 ( (d_internal_tests_desc_french_reads_as(fr,
                                                          en,
                                                          read_as))  &&
                   (d_desc_read(fr,
                                "dites-lui d'arrêter",
                                strlen("dites-lui d'arrêter"),
                                &report) == D_DESC_OK)               &&
                   (report.count > 0u)                               &&
                   (report.readings[0].penalty == 0u) ));
    d_desc_lexicon_free(words);
    d_desc_free(en);
    d_desc_free(fr);

    return;
}

/*
d_tests_desc_french_se
  French's verbs said with their subject's own pronoun, as their lexicon line's
se= says (DS170 A).
  Tests the following:
  - English's "you remember to push 5", "I remember the file", "it remembers
    that the stack is empty", "you do not remember to push 5", "you prepare
    to push 5", "you prepare" and "remember to push 5" written with the
    pronoun, the subject's own, "Vous vous rappelez d'empiler 5." and so
    on; "you prepare the stack" without it, préparer being se=intr
  - in the familiar address "Tu te rappelles d'empiler 5." and "Rappelle-toi
    d'empiler 5.", and in the infinitive "Se rappeler d'empiler 5."
  - "nous nous rappelons d'empiler 5", "ils se préparent à empiler 5",
    "rappelle-toi d'empiler 5" and "se préparer à empiler 5" read at no cost;
    "vous vous préparez" read first without an object, the tie parted by rank
  - .se= on a slot that is no verb's, one neither yes nor intr, and .self on
    a slot that does not agree or is no pronoun's, refused
*/
static void
d_tests_desc_french_se(
    struct dj_test_suite* _suite
)
{
    static const char* const written[] =
    {
        "you remember to push 5",
            "Vous vous rappelez d'empiler 5.",
        "I remember the file",
            "Je me rappelle le fichier.",
        "it remembers that the stack is empty",
            "Il se rappelle que la pile est vide.",
        "you do not remember to push 5",
            "Vous ne vous rappelez pas d'empiler 5.",
        "you prepare to push 5",
            "Vous vous préparez à empiler 5.",
        "you prepare",
            "Vous vous préparez.",
        "remember to push 5",
            "Rappelez-vous d'empiler 5.",
        "you prepare the stack",
            "Vous préparez la pile.",
        NULL
    };
    // English, then French written in the familiar address and in the
    // infinitive
    static const char* const ways[] =
    {
        "you remember to push 5", "Tu te rappelles d'empiler 5.",
                                  "Vous vous rappelez d'empiler 5.",
        "remember to push 5",     "Rappelle-toi d'empiler 5.",
                                  "Se rappeler d'empiler 5.",
        NULL
    };
    static const char* const free_read[] =
    {
        "nous nous rappelons d'empiler 5",
        "ils se préparent à empiler 5",
        "rappelle-toi d'empiler 5",
        "se préparer à empiler 5"
    };
    static const char* const refused[] =
    {
        "CL x : {SUBJ} {noun.se=yes} => (x $1 $2)\n",
        "CL x : {SUBJ} {verb.se=no@1} => (x $1 $2)\n",
        "CL x : {SUBJ} {pronoun.self} {verb@1} => (x $1 $3)\n",
        "CL x : {SUBJ} {noun.self@1} {verb@1} => (x $1 $3)\n"
    };
    static const char* const refusals[] =
    {
        "se= is a verb slot's",
        "se= is yes, intr or none",
        "self is a pronoun slot's that agrees",
        "self is a pronoun slot's that agrees"
    };
    static struct dj_desc_report report;
    struct dj_desc* const        en        = d_desc_new(&dj_desc_en);
    struct dj_desc* const        fr        = d_desc_new(&dj_desc_fr);
    struct dj_desc_style         style;
    char                         said[256] = { 0 };
    char                         why[256]  = { 0 };
    int                          all       = ( (en != NULL) &&
                                               (fr != NULL) );
    int                          no_cost   = all;
    int                          refuses   = all;

    (void)d_test_suite_test(_suite,
                            "English's remember and prepare written in "
                            "French with the subject's own pronoun (DS170 "
                            "A)");
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_french_from(en,
                                                   fr,
                                                   written));

    // each in the familiar address, then in the infinitive
    for (size_t i = 0;
         ( (all) &&
           (ways[i] != NULL) );
         i += 3u)
    {
        for (unsigned k = 0; k < 2u; ++k)
        {
            const char* const          meant =
                d_internal_tests_desc_meaning(en,
                                              ways[i]);
            const struct dj_desc_term* term  = d_desc_term_read(fr,
                                                                meant,
                                                                strlen(meant));

            d_desc_style_init(&style);
            style.address = (uint8_t)( (k == 0u)
                                           ? D_DESC_ADDRESS_FAMILIAR
                                           : D_DESC_ADDRESS_INFINITIVE );
            said[0]       = '\0';
            (void)d_desc_say(fr,
                             term,
                             &style,
                             said,
                             sizeof(said));

            // a statement says no infinitive: the formal one is written
            all = all &&
                  (strcmp(said,
                          ways[i + 1u + k]) == 0);
        }
    }

    (void)d_test_suite_test(_suite,
                            "in the familiar address and in the infinitive");
    D_TEST_CHECK(_suite,
                 all);

    // each read at no cost
    for (size_t i = 0;
         ( (no_cost) &&
           (i < sizeof(free_read) / sizeof(free_read[0])) );
         ++i)
    {
        no_cost = (d_desc_read(fr,
                               free_read[i],
                               strlen(free_read[i]),
                               &report) == D_DESC_OK)  &&
                  (report.count > 0u)                  &&
                  (report.readings[0].penalty == 0u);
    }

    (void)d_test_suite_test(_suite,
                            "read at no cost; \"vous vous préparez\" "
                            "without an object first");
    D_TEST_CHECK(_suite,
                 ( (no_cost)         &&
                   (d_internal_tests_desc_reads(
                        fr,
                        "vous vous préparez",
                        "(statement (clause prepare (subj (pronoun "
                        "you))))"))  &&
                   (d_internal_tests_desc_reads(
                        fr,
                        "je me rappelle d'empiler 5",
                        "(statement (clause remember (subj (pronoun I)) "
                        "(to (clause push (obj 5)))))")) ));

    // each grammar line refused for its .se= or .self
    for (size_t i = 0;
         ( (refuses) &&
           (i < sizeof(refused) / sizeof(refused[0])) );
         ++i)
    {
        why[0]  = '\0';
        refuses = (d_desc_grammar(fr,
                                  refused[i],
                                  strlen(refused[i]),
                                  why,
                                  sizeof(why)) == 1)  &&
                  (strstr(why,
                          refusals[i]) != NULL);
    }

    (void)d_test_suite_test(_suite,
                            ".se= and .self refused where they are no "
                            "slot's they can be");
    D_TEST_CHECK(_suite,
                 refuses);
    d_desc_free(en);
    d_desc_free(fr);

    return;
}

// D_INTERNAL_TESTS_DESC_SIZE
//   macro: a struct's size as D_DESC_SIZE_OF gives it, dj_desc_report's one
// more, as a host built with other headers would have it.
#define D_INTERNAL_TESTS_DESC_SIZE(_name)                                      \
    (sizeof(struct _name) + (strcmp(#_name,                                    \
                                    "dj_desc_report") == 0)),

/*
d_tests_desc_hosts
  What a host of desc asked of it on 12-22 (DS148 to DS153).
  Tests the following:
  - a host's sizes of desc's structs compared with the library's: the same,
    one that differs named, a list too short (DS153 A)
  - "not ... ever" read as never, written so (DS150 A)
  - a word's 's read as "is", the possessive where "is" does not read, and
    the possessive alone where the session says (DS149 A)
  - a word read and never written: its sense's other word written (DS148 A)
  - a construction's number=sg, its verb agreeing (DS151 A)
  - a fold matching fields by tag, in any order, its fact in the grammar's
    order (DS144 A); a fold at top, and under a head (DS146 A)
*/
static void
d_tests_desc_hosts(
    struct dj_test_suite* _suite
)
{
    static const char words[] =
        "noun ref read\n"
        "noun referee sense=ref\n";
    static const char pair[] =
        "ITEM i.pair number=sg : ( {number} , {number} ) => (pair $1 $2)\n";
    static const char folds[] =
        "fold t.passive : (clause $1 (obj $2) (voice passive) (by $3) $4...)"
        " => (clause $1 (subj $3) (obj $2) $4...)\n"
        "fold t.every at top : (clause $1 (subj (np $2 (det every))) $3...)"
        " => (clause $1 (subj (np $2 (det a))) $3...)\n"
        "fold t.any under when : (np $1 (det any)) => (np $1 (det a))\n";
    char                  why[512] = { 0 };
    struct dj_desc* const session = d_desc_new(&dj_desc_en);

    (void)d_test_suite_test(_suite,
                            "a host's sizes of desc's structs, compared "
                            "with the library's (DS153 A)");
    D_TEST_CHECK(_suite,
                 ( (D_DESC_CHECK() == 0)                  &&
                   (D_DESC_CHECK_WHY(why,
                                     sizeof(why)) == 0)   &&
                   (why[0] == '\0')                       &&
                   (d_desc_check_sizes(
                        why,
                        sizeof(why),
                        D_DESC_STRUCTS(D_INTERNAL_TESTS_DESC_SIZE)
                        (size_t)0) == 1)                  &&
                   (strstr(why,
                           "dj_desc_report") != NULL)     &&
                   (d_desc_check_sizes(why,
                                       sizeof(why),
                                       sizeof(struct dj_desc_part),
                                       (size_t)0) == -1)  &&
                   (strstr(why,
                           "fewer") != NULL) ));

    // no session: nothing more to check
    if (session == NULL)
    {
        return;
    }

    (void)d_test_suite_test(_suite,
                            "\"not ... ever\" read as never (DS150 A), a "
                            "word's 's as \"is\" (DS149 A)");
    D_TEST_CHECK(_suite,
                 ( (d_internal_tests_desc_reads(
                        session,
                        "the stack isn't ever empty",
                        "(statement (clause be (subj (np stack (det the))) "
                        "(comp (adj empty)) (freq never)))"))       &&
                   (d_desc_noun_is(session) == D_CFG_DESC_NOUN_IS)  &&
                   (d_internal_tests_desc_reads(
                        session,
                        "the stack's empty",
                        "(statement (clause be (subj (np stack (det the))) "
                        "(comp (adj empty))))"))                    &&
                   (d_desc_set_noun_is(session,
                                       0u) == D_DESC_OK)            &&
                   (d_internal_tests_desc_reads(
                        session,
                        "the stack's empty",
                        "(answer (np empty* (det (poss (np stack (det "
                        "the))))))"))                               &&
                   (d_desc_set_noun_is(session,
                                       2u) == D_DESC_BAD_ARGUMENT)  &&
                   (d_desc_set_noun_is(session,
                                       1u) == D_DESC_OK) ));

    (void)d_test_suite_test(_suite,
                            "a word read and never written (DS148 A), and a "
                            "construction's number (DS151 A)");
    D_TEST_CHECK(_suite,
                 ( (d_desc_lexicon_load(d_desc_words(session),
                                        words,
                                        sizeof(words) - 1u,
                                        NULL,
                                        0u) == 0)      &&
                   (d_internal_tests_desc_reads(
                        session,
                        "the ref is empty",
                        "(statement (clause be (subj (np ref (det the))) "
                        "(comp (adj empty))))"))       &&
                   (d_internal_tests_desc_says(
                        session,
                        "(statement (clause be (subj (np ref (det the))) "
                        "(comp (adj empty))))",
                        "The referee is empty."))      &&
                   (d_desc_grammar(session,
                                   pair,
                                   sizeof(pair) - 1u,
                                   why,
                                   sizeof(why)) == 0)  &&
                   (d_internal_tests_desc_says(
                        session,
                        "(statement (clause be (subj (pair 1 2)) (comp (adj "
                        "empty))))",
                        "(1, 2) is empty.")) ));

    (void)d_test_suite_test(_suite,
                            "a fold by its fields' tags (DS144 A), at top "
                            "and under a head (DS146 A)");
    D_TEST_CHECK(_suite,
                 ( (d_desc_grammar(session,
                                   folds,
                                   sizeof(folds) - 1u,
                                   why,
                                   sizeof(why)) == 0)                     &&
                   (d_internal_tests_desc_fact_is(
                        session,
                        "(clause place (obj (np mark (det a))) (modal may) "
                        "(voice passive) (on (np cell (det a))) (by (np role "
                        "(det a))))",
                        "(clause place (subj (np role (det a))) (obj (np "
                        "mark (det a))) (modal may) (on (np cell (det "
                        "a))))"))                                         &&
                   (d_internal_tests_desc_fact_is(
                        session,
                        "(statement (clause place (subj (np role (det "
                        "every))) (obj (np mark (det a)))))",
                        "(statement (clause place (subj (np role (det a))) "
                        "(obj (np mark (det a)))))"))                     &&
                   (d_internal_tests_desc_fact_is(
                        session,
                        "(statement (when (clause take (subj (np cell (det "
                        "every)))) (clause end (subj (np game (det the))))))",
                        "(statement (when (clause take (subj (np cell (det "
                        "every)))) (clause end (subj (np game (det "
                        "the))))))"))                                     &&
                   (d_internal_tests_desc_fact_is(
                        session,
                        "(statement (when (clause take (obj (np cell (det "
                        "any)))) (clause end (obj (np move (det any))))))",
                        "(statement (when (clause take (obj (np cell (det "
                        "a)))) (clause end (obj (np move (det a))))))"))  &&
                   (d_internal_tests_desc_fact_is(
                        session,
                        "(statement (clause make (obj (np move (det "
                        "any)))))",
                        "(statement (clause make (obj (np move (det "
                        "any)))))")) ));

    d_desc_free(session);

    return;
}

/*
d_tests_desc_number_head
  A construction's number=sg (DS151 A) said of its meaning's head only where
every line making the head says it.
  Tests the following:
  - a pack's own item, (pair 1 2), its verb as one's
  - a noun phrase's line saying sg leaves every other noun phrase's number as
    it was: "How many are on the stack?"
*/
static void
d_tests_desc_number_head(
    struct dj_test_suite* _suite
)
{
    static const char     lines[] =
        "ITEM i.pair number=sg : ( {number} , {number} ) => (pair $1 $2)\n"
        "NP np.each.one number=sg : each one {OF} => (np one (det each) "
        "(of $1))\n";
    struct dj_desc* const session = d_desc_new(&dj_desc_en);

    (void)d_test_suite_test(_suite,
                            "a construction's number said of its head only "
                            "where every line making it says it (DS151 A)");
    D_TEST_CHECK(_suite,
                 ( (session != NULL)          &&
                   (d_desc_grammar(session,
                                   lines,
                                   sizeof(lines) - 1u,
                                   NULL,
                                   0u) == 0)  &&
                   (d_internal_tests_desc_says(
                        session,
                        "(statement (clause be (subj (pair 1 2)) (comp (adj "
                        "empty))))",
                        "(1, 2) is empty."))  &&
                   (d_internal_tests_desc_says(
                        session,
                        "(question (clause be (subj (np (det how-many) "
                        "(plural))) (on (np stack (det the)))))",
                        "How many are on the stack?")) ));
    d_desc_free(session);

    return;
}

/*
d_tests_desc_fold_classes
  A fold's slot of a class, and folds a host adds as it reads (DS145 C).
  Tests the following:
  - "$1:{noun.game.kind}" binds a word of that domain alone; "$1:{noun.mass}"
    a word flagged mass alone; a class of no category is refused
  - d_desc_fold_add: a host's fold, applied; a line that is no fold line
    refused; the host's folds kept when the grammar is composed again
*/
static void
d_tests_desc_fold_classes(
    struct dj_test_suite* _suite
)
{
    static const char words[] =
        "@domain game.kind\n"
        "noun blicket\n";
    static const char folds[] =
        "fold k.any : (np $1:{noun.game.kind} (det any)) => (np $1 (det a))\n"
        "fold k.some : (np $1:{noun.mass} (det some)) => (np $1)\n";
    static const char bad[] =
        "fold k.bad : (np $1:{thing.kind} (det any)) => (np $1)\n";
    static const char each[] =
        "# a kind the host learned\n"
        "fold k.each : (np blicket (det each)) => (np blicket (det every))\n";
    static const char other[] =
        "NP np.blick read : blick {noun.new.sg} => (np $1 (blick))\n";
    static const char either[] =
        "NP np.blick read : {DET} blick {noun.new.sg} {many POSTS} => (np $2 "
        "$1 (blick) $3...)\n";
    char                  why[2048] = { 0 };
    struct dj_desc* const session = d_desc_new(&dj_desc_en);

    // no session: nothing to check
    if (session == NULL)
    {
        return;
    }

    (void)d_test_suite_test(_suite,
                            "a fold's slot of a class binds a word of it "
                            "alone (DS145 C)");
    D_TEST_CHECK(_suite,
                 ( (d_desc_lexicon_load(d_desc_words(session),
                                        words,
                                        sizeof(words) - 1u,
                                        NULL,
                                        0u) == 0)      &&
                   (d_desc_grammar(session,
                                   folds,
                                   sizeof(folds) - 1u,
                                   why,
                                   sizeof(why)) == 0)  &&
                   (d_internal_tests_desc_fact_is(
                        session,
                        "(np blicket (det any))",
                        "(np blicket (det a))"))       &&
                   (d_internal_tests_desc_fact_is(
                        session,
                        "(np move (det any))",
                        "(np move (det any))"))        &&
                   (d_internal_tests_desc_fact_is(
                        session,
                        "(np information (det some))",
                        "(np information)"))           &&
                   (d_internal_tests_desc_fact_is(
                        session,
                        "(np stack (det some))",
                        "(np stack (det some))"))      &&
                   (d_desc_grammar(session,
                                   bad,
                                   sizeof(bad) - 1u,
                                   why,
                                   sizeof(why)) == 1)  &&
                   (strstr(why,
                           "class") != NULL) ));

    (void)d_test_suite_test(_suite,
                            "a host's folds, added as it reads, kept when "
                            "the grammar is composed again");
    D_TEST_CHECK(_suite,
                 ( (d_desc_fold_add(NULL,
                                    each,
                                    sizeof(each) - 1u,
                                    NULL,
                                    0u) == -1)                   &&
                   (d_desc_fold_add(session,
                                    other,
                                    sizeof(other) - 1u,
                                    why,
                                    sizeof(why)) == 1)           &&
                   (strstr(why,
                           "fold lines alone") != NULL)          &&
                   (d_desc_fold_add(session,
                                    each,
                                    sizeof(each) - 1u,
                                    why,
                                    sizeof(why)) == 0)           &&
                   (d_internal_tests_desc_fact_is(
                        session,
                        "(np blicket (det each))",
                        "(np blicket (det every))"))             &&
                   (d_desc_set_grammar_strict(session,
                                              1u) == D_DESC_OK)  &&
                   (d_desc_grammar(session,
                                   either,
                                   sizeof(either) - 1u,
                                   why,
                                   sizeof(why)) == -2)           &&
                   (d_internal_tests_desc_fact_is(
                        session,
                        "(np blicket (det each))",
                        "(np blicket (det every))"))             &&
                   (d_internal_tests_desc_fact_is(
                        session,
                        "(np blicket (det any))",
                        "(np blicket (det a))")) ));

    d_desc_free(session);

    return;
}

/*
d_tests_desc_ways_cost
  A word's 's read as "is" as well as the possessive (DS149 A) costs the
possessive nothing where "is" does not read: a way's cost ranks it against a
commoner way that reads too (L30 B), so where the first way reads nothing,
the cheapest way that reads costs nothing more than its readings do.
  Tests the following:
  - possessives "is" does not read: their meaning and penalty as with
    desc.noun_is off
  - "the stack's empty" the stack being empty still, the possessive a worse
    reading
*/
static void
d_tests_desc_ways_cost(
    struct dj_test_suite* _suite
)
{
    static const char* const said[] =
    {
        "give me the stack's size",
        "what is the stack's top?",
        "the stack's top is 5",
        "show me the stack's top",
        NULL
    };
    static struct dj_desc_report report;
    struct dj_desc* const        session = d_desc_new(&dj_desc_en);
    int                          same    = (session != NULL);
    char                         was[1024] = { 0 };
    unsigned                     cost     = 0u;
    unsigned                     way      = 0u;

    // each possessive, read with "is" a way, then without
    for (size_t i = 0;
         ( (same) &&
           (said[i] != NULL) );
         ++i)
    {
        // read so, its first reading's meaning and penalty
        for (way = 1u;
             ( (same) &&
               (way != ~0u) );
             --way)
        {
            same = ( (d_desc_set_noun_is(session,
                                         way) == D_DESC_OK)  &&
                     (d_desc_read(session,
                                  said[i],
                                  strlen(said[i]),
                                  &report) == D_DESC_OK)     &&
                     (report.count > 0u)                     &&
                     ( (way == 1u) ||
                       ( (report.readings[0].penalty == cost) &&
                         (strcmp(d_internal_tests_desc_meaning(session,
                                                               said[i]),
                                 was) == 0) ) ) );
            cost = report.readings[0].penalty;
            (void)d_strcpy_s(was,
                             sizeof(was),
                             d_internal_tests_desc_meaning(session,
                                                           said[i]));
        }
    }

    (void)d_test_suite_test(_suite,
                            "a possessive \"is\" does not read costs no more "
                            "for \"is\" (DS149 A's mend)");
    D_TEST_CHECK(_suite,
                 same);

    (void)d_test_suite_test(_suite,
                            "\"the stack's empty\" the stack being empty, "
                            "the possessive a worse reading");
    D_TEST_CHECK(_suite,
                 ( (d_desc_set_noun_is(session,
                                       1u) == D_DESC_OK)  &&
                   (d_desc_read(session,
                                "the stack's empty",
                                strlen("the stack's empty"),
                                &report) == D_DESC_OK)    &&
                   (report.count == 2u)                   &&
                   (report.readings[0].penalty <
                    report.readings[1].penalty)           &&
                   (strcmp(d_internal_tests_desc_meaning(
                               session,
                               "the stack's empty"),
                           "(statement (clause be (subj (np stack (det "
                           "the))) (comp (adj empty))))") == 0) ));

    d_desc_free(session);

    return;
}

/*
d_tests_desc_adverb_first
  English's adverb said first, or before its verb or its participle, as the
word form asks (DS165 A): read, and written after the clause.
  Tests the following:
  - "now you push it", "now, you push it", "you now push it", "you quickly
    pushed 5", "you have now pushed it", "you can now push it" and "now push
    5" read as the clause with its adverb after it does, and written so:
    "You push it now."
  - "the stack still holds 5 on top": still, a word MID holds, read where
    it is said, the tie parted by rank
*/
static void
d_tests_desc_adverb_first(
    struct dj_test_suite* _suite
)
{
    static const char* const said[] =
    {
        "now you push it",        "you push it now",
        "now, you push it",       "you push it now",
        "you now push it",        "you push it now",
        "you quickly pushed 5",   "you pushed 5 quickly",
        "you have now pushed it", "you have pushed it now",
        "you can now push it",    "you can push it now",
        "now push 5",             "push 5 now",
        NULL
    };
    struct dj_desc* const session   = d_desc_new(&dj_desc_en);
    int                   same      = (session != NULL);
    char                  was[1024] = { 0 };

    // each sentence: read as its adverb said after the clause reads
    for (size_t i = 0;
         ( (same) &&
           (said[i] != NULL) );
         i += 2u)
    {
        (void)d_strcpy_s(was,
                         sizeof(was),
                         d_internal_tests_desc_meaning(session,
                                                       said[i + 1u]));
        same = ( (was[0] != '\0') &&
                 (strcmp(d_internal_tests_desc_meaning(session,
                                                       said[i]),
                         was) == 0) );
    }

    (void)d_test_suite_test(_suite,
                            "an adverb said first or before its verb read "
                            "as after the clause (DS165 A)");
    D_TEST_CHECK(_suite,
                 ( (same) &&
                   (d_internal_tests_desc_says(
                        session,
                        "(statement (clause push (subj (pronoun you)) (obj "
                        "(pronoun it)) (adv now)))",
                        "You push it now.")) ));

    (void)d_test_suite_test(_suite,
                            "\"the stack still holds 5 on top\": still where "
                            "it is said, the tie parted by rank");
    D_TEST_CHECK(_suite,
                 ( (session != NULL) &&
                   (strcmp(d_internal_tests_desc_meaning(
                               session,
                               "the stack still holds 5 on top"),
                           "(statement (clause hold (subj (np stack (det "
                           "the))) (obj 5) (adv still) (on (np top))))") ==
                    0) ));
    d_desc_free(session);

    return;
}

/*
d_tests_desc_as_said
  A word no lexicon has, read as it was written though English's rules read
it as another's plural too, written as it was in any number (DS175 A).
  Tests the following:
  - "I have 5 gizmos" read two ways, five gizmo* and five gizmos*, each
    written "I have five gizmos.", the second no longer "gizmoses"; "I have
    3 fooies" as said, "fooies"
  - "the gizmos is empty" written as it was, its word as said; "I have 5
    gizmo", whose word the rules read one way, written "I have five
    gizmos."
*/
static void
d_tests_desc_as_said(
    struct dj_test_suite* _suite
)
{
    // each sentence, the word of the reading tried, and how it is written
    static const char* const said[] =
    {
        "I have 5 gizmos",     "gizmo*",  "I have five gizmos.",
        "I have 5 gizmos",     "gizmos*", "I have five gizmos.",
        "I have 3 fooies",     "fooies*", "I have three fooies.",
        "the gizmos is empty", "gizmos*", "The gizmos is empty.",
        "I have 5 gizmo",      "gizmo*",  "I have five gizmos.",
        NULL
    };
    static struct dj_desc_report report;
    struct dj_desc* const        session   = d_desc_new(&dj_desc_en);
    char                         out[256]  = { 0 };
    char                         term[512] = { 0 };
    int                          same      = (session != NULL);

    // each sentence: the reading whose word that is, written as it was
    for (size_t i = 0;
         ( (same) &&
           (said[i] != NULL) );
         i += 3u)
    {
        size_t k = 0u;

        same = (d_desc_read(session,
                            said[i],
                            strlen(said[i]),
                            &report) == D_DESC_OK);

        // its readings, for the one of the word
        for (k = 0u;
             ( (same) &&
               (k < report.count) );
             ++k)
        {
            term[0] = '\0';
            (void)d_desc_term_write(session,
                                    report.readings[k].meaning,
                                    term,
                                    sizeof(term));

            // the one whose meaning names the word
            if (strstr(term,
                       said[i + 1u]) != NULL)
            {
                break;
            }
        }

        out[0] = '\0';
        same   = (same)                          &&
                 (k < report.count)              &&
                 (d_desc_say(session,
                             report.readings[k].meaning,
                             NULL,
                             out,
                             sizeof(out)) > 0u)  &&
                 (strcmp(out,
                         said[i + 2u]) == 0);
    }

    (void)d_test_suite_test(_suite,
                            "a new word read as it was written, written as "
                            "it was in any number (DS175 A)");
    D_TEST_CHECK(_suite,
                 same);
    d_desc_free(session);

    return;
}

/*
d_tests_desc_did_not_to
  English's "did not", a modal and "cannot" negated, and "did ... not"
asked, before an infinitive, an "as" and a that-clause (DS184 A).
  Tests the following:
  - "you did not try to push 5", "you didn't tell it to stop", "did you not
    try to push 5?" and "didn't you tell it that the stack is empty?" read
    in the past first, as "you did not push 5" is; "you will not try to push
    5", "you cannot help it to push 5", "you mustn't say that it is empty"
    and "you could not accept it as the top" read, as none was
  - each written back in English as said, "that" left out where it may be,
    and help's infinitive bare, "You cannot help it push 5." (DS207 A)
  - four written in French: "Vous n'avez pas essayé d'empiler 5.", "Vous ne
    lui permettrez pas d'empiler 5.", "Vous ne pouvez pas l'aider à empiler
    5." and "Est-ce que vous ne lui avez pas dit d'arrêter ?"
*/
static void
d_tests_desc_did_not_to(
    struct dj_test_suite* _suite
)
{
    // each sentence, a part of its first reading, and how English writes it
    static const char* const said[] =
    {
        "you did not try to push 5",                    "(tense past)",
        "You did not try to push 5.",
        "you didn't tell it to stop",                   "(tense past)",
        "You did not tell it to stop.",
        "did you not try to push 5?",                   "(tense past)",
        "Did you not try to push 5?",
        "didn't you tell it that the stack is empty?",  "(tense past)",
        "Did you not tell it that the stack is empty?",
        "you will not try to push 5",                   "(tense future)",
        "You will not try to push 5.",
        "you cannot help it to push 5",                 "(modal can)",
        "You cannot help it push 5.",
        "you mustn't say that it is empty",             "(modal must)",
        "You must not say it is empty.",
        "you could not accept it as the top",           "(modal could)",
        "You could not accept it as the top.",
        NULL
    };
    static const char* const written[] =
    {
        "you did not try to push 5",
        "Vous n'avez pas essayé d'empiler 5.",
        "you will not allow it to push 5",
        "Vous ne lui permettrez pas d'empiler 5.",
        "you cannot help it to push 5",
        "Vous ne pouvez pas l'aider à empiler 5.",
        "did you not tell it to stop?",
        "Est-ce que vous ne lui avez pas dit d'arrêter ?",
        NULL
    };
    struct dj_desc* const en        = d_desc_new(&dj_desc_en);
    struct dj_desc* const fr        = d_desc_new(&dj_desc_fr);
    int                   all       = (en != NULL);
    char                  was[1024] = { 0 };

    (void)d_test_suite_test(_suite,
                            "did not, a modal and cannot negated, and did "
                            "... not asked, before an infinitive (DS184 A)");

    // each sentence: its first reading's part, and written back
    for (size_t i = 0;
         ( (en != NULL) &&
           (said[i] != NULL) );
         i += 3u)
    {
        int right = 0;

        (void)d_strcpy_s(was,
                         sizeof(was),
                         d_internal_tests_desc_meaning(en,
                                                       said[i]));
        right = (strstr(was,
                        said[i + 1u]) != NULL)  &&
                (strstr(was,
                        "(not)") != NULL)       &&
                (d_internal_tests_desc_says(en,
                                            was,
                                            said[i + 2u]));

        // a sentence read or written wrong
        if (!right)
        {
            (void)d_test_suite_note(_suite,
                                    "%s: %s",
                                    said[i],
                                    was);
        }

        all = all && right;
    }

    D_TEST_CHECK(_suite,
                 all);

    (void)d_test_suite_test(_suite,
                            "written in French: the past, the future, can "
                            "and did ... not asked");
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_french_from(en,
                                                   fr,
                                                   written));
    d_desc_free(en);
    d_desc_free(fr);

    return;
}

/*
d_tests_desc_past_perfect_not
  English's past perfect negated and asked, and the perfect asked
negated (DS200 A).
  Tests the following:
  - "you had not pushed 5" and "had you pushed 5?" read in the past
    perfect first, where have not's and have's lines read had as have;
    "have you not pushed 5?", "hadn't you pushed 5?" and "it has not
    stopped" read, as none did
  - each written back as said, "not" after the subject
*/
static void
d_tests_desc_past_perfect_not(
    struct dj_test_suite* _suite
)
{
    // each sentence, a part of its first reading, and how English writes it
    static const char* const said[] =
    {
        "you had not pushed 5",   "(tense past) (aspect perfect) (not)",
        "You had not pushed 5.",
        "had you pushed 5?",      "(tense past) (aspect perfect)",
        "Had you pushed 5?",
        "have you not pushed 5?", "(aspect perfect) (not)",
        "Have you not pushed 5?",
        "hadn't you pushed 5?",   "(tense past) (aspect perfect) (not)",
        "Had you not pushed 5?",
        "it has not stopped",     "(aspect perfect) (not)",
        "It has not stopped.",
        NULL
    };
    struct dj_desc* const en = d_desc_new(&dj_desc_en);

    (void)d_test_suite_test(_suite,
                            "the past perfect negated and asked, and the "
                            "perfect asked negated (DS200 A)");
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_said_back(_suite,
                                                 en,
                                                 said));
    d_desc_free(en);

    return;
}

/*
d_tests_desc_be_perfect
  English's be in the perfect, and the passive in the perfect and the
progressive, negated and asked, and asked after a modal (DS199 A).
  Tests the following:
  - "the stack has been empty", "the stack had not been empty",
    "hasn't the stack been empty?" and "has 5 been on the stack?" read,
    (aspect perfect) on a clause of be, as none did
  - "5 had been pushed", "is 5 being pushed?", "5 was not being
    pushed" and "can 5 be pushed?" read, with (voice passive)
  - each written back as said, "not" after the subject
*/
static void
d_tests_desc_be_perfect(
    struct dj_test_suite* _suite
)
{
    // each sentence, a part of its first reading, and how English writes it
    static const char* const said[] =
    {
        "the stack has been empty",
        "(comp (adj empty)) (aspect perfect)",
        "The stack has been empty.",
        "the stack had not been empty",
        "(tense past) (aspect perfect) (not)",
        "The stack had not been empty.",
        "hasn't the stack been empty?",
        "(aspect perfect) (not)",
        "Has the stack not been empty?",
        "has 5 been on the stack?",
        "(aspect perfect) (on",
        "Has 5 been on the stack?",
        "5 had been pushed",
        "(tense past) (aspect perfect) (voice passive)",
        "5 had been pushed.",
        "is 5 being pushed?",
        "(aspect progressive) (voice passive)",
        "Is 5 being pushed?",
        "5 was not being pushed",
        "(tense past) (aspect progressive) (voice passive) (not)",
        "5 was not being pushed.",
        "can 5 be pushed?",
        "(modal can) (voice passive)",
        "Can 5 be pushed?",
        NULL
    };
    struct dj_desc* const en = d_desc_new(&dj_desc_en);

    (void)d_test_suite_test(_suite,
                            "be's perfect, and the passive's perfect and "
                            "progressive, negated and asked (DS199 A)");
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_said_back(_suite,
                                                 en,
                                                 said));
    d_desc_free(en);

    return;
}

/*
d_tests_desc_modal_perfect
  English's perfect and progressive after a modal or will, negated and
asked, and be's after them (DS201 A).
  Tests the following:
  - "you would have pushed 5", "you will be pushing 5", "you cannot
    have pushed 5" and "could you have pushed 5?" read, the modal or
    will with (aspect perfect) or (aspect progressive), as none did
  - "the stack would have been empty" and "5 could have been pushed"
    read, be's and the passive's
  - each written back as said
*/
static void
d_tests_desc_modal_perfect(
    struct dj_test_suite* _suite
)
{
    // each sentence, a part of its first reading, and how English writes it
    static const char* const said[] =
    {
        "you would have pushed 5",
        "(modal would) (aspect perfect)",
        "You would have pushed 5.",
        "you will be pushing 5",
        "(tense future) (aspect progressive)",
        "You will be pushing 5.",
        "you cannot have pushed 5",
        "(modal can) (aspect perfect)",
        "You cannot have pushed 5.",
        "could you have pushed 5?",
        "(modal could) (aspect perfect)",
        "Could you have pushed 5?",
        "the stack would have been empty",
        "(modal would) (aspect perfect)",
        "The stack would have been empty.",
        "5 could have been pushed",
        "(modal could) (aspect perfect) (voice passive)",
        "5 could have been pushed.",
        NULL
    };
    struct dj_desc* const en = d_desc_new(&dj_desc_en);

    (void)d_test_suite_test(_suite,
                            "a modal or will before the perfect and the "
                            "progressive, and be's after them (DS201 A)");
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_said_back(_suite,
                                                 en,
                                                 said));
    d_desc_free(en);

    return;
}

/*
d_tests_desc_perfect_progressive
  English's perfect progressive, its two aspects in their order
(DS202 A).
  Tests the following:
  - "you have been pushing 5", "you had not been pushing 5" and "have
    you been pushing 5?" read with (aspect perfect) (aspect
    progressive), the perfect's first, as none did
  - "haven't you been pushing 5?" read with not before the subject
  - each written back as said
*/
static void
d_tests_desc_perfect_progressive(
    struct dj_test_suite* _suite
)
{
    // each sentence, a part of its first reading, and how English writes it
    static const char* const said[] =
    {
        "you have been pushing 5",
        "(aspect perfect) (aspect progressive)",
        "You have been pushing 5.",
        "you had not been pushing 5",
        "(tense past) (aspect perfect) (aspect progressive) (not)",
        "You had not been pushing 5.",
        "have you been pushing 5?",
        "(aspect perfect) (aspect progressive)",
        "Have you been pushing 5?",
        "haven't you been pushing 5?",
        "(aspect perfect) (aspect progressive) (not)",
        "Have you not been pushing 5?",
        NULL
    };
    struct dj_desc* const en = d_desc_new(&dj_desc_en);

    (void)d_test_suite_test(_suite,
                            "the perfect progressive, two aspects in their "
                            "order (DS202 A)");
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_said_back(_suite,
                                                 en,
                                                 said));
    d_desc_free(en);

    return;
}

/*
d_tests_desc_asked_not
  English's questions negated after a modal, be and do, with not after
the subject or, as a contraction puts it, before (DS203 A).
  Tests the following:
  - "can't you push 5?", "won't you push 5?", "couldn't you tell it
    to stop?", "won't the stack be empty?", "aren't you pushing 5?"
    and "don't you want to push 5?" read, as none did
  - each written with not after the subject: "Can you not push 5?"
  - two written in French: "Est-ce que vous ne pouvez pas empiler
    5 ?" and "Est-ce que vous ne voulez pas empiler 5 ?"
*/
static void
d_tests_desc_asked_not(
    struct dj_test_suite* _suite
)
{
    // each sentence, a part of its first reading, and how English writes it
    static const char* const said[] =
    {
        "can't you push 5?",             "(modal can) (not)",
        "Can you not push 5?",
        "won't you push 5?",             "(tense future) (not)",
        "Will you not push 5?",
        "couldn't you tell it to stop?", "(modal could) (to",
        "Could you not tell it to stop?",
        "won't the stack be empty?",     "(tense future) (not)",
        "Will the stack not be empty?",
        "aren't you pushing 5?",         "(aspect progressive) (not)",
        "Are you not pushing 5?",
        "don't you want to push 5?",     "(to (clause push (obj 5))) (not)",
        "Do you not want to push 5?",
        NULL
    };
    static const char* const written[] =
    {
        "can't you push 5?",
        "Est-ce que vous ne pouvez pas empiler 5 ?",
        "don't you want to push 5?",
        "Est-ce que vous ne voulez pas empiler 5 ?",
        NULL
    };
    struct dj_desc* const en = d_desc_new(&dj_desc_en);
    struct dj_desc* const fr = d_desc_new(&dj_desc_fr);

    (void)d_test_suite_test(_suite,
                            "questions negated after a modal, be and do, with "
                            "not after or before the subject (DS203 A)");
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_said_back(_suite,
                                                 en,
                                                 said));

    (void)d_test_suite_test(_suite,
                            "two written in French");
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_french_from(en,
                                                   fr,
                                                   written));
    d_desc_free(fr);
    d_desc_free(en);

    return;
}

/*
d_tests_desc_freq_after
  English's how often after an auxiliary (DS205 A).
  Tests the following:
  - "you will never push 5", "you have always pushed 5", "you are
    always pushing 5", "the stack has never been empty", "have you
    ever pushed 5?" and "will the stack ever be empty?" read, (freq
    F) with the auxiliary's part, as none did
  - each written back as said, how often after the auxiliary
*/
static void
d_tests_desc_freq_after(
    struct dj_test_suite* _suite
)
{
    // each sentence, a part of its first reading, and how English writes it
    static const char* const said[] =
    {
        "you will never push 5",          "(freq never) (tense future)",
        "You will never push 5.",
        "you have always pushed 5",       "(freq always) (aspect perfect)",
        "You have always pushed 5.",
        "you are always pushing 5",       "(freq always) (aspect progressive)",
        "You are always pushing 5.",
        "the stack has never been empty", "(freq never) (aspect perfect)",
        "The stack has never been empty.",
        "have you ever pushed 5?",        "(freq ever) (aspect perfect)",
        "Have you ever pushed 5?",
        "will the stack ever be empty?",  "(freq ever) (tense future)",
        "Will the stack ever be empty?",
        NULL
    };
    struct dj_desc* const en = d_desc_new(&dj_desc_en);

    (void)d_test_suite_test(_suite,
                            "how often after a modal, will, have and be "
                            "(DS205 A)");
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_said_back(_suite,
                                                 en,
                                                 said));
    d_desc_free(en);

    return;
}

/*
d_tests_desc_there_not
  English's there negated, and asked negated (DS212 A).
  Tests the following:
  - "there is not a number on the stack", "isn't there a number on
    the stack?", "there cannot be a number on the stack" and "there
    was not a number on the stack" read, the clause's meaning with
    (not), as none did
  - each written back as said where no fold fits, as in a session with
    no stack; the stack's folds are min_stack's tests'
*/
static void
d_tests_desc_there_not(
    struct dj_test_suite* _suite
)
{
    // each sentence, a part of its first reading, and how English writes it
    static const char* const said[] =
    {
        "there is not a number on the stack",    "(not)",
        "There is not a number on the stack.",
        "isn't there a number on the stack?",    "(not)",
        "Is there not a number on the stack?",
        "there cannot be a number on the stack", "(modal can)",
        "There cannot be a number on the stack.",
        "there was not a number on the stack",   "(tense past)",
        "There was not a number on the stack.",
        NULL
    };
    struct dj_desc* const en = d_desc_new(&dj_desc_en);

    (void)d_test_suite_test(_suite,
                            "there negated, and asked negated (DS212 A)");
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_said_back(_suite,
                                                 en,
                                                 said));
    d_desc_free(en);

    return;
}

/*
d_tests_desc_wh_forms
  English's questions asking for a thing in the perfect, the
progressive and negated, whose, and how big in the past (DS210 A).
  Tests the following:
  - "who has pushed 5?", "who did not push 5?", "what has been
    pushed?", "what are you pushing?", "what did you not push?" and
    "how many numbers have you pushed?" read, as none did
  - "whose stack is empty?" read with the possessor asked, (det (poss
    (wh who))), and "how big was the stack?" in the past
  - each written back as said
*/
static void
d_tests_desc_wh_forms(
    struct dj_test_suite* _suite
)
{
    // each sentence, a part of its first reading, and how English writes it
    static const char* const said[] =
    {
        "who has pushed 5?",
        "(subj (wh who)) (obj 5) (aspect perfect)",
        "Who has pushed 5?",
        "who did not push 5?",
        "(tense past) (not)",
        "Who did not push 5?",
        "what has been pushed?",
        "(obj (wh what)) (aspect perfect) (voice passive)",
        "What has been pushed?",
        "what are you pushing?",
        "(obj (wh what)) (aspect progressive)",
        "What are you pushing?",
        "what did you not push?",
        "(obj (wh what)) (tense past) (not)",
        "What did you not push?",
        "how many numbers have you pushed?",
        "(aspect perfect)",
        "How many numbers have you pushed?",
        "whose stack is empty?",
        "(det (poss (wh who)))",
        "Whose stack is empty?",
        "how big was the stack?",
        "(comp (adj big how)) (tense past)",
        "How big was the stack?",
        NULL
    };
    struct dj_desc* const en = d_desc_new(&dj_desc_en);

    (void)d_test_suite_test(_suite,
                            "questions asking for a thing in each form, "
                            "whose, and how big in the past (DS210 A)");
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_said_back(_suite,
                                                 en,
                                                 said));
    d_desc_free(en);

    return;
}

/*
d_tests_desc_few_most
  English's none of, not every, few, most and nobody (DS213 A).
  Tests the following:
  - "few numbers are on the stack" read with (det few), and "a few
    tests failed" with (det a-few), apart; "most numbers are 5" with
    (det most)
  - "none of the numbers is 5", "most of the numbers are 5" and "not
    every number is 5" read, (det none), (det most) and every with
    (not); "nobody pushed 5" read, a pronoun as nothing is
  - each written back as said
*/
static void
d_tests_desc_few_most(
    struct dj_test_suite* _suite
)
{
    // each sentence, a part of its first reading, and how English writes it
    static const char* const said[] =
    {
        "few numbers are on the stack", "(det few) (plural)",
        "Few numbers are on the stack.",
        "a few tests failed",           "(det a-few) (plural)",
        "A few tests failed.",
        "most numbers are 5",           "(det most) (plural)",
        "Most numbers are 5.",
        "none of the numbers is 5",     "(np one (det none) (of",
        "None of the numbers is 5.",
        "most of the numbers are 5",    "(np one (det most) (plural) (of",
        "Most of the numbers are 5.",
        "not every number is 5",        "(det every) (not)",
        "Not every number is 5.",
        "nobody pushed 5",              "(subj (pronoun nobody))",
        "Nobody pushed 5.",
        NULL
    };
    struct dj_desc* const en = d_desc_new(&dj_desc_en);

    (void)d_test_suite_test(_suite,
                            "none of, not every, few, most and nobody (DS213 "
                            "A)");
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_said_back(_suite,
                                                 en,
                                                 said));
    d_desc_free(en);

    return;
}

/*
d_tests_desc_first_last
  English's first, last and next as adverbs, after a command's object
and before its verb (DS208 A).
  Tests the following:
  - "push 5 first", "push 5 last", "first push 5" and "next, pop"
    read with (adv first), (adv last) and (adv next), where "push 5
    first" read five of a word no lexicon had
  - each written with the adverb after: "Push 5 first."
  - written in French: "Empilez 5 d'abord.", "Empilez 5 en
    dernier." and "Dépilez ensuite."
*/
static void
d_tests_desc_first_last(
    struct dj_test_suite* _suite
)
{
    // each sentence, a part of its first reading, and how English writes it
    static const char* const said[] =
    {
        "push 5 first", "(obj 5) (adv first)",
        "Push 5 first.",
        "push 5 last",  "(obj 5) (adv last)",
        "Push 5 last.",
        "first push 5", "(obj 5) (adv first)",
        "Push 5 first.",
        "next, pop",    "(clause pop (adv next))",
        "Pop next.",
        NULL
    };
    static const char* const written[] =
    {
        "push 5 first",
        "Empilez 5 d'abord.",
        "push 5 last",
        "Empilez 5 en dernier.",
        "next, pop",
        "Dépilez ensuite.",
        NULL
    };
    struct dj_desc* const en = d_desc_new(&dj_desc_en);
    struct dj_desc* const fr = d_desc_new(&dj_desc_fr);

    (void)d_test_suite_test(_suite,
                            "first, last and next as adverbs (DS208 A)");
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_said_back(_suite,
                                                 en,
                                                 said));

    (void)d_test_suite_test(_suite,
                            "written in French: d'abord, en dernier, ensuite");
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_french_from(en,
                                                   fr,
                                                   written));
    d_desc_free(fr);
    d_desc_free(en);

    return;
}

/*
d_tests_desc_going_used
  English's near future and habitual past, their own meanings, and
French's aller and imparfait for them (DS204 A).
  Tests the following:
  - "you are going to push 5", "you were not going to push 5", "is the
    stack going to be empty?" and "aren't you going to push 5?" read
    with (aspect prospective); "you used to push 5" and "did you use
    to push 5?" with (tense past) (aspect habitual), as none did
  - each written back as said
  - written in French: "Vous allez empiler 5.", "Vous alliez empiler
    5." and "Vous empiliez 5."; French's reading of aller and an
    infinitive is d_tests_desc_french_to_forms's
*/
static void
d_tests_desc_going_used(
    struct dj_test_suite* _suite
)
{
    // each sentence, a part of its first reading, and how English writes it
    static const char* const said[] =
    {
        "you are going to push 5",
        "(obj 5) (aspect prospective)",
        "You are going to push 5.",
        "you were not going to push 5",
        "(tense past) (aspect prospective) (not)",
        "You were not going to push 5.",
        "is the stack going to be empty?",
        "(aspect prospective)",
        "Is the stack going to be empty?",
        "aren't you going to push 5?",
        "(aspect prospective) (not)",
        "Are you not going to push 5?",
        "you used to push 5",
        "(tense past) (aspect habitual)",
        "You used to push 5.",
        "did you use to push 5?",
        "(tense past) (aspect habitual)",
        "Did you use to push 5?",
        NULL
    };
    static const char* const written[] =
    {
        "you are going to push 5",
        "Vous allez empiler 5.",
        "you were going to push 5",
        "Vous alliez empiler 5.",
        "you used to push 5",
        "Vous empiliez 5.",
        NULL
    };
    struct dj_desc* const en = d_desc_new(&dj_desc_en);
    struct dj_desc* const fr = d_desc_new(&dj_desc_fr);

    (void)d_test_suite_test(_suite,
                            "the near future and the habitual past, their own "
                            "meanings (DS204 A)");
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_said_back(_suite,
                                                 en,
                                                 said));

    (void)d_test_suite_test(_suite,
                            "written in French: aller and an infinitive, and "
                            "the imparfait");
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_french_from(en,
                                                   fr,
                                                   written));
    d_desc_free(fr);
    d_desc_free(en);

    return;
}

/*
d_tests_desc_bare_comp
  English's bare infinitive after an object, for a verb whose line says
to=bare, and an adjective after an object, for a verb whose frames take
comp (DS207 A).
  Tests the following:
  - "make it stop", "let it push 5", "help me push 5", "watch it
    stop", "you made it stop", "did you see it push 5?" and "you
    cannot make it stop" read with (obj X) (to CLAUSE), as none did;
    "I saw it push 5" and "I heard it stop" so, not as a that-clause
    whose verb disagrees; "help me to push 5" read as "help me push
    5" is
  - "keep the stack empty", "you leave the stack empty", "I found the
    stack empty", "can you keep the stack empty?" and "you find it
    very empty" read with (obj X) (comp ADJ), as none did; "make the
    stack empty" first so
  - each written back as said, an infinitive bare after a verb whose
    line says to=bare, "Help me push 5."
*/
static void
d_tests_desc_bare_comp(
    struct dj_test_suite* _suite
)
{
    // each sentence, a part of its first reading, and how English writes it
    static const char* const said[] =
    {
        "make it stop",
        "(obj (pronoun it)) (to (clause stop))",
        "Make it stop.",
        "let it push 5",
        "(clause let (obj (pronoun it)) (to",
        "Let it push 5.",
        "help me push 5",
        "(clause help (obj (pronoun I)) (to",
        "Help me push 5.",
        "help me to push 5",
        "(clause help (obj (pronoun I)) (to",
        "Help me push 5.",
        "watch it stop",
        "(clause watch",
        "Watch it stop.",
        "you made it stop",
        "(tense past) (to (clause stop))",
        "You made it stop.",
        "I saw it push 5",
        "(obj (pronoun it)) (tense past) (to",
        "I saw it push 5.",
        "I heard it stop",
        "(obj (pronoun it)) (tense past) (to",
        "I heard it stop.",
        "did you see it push 5?",
        "(obj (pronoun it)) (tense past) (to",
        "Did you see it push 5?",
        "you cannot make it stop",
        "(modal can) (to (clause stop)) (not)",
        "You cannot make it stop.",
        "keep the stack empty",
        "(comp (adj empty))",
        "Keep the stack empty.",
        "make the stack empty",
        "(comp (adj empty))",
        "Make the stack empty.",
        "you leave the stack empty",
        "(clause leave",
        "You leave the stack empty.",
        "I found the stack empty",
        "(comp (adj empty)) (tense past)",
        "I found the stack empty.",
        "can you keep the stack empty?",
        "(comp (adj empty)) (modal can)",
        "Can you keep the stack empty?",
        "you find it very empty",
        "(comp (adj empty very))",
        "You find it very empty.",
        NULL
    };
    struct dj_desc* const en = d_desc_new(&dj_desc_en);

    (void)d_test_suite_test(_suite,
                            "a bare infinitive or an adjective after the "
                            "object (DS207 A)");
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_said_back(_suite,
                                                 en,
                                                 said));
    d_desc_free(en);

    return;
}

/*
d_tests_desc_ing
  English's -ing form after a verb whose frames take one (DS206 A).
  Tests the following:
  - "stop pushing 5", "start pushing 5", "keep popping", "I like pushing 5",
    "I have finished pushing 5", "did you stop pushing 5?" and their like read
    with (ing CLAUSE), as none did but "start pushing 5", an answer then, a
    start that pushes 5; "stop to push 5" read with (to CLAUSE) as before
  - what the form itself takes: an infinitive, one given to, an adjective, a
    count of times, another -ing form
  - each written back as said
*/
static void
d_tests_desc_ing(
    struct dj_test_suite* _suite
)
{
    // each sentence, a part of its first reading, and how English writes it
    static const char* const said[] =
    {
        "stop pushing 5",
        "(command (clause stop (ing (clause push (obj 5)))))",
        "Stop pushing 5.",
        "stop to push 5",
        "(command (clause stop (to (clause push (obj 5)))))",
        "Stop to push 5.",
        "start pushing 5",
        "(command (clause start (ing (clause push (obj 5)))))",
        "Start pushing 5.",
        "keep popping",
        "(clause keep (ing (clause pop)))",
        "Keep popping.",
        "I like pushing 5",
        "(clause like (subj (pronoun I)) (ing",
        "I like pushing 5.",
        "it stopped working",
        "(tense past) (ing (clause work))",
        "It stopped working.",
        "I have finished pushing 5",
        "(aspect perfect) (ing (clause push (obj 5)))",
        "I have finished pushing 5.",
        "have you stopped popping?",
        "(aspect perfect) (ing (clause pop))",
        "Have you stopped popping?",
        "did you stop pushing 5?",
        "(tense past) (ing (clause push (obj 5)))",
        "Did you stop pushing 5?",
        "I did not stop pushing 5",
        "(tense past) (ing (clause push (obj 5))) (not)",
        "I did not stop pushing 5.",
        "you can keep popping",
        "(modal can) (ing (clause pop))",
        "You can keep popping.",
        "don't start popping",
        "(not (clause start (ing (clause pop))))",
        "Do not start popping.",
        "stop trying to push 5",
        "(ing (clause try (to (clause push (obj 5)))))",
        "Stop trying to push 5.",
        "start giving me numbers",
        "(ing (clause give",
        "Start giving me numbers.",
        "stop being empty",
        "(ing (clause be (comp (adj empty))))",
        "Stop being empty.",
        "try pushing 5 three times",
        "(ing (clause push (obj 5) (times (num 3))))",
        "Try pushing 5 three times.",
        "I hate that it is empty",
        "(clause hate (subj (pronoun I)) (that",
        "I hate it is empty.",
        NULL
    };
    struct dj_desc* const en = d_desc_new(&dj_desc_en);

    (void)d_test_suite_test(_suite,
                            "an -ing form after a verb (DS206 A)");
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_said_back(_suite,
                                                 en,
                                                 said));
    d_desc_free(en);

    return;
}

// dj_tests_desc_kind
//   struct: a kind of English sentence: what it is, and its sentences, each
// with a part of its first reading and how English writes it.
struct dj_tests_desc_kind
{
    const char*        what;  // the kind
    const char* const* said;  // its sentences, NULL after the last
};

// dj_internal_tests_desc_kind_own
//   constant: the one whose thing it is, of any determiner and of more than
// one; and own.
static const char* const dj_internal_tests_desc_kind_own[] =
{
    "a program's name is empty",
    "(det (poss (np program (det a))))",
    "A program's name is empty.",
    "every parameter's name is empty",
    "(det (poss (np parameter (det every))))",
    "Every parameter's name is empty.",
    "no function's body is empty",
    "(det (poss (np function (det no))))",
    "No function's body is empty.",
    "my program's name",
    "(det (poss (np program (det (poss I)))))",
    "My program's name.",
    "the users' files are empty",
    "(det (poss (np user (det the) (plural)))) (plural)",
    "The users' files are empty.",
    "the people's names",
    "(det (poss (np person (det the) (plural)))) (plural)",
    "The people's names.",
    "the program's user's name",
    "(det (poss (np user (det (poss (np program (det the)))))))",
    "The program's user's name.",
    "the box is on its own line",
    "(on (np line (det (poss it)) (adj own)))",
    "The box is on its own line.",
    NULL
};

// dj_internal_tests_desc_kind_rel
//   constant: a clause about a thing, with a not, a modal or the perfect.
static const char* const dj_internal_tests_desc_kind_rel[] =
{
    "a box that does not hold 9 numbers is full",
    "(rel (clause hold (subj (gap))",
    "A box that does not hold nine numbers is full.",
    "a box that can hold 9 numbers",
    "(modal can)))",
    "A box that can hold nine numbers.",
    "a box that has held 9 numbers",
    "(aspect perfect)))",
    "A box that has held nine numbers.",
    "a file that was not saved is open",
    "(tense past) (voice passive) (not)",
    "A file that was not saved is open.",
    "a file that was open is empty",
    "(comp (adj open)) (tense past)",
    "A file that was open is empty.",
    "the files that must be saved",
    "(modal must) (voice passive)",
    "The files that must be saved.",
    "the boxes that have not been opened",
    "(aspect perfect) (voice passive) (not)",
    "The boxes that have not been opened.",
    "the file that the user must save is open",
    "(subj (np user (det the))) (obj (gap)) (modal must)",
    "The file that the user must save is open.",
    "the file the user saved is open",
    "(rel (clause save (subj (np user (det the))) (obj (gap)) (tense past)))",
    "The file that the user saved is open.",
    "every function the program defines",
    "(det every) (rel (clause define (subj (np program",
    "Every function that the program defines.",
    NULL
};

// dj_internal_tests_desc_kind_but
//   constant: what is left out, said with but, and the one a word of order
// says.
static const char* const dj_internal_tests_desc_kind_but[] =
{
    "every box but the last is full",
    "(except (np one (det the) (adj last)))",
    "Every box except the last one is full.",
    "every box, but the last, is full",
    "(except (np one (det the) (adj last)))",
    "Every box except the last one is full.",
    "every box except the first is full",
    "(except (np one (det the) (adj first)))",
    "Every box except the first one is full.",
    "push the first",
    "(obj (np one (det the) (adj first)))",
    "Push the first one.",
    NULL
};

// dj_internal_tests_desc_kind_many
//   constant: how many, said with a bound; some one, only and not all.
static const char* const dj_internal_tests_desc_kind_many[] =
{
    "the box holds at least one number",
    "(obj (np number (num (rel >= 1))))",
    "The box holds at least one number.",
    "the box holds more than one number",
    "(num (rel > 1))",
    "The box holds more than one number.",
    "the box holds no more than one number",
    "(num (rel <= 1))",
    "The box holds at most one number.",
    "the box holds exactly one number",
    "(num (rel = 1))",
    "The box holds exactly one number.",
    "the box holds 5 or more numbers",
    "(num (rel >= 5)) (plural)",
    "The box holds at least 5 numbers.",
    "the box holds 5 numbers or more",
    "(num (rel >= 5)) (plural)",
    "The box holds at least 5 numbers.",
    "the box holds 5 numbers or fewer",
    "(num (rel <= 5)) (plural)",
    "The box holds at most 5 numbers.",
    "the box holds no more than 5 numbers",
    "(num (rel <= 5)) (plural)",
    "The box holds at most 5 numbers.",
    "the box holds no fewer than 5 numbers",
    "(num (rel >= 5)) (plural)",
    "The box holds at least 5 numbers.",
    "the box holds between 3 and 5 numbers",
    "(num (rel between 3 5))",
    "The box holds between 3 and 5 numbers.",
    "the box holds over 100 numbers",
    "(num (rel > 100))",
    "The box holds more than 100 numbers.",
    "the box holds exactly 5 numbers",
    "(num (rel = 5)) (plural)",
    "The box holds exactly 5 numbers.",
    "the box holds more than 5",
    "(obj (np (num (rel > 5)) (plural)))",
    "The box holds more than 5.",
    "the box holds only numbers",
    "(obj (only (np number (plural))))",
    "The box holds only numbers.",
    "push only 5",
    "(obj (only 5))",
    "Push only 5.",
    "only a user may open the file",
    "(subj (only (np user (det a))))",
    "Only a user may open the file.",
    "some user opens the file",
    "(subj (np user (det some)))",
    "Some user opens the file.",
    "not all files are open",
    "(np file (det all) (not) (plural))",
    "Not all files are open.",
    NULL
};

// dj_internal_tests_desc_kind_join
//   constant: two clauses or complements joined, neither, and what one may not
// be in.
static const char* const dj_internal_tests_desc_kind_join[] =
{
    "if the file is open and the box is full, stop",
    "(command (if (and (clause be",
    "If the file is open and the box is full, stop.",
    "stop unless it is full or it holds 9 numbers",
    "(command (unless (or (clause be",
    "Stop unless it is full or it holds nine numbers.",
    "when the stack is empty or it holds 5, pop",
    "(command (when (or (clause be",
    "When the stack is empty or it holds 5, pop.",
    "the file is open and the box is full",
    "(statement (and (clause be",
    "The file is open; the box is full.",
    "the box is full but not saved",
    "(comp (but (adj full) (not (part save))))",
    "The box is full but not saved.",
    "the file is saved and open",
    "(comp (and (part save) (adj open)))",
    "The file is saved and open.",
    "the file is open or saved",
    "(comp (or (adj open) (part save)))",
    "The file is open or saved.",
    "the file is neither open nor saved",
    "(comp (or (adj open) (part save))) (not)",
    "The file is neither open nor saved.",
    "the file was neither open nor empty",
    "(comp (or (adj open) (adj empty))) (tense past) (not)",
    "The file was neither open nor empty.",
    "the box must be open or hold 9 numbers",
    "(same (clause hold (obj (np number (num 9))))",
    "The box must be open or hold nine numbers.",
    "it can push and pop",
    "(modal can)) (same (clause pop))",
    "It can push and pop.",
    "a file may not be in the box",
    "(modal may) (in (np box (det the))) (not)",
    "A file may not be in the box.",
    "it cannot be on the stack",
    "(modal can) (on (np stack (det the))) (not)",
    "It cannot be on the stack.",
    NULL
};

// dj_internal_tests_desc_kind_as
//   constant: what a thing is saved or read as, and what it is called.
static const char* const dj_internal_tests_desc_kind_as[] =
{
    "the error is saved as a file",
    "(voice passive) (as (np file (det a)))",
    "The error is saved as a file.",
    "it must be read as text",
    "(modal must) (voice passive) (as (np text))",
    "It must be read as text.",
    "the file was not saved as text",
    "(tense past) (voice passive) (as (np text)) (not)",
    "The file was not saved as text.",
    "is the file saved as text?",
    "(question (clause save (obj (np file (det the))) (voice passive) (as",
    "Is the file saved as text?",
    "it is called \"todo\"",
    "(clause call (obj (pronoun it)) (voice passive) (as \"todo\"))",
    "It is called \"todo\".",
    "it is named \"todo\"",
    "(clause call (obj (pronoun it)) (voice passive) (as \"todo\"))",
    "It is called \"todo\".",
    "it was called the top",
    "(tense past) (voice passive) (as (np top (det the)))",
    "It was called the top.",
    NULL
};

// dj_internal_tests_desc_kind_asked
//   constant: a question under a verb, in each form.
static const char* const dj_internal_tests_desc_kind_asked[] =
{
    "the user must say what the box holds",
    "(modal must) (that (question (clause hold",
    "The user must say what the box holds.",
    "I do not know whether it is empty",
    "(that (question (clause be (subj (pronoun it)) (comp (adj empty))))) "
        "(not)",
    "I do not know whether it is empty.",
    "did you know whether it is empty?",
    "(tense past) (that (question",
    "Did you know whether it is empty?",
    "tell me who opened the file",
    "(subj (wh who)) (obj (np file (det the))) (tense past)",
    "Tell me who opened the file.",
    "tell me what you pushed",
    "(obj (wh what)) (tense past)",
    "Tell me what you pushed.",
    "tell me what is empty",
    "(subj (wh what)) (comp (adj empty))",
    "Tell me what is empty.",
    "tell me what was pushed",
    "(obj (wh what)) (tense past) (voice passive)",
    "Tell me what was pushed.",
    "tell me where it is",
    "(subj (pronoun it)) (wh where)",
    "Tell me where it is.",
    "tell me why it failed",
    "(wh why) (tense past)",
    "Tell me why it failed.",
    "tell me how it works",
    "(wh how)",
    "Tell me how it works.",
    "tell me which number you pushed",
    "(obj (np number (det which))) (tense past)",
    "Tell me which number you pushed.",
    "I know what I can push",
    "(modal can)",
    "I know what I can push.",
    "tell me if the stack is empty",
    "(that (question (clause be (subj (np stack",
    "Tell me whether the stack is empty.",
    "can you tell me if the stack is empty?",
    "(modal can) (that (question",
    "Can you tell me whether the stack is empty?",
    NULL
};

// dj_internal_tests_desc_kind_told
//   constant: a receiver said first, and what one has tried or is going to do.
static const char* const dj_internal_tests_desc_kind_told[] =
{
    "do you show me the stack?",
    "(to (pronoun I))",
    "Do you show me the stack?",
    "did you show me the stack?",
    "(tense past) (to (pronoun I))",
    "Did you show me the stack?",
    "you did not send us the file",
    "(tense past) (to (pronoun we)) (not)",
    "You did not send us the file.",
    "you will give them 5",
    "(tense future) (to (pronoun they))",
    "You will give them 5.",
    "you have given me 5",
    "(aspect perfect) (to (pronoun I))",
    "You have given me 5.",
    "I am going to give you 5",
    "(aspect prospective) (to (pronoun you))",
    "I am going to give you 5.",
    "remember that it is empty",
    "(command (clause remember (that (clause be",
    "Remember that it is empty.",
    "I have tried to push 5",
    "(aspect perfect) (to (clause push",
    "I have tried to push 5.",
    "I am trying to push 5",
    "(aspect progressive) (to (clause push",
    "I am trying to push 5.",
    "have you tried to push 5?",
    "(aspect perfect) (to (clause push",
    "Have you tried to push 5?",
    "I have told you that it is empty",
    "(aspect perfect) (that (clause be",
    "I have told you that it is empty.",
    "I am going to try to push 5",
    "(aspect prospective) (to (clause push",
    "I am going to try to push 5.",
    "I am going to push 5",
    "(obj 5) (aspect prospective)",
    "I am going to push 5.",
    "it is going to be on the stack",
    "(aspect prospective) (on",
    "It is going to be on the stack.",
    "it is going to be pushed",
    "(aspect prospective) (voice passive)",
    "It is going to be pushed.",
    NULL
};

// dj_internal_tests_desc_kind_words
//   constant: still, allowed, now said otherwise, and what is to be done.
static const char* const dj_internal_tests_desc_kind_words[] =
{
    "is 8 still on the stack?",
    "(subj 8) (on (np stack (det the))) (adv still)",
    "Is 8 still on the stack?",
    "the file must still be saved",
    "(modal must) (voice passive) (adv still)",
    "The file must still be saved.",
    "the file must also be open",
    "(modal must) (adv also)",
    "The file must also be open.",
    "it is already saved",
    "(voice passive) (adv already)",
    "It is already saved.",
    "I have already pushed 5",
    "(aspect perfect) (adv already)",
    "I have already pushed 5.",
    "users are not allowed to stop",
    "(modal may) (not)",
    "Users may not stop.",
    "users are forbidden to stop",
    "(modal may) (not)",
    "Users may not stop.",
    "the file is allowed to be open",
    "(comp (adj open)) (modal may)",
    "The file may be open.",
    "am I allowed to push 5?",
    "(modal may)",
    "May I push 5?",
    "the file has to be saved",
    "(to (clause save (voice passive)))",
    "The file has to be saved.",
    "it has to be on the stack",
    "(to (clause be (on (np stack (det the)))))",
    "It has to be on the stack.",
    "you are told to stop",
    "(voice passive) (to (clause stop))",
    "You are told to stop.",
    "I was told that it is empty",
    "(tense past) (voice passive) (that",
    "I was told that it is empty.",
    "is the stack empty right now?",
    "(adv now)",
    "Is the stack empty now?",
    "is the stack empty at the moment?",
    "(adv now)",
    "Is the stack empty now?",
    "does it hold 8 at the moment?",
    "(adv now)",
    "Does it hold 8 now?",
    "push the top plus 1",
    "(calc (+ (np top (det the)) 1))",
    "Push the top plus 1.",
    "push 6 and what is on top?",
    "(and (command (clause push (obj 6))) (question",
    "Push 6 and what is on top?",
    "push 6; what is on top?",
    "(and (command (clause push (obj 6))) (question",
    "Push 6 and what is on top?",
    NULL
};

// dj_internal_tests_desc_kinds
//   constant: the kinds of DS217 A, in the order they were built.
static const struct dj_tests_desc_kind dj_internal_tests_desc_kinds[] =
{
    { "the one whose thing it is, of any determiner and of more than one",
      dj_internal_tests_desc_kind_own },
    { "a clause about a thing, with a not, a modal or the perfect",
      dj_internal_tests_desc_kind_rel },
    { "what is left out, said with but, and the one a word of order says",
      dj_internal_tests_desc_kind_but },
    { "how many, said with a bound; some one, only and not all",
      dj_internal_tests_desc_kind_many },
    { "two clauses or complements joined, neither, and what one may not be in",
      dj_internal_tests_desc_kind_join },
    { "what a thing is saved or read as, and what it is called",
      dj_internal_tests_desc_kind_as },
    { "a question under a verb, in each form",
      dj_internal_tests_desc_kind_asked },
    { "a receiver said first, and what one has tried or is going to do",
      dj_internal_tests_desc_kind_told },
    { "still, allowed, now said otherwise, and what is to be done",
      dj_internal_tests_desc_kind_words }
};

/*
d_tests_desc_kinds
  English that rules and questions meet, read as none of it was (DS217 A).
  Tests the following:
  - each kind's sentences, a part of each one's first reading, and each
    written back as said
*/
static void
d_tests_desc_kinds(
    struct dj_test_suite* _suite
)
{
    struct dj_desc* const en = d_desc_new(&dj_desc_en);

    // each kind
    for (size_t i = 0;
         i < sizeof(dj_internal_tests_desc_kinds) /
                 sizeof(dj_internal_tests_desc_kinds[0]);
         ++i)
    {
        (void)d_test_suite_test(_suite,
                                dj_internal_tests_desc_kinds[i].what);
        D_TEST_CHECK(_suite,
                     d_internal_tests_desc_said_back(
                         _suite,
                         en,
                         dj_internal_tests_desc_kinds[i].said));
    }

    d_desc_free(en);

    return;
}

/*
d_tests_desc_writes_only
  A session that only writes lasts as one that reads does (DS188 A): a write
gives back what it took from the scratch, and d_desc_scratch_clear gives back
the rest.
  Tests the following:
  - one term, read once, written 1500 times by a session that reads no
    sentence, each "Push 5.", where before the 992nd was written as none
  - a term read and written 1500 times, the scratch given back after each,
    each written; and d_desc_scratch_clear with no session refused
*/
static void
d_tests_desc_writes_only(
    struct dj_test_suite* _suite
)
{
    static const char                text[] = "(command (clause push (obj 5)))";
    struct dj_desc* const            en     = d_desc_new(&dj_desc_en);
    const struct dj_desc_term* const once   =
        (en != NULL) ? d_desc_term_read(en,
                                        text,
                                        sizeof(text) - 1u)
                     : NULL;
    char                             said[64] = { 0 };
    int                              each     = (once != NULL);
    int                              again    = (once != NULL);

    (void)d_test_suite_test(_suite,
                            "a session that only writes lasts as one "
                            "that reads does (DS188 A)");

    // the one term, written again and again with nothing read
    for (size_t i = 0;
         ( (each) &&
           (i < 1500u) );
         ++i)
    {
        each = ( (d_desc_say(en,
                             once,
                             NULL,
                             said,
                             sizeof(said)) > 0u) &&
                 (strcmp(said,
                         "Push 5.") == 0) );
    }

    // a term read each time, the scratch given back after its write
    for (size_t i = 0;
         ( (again) &&
           (i < 1500u) );
         ++i)
    {
        again = (d_internal_tests_desc_says(en,
                                            text,
                                            "Push 5.")) &&
                (d_desc_scratch_clear(en) == D_DESC_OK);
    }

    D_TEST_CHECK(_suite,
                 each);
    D_TEST_CHECK(_suite,
                 again);
    D_TEST_CHECK(_suite,
                 d_desc_scratch_clear(NULL) == D_DESC_BAD_ARGUMENT);
    d_desc_free(en);

    return;
}

/*
d_tests_desc_reader
  The reader's tables, as a host asked of them on 12-22 (DS142, DS147).
  Tests the following:
  - tables built without the exact pass by default, with it where the session
    says, and the same sentence read either way (DS147 A)
  - a grammar whose line makes a conflict no line declares: taken, the first
    read's report counting them, a call saying them (DS142 C)
  - the same refused where the session is strict, saying them, and the session
    reading as before
  - a budget the tables pass: the chart reader reads, the report saying so;
    no budget, the tables again
*/
static void
d_tests_desc_reader(
    struct dj_test_suite* _suite
)
{
    static const char       line[] =
        "ITEM i.either read : either {ITEM} or {ITEM} => (or $1 $2)\n";
    static const char       blick[] =
        "NP np.blick read : {DET} blick {noun.new.sg} {many POSTS} => (np $2 "
        "$1 (blick) $3...)\n";
    static const char       text[] = "the stack is empty";
    char                    why[2048] = { 0 };
    struct dj_desc_report   report;
    struct dj_desc* const   taking   = d_desc_new(&dj_desc_en);
    struct dj_desc* const   refusing = d_desc_new(&dj_desc_en);

    memset(&report,
           0,
           sizeof(report));

    // no sessions: nothing to check
    if ( (taking == NULL) ||
         (refusing == NULL) )
    {
        d_desc_free(taking);
        d_desc_free(refusing);

        return;
    }

    (void)d_test_suite_test(_suite,
                            "the exact pass left out by default, and kept "
                            "where the session says (DS147 A)");
    D_TEST_CHECK(_suite,
                 ( (d_desc_set_lr_exact(taking,
                                        2u) == D_DESC_BAD_ARGUMENT)  &&
                   (d_desc_set_lr_exact(refusing,
                                        1u) == D_DESC_OK)            &&
                   (d_internal_tests_desc_reads(
                        refusing,
                        text,
                        "(statement (clause be (subj (np stack (det the))) "
                        "(comp (adj empty))))"))                     &&
                   (d_desc_set_lr_exact(refusing,
                                        D_CFG_DESC_LR_EXACT) == D_DESC_OK) ));

    (void)d_test_suite_test(_suite,
                            "a conflict no line declares: taken, counted "
                            "and said (DS142 C)");
    D_TEST_CHECK(_suite,
                 ( (d_desc_grammar(taking,
                                   line,
                                   sizeof(line) - 1u,
                                   why,
                                   sizeof(why)) == 0)   &&
                   (d_desc_read(taking,
                                text,
                                strlen(text),
                                &report) == D_DESC_OK)  &&
                   (report.undeclared != 0u)            &&
                   (report.fallback == 0u)              &&
                   (d_desc_undeclared(taking,
                                      why,
                                      sizeof(why)) ==
                    (int)report.undeclared)             &&
                   (strstr(why,
                           "either") != NULL) ));

    (void)d_test_suite_test(_suite,
                            "refused where the session is strict, the "
                            "session reading as before");
    D_TEST_CHECK(_suite,
                 ( (d_desc_set_grammar_strict(refusing,
                                              2u) == D_DESC_BAD_ARGUMENT)  &&
                   (d_desc_set_grammar_strict(refusing,
                                              1u) == D_DESC_OK)            &&
                   (d_desc_grammar(refusing,
                                   blick,
                                   sizeof(blick) - 1u,
                                   why,
                                   sizeof(why)) == -2)                     &&
                   (strstr(why,
                           "np.blick") != NULL)                            &&
                   (d_desc_read(refusing,
                                text,
                                strlen(text),
                                &report) == D_DESC_OK)                     &&
                   (report.undeclared == 0u)                               &&
                   (d_desc_undeclared(refusing,
                                      why,
                                      sizeof(why)) == 0) ));

    (void)d_test_suite_test(_suite,
                            "past the tables' budget, the chart reader "
                            "reads, the report saying so");
    D_TEST_CHECK(_suite,
                 ( (d_desc_set_lr_budget(NULL,
                                         1000u) == D_DESC_BAD_ARGUMENT)  &&
                   (d_desc_set_lr_budget(refusing,
                                         1000u) == D_DESC_OK)            &&
                   (d_internal_tests_desc_reads(
                        refusing,
                        text,
                        "(statement (clause be (subj (np stack (det the))) "
                        "(comp (adj empty))))"))                         &&
                   (d_desc_read(refusing,
                                text,
                                strlen(text),
                                &report) == D_DESC_OK)                   &&
                   (report.fallback == 1u)                               &&
                   (d_desc_undeclared(refusing,
                                      why,
                                      sizeof(why)) == -1)                &&
                   (d_desc_set_lr_budget(refusing,
                                         0u) == D_DESC_OK)               &&
                   (d_desc_read(refusing,
                                text,
                                strlen(text),
                                &report) == D_DESC_OK)                   &&
                   (report.fallback == 0u) ));

    d_desc_free(taking);
    d_desc_free(refusing);

    return;
}

/*
d_tests_desc_place
  A line placed in a .lex text (d_desc_lexicon_place, DS51 B).
  Tests the following:
  - among its category in the part named, in order, the rest kept
  - a text that has the word refuses it; replaced, its line takes the place
  - a text whose lines end in "\r\n" gives the line "\r\n"
  - no such part: the whole text; no entry of its category: the part's end,
    after a last line with no break
  - a line that is not one entry is refused
*/
static
void
d_tests_desc_place(
    struct dj_test_suite* _suite
)
{
    static const char* const text =
        "@domain core\n"
        "# ==== the universal core ====\n"
        "noun thing\n"
        "\n"
        "# ==== the common core ====\n"
        "noun apple\n"
        "noun \"goal box\"\n"
        "verb carry\n"
        "\n"
        "# ==== djinterp ====\n"
        "noun zebra\n";
    static const char* const crlf =
        "@domain core\r\n"
        "noun apple\r\n"
        "noun cherry\r\n";
    static const char* const bare =
        "@domain test\n"
        "verb carry";
    struct dj_desc_lexicon* const check = d_desc_lexicon_new(&dj_desc_en,
                                                             "check");
    const size_t                  box   = (size_t)(strstr(text,
                                                          "noun \"goal") -
                                                   text);
    char*                         out   = NULL;
    size_t                        size  = 0u;
    size_t                        at    = 0u;
    char                          why[128] = { 0 };

    (void)d_test_suite_test(_suite,
                            "a line placed among its category, in order");
    D_TEST_CHECK(_suite,
                 ( (d_desc_lexicon_place(text,
                                         strlen(text),
                                         "noun blicket gloss=\"a thing\"",
                                         "the common core",
                                         D_DESC_PLACE_ADD,
                                         &out,
                                         &size,
                                         &at,
                                         why,
                                         sizeof(why)) == 0)  &&
                   (at == 7u)                                &&
                   (size == strlen(text) + 29u)              &&
                   (strstr(out,
                           "noun apple\nnoun blicket gloss=\"a thing\"\n"
                           "noun \"goal box\"\n") != NULL)   &&
                   (memcmp(out,
                           text,
                           box) == 0)                        &&
                   (memcmp(out + box + 29u,
                           text + box,
                           strlen(text) - box + 1u) == 0) ));
    D_TEST_CHECK(_suite,
                 ( (check != NULL)                 &&
                   (d_desc_lexicon_load(check,
                                        out,
                                        size,
                                        NULL,
                                        0u) == 0)  &&
                   (d_desc_lexicon_find(check,
                                        "blicket",
                                        D_DESC_CATEGORY_NOUN) != NULL) ));
    free(out);

    (void)d_test_suite_test(_suite,
                            "a text that has the word: refused or replaced");
    D_TEST_CHECK(_suite,
                 ( (d_desc_lexicon_place(text,
                                         strlen(text),
                                         "noun \"Goal  Box\" gloss=\"a goal\"",
                                         "the common core",
                                         D_DESC_PLACE_ADD,
                                         &out,
                                         &size,
                                         &at,
                                         why,
                                         sizeof(why)) == 1)  &&
                   (out == NULL)                             &&
                   (at == 7u)                                &&
                   (strstr(why,
                           "has the word already") != NULL) ));
    D_TEST_CHECK(_suite,
                 ( (d_desc_lexicon_place(text,
                                         strlen(text),
                                         "noun \"goal box\" gloss=\"a goal\"",
                                         "the common core",
                                         D_DESC_PLACE_REPLACE,
                                         &out,
                                         &size,
                                         &at,
                                         why,
                                         sizeof(why)) == 0)  &&
                   (at == 7u)                                &&
                   (strstr(out,
                           "noun apple\nnoun \"goal box\" gloss=\"a goal\"\n"
                           "verb carry\n") != NULL) ));
    free(out);

    (void)d_test_suite_test(_suite,
                            "a line takes the text's own break");
    D_TEST_CHECK(_suite,
                 ( (d_desc_lexicon_place(crlf,
                                         strlen(crlf),
                                         "noun banana",
                                         "the common core",
                                         D_DESC_PLACE_ADD,
                                         &out,
                                         &size,
                                         &at,
                                         why,
                                         sizeof(why)) == 0)  &&
                   (at == 3u)                                &&
                   (strcmp(out,
                           "@domain core\r\nnoun apple\r\nnoun banana\r\n"
                           "noun cherry\r\n") == 0) ));
    free(out);

    (void)d_test_suite_test(_suite,
                            "no such part, and none of its category");
    D_TEST_CHECK(_suite,
                 ( (d_desc_lexicon_place(bare,
                                         strlen(bare),
                                         "adj glad",
                                         "the common core",
                                         D_DESC_PLACE_ADD,
                                         &out,
                                         &size,
                                         &at,
                                         why,
                                         sizeof(why)) == 0)  &&
                   (at == 3u)                                &&
                   (strcmp(out,
                           "@domain test\nverb carry\nadj glad\n") == 0) ));
    free(out);

    (void)d_test_suite_test(_suite,
                            "a line that is not one entry");
    D_TEST_CHECK(_suite,
                 ( (d_desc_lexicon_place(text,
                                         strlen(text),
                                         "# a comment",
                                         NULL,
                                         D_DESC_PLACE_ADD,
                                         &out,
                                         &size,
                                         &at,
                                         why,
                                         sizeof(why)) == -1)  &&
                   (d_desc_lexicon_place(text,
                                         strlen(text),
                                         "noun a\nnoun b",
                                         NULL,
                                         D_DESC_PLACE_ADD,
                                         &out,
                                         &size,
                                         &at,
                                         why,
                                         sizeof(why)) == -1)  &&
                   (out == NULL) ));

    d_desc_lexicon_free(check);

    return;
}


//==============================================================================
// 4.  THE GRAMMAR AND READING
//==============================================================================

// sentences and the meanings they read to, best reading first
static const struct
{
    const char* said;
    const char* means;
} dj_internal_tests_desc_readings[] =
{
    { "push 3, 8 and 13",
      "(command (clause push (obj (and 3 8 13))))" },
    { "push twenty-one onto the stack",
      "(command (clause push (obj 21) (onto (np stack (det the)))))" },
    { "is the stack empty?",
      "(question (clause be (subj (np stack (det the))) (comp (adj "
      "empty))))" },
    { "how many numbers are on the stack?",
      "(question (clause be (subj (np number (det how-many) (plural))) (on "
      "(np stack (det the)))))" },
    { "pop two numbers",
      "(command (clause pop (obj (np number (num 2)))))" },
    { "pop 2 nubmers",
      "(command (clause pop (obj (np nubmer* (num 2)))))" },
    // after "X of Y" or a clause, the nearer noun's, as the near rule parts
    // the tie (DS5 A): a clause, a phrase, a list; and agreement over that,
    // "are" taking the list of two
    { "the top of the stack that is empty is 5",
      "(statement (clause be (subj (np top (det the) (of (np stack (det the) "
      "(rel (clause be (subj (gap)) (comp (adj empty)))))))) (comp 5)))" },
    { "the top of the stack on the table is 5",
      "(statement (clause be (subj (np top (det the) (of (np stack (det the) "
      "(on (np table (det the))))))) (comp 5)))" },
    { "the size of the stack or the file is 5",
      "(statement (clause be (subj (np size (det the) (of (or (np stack "
      "(det the)) (np file (det the)))))) (comp 5)))" },
    { "the file that is empty and the stack are open",
      "(statement (clause be (subj (and (np file (det the) (rel (clause be "
      "(subj (gap)) (comp (adj empty))))) (np stack (det the)))) (comp (adj "
      "open))))" },
    // nested: the nearest of three nouns, and the last item of a list
    { "the top of the file of 5 that is empty is 5",
      "(statement (clause be (subj (np top (det the) (of (np file (det the) "
      "(of 5) (rel (clause be (subj (gap)) (comp (adj empty)))))))) (comp "
      "5)))" },
    { "the size of 5 and the stack that is empty is 2",
      "(statement (clause be (subj (np size (det the) (of (and 5 (np stack "
      "(det the) (rel (clause be (subj (gap)) (comp (adj empty))))))))) "
      "(comp 2)))" },
    // contractions, read as the words they stand for (L30 B); one read two
    // ways reads the way that reads, the commoner where both do
    { "don't pop",
      "(command (not (clause pop)))" },
    { "isn't the stack empty?",
      "(question (clause be (subj (np stack (det the))) (comp (adj empty)) "
      "(not)))" },
    { "what\xE2\x80\x99s on top?",
      "(question (clause be (subj (wh what)) (on (np top))))" },
    { "it's empty",
      "(statement (clause be (subj (pronoun it)) (comp (adj empty))))" },
    { NULL, NULL }
};

/*
d_tests_desc_budget
  With a budget small enough (a build with D_CFG_DESC_BUDGET at 256 KiB or
less, as check_desc.sh makes one), a sentence of 121 numbers is past it:
its reading stops with D_DESC_BUDGET, and the next sentence reads.
  Tests the following:
  - a reading past its budget stops there, and the next one reads
*/
static void
d_tests_desc_budget(
    struct dj_test_suite* _suite,
    struct dj_desc*       _session
)
{
#if ( (D_CFG_DESC_BUDGET != 0) &&                                              \
      (D_CFG_DESC_BUDGET <= 262144) )
    struct dj_desc_report   report = { 0 };
    char                    many[1024] = { 0 };
    size_t                  at = 6;
    unsigned                k = 0u;

    (void)d_test_suite_test(_suite,
                            "a reading past its budget stops there, "
                            "and the next one reads");

    // "push 1, 2, ... 120 and 121"
    memcpy(many,
           "push 1",
           6u);

    // each number after the first, a comma or "and" before it
    for (k = 2; k <= 121u; ++k)
    {
        memcpy(many + at,
               (k == 121u) ? " and " : ", ",
               (k == 121u) ? 5u : 2u);
        at += (k == 121u) ? 5u : 2u;

        // its hundreds
        if (k >= 100u)
        {
            many[at++] = (char)('0' + k / 100u);
        }

        // its tens
        if (k >= 10u)
        {
            many[at++] = (char)('0' + (k / 10u) % 10u);
        }

        many[at++] = (char)('0' + k % 10u);
    }

    many[at] = '\0';
    D_TEST_CHECK(_suite,
                 d_desc_read(_session,
                             many,
                             at,
                             &report) ==
                 D_DESC_BUDGET);
    D_TEST_CHECK(_suite,
                 d_desc_read(_session,
                             "pop two numbers",
                             15u,
                             &report) == D_DESC_OK);
#else
    (void)_suite;
    (void)_session;
#endif  // D_CFG_DESC_BUDGET

    return;
}

/*
d_tests_desc_grammar
  The core grammar, a bad grammar, and sentences read.
  Tests the following:
  - the English core grammar loads
  - a bad grammar is refused by its line
  - a comment after a construction's line is not part of it (L50 B)
  - sentences read into the intermediate form
*/
static void
d_tests_desc_grammar(
    struct dj_test_suite* _suite
)
{
    static const char* const  bad  = "\nX x.y : {nown} => (x)\n";
    static const char* const  loop = "LOOP x : {LOOP} => $1\n";
    static const char* const  note = "S x.noted : zork \"zap\"  # a note\n"
                                     "    => (statement (say \"a # b\")) # a "
                                     "note\n";
    char                      why[256] = { 0 };
    size_t                    i = 0u;

    struct dj_desc* session = d_desc_new(&dj_desc_en);

    (void)d_test_suite_test(_suite,
                            "the English core grammar loads");

    D_TEST_CHECK(_suite,
                 session != NULL);

    // no session: nothing to check
    if (session == NULL)
    {
        return;
    }

    (void)d_test_suite_test(_suite,
                            "a bad grammar is refused by its line");

    D_TEST_CHECK(_suite,
                 d_desc_grammar(session,
                                bad,
                                strlen(bad),
                                why,
                                sizeof(why)) == 2);
    D_TEST_CHECK(_suite,
                 strstr(why,
                        "not a slot") != NULL);
    // left recursion loads (DS8 A); a category that reads itself alone
    // would read every sentence endlessly many ways
    D_TEST_CHECK(_suite,
                 d_desc_grammar(session,
                                loop,
                                strlen(loop),
                                why,
                                sizeof(why)) != 0);
    D_TEST_CHECK(_suite,
                 strstr(why,
                        "read itself") != NULL);

    (void)d_test_suite_test(_suite,
                            "a comment after a construction's line "
                            "is not part of it (L50 B)");

    D_TEST_CHECK(_suite,
                 d_desc_grammar(session,
                                note,
                                strlen(note),
                                why,
                                sizeof(why)) == 0);
    D_TEST_CHECK_TEXT(
        _suite,
        "zork zap",
        d_test_text_cstr(d_internal_tests_desc_meaning(session,
                                                       "zork zap")),
        d_test_text_cstr("(statement (say \"a # b\"))"));

    struct dj_desc_lexicon* words = d_desc_lexicon_new(&dj_desc_en,
                                                       "stack");
    (void)d_desc_lexicon_load(words,
                              dj_internal_tests_desc_stack_words,
                              strlen(dj_internal_tests_desc_stack_words),
                              NULL,
                              0);
    (void)d_desc_use(session,
                     words);

    (void)d_test_suite_test(_suite,
                            "sentences read into the intermediate "
                            "form");

    // each sentence and what it reads as
    for (i = 0; dj_internal_tests_desc_readings[i].said != NULL; ++i)
    {
        D_TEST_CHECK_TEXT(
            _suite,
            dj_internal_tests_desc_readings[i].said,
            d_test_text_cstr(d_internal_tests_desc_meaning(
                                 session,
                                 dj_internal_tests_desc_readings[i].said)),
            d_test_text_cstr(dj_internal_tests_desc_readings[i].means));
    }

    d_tests_desc_budget(_suite,
                        session);

    d_desc_free(session);
    d_desc_lexicon_free(words);

    return;
}

// lines that the readers once misread, each now refused by its line, with
// why (res/abnf/desc/desc_gram.abnf and desc_lex.abnf say what a line is)
static const struct
{
    const char* text;
    int         line;
    const char* why;
} dj_internal_tests_desc_bad_grammars[] =
{
    { "s x : a => (b)\n",                 1, "not a category" },
    { "S X : a => (b)\n",                 1, "not a name" },
    { "S x : {CL => (b)\n",               1, "an unclosed { or [" },
    { "S x : [the} {CL} => (b)\n",        1, "an unclosed { or [" },
    { "S x : \"no one {CL} => (b)\n",     1, "an unended quote" },
    { "S x : => (b)\n",                   1, "a construction with no pattern" },
    { "# a note\n    S x : a => (b)\n",   2, "carries on no construction" },
    { "S x : a => (b)\n\n    S y : a => (b)\n", 3,
      "carries on no construction" },
    { "S x : a\n    b => (b\n    c)\nS y : {=} => (b)\n", 4,
      "a lemma slot with no lemma" },
    { NULL, 0, NULL }
}, dj_internal_tests_desc_bad_words[] =
{
    { "noun x gloss=\"unended\n",         1, "an unended quote" },
    { "noun x\nnoun y rank=-1\n",         2, "not a number" },
    { "noun x class=256\n",               1, "not a number" },
    { "noun x class=two\n",               1, "not a number" },
    { "pronoun \"a b c d e f g\" 3.sg\n", 1, "more words" },
    { NULL, 0, NULL }
};

/*
d_tests_desc_refusals
  Lines a grammar or a lexicon refuses, and why.
  Tests the following:
  - a grammar line once misread is refused by its line, with why
  - a lexicon line once misread is refused by its line, with why
  - the most a lexicon line holds loads
*/
static void
d_tests_desc_refusals(
    struct dj_test_suite* _suite
)
{
    const char*               text = NULL;
    char                      why[256] = { 0 };
    char                      line[1200] = { 0 };

    struct dj_desc* session = d_desc_new(&dj_desc_en);
    struct dj_desc_lexicon* words = d_desc_lexicon_new(&dj_desc_en,
                                                       "probe");

    // no session or no words
    if ( (session == NULL) ||
         (words == NULL) )
    {
        D_TEST_CHECK(_suite,
                     ( (session != NULL) &&
                       (words != NULL) ));
        d_desc_free(session);
        d_desc_lexicon_free(words);

        return;
    }

    (void)d_test_suite_test(_suite,
                            "a grammar line once misread is refused "
                            "by its line, with why");

    // each grammar that must be refused
    for (size_t i = 0; dj_internal_tests_desc_bad_grammars[i].text != NULL; ++i)
    {
        text = dj_internal_tests_desc_bad_grammars[i].text;
        D_TEST_CHECK(_suite,
                     d_desc_grammar(session,
                                    text,
                                    strlen(text),
                                    why,
                                    sizeof(why)) ==
                     dj_internal_tests_desc_bad_grammars[i].line);
        D_TEST_CHECK(_suite,
                     strstr(why,
                            dj_internal_tests_desc_bad_grammars[i].why)
                     != NULL);
    }

#if (D_CFG_DESC_LINE <= 1100)
    memset(line,
           0,
           sizeof(line));
    memcpy(line,
           "S x : ",
           6u);
    memset(line + 6,
           'w',
           1100u);
    memcpy(line + 1106,
           " => (x)\n",
           8u);
    D_TEST_CHECK(_suite,
                 d_desc_grammar(session,
                                line,
                                strlen(line),
                                why,
                                sizeof(why)) == 1);
    D_TEST_CHECK(_suite,
                 strstr(why,
                        "longer than a line may be") != NULL);
#endif  // D_CFG_DESC_LINE

    (void)d_test_suite_test(_suite,
                            "a lexicon line once misread is refused "
                            "by its line, with why");

    // each lexicon line that must be refused
    for (size_t i = 0; dj_internal_tests_desc_bad_words[i].text != NULL; ++i)
    {
        text = dj_internal_tests_desc_bad_words[i].text;
        D_TEST_CHECK(_suite,
                     d_desc_lexicon_load(words,
                                         text,
                                         strlen(text),
                                         why,
                                         sizeof(why)) ==
                     dj_internal_tests_desc_bad_words[i].line);
        D_TEST_CHECK(_suite,
                     strstr(why,
                            dj_internal_tests_desc_bad_words[i].why)
                     != NULL);
    }

    memset(line,
           0,
           sizeof(line));
    memcpy(line,
           "noun x",
           6u);

    // a field more than a line holds
    for (size_t i = 0; i < D_DESC_LEX_FIELDS - 1u; ++i)
    {
        memcpy(line + 6u + i * 5u,
               " mass",
               5u);
    }

    D_TEST_CHECK(_suite,
                 d_desc_lexicon_load(words,
                                     line,
                                     strlen(line),
                                     why,
                                     sizeof(why)) == 1);
    D_TEST_CHECK(_suite,
                 strstr(why,
                        "more fields") != NULL);

    (void)d_test_suite_test(_suite,
                            "the most a lexicon line holds loads");

    line[6u + (D_DESC_LEX_FIELDS - 2u) * 5u] = '\0';
    text = "pronoun \"a b c d e f\" 3.sg class=255 rank=4294967295\n";
    D_TEST_CHECK(_suite,
                 d_desc_lexicon_load(words,
                                     line,
                                     strlen(line),
                                     NULL,
                                     0u) == 0);
    D_TEST_CHECK(_suite,
                 d_desc_lexicon_load(words,
                                     text,
                                     strlen(text),
                                     NULL,
                                     0u) == 0);

    d_desc_free(session);
    d_desc_lexicon_free(words);

    return;
}

// lexicon texts whose values stand in one form only: a '#' that would begin a
// comment, a tab, quotes a value holds, which pair with those around it
static const char* const dj_internal_tests_desc_back_words[] =
{
    "noun \"#\" gloss=hash\n",
    "noun x gloss=\"one\ttwo\"\n",
    "noun x gloss=\"\"\n",
    "noun x gloss=a\"b c\"d\n",
    "noun x gloss=\"b c\"d\n",
    "noun x gloss=\"a \"b\" c\"\n",
    "noun x gloss=\"\"a\" \"b\"\"\n",
    "noun x gloss=#a\"b c\"\n",
    NULL
};

/*
d_tests_desc_written_back
  A lexicon's text, which must load as the lexicon it was written from.
  Tests the following:
  - each value is written in the form that reads back: with a '#', a tab or
    quotes of its own, and empty
  - a line with a control character is refused, by its line, and with a tab
    or a '\r' at its end it is not
*/
static void
d_tests_desc_written_back(
    struct dj_test_suite* _suite
)
{
    char out[128] = { 0 };
    char why[256] = { 0 };

    (void)d_test_suite_test(_suite,
                            "a lexicon's value is written in the form that "
                            "reads back");

    // each text, loaded and written
    for (size_t i = 0; dj_internal_tests_desc_back_words[i] != NULL; ++i)
    {
        const char* const       text  = dj_internal_tests_desc_back_words[i];
        struct dj_desc_lexicon* words = d_desc_lexicon_new(&dj_desc_en,
                                                           "back");

        D_TEST_CHECK(_suite,
                     d_desc_lexicon_load(words,
                                         text,
                                         strlen(text),
                                         why,
                                         sizeof(why)) == 0);
        (void)d_desc_lexicon_write(words,
                                   out,
                                   sizeof(out));
        D_TEST_CHECK_TEXT(_suite,
                          "the text written back",
                          d_test_text_cstr(out),
                          d_test_text_cstr(text));
        d_desc_lexicon_free(words);
    }

    (void)d_test_suite_test(_suite,
                            "a lexicon line with a control character is "
                            "refused");

    static const char       zero[]  = "noun x\nnoun y gloss=a\0b\n";
    static const char       other[] = "noun x gloss=\"a\rb\"\n";
    static const char       ends[]  = "noun\tx\tgloss=a\r\n";
    struct dj_desc_lexicon* words   = d_desc_lexicon_new(&dj_desc_en,
                                                         "controls");

    D_TEST_CHECK(_suite,
                 d_desc_lexicon_load(words,
                                     zero,
                                     sizeof(zero) - 1u,
                                     why,
                                     sizeof(why)) == 2);
    D_TEST_CHECK(_suite,
                 strstr(why,
                        "a control character") != NULL);
    D_TEST_CHECK(_suite,
                 d_desc_lexicon_load(words,
                                     other,
                                     sizeof(other) - 1u,
                                     why,
                                     sizeof(why)) == 1);
    D_TEST_CHECK(_suite,
                 d_desc_lexicon_load(words,
                                     ends,
                                     sizeof(ends) - 1u,
                                     why,
                                     sizeof(why)) == 0);
    d_desc_lexicon_free(words);

    return;
}


//==============================================================================
// 5.  TIES
//==============================================================================

// constructions that tie with core's, made for the rules to part: "push 5"
// read flat, ranked before core's; "push the zork" read with no new word, at
// what the new word costs
static const char* const dj_internal_tests_desc_tie_grammar =
    "S zz.flat read rank=-1 : push {number}  => (statement (flat $1))\n"
    "S zz.zork read cost=1  : push the zork  => (statement (zork))\n";

/**
 * @brief What a session puts first with a chain of ties: its first reading's
 *        meaning, when the chain leaves one first.
 *
 * @param[in,out] _session   the session; its ties become the chain.
 * @param[in]     _rules     the chain, as text.
 * @param[in]     _sentence  the sentence read.
 * @param[out]    _report    the reading's report.
 * @return the meaning, in a static buffer the next call writes over; "" when
 *         the chain leaves a tie, or nothing reads.
 */
static const char*
d_internal_tests_desc_tie_first(
    struct dj_desc*        _session,
    const char*            _rules,
    const char*            _sentence,
    struct dj_desc_report* _report
)
{
    static char text[1024] = { 0 };

    text[0] = '\0';

    // the chain set and the sentence read: its first reading
    if ( (d_desc_set_ties_text(_session,
                               D_DESC_TIES_RESOLVE,
                               1u,
                               _rules,
                               strlen(_rules)) == 0)  &&
         (d_desc_read(_session,
                      _sentence,
                      strlen(_sentence),
                      _report) ==
          D_DESC_OK)                                  &&
         (_report->count != 0u)                       &&
         ( (_report->count == 1u)             ||
           (_report->readings[1].rank != 0u)  ||
           (_report->readings[1].penalty != _report->readings[0].penalty) ) )
    {
        (void)d_desc_term_write(_session,
                                _report->readings[0].meaning,
                                text,
                                sizeof(text));
    }

    return text;
}

/**
 * @brief Whether a meaning is a statement.
 *
 * @param[in] _session  the session, which holds the symbols' text.
 * @param[in] _meaning  the meaning; may be NULL.
 * @return 1 when it is a list headed "statement"; else 0.
 */
static int
d_internal_tests_desc_tie_statement(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _meaning
)
{
    return ( (_meaning != NULL)                    &&
             (_meaning->kind == D_DESC_TERM_LIST)  &&
             (_meaning->count != 0u)               &&
             (strcmp(d_desc_symbol_text(_session,
                                        _meaning->items[0]->symbol),
                     "statement") == 0) );
}

/**
 * @brief A receiver that accepts all; given a context, one that refuses a
 *        statement.
 *
 * @param[in]  _context  non-null to refuse statements.
 * @param[in]  _session  the session.
 * @param[in]  _meaning  the reading's meaning.
 * @param[in]  _dry      whether it is only asked; it acts on nothing either
 *                       way.
 * @param[out] _reply    on a refusal, why.
 * @return D_DESC_REFUSED for a statement it refuses; else D_DESC_OK.
 */
static int
d_internal_tests_desc_tie_take(
    void*                      _context,
    struct dj_desc*            _session,
    const struct dj_desc_term* _meaning,
    int                        _dry,
    struct dj_desc_reply*      _reply
)
{
    (void)_dry;

    // a statement offered: refused, saying why
    if ( (_context != NULL) &&
         (d_internal_tests_desc_tie_statement(_session,
                                              _meaning)) )
    {
        memcpy(_reply->why,
               "No statements.",
               15u);

        return D_DESC_REFUSED;
    }

    return D_DESC_OK;
}

/**
 * @brief A machine rule that keeps the statements among the readings tied;
 *        given a context, one that cannot tell them apart.
 *
 * @param[in]  _context  non-null to say it cannot tell.
 * @param[in]  _session  the session.
 * @param[in]  _tied     the readings still tied, in the order read.
 * @param[in]  _count    how many.
 * @param[out] _keep     1 for each statement, 0 for the rest.
 * @return 1 when given a context, so that all are kept; else 0.
 */
static int
d_internal_tests_desc_tie_machine(
    void*                         _context,
    const struct dj_desc*         _session,
    const struct dj_desc_reading* _tied,
    size_t                        _count,
    uint8_t*                      _keep
)
{
    // each tied reading: kept where it is a statement
    for (size_t i = 0; i < _count; ++i)
    {
        _keep[i] =
            (uint8_t)d_internal_tests_desc_tie_statement(_session,
                                                         _tied[i].meaning);
    }

    return (_context != NULL) ? 1 : 0;
}

/*
d_tests_desc_tie_text
  Ties by name and as text.
  Tests the following:
  - a tie's rules, by their names in any case
  - a chain read from text, and written back as snprintf would
  - text that is not a chain is refused, the chain as it was
  - the knobs give the ties a session is made with
*/
static void
d_tests_desc_tie_text(
    struct dj_test_suite* _suite
)
{
    struct dj_desc_ties  ties = { 0 };
    struct dj_desc_ties  knob = { 0 };
    char                 text[64] = { 0 };
    char                 many[256] = { 0 };
    size_t               i = 0u;

    (void)d_test_suite_test(_suite,
                            "a tie's rules, by their names in any "
                            "case");

    D_TEST_CHECK(_suite,
                 ( (d_desc_tie_find("near",
                                    4u) == D_DESC_TIE_NEAR) &&
                   (d_desc_tie_find("FiRsT",
                                    5u) == D_DESC_TIE_FIRST) ));
    D_TEST_CHECK(_suite,
                 ( (d_desc_tie_find("nearer",
                                    6u) == D_DESC_TIE_END)  &&
                   (d_desc_tie_find("nea",
                                    3u) == D_DESC_TIE_END)  &&
                   (d_desc_tie_find("",
                                    0u) == D_DESC_TIE_END)  &&
                   (d_desc_tie_find(NULL,
                                    4u) == D_DESC_TIE_END) ));

    // each rule: its name read back
    for (i = 1; i < D_DESC_TIE_RULE_COUNT; ++i)
    {
        const char* name = d_desc_tie_name((unsigned)i);

        D_TEST_CHECK(_suite,
                     d_desc_tie_find(name,
                                     strlen(name)) == i);
    }

    D_TEST_CHECK(_suite,
                 ( (d_desc_tie_name(D_DESC_TIE_END)[0] == '\0') &&
                   (d_desc_tie_name(D_DESC_TIE_RULE_COUNT)[0] == '\0') ));

    (void)d_test_suite_test(_suite,
                            "a chain read from text, and written "
                            "back as snprintf would");

    memset(&ties,
           0,
           sizeof(ties));
    D_TEST_CHECK(_suite,
                 d_desc_ties_parse(&ties,
                                   " near , Fewer,first ",
                                   20u) == 0);
    D_TEST_CHECK(_suite,
                 ( (ties.count == 3u)                   &&
                   (ties.rules[0] == D_DESC_TIE_NEAR)   &&
                   (ties.rules[1] == D_DESC_TIE_FEWER)  &&
                   (ties.rules[2] == D_DESC_TIE_FIRST) ));
    D_TEST_CHECK(_suite,
                 ( (d_desc_ties_write(&ties,
                                      text,
                                      sizeof(text)) ==
                    16u) &&
                   (strcmp(text,
                           "near,fewer,first") == 0) ));
    D_TEST_CHECK(_suite,
                 ( (d_desc_ties_write(&ties,
                                      text,
                                      5u) == 16u) &&
                   (strcmp(text,
                           "near") == 0) ));
    D_TEST_CHECK(_suite,
                 ( (d_desc_ties_parse(&ties,
                                      " \t",
                                      2u) == 0)  &&
                   (ties.count == 0u)            &&
                   (d_desc_ties_write(&ties,
                                      text,
                                      sizeof(text)) ==
                    0u)                          &&
                   (text[0] == '\0') ));

    (void)d_test_suite_test(_suite,
                            "text that is not a chain is refused, "
                            "the chain as it was");

    (void)d_desc_ties_parse(&ties,
                            "far",
                            3u);
    D_TEST_CHECK(_suite,
                 ( (d_desc_ties_parse(&ties,
                                      "near,,first",
                                      11u) ==
                    D_DESC_BAD_ARGUMENT)  &&
                   (d_desc_ties_parse(&ties,
                                      "near,",
                                      5u) ==
                    D_DESC_BAD_ARGUMENT)  &&
                   (d_desc_ties_parse(&ties,
                                      "nearest",
                                      7u) ==
                    D_DESC_BAD_ARGUMENT) ));

    // a rule more than a chain holds
    for (i = 0, many[0] = '\0'; i <= D_DESC_TIE_CHAIN; ++i)
    {
        (void)d_strcat_s(many,
                         sizeof(many),
                         (i != 0u) ? ",first" : "first");
    }

    D_TEST_CHECK(_suite,
                 d_desc_ties_parse(&ties,
                                   many,
                                   strlen(many)) ==
                 D_DESC_BAD_ARGUMENT);
    D_TEST_CHECK(_suite,
                 ( (ties.count == 1u) &&
                   (ties.rules[0] == D_DESC_TIE_FAR) ));

    (void)d_test_suite_test(_suite,
                            "the knobs give the ties a session is "
                            "made with");

    memset(&knob,
           0,
           sizeof(knob));
    D_TEST_CHECK(_suite,
                 ( (d_desc_ties_default(&ties) == 0) &&
                   (d_desc_ties_parse(&knob,
                                      D_CFG_DESC_TIE_RULES,
                                      strlen(D_CFG_DESC_TIE_RULES)) ==
                    0) ));
    D_TEST_CHECK(_suite,
                 ( (ties.accept == D_CFG_DESC_TIES)      &&
                   (ties.offer == D_CFG_DESC_TIE_OFFER)  &&
                   (ties.machine == NULL)                &&
                   (ties.count == knob.count)            &&
                   (memcmp(ties.rules,
                           knob.rules,
                           knob.count) == 0) ));

    return;
}

/*
d_tests_desc_tie_reading
  A tie parted by the nearer noun, and a reading's parts.
  Tests the following:
  - near parts a tie: the clause with the nearer noun; far, the farther
  - refused, a tie is ambiguous as before; one the rules leave, too
  - a reading's parts: the whole first, each within the part it is in
  - a session's ties, set whole or as text, refused when wrong and unchanged
*/
static void
d_tests_desc_tie_reading(
    struct dj_test_suite* _suite,
    struct dj_desc*       _session
)
{
    static const char* const   top = "the top of the stack that is empty is 5";
    struct dj_desc_receiver    take =
        D_DESC_RECEIVER_INIT("take",
                             NULL,
                             &d_internal_tests_desc_tie_take,
                             NULL);
    struct dj_desc_report      report = { 0 };
    struct dj_desc_reply       reply = { 0 };
    struct dj_desc_ties        ties = *d_desc_ties(_session);
    size_t                     i = 0u;
    int                        nested = 1;

    (void)d_test_suite_test(_suite,
                            "near parts a tie: the clause with the "
                            "nearer noun; far, the farther");

    D_TEST_CHECK(_suite,
                 strstr(d_internal_tests_desc_tie_first(_session,
                                                        "near",
                                                        top,
                                                        &report),
                        "(of (np stack (det the) (rel") != NULL);
    D_TEST_CHECK(_suite,
                 ( (report.tied == 2u)                 &&
                   (report.parted == D_DESC_TIE_NEAR)  &&
                   (report.readings[0].rank == 0u)     &&
                   (report.readings[1].rank == 1u) ));
    D_TEST_CHECK(_suite,
                 (d_desc_offer(_session,
                               top,
                               strlen(top),
                               &take,
                               &report,
                               &reply) == D_DESC_OK));
    D_TEST_CHECK(_suite,
                 strstr(d_internal_tests_desc_tie_first(_session,
                                                        "far",
                                                        top,
                                                        &report),
                        "(of (np stack (det the))) (rel") != NULL);

    (void)d_test_suite_test(_suite,
                            "refused, a tie is ambiguous as before; "
                            "one the rules leave, too");

    D_TEST_CHECK(_suite,
                 d_desc_set_ties_text(_session,
                                      D_DESC_TIES_REFUSE,
                                      1u,
                                      "near",
                                      4u) == 0);
    D_TEST_CHECK(_suite,
                 ( (d_desc_read(_session,
                                top,
                                strlen(top),
                                &report) ==
                    D_DESC_OK)            &&
                   (report.tied == 2u)    &&
                   (report.parted == 0u)  &&
                   (report.readings[1].rank == 0u) ));
    D_TEST_CHECK(_suite,
                 d_desc_offer(_session,
                              top,
                              strlen(top),
                              &take,
                              &report,
                              &reply) == D_DESC_AMBIGUOUS);
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_tie_first(_session,
                                                 "rank",
                                                 top,
                                                 &report)[0] == '\0');
    D_TEST_CHECK(_suite,
                 d_desc_offer(_session,
                              top,
                              strlen(top),
                              &take,
                              &report,
                              &reply) == D_DESC_AMBIGUOUS);

    (void)d_test_suite_test(_suite,
                            "a reading's parts: the whole first, each "
                            "within the part it is in");

    D_TEST_CHECK(_suite,
                 ( (d_desc_read(_session,
                                "push 3, 8 and 13",
                                16u,
                                &report) == D_DESC_OK) &&
                   (report.readings[0].part_count > 2u) ));
    const struct dj_desc_part* part = report.readings[0].parts;

    // each part after the first, nested in it
    for (i = 1;
         ( (part != NULL) &&
           (i < report.readings[0].part_count) );
         ++i)
    {
        nested = ( (nested)                                       &&
                   (part[i].parent < i)                           &&
                   (part[part[i].parent].start <= part[i].start)  &&
                   (part[i].start <= part[i].end)                 &&
                   (part[i].end <= part[part[i].parent].end) );
    }

    D_TEST_CHECK(_suite,
                 ( (part != NULL)          &&
                   (part[0].start == 0u)   &&
                   (part[0].end == 6u)     &&
                   (part[0].parent == 0u)  &&
                   (nested) ));

    (void)d_test_suite_test(_suite,
                            "a session's ties, set whole or as text, "
                            "refused when wrong and unchanged");

    D_TEST_CHECK(_suite,
                 d_desc_set_ties(_session,
                                 &ties) == 0);
    ties.accept = 2u;
    D_TEST_CHECK(_suite,
                 d_desc_set_ties(_session,
                                 &ties) ==
                 D_DESC_BAD_ARGUMENT);
    ties.accept   = D_DESC_TIES_RESOLVE;
    ties.rules[0] = D_DESC_TIE_RULE_COUNT;
    ties.count    = 1u;
    D_TEST_CHECK(_suite,
                 ( (d_desc_set_ties(_session,
                                    &ties) ==
                    D_DESC_BAD_ARGUMENT)                              &&
                   (d_desc_set_ties_text(_session,
                                         1u,
                                         1u,
                                         "nigh",
                                         4u) == D_DESC_BAD_ARGUMENT)  &&
                   (d_desc_set_ties_text(_session,
                                         1u,
                                         2u,
                                         "near",
                                         4u) == D_DESC_BAD_ARGUMENT) ));
    D_TEST_CHECK(_suite,
                 ( (d_desc_ties(_session)->accept == D_CFG_DESC_TIES)  &&
                   (d_desc_set_ties(NULL,
                                    &ties) ==
                    D_DESC_BAD_ARGUMENT)                               &&
                   (d_desc_ties(NULL) == NULL) ));

    return;
}

/*
d_tests_desc_tie_rules
  Each tie rule, a program's machine, and an offer when the first is refused.
  Tests the following:
  - each rule keeps the readings it likes best
  - a program's machine parts a tie, or keeps all when it cannot tell
  - a reading the rules set aside is offered when the first is refused, or never
*/
static void
d_tests_desc_tie_rules(
    struct dj_test_suite* _suite,
    struct dj_desc*       _session
)
{
    static const char* const   flat = "(statement (flat 5))";
    static const char* const   core = "(command (clause push (obj 5)))";
    struct dj_desc_receiver    picky =
        D_DESC_RECEIVER_INIT("picky",
                             &picky,
                             &d_internal_tests_desc_tie_take,
                             NULL);
    struct dj_desc_report      report = { 0 };
    struct dj_desc_reply       reply = { 0 };
    struct dj_desc_ties        ties = { 0 };

    (void)d_test_suite_test(_suite,
                            "each rule keeps the readings it likes "
                            "best");

    D_TEST_CHECK(_suite,
                 ( (strcmp(d_internal_tests_desc_tie_first(_session,
                                                           "near",
                                                           "push 5",
                                                           &report),
                           flat) == 0) &&
                   (strcmp(d_internal_tests_desc_tie_first(_session,
                                                           "far",
                                                           "push 5",
                                                           &report),
                           core) == 0) ));
    D_TEST_CHECK(_suite,
                 ( (strcmp(d_internal_tests_desc_tie_first(_session,
                                                           "fewer",
                                                           "push 5",
                                                           &report),
                           flat) == 0) &&
                   (strcmp(d_internal_tests_desc_tie_first(_session,
                                                           "more",
                                                           "push 5",
                                                           &report),
                           core) == 0) ));
    D_TEST_CHECK(_suite,
                 ( (strcmp(d_internal_tests_desc_tie_first(_session,
                                                           "shallow",
                                                           "push 5",
                                                           &report),
                           flat) == 0) &&
                   (strcmp(d_internal_tests_desc_tie_first(_session,
                                                           "deep",
                                                           "push 5",
                                                           &report),
                           core) == 0) ));
    D_TEST_CHECK(_suite,
                 ( (strcmp(d_internal_tests_desc_tie_first(_session,
                                                           "order",
                                                           "push 5",
                                                           &report),
                           core) == 0) &&
                   (strcmp(d_internal_tests_desc_tie_first(_session,
                                                           "rank",
                                                           "push 5",
                                                           &report),
                           flat) == 0) ));
    D_TEST_CHECK(_suite,
                 ( (strcmp(d_internal_tests_desc_tie_first(_session,
                                                           "known",
                                                           "push the zork",
                                                           &report),
                           "(statement (zork))") == 0) &&
                   (d_internal_tests_desc_tie_first(_session,
                                                    "known",
                                                    "push 5",
                                                    &report)[0] == '\0') ));
    D_TEST_CHECK(_suite,
                 ( (d_internal_tests_desc_tie_first(_session,
                                                    "first",
                                                    "push 5",
                                                    &report)[0] != '\0') &&
                   (report.parted == D_DESC_TIE_FIRST) ));

    (void)d_test_suite_test(_suite,
                            "a program's machine parts a tie, or "
                            "keeps all when it cannot tell");

    ties          = *d_desc_ties(_session);
    ties.machine  = &d_internal_tests_desc_tie_machine;
    ties.context  = NULL;
    (void)d_desc_set_ties(_session,
                          &ties);
    D_TEST_CHECK(_suite,
                 ( (strcmp(d_internal_tests_desc_tie_first(_session,
                                                           "machine",
                                                           "push 5",
                                                           &report),
                           flat) == 0) &&
                   (report.parted == D_DESC_TIE_MACHINE) ));
    ties.context = &ties;
    (void)d_desc_set_ties(_session,
                          &ties);
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_tie_first(_session,
                                                 "machine",
                                                 "push 5",
                                                 &report)[0] ==
                 '\0');

    (void)d_test_suite_test(_suite,
                            "a reading the rules set aside is "
                            "offered when the first is refused, or never");

    (void)d_internal_tests_desc_tie_first(_session,
                                          "fewer",
                                          "push 5",
                                          &report);
    D_TEST_CHECK(_suite,
                 d_desc_offer(_session,
                              "push 5",
                              6u,
                              &picky,
                              &report,
                              &reply) == D_DESC_OK);
    D_TEST_CHECK(_suite,
                 ( (d_desc_set_ties_text(_session,
                                         1u,
                                         0u,
                                         "fewer",
                                         5u) == 0)  &&
                   (d_desc_read(_session,
                                "push 5",
                                6u,
                                &report) ==
                    D_DESC_OK)                      &&
                   (d_desc_offer(_session,
                                 "push 5",
                                 6u,
                                 &picky,
                                 &report,
                                 &reply) == D_DESC_REFUSED) ));

    return;
}

/**
 * @brief A session of English with the stack's words and the constructions made
 *        to tie.
 *
 * @param[in] _words  the stack's lexicon.
 * @return the session, which the caller frees; NULL when it could not be made.
 */
static struct dj_desc*
d_internal_tests_desc_tie_session(
    const struct dj_desc_lexicon* _words
)
{
    struct dj_desc* session = d_desc_new(&dj_desc_en);

    // words or a grammar the session will not take
    if ( (session != NULL) &&
         ( (d_desc_use(session,
                       _words) != 0) ||
           (d_desc_grammar(session,
                           dj_internal_tests_desc_tie_grammar,
                           strlen(dj_internal_tests_desc_tie_grammar),
                           NULL,
                           0u) != 0) ) )
    {
        d_desc_free(session);
        session = NULL;
    }

    return session;
}

/*
d_tests_desc_tie_heard
  How a sentence was written, and what a session has lately read.
  Tests the following:
  - how a sentence was written is its first reading's; heard keeps what a
    session has lately read with
*/
static void
d_tests_desc_tie_heard(
    struct dj_test_suite*         _suite,
    const struct dj_desc_lexicon* _words
)
{
    struct dj_desc*         flat = d_internal_tests_desc_tie_session(_words);
    struct dj_desc*         core = d_internal_tests_desc_tie_session(_words);
    struct dj_desc_report   report = { 0 };
    int                     seen = 0;

    (void)d_test_suite_test(_suite,
                            "how a sentence was written is its first "
                            "reading's; heard keeps what a session has "
                            "lately read with");

    D_TEST_CHECK(_suite,
                 ( (flat != NULL) &&
                   (core != NULL) ));

    // both sessions made: each hears one reading, then reads by what it heard
    if ( (flat != NULL) &&
         (core != NULL) )
    {
        (void)d_internal_tests_desc_tie_first(flat,
                                              "fewer",
                                              "push 5",
                                              &report);

        // each construction seen, for the one heard
        for (size_t i = 0; i < report.seen.used; ++i)
        {
            seen = ( (seen) ||
                     (strcmp(d_desc_symbol_text(flat,
                                                report.seen.names[i]),
                             "zz.flat") == 0) );
        }

        D_TEST_CHECK(_suite,
                     ( (seen)                             &&
                       (report.readings[1].seen != NULL)  &&
                       (report.readings[1].seen->used >
                        report.readings[0].seen->used) ));
        D_TEST_CHECK(_suite,
                     strcmp(d_internal_tests_desc_tie_first(flat,
                                                            "heard",
                                                            "push 6",
                                                            &report),
                            "(statement (flat 6))") == 0);
        (void)d_internal_tests_desc_tie_first(core,
                                              "more",
                                              "push 5",
                                              &report);
        D_TEST_CHECK(_suite,
                     strcmp(d_internal_tests_desc_tie_first(core,
                                                            "heard",
                                                            "push 6",
                                                            &report),
                            "(command (clause push (obj 6)))") ==
                     0);
    }

    d_desc_free(flat);
    d_desc_free(core);

    return;
}

/**
 * @brief How a session writes a meaning, given as text.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _meaning  the meaning's text.
 * @return the sentence, in a static buffer the next call writes over; "" for
 *         none.
 */
static const char*
d_internal_tests_desc_tie_say(
    struct dj_desc* _session,
    const char*     _meaning
)
{
    static char                      text[256] = { 0 };
    const struct dj_desc_term* const term      =
        d_desc_term_read(_session,
                         _meaning,
                         strlen(_meaning));

    text[0] = '\0';
    (void)d_desc_say(_session,
                     term,
                     NULL,
                     text,
                     sizeof(text));

    return text;
}

/*
d_tests_desc_tie_index
  What a grammar's lines are found and ordered by, once the grammar changes.
  Tests the following:
  - a line given after a session has read and written is ranked in a tie, and
    written, by what it says; a text refused leaves both as they were
*/
static void
d_tests_desc_tie_index(
    struct dj_test_suite*         _suite,
    const struct dj_desc_lexicon* _words
)
{
    static const char* const push  = "(command (clause push (obj 5)))";
    static const char* const shove =
        "S zz.shove say : shove {number} => (command (clause push (obj $1)))\n";
    static const char* const wrong =
        "S zz.hurl say rank=-9 : hurl {number} "
        "=> (command (clause push (obj $1)))\n"
        "S zz.bad : push {nosuch} => (x)\n";
    struct dj_desc_report    report = { 0 };
    struct dj_desc*          session = d_desc_new(&dj_desc_en);

    (void)d_test_suite_test(_suite,
                            "a line given late is ranked and written as "
                            "one given first, and a text refused changes "
                            "neither");

    // no session, or no words
    if ( (session == NULL) ||
         (d_desc_use(session,
                     _words) != 0) )
    {
        D_TEST_CHECK(_suite,
                     0);
        d_desc_free(session);

        return;
    }

    D_TEST_CHECK(_suite,
                 ( (strcmp(d_internal_tests_desc_tie_first(session,
                                                           "rank",
                                                           "push 5",
                                                           &report),
                           push) == 0) &&
                   (strcmp(d_internal_tests_desc_tie_say(session,
                                                         push),
                           "Push 5.") == 0) ));
    D_TEST_CHECK(_suite,
                 ( (d_desc_grammar(session,
                                   dj_internal_tests_desc_tie_grammar,
                                   strlen(dj_internal_tests_desc_tie_grammar),
                                   NULL,
                                   0u) == 0)              &&
                   (d_desc_grammar(session,
                                   shove,
                                   strlen(shove),
                                   NULL,
                                   0u) == 0)              &&
                   (strcmp(d_internal_tests_desc_tie_first(session,
                                                           "rank",
                                                           "push 5",
                                                           &report),
                           "(statement (flat 5))") == 0)  &&
                   (strcmp(d_internal_tests_desc_tie_say(session,
                                                         push),
                           "Shove 5.") == 0) ));
    D_TEST_CHECK(_suite,
                 ( (d_desc_grammar(session,
                                   wrong,
                                   strlen(wrong),
                                   NULL,
                                   0u) == 2)              &&
                   (strcmp(d_internal_tests_desc_tie_first(session,
                                                           "rank",
                                                           "push 5",
                                                           &report),
                           "(statement (flat 5))") == 0)  &&
                   (strcmp(d_internal_tests_desc_tie_say(session,
                                                         push),
                           "Shove 5.") == 0) ));
    d_desc_free(session);

    return;
}

/*
d_tests_desc_ties
  The ties' section of the suite.
  Tests the following:
  - d_tests_desc_tie_text
  - d_tests_desc_tie_reading
  - d_tests_desc_tie_rules
  - d_tests_desc_tie_heard
  - d_tests_desc_tie_index
*/
static void
d_tests_desc_ties(
    struct dj_test_suite* _suite
)
{
    struct dj_desc_lexicon*   words = d_desc_lexicon_new(&dj_desc_en,
                                                         "stack");

    d_tests_desc_tie_text(_suite);

    // words that do not load
    if ( (words == NULL) ||
         (d_desc_lexicon_load(words,
                              dj_internal_tests_desc_stack_words,
                              strlen(dj_internal_tests_desc_stack_words),
                              NULL,
                              0) != 0) )
    {
        D_TEST_CHECK(_suite,
                     words != NULL);
        d_desc_lexicon_free(words);

        return;
    }

    // the reading tests before the constructions made to tie are added
    struct dj_desc* session = d_desc_new(&dj_desc_en);
    D_TEST_CHECK(_suite,
                 ( (session != NULL) &&
                   (d_desc_use(session,
                               words) == 0) ));

    // a session: its readings ranked
    if (session != NULL)
    {
        d_tests_desc_tie_reading(_suite,
                                 session);
        d_desc_free(session);
    }

    session = d_internal_tests_desc_tie_session(words);
    D_TEST_CHECK(_suite,
                 session != NULL);

    // a session: its rules
    if (session != NULL)
    {
        d_tests_desc_tie_rules(_suite,
                               session);
        d_desc_free(session);
    }

    d_tests_desc_tie_heard(_suite,
                           words);
    d_tests_desc_tie_index(_suite,
                           words);
    d_desc_lexicon_free(words);

    return;
}


//==============================================================================
// 6.  STYLE
//==============================================================================

/*
d_tests_desc_evidence
  A conversation's evidence, and its room.
  Tests the following:
  - a conversation's evidence keeps what a sentence did not see
  - constructions past its room push out the longest unused
*/
static void
d_tests_desc_evidence(
    struct dj_test_suite* _suite
)
{
    struct dj_desc_evidence heard = { 0 };
    struct dj_desc_evidence   said = { 0 };

    memset(&heard,
           0,
           sizeof(heard));
    memset(&said,
           0,
           sizeof(said));

    (void)d_test_suite_test(_suite,
                            "a conversation's evidence keeps what a "
                            "sentence did not see");

    said.grouping   = 2u;
    said.serial     = 1u;
    said.used       = 2u;
    said.names[0]   = 7u;
    said.choices[0] = 1u;
    said.names[1]   = 9u;
    d_desc_evidence_fold(&heard,
                         &said);

    memset(&said,
           0,
           sizeof(said));
    said.mark       = '?';
    said.used       = 1u;
    said.names[0]   = 7u;
    said.choices[0] = 2u;
    d_desc_evidence_fold(&heard,
                         &said);

    D_TEST_CHECK(_suite,
                 ( (heard.grouping == 2u)  &&
                   (heard.serial == 1u)    &&
                   (heard.mark == '?') ));
    D_TEST_CHECK(_suite,
                 ( (heard.used == 2u)      &&
                   (heard.names[0] == 9u)  &&
                   (heard.names[1] == 7u)  &&
                   (heard.choices[1] == 2u) ));

    (void)d_test_suite_test(_suite,
                            "constructions past its room push out "
                            "the longest unused");

    // each slot of the evidence, filled
    for (size_t i = 0; i < D_DESC_EVIDENCE_USED; ++i)
    {
        memset(&said,
               0,
               sizeof(said));
        said.used     = 1u;
        said.names[0] = (uint32_t)(100u + i);
        d_desc_evidence_fold(&heard,
                             &said);
    }

    D_TEST_CHECK(_suite,
                 ( (heard.used == D_DESC_EVIDENCE_USED)  &&
                   (heard.names[0] == 100u)              &&
                   (heard.names[D_DESC_EVIDENCE_USED - 1u] ==
                    100u + D_DESC_EVIDENCE_USED - 1u) ));

    return;
}


//==============================================================================
// 7.  THE SECTION
//==============================================================================

/*
d_tests_desc
  The suite's first section: desc's sessions, its text, lexicons, grammars and
ties.
  Tests the following:
  - d_tests_desc_characters
  - d_tests_desc_terms
  - d_tests_desc_numbers
  - d_tests_desc_articles
  - d_tests_desc_lexicons
  - d_tests_desc_evidence
  - d_tests_desc_grammar
  - d_tests_desc_refusals
  - d_tests_desc_written_back
  - d_tests_desc_ties
*/
void
d_tests_desc(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_module(_suite,
                              "desc");
    (void)d_test_suite_describe(_suite,
                                "desc: one lexer, parser and intermediate "
                                "form for djinterp's natural language");

    (void)d_test_suite_block(_suite,
                             "desc_text");
    d_tests_desc_characters(_suite);

    (void)d_test_suite_block(_suite,
                             "desc_en");
    d_tests_desc_terms(_suite);
    d_tests_desc_numbers(_suite);
    d_tests_desc_articles(_suite);

    (void)d_test_suite_block(_suite,
                             "desc_lexicon");
    d_tests_desc_lexicons(_suite);
    d_tests_desc_place(_suite);
    d_tests_desc_root(_suite);
    d_tests_desc_british(_suite);
    d_tests_desc_british_ize(_suite);
    d_tests_desc_french(_suite);
    d_tests_desc_french_writes(_suite);
    d_tests_desc_french_ways(_suite);
    d_tests_desc_french_allowed(_suite);
    d_tests_desc_french_each(_suite);
    d_tests_desc_french_subjunctive(_suite);
    d_tests_desc_french_none(_suite);
    d_tests_desc_french_plural(_suite);
    d_tests_desc_french_participle(_suite);
    d_tests_desc_french_none_many(_suite);
    d_tests_desc_french_to(_suite);
    d_tests_desc_french_need(_suite);
    d_tests_desc_french_spelling(_suite);
    d_tests_desc_french_stems(_suite);
    d_tests_desc_french_future_not(_suite);
    d_tests_desc_french_to_to(_suite);
    d_tests_desc_french_led_astray(_suite);
    d_tests_desc_french_bare_command(_suite);
    d_tests_desc_french_cards(_suite);
    d_tests_desc_french_case_cost(_suite);
    d_tests_desc_french_want_que(_suite);
    d_tests_desc_french_tell(_suite);
    d_tests_desc_french_inverted(_suite);
    d_tests_desc_french_object_to(_suite);
    d_tests_desc_french_se(_suite);
    d_tests_desc_french_to_forms(_suite);
    d_tests_desc_french_to_ways(_suite);
    d_tests_desc_hosts(_suite);
    d_tests_desc_ways_cost(_suite);
    d_tests_desc_adverb_first(_suite);
    d_tests_desc_as_said(_suite);
    d_tests_desc_did_not_to(_suite);
    d_tests_desc_past_perfect_not(_suite);
    d_tests_desc_be_perfect(_suite);
    d_tests_desc_modal_perfect(_suite);
    d_tests_desc_perfect_progressive(_suite);
    d_tests_desc_asked_not(_suite);
    d_tests_desc_freq_after(_suite);
    d_tests_desc_there_not(_suite);
    d_tests_desc_wh_forms(_suite);
    d_tests_desc_few_most(_suite);
    d_tests_desc_first_last(_suite);
    d_tests_desc_going_used(_suite);
    d_tests_desc_bare_comp(_suite);
    d_tests_desc_ing(_suite);
    d_tests_desc_kinds(_suite);
    d_tests_desc_writes_only(_suite);
    d_tests_desc_reader(_suite);
    d_tests_desc_fold_classes(_suite);
    d_tests_desc_number_head(_suite);

    (void)d_test_suite_block(_suite,
                             "desc_style");
    d_tests_desc_evidence(_suite);

    (void)d_test_suite_block(_suite,
                             "desc");
    d_tests_desc_grammar(_suite);
    d_tests_desc_refusals(_suite);
    d_tests_desc_written_back(_suite);

    (void)d_test_suite_block(_suite,
                             "desc_ties");
    d_tests_desc_ties(_suite);

    return;
}
