/*******************************************************************************
* djinterp [desc]                                                 abnf_readers.c
*
*   Hands a text to the engine's own reader for its kind, to see whether the
* reader takes it. term: d_desc_term_read, with an English session; gram:
* d_desc_grammar, into an English session beside the core grammar; lex:
* d_desc_lexicon_load, into a new English lexicon; pack: d_desc_pack_load,
* untrusted, into an English session, whose readers made from the specs read
* it - taken unless its text is not a pack, whether or not the session would
* hold it; corpus and logic: the same, as a pack's corpus, and as what a pack
* with a few messages says its sentences mean; elicit: d_desc_elicit_read, each
* line of the text a line of a language's questions, as desc_gen makes them.
* Prints "taken" and exits 0, or "refused: why" and exits 1.
* abnf_differential.py, beside it, runs it over the ABNF self-test's cases.
*   usage:   abnf_readers term|gram|lex|pack|corpus|logic|elicit < TEXT
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/c/desc/probe/abnf_readers.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.30
*                                                            revised: 2026.12.27
*******************************************************************************/
// std
#include <stddef.h>  // NULL, size_t
#include <stdio.h>   // fprintf, stderr, stdin
#include <string.h>  // strcmp
// djinterp
#include "djinterp/c/string_fn.h"          // d_strcpy_s (DS81 A)
#include "djinterp/c/desc/desc_elicit.h"   // the word form's questions
#include "djinterp/c/desc/desc_session.h"  // sessions, receivers
#include "djinterp/c/desc/desc_en.h"       // English
#include "djinterp/c/desc/desc_lexicon.h"  // lexicons
#include "djinterp/c/desc/desc_term.h"     // terms


static char        dj_internal_text[1 << 16];
static char        dj_internal_whole[(1 << 16) + 256];
static const char* dj_internal_lines[4096];

/**
 * @brief A language's questions read as a form reads them: the text's lines,
 *        each ended where it ends, handed to d_desc_elicit_read.
 *
 * @param[in,out] _text      the text; its line breaks become ends.
 * @param[out]    _why       why a line is not one, when it is not.
 * @param[in]     _capacity  _why's size in bytes.
 * @return 0 when every line reads; 1 when one does not.
 */
static int
d_internal_probe_elicit(
    char*  _text,
    char*  _why,
    size_t _capacity
)
{
    size_t n = 0u;

    // each line of the text
    for (char* at = _text;
         ( (*at != '\0') &&
           (n < sizeof(dj_internal_lines) /
                    sizeof(dj_internal_lines[0]) - 1u) ); )
    {
        char* end = strchr(at,
                           '\n');

        dj_internal_lines[n++] = at;

        // the last line, with no line break after it
        if (end == NULL)
        {
            break;
        }

        *end = '\0';
        at   = end + 1;
    }

    dj_internal_lines[n] = NULL;

    return (d_desc_elicit_read(dj_internal_lines,
                               _why,
                               _capacity) == 0) ? 0 : 1;
}

/**
 * @brief A pack's text read by the session's spec-made readers.
 *
 * @param[in,out] _session   the session.
 * @param[in]     _text      the pack's text.
 * @param[in]     _size      its size in bytes.
 * @param[out]    _why       why it is not a pack, when it is not.
 * @param[in]     _capacity  _why's size in bytes.
 * @return 0 when it is a pack, whether or not the session holds it; 1 when its
 *         text is not.
 */
static int
d_internal_probe_pack(
    struct dj_desc* _session,
    const char*     _text,
    size_t          _size,
    char*           _why,
    size_t          _capacity
)
{
    struct dj_desc_pack* pack = NULL;

    return (d_desc_pack_load(_session,
                             _text,
                             _size,
                             0u,
                             NULL,
                             &pack,
                             _why,
                             _capacity) == D_DESC_BAD_TEXT) ? 1 : 0;
}

