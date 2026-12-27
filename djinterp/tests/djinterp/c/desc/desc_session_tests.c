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
*                                                            revised: 2026.12.26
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
        "Je ne voulais pas un nombre.",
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
 *        French as the pair's second says.
 *
 * @param[in,out] _en     an English session.
 * @param[in,out] _fr     a French session.
 * @param[in]     _pairs  an English sentence and its French, by twos, ended
 *                        by NULL.
 * @return 1 when every one is, else 0.
 */
static int
d_internal_tests_desc_french_from(
    struct dj_desc*          _en,
    struct dj_desc*          _fr,
    const char* const*       _pairs
)
{
    char meant[1024] = { 0 };
    char said[256] = { 0 };
    int  writes = ( (_fr != NULL) &&
                    (_en != NULL) );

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
                             NULL,
                             said,
                             sizeof(said)) > 0u)  &&
                 (strcmp(said,
                         _pairs[i + 1u]) == 0);
    }

    return writes;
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
        "I did not want a number",          "Je ne voulais pas un nombre.",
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
    que", none as the subject and as the object, "il n'y a pas de pile"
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
        "(statement (clause exist (subj (np stack)) (not)))",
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
    dépiler.", no contraction taking in an object pronoun
  - "you allow it to push 5" and "I want you to push 2" not written: le
    would be lui after permettre, and vouloir takes no object before its
    infinitive
  - "vous essayez d'empiler 5", "vous commencez à dépiler", "vous aimez
    empiler 5", "vous l'aidez à empiler 5", "essayez d'empiler 5" and
    "commencez à le dépiler" read at no cost; "vous essayez empiler 5",
    "vous aimez d'empiler 5", "je vous veux empiler 2" and "essayez
    d'empilez 5" not read
  - .to= on a slot that is no verb's, on a lemma's, and twice, refused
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
        NULL
    };
    static const char* const unwritten[] =
    {
        "you allow it to push 5",
        "I want you to push 2"
    };
    static const char* const free_read[] =
    {
        "vous essayez d'empiler 5",
        "vous commencez à dépiler",
        "vous aimez empiler 5",
        "vous l'aidez à empiler 5",
        "essayez d'empiler 5",
        "commencez à le dépiler"
    };
    static const char* const unread[] =
    {
        "vous essayez empiler 5",
        "vous aimez d'empiler 5",
        "je vous veux empiler 2",
        "essayez d'empilez 5"
    };
    static const char* const refused[] =
    {
        "CL x : {SUBJ} {noun.to=de} => (x $1 $2)\n",
        "CL x : {SUBJ} {=vouloir.to=de@1} {verb.inf} => (x $1 $2)\n",
        "CL x : {SUBJ} {verb.to=de.to=à@1} => (x $1 $2)\n"
    };
    static struct dj_desc_report report;
    struct dj_desc* const        en        = d_desc_new(&dj_desc_en);
    struct dj_desc* const        fr        = d_desc_new(&dj_desc_fr);
    char                         said[256] = { 0 };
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

    // each meaning French has no line for: nothing written
    for (size_t i = 0;
         ( (none) &&
           (i < sizeof(unwritten) / sizeof(unwritten[0])) );
         ++i)
    {
        const char* const          meant =
            d_internal_tests_desc_meaning(en,
                                          unwritten[i]);
        const struct dj_desc_term* term  = d_desc_term_read(fr,
                                                            meant,
                                                            strlen(meant));

        said[0] = '\0';
        (void)d_desc_say(fr,
                         term,
                         NULL,
                         said,
                         sizeof(said));
        none    = ( (term != NULL) &&
                    (said[0] == '\0') );
    }

    (void)d_test_suite_test(_suite,
                            "an object pronoun that would be lui, and one "
                            "before vouloir, not written");
    D_TEST_CHECK(_suite,
                 none);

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
                            "and not by another's");
    D_TEST_CHECK(_suite,
                 ( (no_cost) &&
                   (not_read) ));

    // each grammar line refused for its .to=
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
                          "to= is a verb slot's") != NULL);
    }

    (void)d_test_suite_test(_suite,
                            ".to= on a slot that is no verb's, on a "
                            "lemma's, and twice, refused");
    D_TEST_CHECK(_suite,
                 refuses);
    d_desc_free(en);
    d_desc_free(fr);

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
        NULL
    };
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
    struct dj_desc* const fr = d_desc_new(&dj_desc_fr);
    struct dj_desc* const en = d_desc_new(&dj_desc_en);

    (void)d_test_suite_test(_suite,
                            "French written as a style addresses and asks "
                            "(DS123 B); its gaps built (DS128 A)");
    D_TEST_CHECK(_suite,
                 ( (fr != NULL) &&
                   (en != NULL) ));

    // each meaning, written in each way
    for (size_t i = 0;
         ( (fr != NULL) &&
           (ways[i] != NULL) );
         i += 6u)
    {
        const struct dj_desc_term* term = d_desc_term_read(fr,
                                                           ways[i],
                                                           strlen(ways[i]));

        // in each way
        for (size_t k = 0; k < 5u; ++k)
        {
            d_desc_style_init(&style);
            style.address = (uint8_t)styles[k][0];
            style.asking  = (uint8_t)styles[k][1];
            said[0]       = '\0';
            (void)d_desc_say(fr,
                             term,
                             &style,
                             said,
                             sizeof(said));
            D_TEST_CHECK_TEXT(_suite,
                              ways[i],
                              d_test_text_cstr(said),
                              d_test_text_cstr(ways[i + 1u + k]));
        }
    }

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

/*
d_tests_desc_ties
  The ties' section of the suite.
  Tests the following:
  - d_tests_desc_tie_text
  - d_tests_desc_tie_reading
  - d_tests_desc_tie_rules
  - d_tests_desc_tie_heard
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
    d_tests_desc_hosts(_suite);
    d_tests_desc_ways_cost(_suite);
    d_tests_desc_adverb_first(_suite);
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
