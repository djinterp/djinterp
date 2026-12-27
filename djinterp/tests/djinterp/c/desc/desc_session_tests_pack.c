/*******************************************************************************
* djinterp [desc]                                      desc_session_tests_pack.c
*
*   Packs (desc_pack.h, the parser plan's step 7), tested: one loaded, read,
* held twice and unloaded; two loaded in either order, to one grammar; a
* pack's text held to its spec and to its limits; each refusal, with why, and
* the session left as it was; a stamped pack trusted, and checked again in a
* set it was not stamped for; its corpus read by d_desc_check; and a word's
* senses, each receiver taking its own domain's (L21 A).
*
*
* requires:  C17
* path:      /tests/djinterp/c/desc/desc_session_tests_pack.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.08
*                                                            revised: 2026.12.26
*******************************************************************************/
#include "./desc_session_tests.h"  // corresponding header
// std
#include <stddef.h>  // NULL, size_t
#include <stdio.h>   // snprintf
#include <string.h>  // memcpy, strcmp, strlen, strstr
// djinterp
#include "../../../../inc/djinterp/c/desc/desc_en.h"       // English
#include "../../../../inc/djinterp/c/desc/desc_session.h"  // sessions, packs
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // uint64_t


//==============================================================================
// 1.  PACKS
//==============================================================================

// D_TESTS_DESC_LAMP_HEAD
//   constant: a lamp's head. The lamp: words, one with a sense; a
// construction of its own, in a category the core opens, with a slot of a
// category the pack defines; a message, with a line for one address
// (DS140 B); and a corpus.
#define D_TESTS_DESC_LAMP_HEAD                                                \
    "# a lamp, named as it is dubbed\n"                                       \
    "pack test.lamp\n"                                                        \
    "version 2\n"                                                             \
    "language en\n"                                                           \
    "ir 0\n"

// D_TESTS_DESC_LAMP_BODY
//   constant: the lamp's body, after its head.
#define D_TESTS_DESC_LAMP_BODY                                                \
    "receiver test.lamp\n"                                                    \
    "extends S\n"                                                             \
    "defines DUBBED\n"                                                        \
    "== lexicon\n"                                                            \
    "noun lamp\n"                                                             \
    "verb dub\n"                                                              \
    "verb dim sense=lower\n"                                                  \
    "== grammar\n"                                                            \
    "S      cmd.dub : {=dub.base} {OBJ} {DUBBED} => "                         \
    "(command (clause dub (obj $1) (as $2)))\n"                               \
    "DUBBED dubbed  : {name.new} => $1\n"                                     \
    "== messages\n"                                                           \
    "dub-what = Dub it what? Say a name: dub the lamp sparky.\n"              \
    "dub-what.infinitive = Dub it what? Say a name: dub the lamp sparky, "    \
    "or such.\n"

static const char dj_internal_tests_desc_lamp[] =
    D_TESTS_DESC_LAMP_HEAD
    D_TESTS_DESC_LAMP_BODY
    "== corpus\n"
    "dim the lamp\n";

// a kettle, the same shape as the lamp, to be loaded beside it
static const char dj_internal_tests_desc_kettle[] =
    "pack test.kettle\n"
    "version 1\n"
    "language en\n"
    "ir 0\n"
    "extends S\n"
    "defines LABEL\n"
    "== lexicon\n"
    "noun kettle\n"
    "verb label\n"
    "== grammar\n"
    "S     cmd.label : {=label.base} {OBJ} {LABEL} => "
    "(command (clause label (obj $1) (as $2)))\n"
    "LABEL labeled   : {name.new} => $1\n";

// a pack whose verb's frame lists three phrases (DS67 A)
static const char dj_internal_tests_desc_rover[] =
    "pack test.rover\n"
    "version 1\n"
    "language en\n"
    "ir 0\n"
    "== lexicon\n"
    "verb rove frame=\"obj? along>along across>across over>over\"\n";

// two packs that give "push" senses of their own, and words of their own;
// "bank" is no word of the core's, and the sled's joins the git's
static const char dj_internal_tests_desc_git[] =
    "pack test.git\n"
    "version 1\n"
    "language en\n"
    "ir 0\n"
    "== lexicon\n"
    "verb push sense=upload\n"
    "verb frob sense=frobnicate\n"
    "noun bank sense=riverbank\n";

static const char dj_internal_tests_desc_sled[] =
    "pack test.sled\n"
    "version 1\n"
    "language en\n"
    "ir 0\n"
    "== lexicon\n"
    "verb push sense=shove\n"
    "noun sled\n"
    "noun bank sense=snowbank\n";

/**
 * @brief Reads a sentence: its first reading's meaning, written.
 *
 * @param[in,out] _session   the session.
 * @param[in]     _text      the sentence.
 * @param[out]    _out       the meaning.
 * @param[in]     _capacity  _out's size, in bytes.
 * @return D_DESC_OK for one reading, D_DESC_AMBIGUOUS for more; else the
 *         reading's status.
 */
static int
d_internal_tests_desc_pack_read(
    struct dj_desc* _session,
    const char*     _text,
    char*           _out,
    size_t          _capacity
)
{
    struct dj_desc_report report = { 0 };

    _out[0] = '\0';

    // a sentence that does not read
    if (d_desc_read(_session,
                    _text,
                    strlen(_text),
                    &report) != D_DESC_OK)
    {
        return report.status;
    }

    (void)d_desc_term_write(_session,
                            report.readings[0].meaning,
                            _out,
                            _capacity);

    return (report.count == 1u) ? D_DESC_OK : D_DESC_AMBIGUOUS;
}

