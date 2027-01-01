/*******************************************************************************
* djinterp [desc]                                      desc_session_tests_data.c
*
*   desc's data, tested: what desc_gen makes of res/desc/ and
* the engine reads. The feature layout (English's two octets, and agreement
* over it checked against its definition for every pair of words); features
* read and written by a language's own names; forms by rules - English's, and a
* toy morphology's, to show the rule engine knows no English; a form chosen
* among those a word has, and a meaning read two ways counted once; live words,
* read through a source as it stands; lines loaded; and English, whole, as the
* data made it.
*
*
* requires:  C17
* path:      /tests/djinterp/c/desc/desc_session_tests_data.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "./desc_session_tests.h"  // corresponding header
// std
#include <string.h>  // strcmp, strlen
// djinterp
#include "../../../../inc/djinterp/c/desc/desc_session.h"  // sessions
#include "../../../../inc/djinterp/c/desc/desc_en.h"       // English


//==============================================================================
// 1.  THE LAYOUT
//==============================================================================

/**
 * @brief Whether two words agree by definition: every dimension both say is the
 *        same.
 *
 * @param[in] _a  the one word's features.
 * @param[in] _b  the other's.
 * @return 1 when they agree; else 0.
 */
static int
d_tests_desc_agree_by_hand(
    dj_desc_features _a,
    dj_desc_features _b
)
{
    dj_desc_features   m = 0u;

    // each dimension, by hand
    for (unsigned d = 0; d < D_DESC_DIMENSIONS; ++d)
    {
        m = d_desc_dimension(&dj_desc_en,
                             d);

        // both say it, and differently
        if ( ((_a & m) != 0u)  &&
             ((_b & m) != 0u)  &&
             ((_a & m) != (_b & m)) )
        {
            return 0;
        }
    }

    return 1;
}

/*
d_tests_desc_layout
  English's feature word, as the data made it: its case three bits wide, as
French's dat, a pronoun's of one given to, has it (DS168 A).
  Tests the following:
  - English's feature word: two octets, made from data
*/
static void
d_tests_desc_layout(
    struct dj_test_suite* _suite
)
{
    unsigned           wrong_agree = 0;
    unsigned           wrong_merge = 0;
    dj_desc_features   m = 0u;

    (void)d_test_suite_test(_suite,
                            "English's feature word: two octets, made "
                            "from data");

    D_TEST_CHECK(_suite,
                 (D_DESC_EN_FIELDS == 0x1FFFu)  &&
                 (D_DESC_EN_HI == 0x14AAu)      &&
                 (D_DESC_EN_LO == 0xB55u)       &&
                 (D_DESC_EN_OCTETS == 2u));
    D_TEST_CHECK(_suite,
                 sizeof(dj_desc_en_features) == 2u);

    // the engine's word: the knob's width, by default the narrowest that
    // holds every built language's (L10 A)
    D_TEST_CHECK(_suite,
                 (D_DESC_EN_BITS == 13u) &&
                 (D_DESC_FEATURE_BITS_NEEDED == 32));
    D_TEST_CHECK(_suite,
                 sizeof(dj_desc_features) * 8u ==
                 (size_t)D_CFG_DESC_FEATURE_BITS);
    D_TEST_CHECK(_suite,
                 (D_DESC_FEATURE_NUMBER == 0x03u)    &&
                 (D_DESC_FEATURE_PERSON == 0x0Cu)    &&
                 (D_DESC_FEATURE_TENSE == 0x30u)     &&
                 (D_DESC_FEATURE_VERBFORM == 0xC0u)  &&
                 (D_DESC_FEATURE_CASE == 0x700u));

    // the dimensions English's forms do not tell apart, it has not; case it
    // has, for its pronouns (I, me)
    D_TEST_CHECK(_suite,
                 (d_desc_dimension(&dj_desc_en,
                                   D_DESC_DIMENSION_MOOD) ==
                  0u)                                               &&
                 (d_desc_dimension(&dj_desc_en,
                                   D_DESC_DIMENSION_GENDER) == 0u)  &&
                 (d_desc_dimension(&dj_desc_en,
                                   D_DESC_DIMENSION_CASE) ==
                  D_DESC_FEATURE_CASE));

    // agreement, every field at once, is the definition, for every pair;
    // and a merge is a's dimensions, then b's where a says none
    for (dj_desc_features a = 0; a <= D_DESC_EN_FIELDS; ++a)
    {
        // each pair of features
        for (dj_desc_features b = 0; b <= D_DESC_EN_FIELDS; ++b)
        {
            // disagreeing with the hand's answer
            if (d_desc_features_agree(&dj_desc_en,
                                      a,
                                      b) !=
                d_tests_desc_agree_by_hand(a,
                                           b))
            {
                ++wrong_agree;
            }

            dj_desc_features want = a;

            // each dimension, by hand
            for (unsigned d = 0; d < D_DESC_DIMENSIONS; ++d)
            {
                m = d_desc_dimension(&dj_desc_en,
                                     d);

                // one a leaves unsaid: b's
                if ((a & m) == 0u)
                {
                    want |= b & m;
                }
            }

            // merged otherwise than by hand
            if (d_desc_features_merge(&dj_desc_en,
                                      a,
                                      b) != want)
            {
                ++wrong_merge;
            }
        }
    }

    D_TEST_CHECK(_suite,
                 wrong_agree == 0u);
    D_TEST_CHECK(_suite,
                 wrong_merge == 0u);

    return;
}