/**
 * @brief A part of a pack read as a pack's (d_internal_probe_pack): what is
 *        before it, then the text.
 *
 * @param[in,out] _session   the session.
 * @param[in]     _part      the pack to the part's first line.
 * @param[in]     _text      the part's text.
 * @param[out]    _why       why it is not one, when it is not.
 * @param[in]     _capacity  _why's size in bytes.
 * @return 0 when it is, 1 when it is not.
 */
static int
d_internal_probe_part(
    struct dj_desc* _session,
    const char*     _part,
    const char*     _text,
    char*           _why,
    size_t          _capacity
)
{
    const size_t size = (size_t)snprintf(dj_internal_whole,
                                         sizeof(dj_internal_whole),
                                         "%s%s",
                                         _part,
                                         _text);

    return d_internal_probe_pack(_session,
                                 dj_internal_whole,
                                 size,
                                 _why,
                                 _capacity);
}

/*
main
  The kind and the file are read from the arguments, then the text is handed
to that kind's reader; its answer is printed.
*/
int
main(
    int    _argc,
    char** _argv
)
{
    char                      why[512] = { 0 };
    int                       line = 0;

    // not one argument
    if (_argc != 2)
    {
        fprintf(stderr,
                "usage: abnf_readers term|gram|lex|pack|corpus|logic|elicit "
                "< TEXT\n");

        return 2;
    }

    size_t size = fread(dj_internal_text,
                        1,
                        sizeof(dj_internal_text) - 1u,
                        stdin);
    dj_internal_text[size] = '\0';
    why[0] = '\0';
    struct dj_desc* session = d_desc_new(&dj_desc_en);

    // no session
    if (session == NULL)
    {
        printf("refused: no session\n");

        return 2;
    }

    // a term
    if (strcmp(_argv[1],
               "term") == 0)
    {
        line = (d_desc_term_read(session,
                                 dj_internal_text,
                                 size) == NULL) ? 1 : 0;
        (void)d_strcpy_s(why,
                         sizeof(why),
                         "not a term");
    }
    else if (strcmp(_argv[1],
                    "gram") == 0)
    {
        line = d_desc_grammar(session,
                              dj_internal_text,
                              size,
                              why,
                              sizeof(why));
    }
    else if (strcmp(_argv[1],
                    "lex") == 0)
    {
        struct dj_desc_lexicon* words = d_desc_lexicon_new(&dj_desc_en,
                                                           "probe");
        line  = (words == NULL) ? -1 : d_desc_lexicon_load(words,
                                                           dj_internal_text,
                                                           size,
                                                           why,
                                                           sizeof(why));
        d_desc_lexicon_free(words);
    }
    else if (strcmp(_argv[1],
                    "pack") == 0)
    {
        line = d_internal_probe_pack(session,
                                     dj_internal_text,
                                     size,
                                     why,
                                     sizeof(why));
    }
    else if (strcmp(_argv[1],
                    "corpus") == 0)
    {
        line = d_internal_probe_part(session,
                                     "pack probe.corpus\n"
                                     "version 1\nlanguage en\nir 0\n"
                                     "== corpus\n",
                                     dj_internal_text,
                                     why,
                                     sizeof(why));
    }
    else if (strcmp(_argv[1],
                    "logic") == 0)
    {
        line = d_internal_probe_part(session,
                                     "pack probe.logic\n"
                                     "version 1\nlanguage en\nir 0\n"
                                     "== messages\n"
                                     "tell-me = Tell me.\n"
                                     "can-say = I can say it.\n"
                                     "== logic\n",
                                     dj_internal_text,
                                     why,
                                     sizeof(why));
    }
    else if (strcmp(_argv[1],
                    "elicit") == 0)
    {
        line = d_internal_probe_elicit(dj_internal_text,
                                       why,
                                       sizeof(why));
    }
    else
    {
        fprintf(stderr,
                "abnf_readers: no kind %s\n",
                _argv[1]);
        d_desc_free(session);

        return 2;
    }

    d_desc_free(session);

    // a line refused
    if (line != 0)
    {
        printf("refused: line %d: %s\n",
               line,
               why);

        return 1;
    }

    printf("taken\n");

    return 0;
}