/**
 * @brief Loads a pack's text.
 *
 * @param[in,out] _session   the session.
 * @param[in]     _text      the pack, NUL-ended.
 * @param[out]    _pack      the pack loaded.
 * @param[out]    _why       why it was refused.
 * @param[in]     _capacity  _why's size, in bytes.
 * @return d_desc_pack_load's status.
 */
static int
d_internal_tests_desc_pack_put(
    struct dj_desc*       _session,
    const char*           _text,
    struct dj_desc_pack** _pack,
    char*                 _why,
    size_t                _capacity
)
{
    return d_desc_pack_load(_session,
                            _text,
                            strlen(_text),
                            0u,
                            NULL,
                            _pack,
                            _why,
                            _capacity);
}


//==============================================================================
// 2.  LOADING AND UNLOADING
//==============================================================================

/*
d_tests_desc_pack_load
  A pack loaded, read, held and unloaded.
  Tests the following:
  - a pack loaded, read, held twice and unloaded
  - a message's line for an address said where a style's address is its,
    else its plain line (DS140 B)
*/
static void
d_tests_desc_pack_load(
    struct dj_test_suite* _suite
)
{
    struct dj_desc*              session = d_desc_new(&dj_desc_en);
    struct dj_desc_pack*         pack    = NULL;
    struct dj_desc_pack*         again   = NULL;
    const struct dj_desc_pack*   held[2] = { 0 };
    char                         why[512] = { 0 };
    char                         out[256] = { 0 };
    struct dj_desc_style         style;

    (void)d_test_suite_test(_suite,
                            "a pack loaded, read, held twice and "
                            "unloaded");

    D_TEST_CHECK(_suite,
                 session != NULL);

    // no session: nothing to check
    if (session == NULL)
    {
        return;
    }

    const uint64_t before = d_desc_digest(session);

    D_TEST_CHECK(_suite,
                 ( (d_internal_tests_desc_pack_put(session,
                                                   dj_internal_tests_desc_lamp,
                                                   &pack,
                                                   why,
                                                   sizeof(why)) ==
                    D_DESC_OK) &&
                   (pack != NULL) ));

    // a pack that does not load
    if (pack == NULL)
    {
        d_desc_free(session);

        return;
    }

    // what it is, and what it says
    D_TEST_CHECK(_suite,
                 ( (strcmp(d_desc_pack_name(pack),
                           "test.lamp") == 0)          &&
                   (d_desc_pack_version(pack) == 2ul)  &&
                   (strcmp(d_desc_pack_receiver(pack),
                           "test.lamp") == 0)          &&
                   (!d_desc_pack_trusted(pack)) ));
    D_TEST_CHECK(_suite,
                 ( (strcmp(d_desc_pack_say(pack,
                                           "dub-what"),
                           "Dub it what? Say a name: dub the lamp "
                           "sparky.") == 0) &&
                   (d_desc_pack_say(pack,
                                    "dub") == NULL) ));

    // a message's line for an address where the style's is one it has, else
    // its plain line (DS140 B)
    d_desc_style_init(&style);
    style.address = (uint8_t)D_DESC_ADDRESS_INFINITIVE;
    D_TEST_CHECK(_suite,
                 ( (strcmp(d_desc_pack_say_as(pack,
                                              "dub-what",
                                              &style),
                           "Dub it what? Say a name: dub the lamp sparky, "
                           "or such.") == 0)                   &&
                   (strcmp(d_desc_pack_say_as(pack,
                                              "dub-what",
                                              NULL),
                           d_desc_pack_say(pack,
                                           "dub-what")) == 0)  &&
                   (d_desc_pack_say_as(pack,
                                       "dub",
                                       &style) == NULL) ));
    style.address = (uint8_t)D_DESC_ADDRESS_FAMILIAR;
    D_TEST_CHECK(_suite,
                 (strcmp(d_desc_pack_say_as(pack,
                                            "dub-what",
                                            &style),
                         d_desc_pack_say(pack,
                                         "dub-what")) == 0));
    D_TEST_CHECK(_suite,
                 ( (d_desc_packs(session,
                                 held,
                                 2u) == 1u)  &&
                   (held[0] == pack)         &&
                   (d_desc_digest(session) != before) ));

    // its words, in its sense, and its construction, by its name
    D_TEST_CHECK(_suite,
                 ( (d_internal_tests_desc_pack_read(
                        session,
                        "dim the lamp",
                        out,
                        sizeof(out)) == D_DESC_OK) &&
                   (strcmp(out,
                           "(command (clause lower (obj (np lamp "
                           "(det the)))))") == 0) ));
    D_TEST_CHECK(_suite,
                 ( (d_internal_tests_desc_pack_read(
                        session,
                        "dub the lamp sparky",
                        out,
                        sizeof(out)) == D_DESC_OK) &&
                   (strcmp(out,
                           "(command (clause dub (obj (np lamp "
                           "(det the))) (as (name sparky*))))") ==
                    0) ));

    // the same pack again: the same handle, held once more
    D_TEST_CHECK(_suite,
                 ( (d_internal_tests_desc_pack_put(session,
                                                   dj_internal_tests_desc_lamp,
                                                   &again,
                                                   why,
                                                   sizeof(why)) ==
                    D_DESC_OK)      &&
                   (again == pack)  &&
                   (d_desc_packs(session,
                                 NULL,
                                 0u) == 1u) ));
    D_TEST_CHECK(_suite,
                 d_desc_pack_unload(session,
                                    again) == D_DESC_OK);
    D_TEST_CHECK(_suite,
                 d_desc_packs(session,
                              NULL,
                              0u) == 1u);
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_pack_read(session,
                                                 "dim the lamp",
                                                 out,
                                                 sizeof(out)) == D_DESC_OK);

    // the last unload takes it out: its words and its grammar gone
    D_TEST_CHECK(_suite,
                 d_desc_pack_unload(session,
                                    pack) == D_DESC_OK);
    D_TEST_CHECK(_suite,
                 ( (d_desc_packs(session,
                                 NULL,
                                 0u) == 0u) &&
                   (d_desc_digest(session) == before) ));
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_pack_read(session,
                                                 "dim the lamp",
                                                 out,
                                                 sizeof(out)) != D_DESC_OK);
    D_TEST_CHECK(_suite,
                 ( (d_desc_pack_unload(session,
                                       NULL) ==
                    D_DESC_BAD_ARGUMENT)  &&
                   (d_desc_pack_load(NULL,
                                     dj_internal_tests_desc_lamp,
                                     1u,
                                     0u,
                                     NULL,
                                     &pack,
                                     why,
                                     sizeof(why)) ==
                    D_DESC_BAD_ARGUMENT)  &&
                   (pack == NULL) ));

    d_desc_free(session);

    return;
}