/*
d_tests_desc_feature_names
  Features by English's own names.
  Tests the following:
  - features by English's own names
*/
static void
d_tests_desc_feature_names(
    struct dj_test_suite* _suite
)
{
    dj_desc_features   features = 0u;
    char               text[64] = { 0 };

    (void)d_test_suite_test(_suite,
                            "features by English's own names");

    D_TEST_CHECK(_suite,
                 (d_desc_features_read(&dj_desc_en,
                                       "pres.3.sg",
                                       9,
                                       &features) == 0) &&
                 (features == (D_DESC_FEATURE_PRESENT |
                               D_DESC_FEATURE_THIRD |
                               D_DESC_FEATURE_SG)));

    // another language's names are not English's: it has two cases, not
    // Latin's seven, and no gender or mood
    D_TEST_CHECK(_suite,
                 (d_desc_features_read(&dj_desc_en,
                                       "acc",
                                       3,
                                       NULL) ==
                  0)                                 &&
                 (d_desc_features_read(&dj_desc_en,
                                       "dat",
                                       3,
                                       NULL) ==
                  -1)                                &&
                 (d_desc_features_read(&dj_desc_en,
                                       "m",
                                       1,
                                       NULL) == -1)  &&
                 (d_desc_features_read(&dj_desc_en,
                                       "imp",
                                       3,
                                       NULL) == -1));

    (void)d_desc_features_write(&dj_desc_en,
                                D_DESC_FEATURE_PL | D_DESC_FEATURE_THIRD,
                                text,
                                sizeof(text));
    D_TEST_CHECK_TEXT(_suite,
                      "pl.3",
                      d_test_text_cstr(text),
                      d_test_text_cstr("pl.3"));

    return;
}


//==============================================================================
// 2.  FORMS BY RULES
//==============================================================================

struct dj_tests_desc_form
{
    unsigned    category;
    const char* lemma;
    unsigned    flags;
    const char* past;     // a listed past, or NULL
    unsigned    form;
    const char* expected;
};