/*
d_tests_desc_pack_order
  Two packs in either order make one grammar, and read alike.
  Tests the following:
  - two packs, loaded in either order, make one grammar
*/
static void
d_tests_desc_pack_order(
    struct dj_test_suite* _suite
)
{
    struct dj_desc*        one = d_desc_new(&dj_desc_en);
    struct dj_desc*        two = d_desc_new(&dj_desc_en);
    struct dj_desc_pack*   pack = NULL;
    char                   why[512] = { 0 };
    char                   a[256] = { 0 };
    char                   b[256] = { 0 };

    (void)d_test_suite_test(_suite,
                            "two packs, loaded in either order, make "
                            "one grammar");

    int ok = ( (one != NULL) &&
               (two != NULL) );
    D_TEST_CHECK(_suite,
                 ok);

    // both sessions: the two packs, in either order
    if (ok)
    {
        ok = ( (d_internal_tests_desc_pack_put(one,
                                               dj_internal_tests_desc_lamp,
                                               &pack,
                                               why,
                                               sizeof(why)) == D_DESC_OK)  &&
               (d_internal_tests_desc_pack_put(one,
                                               dj_internal_tests_desc_kettle,
                                               &pack,
                                               why,
                                               sizeof(why)) == D_DESC_OK)  &&
               (d_internal_tests_desc_pack_put(two,
                                               dj_internal_tests_desc_kettle,
                                               &pack,
                                               why,
                                               sizeof(why)) == D_DESC_OK)  &&
               (d_internal_tests_desc_pack_put(two,
                                               dj_internal_tests_desc_lamp,
                                               &pack,
                                               why,
                                               sizeof(why)) == D_DESC_OK) );
        D_TEST_CHECK(_suite,
                     ok);
        D_TEST_CHECK(_suite,
                     d_desc_digest(one) == d_desc_digest(two));

        (void)d_internal_tests_desc_pack_read(one,
                                              "label the kettle tom",
                                              a,
                                              sizeof(a));
        (void)d_internal_tests_desc_pack_read(two,
                                              "label the kettle tom",
                                              b,
                                              sizeof(b));
        D_TEST_CHECK(_suite,
                     ( (strcmp(a,
                               b) == 0) &&
                       (strcmp(a,
                               "(command (clause label (obj (np "
                               "kettle (det the))) (as (name "
                               "tom*))))") == 0) ));
    }

    d_desc_free(one);
    d_desc_free(two);

    return;
}


//==============================================================================
// 3.  REFUSALS
//==============================================================================

struct dj_tests_desc_refusal
{
    const char*   text;
    int           status;
    const char*   why;     // what why must hold
};

static const struct dj_tests_desc_refusal dj_internal_tests_desc_refusals[] =
{
    // its text, held to its spec, with the line and column
    { "pack test.lamp\nversion 2\nlanguage en\nir 0\nwhat is this\n",
      D_DESC_BAD_TEXT, "line 5, column 1" },
    { "pack Test\nversion 2\nlanguage en\nir 0\n",
      D_DESC_BAD_TEXT, "line 1, column 6" },
    { "pack test.lamp\nversion 2\nir 0\n",
      D_DESC_BAD_TEXT, "name, version, language and ir" },
    // a session that will not hold it
    { "pack test.lamp\nversion 2\nlanguage fr\nir 0\n",
      D_DESC_REFUSED, "a pack for fr" },
    { "pack test.lamp\nversion 2\nlanguage en\nir 1\n",
      D_DESC_REFUSED, "meaning's version 1" },
    { "pack test.lamp\nversion 2\nlanguage en\nir 0\nextends DET\n"
      "== lexicon\nverb dub\n"
      "== grammar\nDET d.dub : {=dub.base} => (det dub)\n",
      D_DESC_REFUSED, "DET, which the core does not open" },
    { "pack test.lamp\nversion 2\nlanguage en\nir 0\n"
      "== lexicon\nverb dub\n"
      "== grammar\nQ q.dub : {=dub.base} => (question dub)\n",
      D_DESC_REFUSED, "does not extend: 'Q'" },
    { "pack test.lamp\nversion 2\nlanguage en\nir 0\ndefines S\n",
      D_DESC_REFUSED, "defines S" },
    { "pack test.lamp\nversion 2\nlanguage en\nir 0\n"
      "== lexicon\n@domain other\nnoun lamp\n",
      D_DESC_REFUSED, "a domain other than the pack's" },
    // a word of the core's, read another way
    { "pack test.lamp\nversion 2\nlanguage en\nir 0\n"
      "== lexicon\nnoun stack mass\n",
      D_DESC_REFUSED, "'stack' is the core's" },
    // a conflict no expect line declares: the sentence, and what read it
    { "pack test.lamp\nversion 2\nlanguage en\nir 0\nextends ITEM\n"
      "== lexicon\nnoun lamp\n"
      "== grammar\nITEM i.lamp : {=lamp.base} => (lamp)\n",
      D_DESC_REFUSED, "reads two ways" }
};

/**
 * @brief How many times a text holds another.
 *
 * @param[in] _text  the text.
 * @param[in] _part  what it may hold.
 * @return the count.
 */
static size_t
d_internal_tests_desc_count(
    const char* _text,
    const char* _part
)
{
    size_t n = 0u;

    // each, after the one before
    for (const char* at = strstr(_text,
                                 _part);
         at != NULL;
         at = strstr(at + 1,
                     _part))
    {
        ++n;
    }

    return n;
}

/*
d_tests_desc_pack_refused
  The packs a session refuses, and why.
  Tests the following:
  - each refusal says why, and leaves the session as it was
  - a refusal says each conflict no line declares, or the first where the
    session says (DS154 C)
*/
static void
d_tests_desc_pack_refused(
    struct dj_test_suite* _suite
)
{
    struct dj_desc*        session = d_desc_new(&dj_desc_en);
    struct dj_desc_pack*   pack = NULL;
    struct dj_desc_pack*   lamp    = NULL;
    char                   why[1024] = { 0 };
    char                   out[256] = { 0 };
    int                    all     = 1;

    (void)d_test_suite_test(_suite,
                            "each refusal says why, and leaves the "
                            "session as it was");

    D_TEST_CHECK(_suite,
                 session != NULL);

    // no session: nothing to check
    if (session == NULL)
    {
        return;
    }

    const uint64_t before = d_desc_digest(session);

    // each pack that must be refused
    for (size_t i = 0;
         i < sizeof(dj_internal_tests_desc_refusals) /
             sizeof(dj_internal_tests_desc_refusals[0]);
         ++i)
    {
        pack   = NULL;
        const int status = d_internal_tests_desc_pack_put(
                               session,
                               dj_internal_tests_desc_refusals[i].text,
                               &pack,
                               why,
                               sizeof(why));

        // refused otherwise than it must be
        if ( (status != dj_internal_tests_desc_refusals[i].status)     ||
             (pack != NULL)                                            ||
             (strstr(why,
                     dj_internal_tests_desc_refusals[i].why) == NULL)  ||
             (d_desc_digest(session) != before)                        ||
             (d_desc_packs(session,
                           NULL,
                           0u) != 0u) )
        {
            all = 0;
        }
    }

    D_TEST_CHECK(_suite,
                 all);
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_pack_read(session,
                                                 "push 5",
                                                 out,
                                                 sizeof(out)) == D_DESC_OK);

    // a pack of a name the session holds, of another text
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_pack_put(session,
                                                dj_internal_tests_desc_lamp,
                                                &lamp,
                                                why,
                                                sizeof(why)) ==
                 D_DESC_OK);
    pack = NULL;
    D_TEST_CHECK(_suite,
                 ( (d_internal_tests_desc_pack_put(
                       session,
                       "pack test.lamp\nversion 3\nlanguage en\nir 0\n",
                       &pack,
                       why,
                       sizeof(why)) == D_DESC_REFUSED)         &&
                   (strstr(why,
                           "another pack test.lamp") != NULL)  &&
                   (d_desc_packs(session,
                                 NULL,
                                 0u) == 1u) ));

    // each conflict no line declares said, or the first alone (DS154 C)
    static const char two[] =
        "pack test.lamp\nversion 2\nlanguage en\nir 0\nextends ITEM\n"
        "== lexicon\nnoun lamp\n"
        "== grammar\nITEM i.lamp : {=lamp.base} => (lamp)\n"
        "ITEM i.lamp2 : {=lamp.base} lit => (lamp lit)\n";
    struct dj_desc* const every = d_desc_new(&dj_desc_en);
    struct dj_desc* const first = d_desc_new(&dj_desc_en);
    static char           each[16384];
    static char           only[16384];

    pack = NULL;
    D_TEST_CHECK(_suite,
                 ( (first != NULL)                                       &&
                   (every != NULL)                                       &&
                   (d_internal_tests_desc_pack_put(every,
                                                   two,
                                                   &pack,
                                                   each,
                                                   sizeof(each)) ==
                    D_DESC_REFUSED)                                      &&
                   (d_internal_tests_desc_count(each,
                                                "reads two ways") > 1u)  &&
                   (d_desc_set_check_all(first,
                                         0u) == D_DESC_OK)               &&
                   (d_desc_set_check_all(first,
                                         2u) == D_DESC_BAD_ARGUMENT)     &&
                   (d_internal_tests_desc_pack_put(first,
                                                   two,
                                                   &pack,
                                                   only,
                                                   sizeof(only)) ==
                    D_DESC_REFUSED)                                      &&
                   (d_internal_tests_desc_count(only,
                                                "reads two ways") == 1u) ));

    d_desc_free(first);
    d_desc_free(every);
    d_desc_free(session);

    return;
}