static const struct dj_tests_desc_form dj_internal_tests_desc_forms[] =
{
    { D_DESC_CATEGORY_NOUN, "box",             0u, NULL, 1u, "boxes" },
    { D_DESC_CATEGORY_NOUN, "party",           0u, NULL, 1u, "parties" },
    { D_DESC_CATEGORY_NOUN, "day",             0u, NULL, 1u, "days" },
    { D_DESC_CATEGORY_NOUN, "Kennedy",         0u, NULL, 1u, "Kennedys" },
    { D_DESC_CATEGORY_NOUN, "wolf",            0u, NULL, 1u, "wolves" },
    { D_DESC_CATEGORY_NOUN, "knife",           0u, NULL, 1u, "knives" },
    { D_DESC_CATEGORY_NOUN, "hero",            0u, NULL, 1u, "heroes" },
    { D_DESC_CATEGORY_NOUN, "piano",           0u, NULL, 1u, "pianos" },
    { D_DESC_CATEGORY_NOUN, "goal box",        0u, NULL, 1u, "goal boxes" },
    { D_DESC_CATEGORY_NOUN, "point of view",   0u, NULL, 1u,
      "points of view" },
    { D_DESC_CATEGORY_NOUN, "sheep", D_DESC_FLAG_INVARIANT, NULL, 1u,
      "sheep" },
    { D_DESC_CATEGORY_NOUN, "box",             0u, NULL, 2u, "" },
    { D_DESC_CATEGORY_VERB, "stop",            0u, NULL, 2u, "stopped" },
    { D_DESC_CATEGORY_VERB, "stop",            0u, NULL, 4u, "stopping" },
    { D_DESC_CATEGORY_VERB, "stop",            0u, NULL, 1u, "stops" },
    { D_DESC_CATEGORY_VERB, "carry",           0u, NULL, 2u, "carried" },
    { D_DESC_CATEGORY_VERB, "carry",           0u, NULL, 1u, "carries" },
    { D_DESC_CATEGORY_VERB, "go",              0u, NULL, 1u, "goes" },
    { D_DESC_CATEGORY_VERB, "tie",             0u, NULL, 4u, "tying" },
    { D_DESC_CATEGORY_VERB, "hoe",             0u, NULL, 4u, "hoeing" },
    { D_DESC_CATEGORY_VERB, "make",            0u, NULL, 4u, "making" },
    { D_DESC_CATEGORY_VERB, "open",            0u, NULL, 2u, "opened" },
    { D_DESC_CATEGORY_VERB, "prefer", D_DESC_FLAG_DOUBLE, NULL, 2u,
      "preferred" },
    { D_DESC_CATEGORY_VERB, "hold",            0u, "held", 3u, "held" },
    { D_DESC_CATEGORY_VERB, "push",            0u, NULL, 3u, "pushed" },
    { 0u, NULL, 0u, NULL, 0u, NULL }
};

struct dj_tests_desc_lemma
{
    unsigned    category;
    const char* word;
    const char* expected;  // "" for none
};

static const struct dj_tests_desc_lemma dj_internal_tests_desc_lemmas[] =
{
    { D_DESC_CATEGORY_NOUN, "parties",   "party" },
    { D_DESC_CATEGORY_NOUN, "boxes",     "box" },
    { D_DESC_CATEGORY_NOUN, "wolves",    "wolf" },
    { D_DESC_CATEGORY_NOUN, "keepers",   "keeper" },
    { D_DESC_CATEGORY_NOUN, "bus",       "" },
    { D_DESC_CATEGORY_NOUN, "class",     "" },
    { D_DESC_CATEGORY_VERB, "wolves",    "wolve" },
    { D_DESC_CATEGORY_VERB, "pushes",    "push" },
    { 0u, NULL, NULL }
};