/*
d_tests_desc_pack_limits
  A pack past each limit.
  Tests the following:
  - a pack past a limit is too long
*/
static void
d_tests_desc_pack_limits(
    struct dj_test_suite* _suite
)
{
    struct dj_desc*              session = d_desc_new(&dj_desc_en);
    struct dj_desc_pack_limits   limits = { 0 };
    struct dj_desc_pack*         pack = NULL;
    char                         why[512] = { 0 };
    size_t                       size    = strlen(dj_internal_tests_desc_lamp);
    int                          all     = 1;

    (void)d_test_suite_test(_suite,
                            "a pack past a limit is too long");

    D_TEST_CHECK(_suite,
                 session != NULL);

    // no session: nothing to check
    if (session == NULL)
    {
        return;
    }

    // each limit, one under what the pack needs
    for (size_t i = 0; i < 6u; ++i)
    {
        d_desc_pack_limits_default(&limits);

        // the limit lowered
        switch (i)
        {
            case 0:  limits.bytes         = size - 1u; break;
            case 1:  limits.lines         = 4u;        break;
            case 2:  limits.entries       = 2u;        break;
            case 3:  limits.constructions = 1u;        break;
            case 4:  limits.messages      = 0u;        break;
            default: limits.sentences     = 0u;        break;
        }

        pack = NULL;

        // a pack loaded past a limit
        if ( (d_desc_pack_load(session,
                               dj_internal_tests_desc_lamp,
                               size,
                               0u,
                               &limits,
                               &pack,
                               why,
                               sizeof(why)) != D_DESC_TOO_LONG)  ||
             (pack != NULL)                                      ||
             (d_desc_packs(session,
                           NULL,
                           0u) != 0u) )
        {
            all = 0;
        }
    }

    D_TEST_CHECK(_suite,
                 all);

    // at its limits, it loads: its two messages are its plain line and its
    // line for an address (DS140 B)
    d_desc_pack_limits_default(&limits);
    limits.bytes         = size;
    limits.entries       = 3u;
    limits.constructions = 2u;
    limits.messages      = 2u;
    limits.sentences     = 1u;
    D_TEST_CHECK(_suite,
                 d_desc_pack_load(session,
                                  dj_internal_tests_desc_lamp,
                                  size,
                                  0u,
                                  &limits,
                                  &pack,
                                  why,
                                  sizeof(why)) == D_DESC_OK);

    d_desc_free(session);

    return;
}

/*
d_tests_desc_pack_frame_phrases
  A pack's limit on its lexicon's frames (DS67 A).
  Tests the following:
  - the knob's by default, and 0 or past the knob the knob's
  - a frame past the limit: the line refused, saying how many it lists
  - a frame at the limit loads
*/
static void
d_tests_desc_pack_frame_phrases(
    struct dj_test_suite* _suite
)
{
    struct dj_desc_pack_limits limits = { 0 };
    struct dj_desc_pack*       pack   = NULL;
    char                       why[512] = { 0 };
    const size_t               size   = strlen(dj_internal_tests_desc_rover);
    const size_t               tries[4] =
    {
        0u, (size_t)D_CFG_DESC_FRAME_PHRASES + 1u, 3u, 2u
    };
    int                        loads[4] = { 0 };

    (void)d_test_suite_test(_suite,
                            "a pack's limit on its lexicon's frames");
    d_desc_pack_limits_default(&limits);
    D_TEST_CHECK(_suite,
                 limits.frame_phrases == (size_t)D_CFG_DESC_FRAME_PHRASES);

    // each limit: 0 and past the knob the knob's, then 3, then 2
    for (size_t i = 0; i < 4u; ++i)
    {
        struct dj_desc* session = d_desc_new(&dj_desc_en);

        limits.frame_phrases = tries[i];
        pack                 = NULL;
        why[0]               = '\0';
        loads[i]             = (session != NULL)
            ? d_desc_pack_load(session,
                               dj_internal_tests_desc_rover,
                               size,
                               0u,
                               &limits,
                               &pack,
                               why,
                               sizeof(why))
            : -1;
        d_desc_free(session);
    }

    D_TEST_CHECK(_suite,
                 ( (loads[0] == D_DESC_OK)        &&
                   (loads[1] == D_DESC_OK)        &&
                   (loads[2] == D_DESC_OK)        &&
                   (loads[3] == D_DESC_BAD_TEXT)  &&
                   (strstr(why,
                           "a frame of 3 phrases, more than the 2 this "
                           "lexicon takes") != NULL) ));

    return;
}


//==============================================================================
// 4.  STAMPS AND CHECKS
//==============================================================================

/**
 * @brief The lamp, stamped with a digest.
 *
 * @param[in]  _digest    the digest.
 * @param[out] _out       the pack's text.
 * @param[in]  _capacity  _out's size, in bytes.
 */
static void
d_internal_tests_desc_pack_stamped(
    uint64_t _digest,
    char*    _out,
    size_t   _capacity
)
{
    (void)snprintf(_out,
                   _capacity,
                   "%schecked %08lx%08lx\n%s",
                   D_TESTS_DESC_LAMP_HEAD,
                   (unsigned long)((_digest >> 32) & 0xFFFFFFFFul),
                   (unsigned long)(_digest & 0xFFFFFFFFul),
                   D_TESTS_DESC_LAMP_BODY "== corpus\ndim the lamp\n");

    return;
}

/*
d_tests_desc_pack_stamp
  A stamped pack, trusted or checked.
  Tests the following:
  - a stamped pack is trusted in the set it names, and checked in another
*/
static void
d_tests_desc_pack_stamp(
    struct dj_test_suite* _suite
)
{
    struct dj_desc*        one = d_desc_new(&dj_desc_en);
    struct dj_desc*        two = d_desc_new(&dj_desc_en);
    struct dj_desc*        three = d_desc_new(&dj_desc_en);
    struct dj_desc_pack*   pack = NULL;
    struct dj_desc_pack*   other = NULL;
    char                   stamped[1024] = { 0 };
    char                   why[512] = { 0 };
    uint64_t               digest = 0;

    (void)d_test_suite_test(_suite,
                            "a stamped pack is trusted in the set it "
                            "names, and checked in another");

    D_TEST_CHECK(_suite,
                 ( (one != NULL)  &&
                   (two != NULL)  &&
                   (three != NULL) ));

    // a session that takes the pack: its digest
    if ( (one != NULL) &&
         (d_internal_tests_desc_pack_put(one,
                                         dj_internal_tests_desc_lamp,
                                         &pack,
                                         why,
                                         sizeof(why)) == D_DESC_OK) )
    {
        digest = d_desc_digest(one);
    }

    D_TEST_CHECK(_suite,
                 ( (pack != NULL) &&
                   (digest != 0u) ));
    d_internal_tests_desc_pack_stamped(digest,
                                       stamped,
                                       sizeof(stamped));

    // the set it was checked in: trusted
    pack = NULL;
    D_TEST_CHECK(
        _suite,
        ( (two != NULL)                                               &&
          (d_internal_tests_desc_pack_put(two,
                                          stamped,
                                          &pack,
                                          why,
                                          sizeof(why)) == D_DESC_OK)  &&
          (pack != NULL)                                              &&
          (d_desc_pack_trusted(pack))                                 &&
          (d_desc_digest(two) == digest) ));

    // another set, with the kettle: checked, and held
    pack = NULL;
    D_TEST_CHECK(
        _suite,
        ( (three != NULL)                                             &&
          (d_internal_tests_desc_pack_put(three,
                                          dj_internal_tests_desc_kettle,
                                          &other,
                                          why,
                                          sizeof(why)) ==
           D_DESC_OK)                                                 &&
          (d_internal_tests_desc_pack_put(three,
                                          stamped,
                                          &pack,
                                          why,
                                          sizeof(why)) == D_DESC_OK)  &&
          (pack != NULL)                                              &&
          (!d_desc_pack_trusted(pack)) ));

    d_desc_free(one);
    d_desc_free(two);
    d_desc_free(three);

    return;
}

/*
d_tests_desc_pack_check
  D_desc_check reads each pack's corpus as its lines say.
  Tests the following:
  - a pack's corpus, read by d_desc_check
*/
static void
d_tests_desc_pack_check(
    struct dj_test_suite* _suite
)
{
    static const char wrong[] =
        D_TESTS_DESC_LAMP_HEAD
        D_TESTS_DESC_LAMP_BODY
        "== corpus\n"
        "dim the lamp\n"
        "dim the lamp => dim a lamp\n";
    struct dj_desc*        session = d_desc_new(&dj_desc_en);
    struct dj_desc*        other   = d_desc_new(&dj_desc_en);
    struct dj_desc_pack*   pack = NULL;
    char                   why[512] = { 0 };

    (void)d_test_suite_test(_suite,
                            "a pack's corpus, read by d_desc_check");

    D_TEST_CHECK(_suite,
                 ( (session != NULL)  &&
                   (other != NULL)    &&
                   (d_internal_tests_desc_pack_put(session,
                                                   dj_internal_tests_desc_lamp,
                                                   &pack,
                                                   why,
                                                   sizeof(why)) ==
                    D_DESC_OK)        &&
                   (d_desc_check(session,
                                 why,
                                 sizeof(why)) ==
                    D_DESC_OK) ));

    // a load reads no corpus; a check does, and says which line
    D_TEST_CHECK(
        _suite,
        ( (other != NULL)                                             &&
          (d_internal_tests_desc_pack_put(other,
                                          wrong,
                                          &pack,
                                          why,
                                          sizeof(why)) == D_DESC_OK)  &&
          (d_desc_check(other,
                        why,
                        sizeof(why)) ==
           D_DESC_REFUSED)                                            &&
          (strstr(why,
                  "corpus, line") != NULL)                            &&
          (strstr(why,
                  "dim the lamp") != NULL) ));

    d_desc_free(session);
    d_desc_free(other);

    return;
}


//==============================================================================
// 5.  SCOPED SENSES
//==============================================================================