// a toy morphology, of no language: a plural in -n after an e, -en after
// an umlaut and r, else -en; its lemma the plural's less its -n
static const struct dj_desc_letter_class dj_internal_tests_desc_toy_classes[] =
{
    { "\xC3\xA4\xC3\xB6\xC3\xBC", 0u },  // U: a umlaut, o umlaut, u umlaut
    { NULL, 0u }
};
static const char* const dj_internal_tests_desc_toy_e[]    = { "e", NULL };
static const char* const dj_internal_tests_desc_toy_ur[]   = { "\x01r", NULL };
static const char* const dj_internal_tests_desc_toy_n[]    = { "n", NULL };
static const struct dj_desc_rule_test dj_internal_tests_desc_toy_tests[] =
{
    { D_DESC_TEST_ENDS, 0u, 0u, 0u, dj_internal_tests_desc_toy_e },
    { D_DESC_TEST_ENDS, 0u, 0u, 0u, dj_internal_tests_desc_toy_ur },
    { D_DESC_TEST_ENDS, 0u, 0u, 0u, dj_internal_tests_desc_toy_n },
    { 0u, 0u, 0u, 0u, NULL }
};
static const struct dj_desc_rule_step dj_internal_tests_desc_toy_steps[] =
{
    { D_DESC_STEP_ADD,    0u, "n" },
    { D_DESC_STEP_ADD,    0u, "en" },
    { D_DESC_STEP_DROP,   1u, NULL },
    { D_DESC_STEP_NONE, 0u, NULL },
    { 0u, 0u, NULL }
};
static const struct dj_desc_rule dj_internal_tests_desc_toy_rules[] =
{
    { 0u, 1u, 0u, 1u },  // ends e: +n
    { 1u, 1u, 1u, 1u },  // ends umlaut r: +en
    { 0u, 0u, 1u, 1u },  // else +en
    { 2u, 1u, 2u, 1u },  // lemma: ends n, -1
    { 0u, 0u, 3u, 1u },  // lemma: else none
    { 0u, 0u, 0u, 0u }
};
static const struct dj_desc_rule_set dj_internal_tests_desc_toy_sets[] =
{
    { D_DESC_CATEGORY_NOUN, 1u, 0u, 0u, 3u },
    { D_DESC_CATEGORY_NOUN, 1u, 1u, 3u, 2u },
    { 0u, 0u, 0u, 0u, 0u }
};
static const struct dj_desc_head dj_internal_tests_desc_toy_heads[] =
{
    { 0u, NULL }
};
static const struct dj_desc_morphology dj_internal_tests_desc_toy =
{
    dj_internal_tests_desc_toy_classes, dj_internal_tests_desc_toy_heads,
    dj_internal_tests_desc_toy_sets, dj_internal_tests_desc_toy_rules,
    dj_internal_tests_desc_toy_tests, dj_internal_tests_desc_toy_steps
};

/*
d_tests_desc_rules
  Forms made by rules: English's, and a toy language's.
  Tests the following:
  - forms by English's rules, and a toy language's
*/
static void
d_tests_desc_rules(
    struct dj_test_suite* _suite
)
{
    struct dj_desc_entry   entry = { 0 };
    char                   text[128] = { 0 };
    unsigned               wrong = 0;

    (void)d_test_suite_test(_suite,
                            "forms by English's rules, and a toy "
                            "language's");

    // each lemma and form
    for (size_t i = 0; dj_internal_tests_desc_forms[i].lemma != NULL; ++i)
    {
        memset(&entry,
               0,
               sizeof(entry));
        entry.lemma    = dj_internal_tests_desc_forms[i].lemma;
        entry.category = (uint16_t)dj_internal_tests_desc_forms[i].category;
        entry.flags    = (uint16_t)dj_internal_tests_desc_forms[i].flags;
        entry.forms[D_DESC_WORD_FORM_PAST] =
            dj_internal_tests_desc_forms[i].past;
        (void)d_desc_inflect(&dj_desc_en,
                             &entry,
                             dj_internal_tests_desc_forms[i].form,
                             text,
                             sizeof(text));

        // a form made wrong
        if (strcmp(text,
                   dj_internal_tests_desc_forms[i].expected) != 0)
        {
            ++wrong;
            (void)d_test_suite_note(_suite,
                                    "%s form %u: %s, not %s",
                                    dj_internal_tests_desc_forms[i].lemma,
                                    dj_internal_tests_desc_forms[i].form,
                                    text,
                                    dj_internal_tests_desc_forms[i].expected);
        }
    }

    // each form and its lemma
    for (size_t i = 0; dj_internal_tests_desc_lemmas[i].word != NULL; ++i)
    {
        (void)d_desc_lemma(&dj_desc_en,
                           dj_internal_tests_desc_lemmas[i].word,
                           strlen(dj_internal_tests_desc_lemmas[i].word),
                           dj_internal_tests_desc_lemmas[i].category,
                           D_DESC_WORD_FORM_PLURAL,
                           text,
                           sizeof(text));

        // a lemma found wrong
        if (strcmp(text,
                   dj_internal_tests_desc_lemmas[i].expected) != 0)
        {
            ++wrong;
            (void)d_test_suite_note(_suite,
                                    "lemma of %s: %s, not %s",
                                    dj_internal_tests_desc_lemmas[i].word,
                                    text,
                                    dj_internal_tests_desc_lemmas[i].expected);
        }
    }

    D_TEST_CHECK(_suite,
                 wrong == 0u);

    // English's rules are its language's tables, and no hook of its
    D_TEST_CHECK(_suite,
                 (dj_desc_en.inflect == NULL)  &&
                 (dj_desc_en.lemma == NULL)    &&
                 (dj_desc_en.morphology != NULL));

    // the same engine, a toy's tables: a class of UTF-8 letters
    memset(&entry,
           0,
           sizeof(entry));
    entry.category = D_DESC_CATEGORY_NOUN;
    entry.lemma    = "Katze";
    (void)d_desc_rules_form(&dj_internal_tests_desc_toy,
                            &entry,
                            1u,
                            text,
                            sizeof(text));
    D_TEST_CHECK_TEXT(_suite,
                      "Katze",
                      d_test_text_cstr(text),
                      d_test_text_cstr("Katzen"));
    entry.lemma = "T\xC3\xBCr";
    (void)d_desc_rules_form(&dj_internal_tests_desc_toy,
                            &entry,
                            1u,
                            text,
                            sizeof(text));
    D_TEST_CHECK_TEXT(_suite,
                      "Tuer",
                      d_test_text_cstr(text),
                      d_test_text_cstr("T\xC3\xBCren"));
    entry.lemma = "Frau";
    (void)d_desc_rules_form(&dj_internal_tests_desc_toy,
                            &entry,
                            1u,
                            text,
                            sizeof(text));
    D_TEST_CHECK_TEXT(_suite,
                      "Frau",
                      d_test_text_cstr(text),
                      d_test_text_cstr("Frauen"));
    D_TEST_CHECK(_suite,
                 (d_desc_rules_lemma(&dj_internal_tests_desc_toy,
                                     "Katzen",
                                     6,
                                     D_DESC_CATEGORY_NOUN,
                                     1u,
                                     text,
                                     sizeof(text)) == 5u) &&
                 (strcmp(text,
                         "Katze") == 0));
    D_TEST_CHECK(_suite,
                 d_desc_rules_lemma(&dj_internal_tests_desc_toy,
                                    "Frau",
                                    4,
                                    D_DESC_CATEGORY_NOUN,
                                    1u,
                                    text,
                                    sizeof(text)) == 0u);

    // a doubled letter is a whole letter, never half of one
    memset(&entry,
           0,
           sizeof(entry));
    entry.category = D_DESC_CATEGORY_VERB;
    entry.flags    = D_DESC_FLAG_DOUBLE;
    entry.lemma    = "caf\xC3\xA9";
    (void)d_desc_inflect(&dj_desc_en,
                         &entry,
                         D_DESC_WORD_FORM_ING,
                         text,
                         sizeof(text));
    D_TEST_CHECK_TEXT(_suite,
                      "cafe, doubled",
                      d_test_text_cstr(text),
                      d_test_text_cstr("caf\xC3\xA9\xC3\xA9ing"));

    return;
}


//==============================================================================
// 3.  LIVE WORDS
//==============================================================================

// a source of one name, there while _on is set
struct dj_tests_desc_live
{
    struct dj_desc_entry   name;
    int                    on;
};

/**
 * @brief A live source's entry: its one word while it is on.
 *
 * @param[in] _context  the source's state, a struct dj_tests_desc_live.
 * @param[in] _index    the entry's index.
 * @return the word, at index 0 while the source is on; else NULL.
 */
static const struct dj_desc_entry*
d_tests_desc_live_entry(
    void*  _context,
    size_t _index
)
{
    struct dj_tests_desc_live* live = (struct dj_tests_desc_live*)_context;

    return ( (_index == 0u) &&
             live->on ) ? &live->name : NULL;
}