/**
 * @brief A receiver that takes every meaning, and keeps it written.
 *
 * @param[out] _context  the meaning, written, in a buffer of 256 bytes.
 * @param[in]  _session  the session.
 * @param[in]  _meaning  the reading's meaning.
 * @param[in]  _dry      unread.
 * @param[out] _reply    unread.
 * @return D_DESC_OK.
 */
static int
d_internal_tests_desc_pack_take(
    void*                      _context,
    struct dj_desc*            _session,
    const struct dj_desc_term* _meaning,
    int                        _dry,
    struct dj_desc_reply*      _reply
)
{
    (void)_dry;
    (void)_reply;
    (void)d_desc_term_write(_session,
                            _meaning,
                            (char*)_context,
                            256u);

    return D_DESC_OK;
}

struct dj_tests_desc_sense
{
    const char*   said;
    const char*   domain;
    const char*   meant;
};

static const struct dj_tests_desc_sense dj_internal_tests_desc_senses[] =
{
    // the core's sense, and each pack's in its own domain, or one within it
    { "push 5",        NULL,              "(command (clause push (obj 5)))" },
    { "push 5",        "test.git",        "(command (clause upload (obj 5)))" },
    { "push 5",        "test.sled",       "(command (clause shove (obj 5)))" },
    { "push 5",        "test.git.remote", "(command (clause upload (obj 5)))" },
    { "push 5",        "test",            "(command (clause push (obj 5)))" },
    { "push 5",        "test.gitlab",     "(command (clause push (obj 5)))" },
    // a word only a pack has is in its sense everywhere
    { "frob the sled", NULL,
      "(command (clause frobnicate (obj (np sled (det the)))))" },
    { "frob the sled", "test.sled",
      "(command (clause frobnicate (obj (np sled (det the)))))" },
    // two packs' word, the core's none: the first pack's by name, and each
    // pack's in its domain
    { "push the bank", NULL,
      "(command (clause push (obj (np riverbank (det the)))))" },
    { "push the bank", "test.sled",
      "(command (clause shove (obj (np snowbank (det the)))))" },
    { "push the bank", "test.git",
      "(command (clause upload (obj (np riverbank (det the)))))" }
};

/*
d_tests_desc_pack_senses
  A word's senses, by domain (L21 A).
  Tests the following:
  - a word's senses, each receiver taking its own domain's (L21 A)
*/
static void
d_tests_desc_pack_senses(
    struct dj_test_suite* _suite
)
{
    struct dj_desc*              session = d_desc_new(&dj_desc_en);
    struct dj_desc_pack*         git     = NULL;
    struct dj_desc_pack*         sled    = NULL;
    struct dj_desc_receiver      receiver = { 0 };
    struct dj_desc_report        report = { 0 };
    struct dj_desc_reply         reply = { 0 };
    char                         seen[256] = { 0 };
    char                         why[512] = { 0 };
    int                          all = 1;

    (void)d_test_suite_test(_suite,
                            "a word's senses, each receiver taking "
                            "its own domain's (L21 A)");

    D_TEST_CHECK(_suite,
                 ( (session != NULL)  &&
                   (d_internal_tests_desc_pack_put(session,
                                                   dj_internal_tests_desc_sled,
                                                   &sled,
                                                   why,
                                                   sizeof(why)) ==
                    D_DESC_OK)        &&
                   (d_internal_tests_desc_pack_put(session,
                                                   dj_internal_tests_desc_git,
                                                   &git,
                                                   why,
                                                   sizeof(why)) ==
                    D_DESC_OK) ));

    // no packs
    if ( (git == NULL) ||
         (sled == NULL) )
    {
        d_desc_free(session);

        return;
    }

    receiver.object.meta = &dj_desc_receiver_meta;
    receiver.name        = "taker";
    receiver.context     = seen;
    receiver.accept      = d_internal_tests_desc_pack_take;

    // each sentence and the sense it must read in
    for (size_t i = 0;
         i < sizeof(dj_internal_tests_desc_senses) /
             sizeof(dj_internal_tests_desc_senses[0]);
         ++i)
    {
        receiver.domain = dj_internal_tests_desc_senses[i].domain;
        seen[0]         = '\0';

        // read otherwise
        if ( (d_desc_read(session,
                          dj_internal_tests_desc_senses[i].said,
                          strlen(dj_internal_tests_desc_senses[i].said),
                          &report) !=
              D_DESC_OK)                          ||
             (d_desc_offer(session,
                           dj_internal_tests_desc_senses[i].said,
                           strlen(dj_internal_tests_desc_senses[i].said),
                           &receiver,
                           &report,
                           &reply) != D_DESC_OK)  ||
             (strcmp(seen,
                     dj_internal_tests_desc_senses[i].meant) != 0) )
        {
            all = 0;
        }
    }

    D_TEST_CHECK(_suite,
                 all);

    // a meaning kept keeps its senses; scoping copies, and changes nothing
    // it was given; a meaning with none is itself in any domain
    D_TEST_CHECK(_suite,
                 d_desc_read(session,
                             "push 5",
                             6u,
                             &report) ==
                 D_DESC_OK);
    const struct dj_desc_term* kept =
        d_desc_term_keep(session,
                         report.readings[0].meaning);
    const struct dj_desc_term* scoped = d_desc_scope_meaning(session,
                                                             kept,
                                                             "test.sled");
    (void)d_desc_term_write(session,
                            scoped,
                            seen,
                            sizeof(seen));
    D_TEST_CHECK(_suite,
                 ( (kept != NULL)    &&
                   (scoped != kept)  &&
                   (strcmp(seen,
                           "(command (clause shove (obj 5)))") ==
                    0) ));
    (void)d_desc_term_write(session,
                            kept,
                            seen,
                            sizeof(seen));
    D_TEST_CHECK(_suite,
                 strcmp(seen,
                        "(command (clause push (obj 5)))") == 0);
    D_TEST_CHECK(_suite,
                 ( (d_desc_read(session,
                                "describe the stack",
                                18u,
                                &report) == D_DESC_OK) &&
                   (d_desc_scope_meaning(session,
                                         report.readings[0].meaning,
                                         "test.git") ==
                    report.readings[0].meaning) ));

    // the sled gone, its sense goes with it
    D_TEST_CHECK(_suite,
                 d_desc_pack_unload(session,
                                    sled) == D_DESC_OK);
    receiver.domain = "test.sled";
    D_TEST_CHECK(_suite,
                 ( (d_desc_read(session,
                                "push 5",
                                6u,
                                &report) ==
                    D_DESC_OK)                          &&
                   (d_desc_offer(session,
                                 "push 5",
                                 6u,
                                 &receiver,
                                 &report,
                                 &reply) == D_DESC_OK)  &&
                   (strcmp(seen,
                           "(command (clause push (obj 5)))") ==
                    0) ));

    d_desc_free(session);

    return;
}