/*
d_tests_desc_sources
  Live words through a source.
  Tests the following:
  - live words, through a source as it stands
*/
static void
d_tests_desc_sources(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_desc_live   live = { 0 };
    struct dj_desc_source       source = { 0 };
    struct dj_desc_analysis     found[4] = { 0 };

    (void)d_test_suite_test(_suite,
                            "live words, through a source as it "
                            "stands");

    memset(&live,
           0,
           sizeof(live));
    live.name.lemma    = "Rex";
    live.name.category = D_DESC_CATEGORY_NAME;
    live.on            = 1;
    source.object.meta = &dj_desc_source_meta;
    source.context     = &live;
    source.entry       = d_tests_desc_live_entry;

    struct dj_desc* session = d_desc_new(&dj_desc_en);
    struct dj_desc_lexicon* lexicon = d_desc_lexicon_new(&dj_desc_en,
                                                         "live");

    // no session or no lexicon
    if ( (session == NULL) ||
         (lexicon == NULL) )
    {
        D_TEST_CHECK(_suite,
                     (session != NULL) &&
                     (lexicon != NULL));
        d_desc_lexicon_free(lexicon);
        d_desc_free(session);

        return;
    }

    D_TEST_CHECK(_suite,
                 d_desc_lexicon_load_lines(lexicon,
                                           dj_desc_en.lexicon,
                                           NULL,
                                           0) == 0);
    d_desc_lexicon_source(lexicon,
                          &source);
    (void)d_desc_use(session,
                     lexicon);

    // read as the lexicon's own words are: case ignored, found, counted
    D_TEST_CHECK(_suite,
                 (d_desc_lexicon_analyse(lexicon,
                                         "rex",
                                         3,
                                         found,
                                         4) == 1u) &&
                 (found[0].entry == &live.name));
    D_TEST_CHECK(_suite,
                 d_desc_lexicon_find(lexicon,
                                     "Rex",
                                     D_DESC_CATEGORY_NAME) ==
                 &live.name);
    D_TEST_CHECK(_suite,
                 d_desc_lexicon_entry(lexicon,
                                      d_desc_lexicon_count(lexicon) - 1u) ==
                 &live.name);
    D_TEST_CHECK(_suite,
                 d_desc_known(session,
                              "REX",
                              3) &&
                 d_desc_known(session,
                              "frobnicate",
                              10) == 0);

    // gone when the source no longer has it
    live.on = 0;
    D_TEST_CHECK(_suite,
                 (d_desc_lexicon_analyse(lexicon,
                                         "rex",
                                         3,
                                         found,
                                         4) == 0u) &&
                 !d_desc_known(session,
                               "rex",
                               3));

    d_desc_free(session);
    d_desc_lexicon_free(lexicon);

    return;
}


//==============================================================================
// 4.  THE PACK, AS THE DATA MADE IT
//==============================================================================

/*
d_tests_desc_pack
  English, whole.
  Tests the following:
  - English, whole, as the data made it
*/
static void
d_tests_desc_pack(
    struct dj_test_suite* _suite
)
{
    int    whole = 1;
    int    hundred = 0;

    (void)d_test_suite_test(_suite,
                            "English, whole, as the data made it");

    D_TEST_CHECK(_suite,
                 (strcmp(dj_desc_en.tag,
                         "en") == 0)                              &&
                 (dj_desc_en.layout != NULL)                      &&
                 (dj_desc_en.layout->octets == D_DESC_EN_OCTETS)  &&
                 (dj_desc_en.context == NULL));

    // each message the pack must give
    for (size_t i = 0; i < D_DESC_MESSAGES; ++i)
    {
        whole = whole &&
                (dj_desc_en.messages[i] != NULL);
    }

    // each number word, for hundred
    for (size_t i = 0; dj_desc_en.number_words[i] != NULL; ++i)
    {
        hundred = hundred ||
                  (strcmp(dj_desc_en.number_words[i],
                          "hundred") == 0);
    }

    D_TEST_CHECK(_suite,
                 whole &&
                 hundred);
    D_TEST_CHECK_TEXT(
        _suite,
        "the unknown word",
        d_test_text_cstr(dj_desc_en.messages[D_DESC_MESSAGE_UNKNOWN_WORD]),
        d_test_text_cstr("I don't know the word '%s'."));
    D_TEST_CHECK(_suite,
                 (dj_desc_en.number_read != NULL)   &&
                 (dj_desc_en.number_write != NULL)  &&
                 (dj_desc_en.article != NULL));

    return;
}

/*
d_tests_desc_choice
  The form writing chooses is one the word has: "you are", but "you dare",
as dare (an auxiliary here, and only one) has no "are" of its own though an
auxiliary may; and a meaning read two ways - "do" is an auxiliary and a verb,
and {=do} reads either - is one reading.
  Tests the following:
  - a form chosen among those a word has; a meaning read two ways, once
*/
static void
d_tests_desc_choice(
    struct dj_test_suite* _suite
)
{
    static const char* const said[][2] =
    {
        { "(statement (clause be (subj (pronoun I)) (comp (adj ready))))",
          "I am ready." },
        { "(statement (clause be (subj (pronoun you)) (comp (adj ready))))",
          "You are ready." },
        { "(statement (clause be (subj (pronoun you)) (comp (adj ready)) "
          "(tense past)))", "You were ready." },
        { "(statement (clause see (subj (pronoun you)) (obj (pronoun it)) "
          "(not)))", "You do not see it." },
        { "(statement (clause see (subj (pronoun he)) (obj (pronoun I)) "
          "(not)))", "He does not see me." },
        { "(statement (clause see (subj (pronoun you)) (obj (pronoun it)) "
          "(modal dare) (not)))", "You dare not see it." },
        { "(statement (clause see (subj (pronoun he)) (obj (pronoun it)) "
          "(modal dare) (not)))", "He dares not see it." },
        { NULL, NULL }
    };
    static const char        dare[] = "aux dare s=dares past=dared function";
    static const char        dare_not[] =
        "CL cl.dare.not : {SUBJ} {=dare@1} not {verb.base} {OBJ} => "
        "(clause $2 (subj $1) (obj $3) (modal dare) (not))";
    struct dj_desc*              session = NULL;
    struct dj_desc_report        report = { 0 };
    const struct dj_desc_term*   term = NULL;
    char                         text[128] = { 0 };
    size_t                       i = 0u;

    (void)d_test_suite_test(_suite,
                            "a form chosen among those a word has; a "
                            "meaning read two ways, once");

    session = d_desc_new(&dj_desc_en);
    D_TEST_CHECK(_suite,
                 session != NULL);

    // no session: nothing to check
    if (session == NULL)
    {
        return;
    }

    D_TEST_CHECK(_suite,
                 (d_desc_lexicon_load(d_desc_words(session),
                                      dare,
                                      sizeof(dare) - 1u,
                                      NULL,
                                      0u) == 0) &&
                 (d_desc_grammar(session,
                                 dare_not,
                                 sizeof(dare_not) - 1u,
                                 NULL,
                                 0u) == 0));

    // each meaning and how it is said
    for (i = 0; said[i][0] != NULL; ++i)
    {
        term    = d_desc_term_read(session,
                                   said[i][0],
                                   strlen(said[i][0]));
        text[0] = '\0';

        // a meaning that reads: said
        if (term != NULL)
        {
            (void)d_desc_say(session,
                             term,
                             NULL,
                             text,
                             sizeof(text));
        }

        D_TEST_CHECK_TEXT(_suite,
                          said[i][1],
                          d_test_text_cstr(text),
                          d_test_text_cstr(said[i][1]));
    }

    D_TEST_CHECK(_suite,
                 (d_desc_read(session,
                              "do you see it?",
                              14,
                              &report) == D_DESC_OK) &&
                 (report.count == 1u));

    d_desc_free(session);

    return;
}


//==============================================================================
// 5.  THE SECTION
//==============================================================================

/*
d_tests_desc_data
  The languages-as-data section of the suite.
  Tests the following:
  - d_tests_desc_layout
  - d_tests_desc_feature_names
  - d_tests_desc_rules
  - d_tests_desc_choice
  - d_tests_desc_sources
  - d_tests_desc_pack
*/
void
d_tests_desc_data(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_block(_suite,
                             "desc's data");

    d_tests_desc_layout(_suite);
    d_tests_desc_feature_names(_suite);
    d_tests_desc_rules(_suite);
    d_tests_desc_choice(_suite);
    d_tests_desc_sources(_suite);
    d_tests_desc_pack(_suite);

    return;
}