// D_INTERNAL_TESTS_DESC_GROWN
//   constant: the nouns two packs both have. The second's senses of them are
// longer together than the names a session starts with.
#define D_INTERNAL_TESTS_DESC_GROWN 120

/*
d_tests_desc_pack_names
  A session's names, which reading adds to: a word's senses in the packs'
domains, the first time it is read. Their table's texts move as it grows, so
nothing may keep one's text over a read of another; the address sanitizer's
job sees one that does.
  Tests the following:
  - many words, each read first in two packs' senses, are each read
*/
static void
d_tests_desc_pack_names(
    struct dj_test_suite* _suite
)
{
    static const char* const heads[2] =
    {
        "pack test.far\nversion 1\nlanguage en\nir 0\n== lexicon\n",
        "pack test.near\nversion 1\nlanguage en\nir 0\n== lexicon\n"
    };
    static const char sense[] =
        " sense=what-the-second-pack-says-of-the-gadget-whose-number-in-the-"
        "list-of-its-gadgets-is-";
    static char           text[16384];
    struct dj_desc*       session = d_desc_new(&dj_desc_en);
    struct dj_desc_report report = { 0 };
    char                  why[512] = { 0 };
    int                   all = 1;

    (void)d_test_suite_test(_suite,
                            "words read first in two packs' senses, as the "
                            "session's names grow");

    // each pack, its nouns the same: the first by name says no sense, so that
    // the names reading adds are nearly all the second's senses
    for (size_t p = 0; p < 2u; ++p)
    {
        struct dj_desc_pack* pack = NULL;
        size_t               at   = strlen(heads[p]);

        memcpy(text,
               heads[p],
               at + 1u);

        // each noun, a line
        for (int i = 0; i < D_INTERNAL_TESTS_DESC_GROWN; ++i)
        {
            at += (size_t)((p == 0u) ? snprintf(text + at,
                                                sizeof(text) - at,
                                                "noun gadget%d\n",
                                                i)
                                     : snprintf(text + at,
                                                sizeof(text) - at,
                                                "noun gadget%d%s%d\n",
                                                i,
                                                sense,
                                                i));
        }

        D_TEST_CHECK(_suite,
                     d_internal_tests_desc_pack_put(session,
                                                    text,
                                                    &pack,
                                                    why,
                                                    sizeof(why)) ==
                     D_DESC_OK);
    }

    // each noun, read once
    for (int i = 0; i < D_INTERNAL_TESTS_DESC_GROWN; ++i)
    {
        (void)snprintf(text,
                       sizeof(text),
                       "push the gadget%d",
                       i);

        // one that does not read
        if (d_desc_read(session,
                        text,
                        strlen(text),
                        &report) != D_DESC_OK)
        {
            all = 0;
        }
    }

    D_TEST_CHECK(_suite,
                 all);

    d_desc_free(session);

    return;
}


//==============================================================================
// 6.  THE SECTION
//==============================================================================

/*
d_tests_desc_packs
  The packs' section of the suite.
  Tests the following:
  - d_tests_desc_pack_load
  - d_tests_desc_pack_order
  - d_tests_desc_pack_refused
  - d_tests_desc_pack_limits
  - d_tests_desc_pack_stamp
  - d_tests_desc_pack_check
  - d_tests_desc_pack_senses
  - d_tests_desc_pack_names
*/
void
d_tests_desc_packs(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_block(_suite,
                             "desc_pack");
    d_tests_desc_pack_load(_suite);
    d_tests_desc_pack_order(_suite);
    d_tests_desc_pack_refused(_suite);
    d_tests_desc_pack_limits(_suite);
    d_tests_desc_pack_frame_phrases(_suite);
    d_tests_desc_pack_stamp(_suite);
    d_tests_desc_pack_check(_suite);
    d_tests_desc_pack_senses(_suite);
    d_tests_desc_pack_names(_suite);

    return;
}
