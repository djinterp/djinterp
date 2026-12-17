/*******************************************************************************
* djinterp [desc]                                                    desc_djin.c
*
*   desc's djin record and its `form` command, declared in desc_djin.h. The
* command reads its word and category from the parse's command, opens a
* session on English and a form on the word (desc_elicit.h), then asks: each
* question, its choices numbered and named, and a hint at what it takes, on
* the call's standard output; each answer a line of standard input, given to
* the form, which takes it or says why not and asks again. Once the form has
* nothing left to ask, the command writes what it settled.
*   The command keeps nothing between calls: the session and the form are
* the call's, and freed before it returns. Where a tree is named (--tree, or
* desc.tree), the session reads its res/desc/<tag>/ lexicons over the
* built-in ones (DS51 B): its core.lex, and the words of its other .lex files
* that no core has; and with --tree, the settled line is written into the
* tree's core.lex, or the --domain's .lex file, in its place. Every lexicon it
* reads from a file, and the file it writes read back, takes as many phrases
* a frame as desc.frame_phrases lets (DS67 A).
*
*
* path:      /src/djinterp/c/desc/desc_djin.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
*                                                            revised: 2026.12.17
*******************************************************************************/
#include "../../../../inc/djinterp/c/desc/desc_djin.h"  // corresponding header
// std
#include <errno.h>   // errno
#include <stdio.h>   // fgets, getc, snprintf, stdin
#include <stdlib.h>  // free, malloc, qsort
#include <string.h>  // memcpy, strchr, strcmp, strerror, strlen, strstr
// djinterp
#include "./desc_internal.h"  // dj_desc's core lexicon
#include "../../../../inc/djinterp/c/desc/desc_book.h"  // the Sheet
#include "../../../../inc/djinterp/c/desc/desc_elicit.h"  // the form
#include "../../../../inc/djinterp/c/desc/desc_en.h"  // English
#include "../../../../inc/djinterp/c/desc/desc_lexicon.h"  // categories
#include "../../../../inc/djinterp/c/desc/desc_options.h"  // desc's frame
#include "../../../../inc/djinterp/c/dversion.h"  // D_VERSION_STRING
#include "../../../../inc/djinterp/c/filesys/file_dir.h"  // a tree's folder
#include "../../../../inc/djinterp/c/util/sink_common.h"  // d_sink_emit
#include "../../../../inc/djinterp/modules/parse/c/cli/arg_parser/arg_command.h"  // commands
#include "../../../../inc/djinterp/modules/parse/c/cli/arg_parser/arg_option.h"  // options
#include "../../../../inc/djinterp/tools/cli/c/cli_io.h"  // files
#include "../../../../inc/djinterp/tools/cli/c/cli_program.h"  // reports


/*
TABLE OF CONTENTS
=================
1.  WRITING AND READING
2.  THE TREE
3.  ASKING
4.  THE BATCH RUN
5.  THE COMMAND
6.  THE RECORD
*/


//==============================================================================
// 1.  WRITING AND READING
//==============================================================================

// D_INTERNAL_DESC_DJIN_ANSWER
//   constant: the most bytes of an answer, its end included.
#define D_INTERNAL_DESC_DJIN_ANSWER 1024u

// D_INTERNAL_DESC_DJIN_WHY
//   constant: the room for why a form was not made, or an answer not taken.
#define D_INTERNAL_DESC_DJIN_WHY    256u

#if D_CFG_DESC_ENGLISH

/**
 * @brief Writes a text to the call's standard output.
 *
 * @param[in] _call  the call.
 * @param[in] _text  the text, ended.
 * @return 1 if the output took it all, else 0.
 */
static
int
d_internal_desc_djin_put(
    const struct dj_djin_call* _call,
    const char*                _text
)
{
    return (d_sink_emit(_call->out,
                        _text,
                        strlen(_text)) == 1) ? 1 : 0;
}

#endif  // D_CFG_DESC_ENGLISH

/**
 * @brief Copies an operand's or an option's one value, ended.
 *
 * @param[in]  _command   the parse's command.
 * @param[in]  _name      the operand's or option's name.
 * @param[out] _out       where to copy it.
 * @param[in]  _capacity  _out's size in bytes.
 * @return 1 for one value that fits; 0 for none, or one too long.
 */
static
int
d_internal_desc_djin_value(
    struct dj_arg_command* _command,
    const char*            _name,
    char*                  _out,
    size_t                 _capacity
)
{
    size_t                           count = 0u;
    const struct dj_pack_text* const value =
        d_arg_option_values(d_arg_command_option(_command,
                                                 _name),
                            &count);

    // one value, with room for its end
    if ( (count != 1u) ||
         (value == NULL) ||
         (value->length >= _capacity) )
    {
        return 0;
    }

    memcpy(_out,
           value->data,
           value->length);
    _out[value->length] = '\0';

    return 1;
}

/**
 * @brief Names a category by its word, as `--category` gives it.
 *
 * @param[in] _word  verb, noun, adjective or adverb; adj and adv too.
 * @return the category, D_DESC_CATEGORY_VERB and the rest; 0 for none.
 */
static
unsigned
d_internal_desc_djin_category(
    const char* _word
)
{
    // each word and its category
    static const struct
    {
        const char* word;
        unsigned    category;
    } dj_internal_desc_djin_categories[] =
    {
        { "verb",      D_DESC_CATEGORY_VERB },
        { "noun",      D_DESC_CATEGORY_NOUN },
        { "adjective", D_DESC_CATEGORY_ADJ  },
        { "adj",       D_DESC_CATEGORY_ADJ  },
        { "adverb",    D_DESC_CATEGORY_ADV  },
        { "adv",       D_DESC_CATEGORY_ADV  }
    };

    // each category's word, for the one given
    for (size_t i = 0u;
         i < sizeof(dj_internal_desc_djin_categories) /
             sizeof(dj_internal_desc_djin_categories[0]);
         ++i)
    {
        if (strcmp(_word,
                   dj_internal_desc_djin_categories[i].word) == 0)
        {
            return dj_internal_desc_djin_categories[i].category;
        }
    }

    return 0u;
}

#if D_CFG_DESC_ENGLISH

/**
 * @brief Reads an answer, a line of standard input, its line's end dropped.
 *
 * @param[out] _out       where to put it.
 * @param[in]  _capacity  _out's size in bytes.
 * @return 1 for a line; 0 for a blank line or the input's end; -1 for a line
 *         longer than _out, read to its end and dropped.
 */
static
int
d_internal_desc_djin_answer(
    char*  _out,
    size_t _capacity
)
{
    size_t length = 0u;

    // the input's end
    if (fgets(_out,
              (int)_capacity,
              stdin) == NULL)
    {
        return 0;
    }

    length = strlen(_out);

    // a line longer than the room: the rest of it read and dropped
    if ( (length == _capacity - 1u) &&
         (_out[length - 1u] != '\n') )
    {
        int c = getc(stdin);

        // the rest of the line, passed over
        while ( (c != EOF) &&
                (c != '\n') )
        {
            c = getc(stdin);
        }

        return -1;
    }

    // its end, \n or \r\n, dropped
    while ( (length > 0u) &&
            ( (_out[length - 1u] == '\n') ||
              (_out[length - 1u] == '\r') ) )
    {
        _out[--length] = '\0';
    }

    return (length > 0u) ? 1 : 0;
}

/**
 * @brief Copies a string.
 *
 * @param[in] _text  the string.
 * @return the copy, malloc'd; NULL for no memory.
 */
static
char*
d_internal_desc_djin_copy(
    const char* _text
)
{
    const size_t size = strlen(_text) + 1u;
    char* const  copy = (char*)malloc(size);

    // the copy, ended with a zero
    if (copy != NULL)
    {
        memcpy(copy,
               _text,
               size);
    }

    return copy;
}

#endif  // D_CFG_DESC_ENGLISH


//==============================================================================
// 2.  THE TREE
//==============================================================================

// D_INTERNAL_DESC_DJIN_PATH
//   constant: the most bytes of a path into a tree, its end included.
#define D_INTERNAL_DESC_DJIN_PATH   4096u

// D_INTERNAL_DESC_DJIN_FILES
//   constant: the most .lex files of a language a session reads of a tree.
#define D_INTERNAL_DESC_DJIN_FILES  64u

// D_INTERNAL_DESC_DJIN_PART
//   constant: the part of a tree's core.lex a word the form settles goes in,
// by its heading: the common core, the words most sentences need.
#define D_INTERNAL_DESC_DJIN_PART   "the common core"

// dj_internal_desc_djin_tree
//   struct: what a session reads of a tree (DS51 B): the tree's folder; its
// core.lex, used over the built-in core; and the words of its other .lex
// files that no core has, used above that.
struct dj_internal_desc_djin_tree
{
    char                    dir[D_INTERNAL_DESC_DJIN_PATH];
    struct dj_desc_lexicon* core;
    struct dj_desc_lexicon* domains;
};

#if D_CFG_DESC_ENGLISH

/**
 * @brief A path into a tree: its folder, then res, desc, a language's tag and
 *        a name, joined by the platform's separator.
 *
 * @param[out] _out       where to write it.
 * @param[in]  _capacity  _out's size in bytes.
 * @param[in]  _dir       the tree's folder.
 * @param[in]  _tag       the language's tag.
 * @param[in]  _name      a name in the language's folder; `NULL` for the
 *                        folder.
 * @return 0; -1 for a path longer than _out.
 */
static
int
d_internal_desc_djin_path(
    char*       _out,
    size_t      _capacity,
    const char* _dir,
    const char* _tag,
    const char* _name
)
{
    const char* const parts[4] = { "res", "desc", _tag, _name };
    const size_t      length   = strlen(_dir);
    int               held     = (length < _capacity) ? 0 : -1;

    if (held == 0)
    {
        memcpy(_out,
               _dir,
               length + 1u);
    }

    // each part, after a separator
    for (size_t i = 0u;
         (held == 0) &&
         (i < 4u) &&
         (parts[i] != NULL);
         ++i)
    {
        held = (d_dir_entry_path(_out,
                                 _capacity,
                                 _out,
                                 parts[i]) != NULL) ? 0 : -1;
    }

    return held;
}

/**
 * @brief Reads a .lex file into a lexicon, its frames held to
 *        desc.frame_phrases (DS67 A).
 *
 * @param[in,out] _lexicon  the lexicon, empty.
 * @param[in]     _path     the file.
 * @param[out]    _why      why not.
 * @param[in]     _cap      _why's size.
 * @return 0; -1 for a file not read, a line refused, or no memory, said in
 *         _why.
 */
static
int
d_internal_desc_djin_load(
    struct dj_desc_lexicon* _lexicon,
    const char*             _path,
    char*                   _why,
    size_t                  _cap
)
{
    char   bad[D_INTERNAL_DESC_DJIN_WHY] = { 0 };
    char*  text                          = NULL;
    size_t size                          = 0u;
    int    error                         = 0;
    int    line                          = 0;

    // the run's limit set before any line is read; an empty lexicon takes
    // any limit desc.frame_phrases lets
    (void)d_desc_lexicon_set_frame_phrases(_lexicon,
                                           d_desc_option_frame_phrases());
    error = d_cli_read_file(_path,
                            &text,
                            &size);
    line  = (error == 0) ? d_desc_lexicon_load(_lexicon,
                                               text,
                                               size,
                                               bad,
                                               sizeof(bad))
                         : 0;

    d_cli_free(text);

    // the file, and each of its lines
    if (error != 0)
    {
        (void)snprintf(_why,
                       _cap,
                       "%s: %s",
                       _path,
                       strerror(error));
    }
    else if (line != 0)
    {
        (void)snprintf(_why,
                       _cap,
                       "%s, line %d: %s",
                       _path,
                       line,
                       ( (line > 0) &&
                         (bad[0] != '\0') ) ? bad : "no memory");
    }

    return ( (error == 0) &&
             (line == 0) ) ? 0 : -1;
}

/**
 * @brief Orders two names, byte by byte, for qsort.
 *
 * @param[in] _a  a name's place.
 * @param[in] _b  another's.
 * @return as strcmp.
 */
static
int
d_internal_desc_djin_by_name(
    const void* _a,
    const void* _b
)
{
    return strcmp(*(const char* const*)_a,
                  *(const char* const*)_b);
}

/**
 * @brief The names of a language's .lex files in a tree, but core.lex, in
 *        order by name, as packs compose (DS17 A).
 *
 * @param[in]  _folder    the language's folder.
 * @param[out] _names     the names, each malloc'd.
 * @param[in]  _capacity  how many _names holds.
 * @return how many; -1 for a folder not read, more files than _names holds,
 *         or no memory, the names read so far freed.
 */
static
long
d_internal_desc_djin_files(
    const char* _folder,
    char**      _names,
    size_t      _capacity
)
{
    struct dj_dir_t* const dir   = d_dir_open(_folder);
    size_t                 count = 0u;
    int                    held  = (dir != NULL) ? 0 : -1;
    const char*            name  = NULL;
    uint8_t                type  = 0u;

    errno = 0;

    // each .lex file but core.lex
    while ( (held == 0) &&
            ( (name = d_dir_read_name(dir,
                                      &type)) != NULL) )
    {
        const size_t length = strlen(name);

        if ( (type != DT_DIR) &&
             (length > 4u) &&
             (strcmp(name + length - 4u,
                     ".lex") == 0) &&
             (strcmp(name,
                     "core.lex") != 0) )
        {
            // past the room, or no memory: refused
            if (count == _capacity)
            {
                held = -1;
            }
            else
            {
                _names[count] = d_internal_desc_djin_copy(name);
                held          = (_names[count] != NULL) ? 0 : -1;
                count        += (held == 0) ? 1u : 0u;
            }
        }

        errno = 0;
    }

    held = ( (held == 0) &&
             (errno == 0) ) ? 0 : -1;

    // the folder, closed where it was opened
    if (dir != NULL)
    {
        (void)d_dir_close(dir);
    }

    // what was read, freed on a failure
    while ( (held != 0) &&
            (count > 0u) )
    {
        free(_names[--count]);
    }

    // the names in order
    if (held == 0)
    {
        qsort((void*)_names,
              count,
              sizeof(*_names),
              d_internal_desc_djin_by_name);
    }

    return (held == 0) ? (long)count : -1;
}

/**
 * @brief Adds to a lexicon each entry of another that no core has: neither
 *        the tree's core.lex nor the built-in core (DS19 A: a domain's word
 *        reads as the core's), and that no file before it gave.
 *
 * @param[in,out] _into     the lexicon added to.
 * @param[in]     _from     a domain's lexicon.
 * @param[in]     _session  the session, its built-in core.
 * @param[in]     _tree     the tree, its core.lex's lexicon.
 * @return 0; -1 for no memory.
 */
static
int
d_internal_desc_djin_new_words(
    struct dj_desc_lexicon*                  _into,
    const struct dj_desc_lexicon*            _from,
    const struct dj_desc*                    _session,
    const struct dj_internal_desc_djin_tree* _tree
)
{
    const size_t count = d_desc_lexicon_count(_from);
    int          held  = 0;

    // each word of the lexicon read
    for (size_t i = 0u;
         (held == 0) &&
         (i < count);
         ++i)
    {
        const struct dj_desc_entry* const entry = d_desc_lexicon_entry(_from,
                                                                       i);

        if ( (entry != NULL) &&
             (d_desc_lexicon_find(_tree->core,
                                  entry->lemma,
                                  entry->category) == NULL) &&
             (d_desc_lexicon_find(_session->core,
                                  entry->lemma,
                                  entry->category) == NULL) )
        {
            held = (d_desc_lexicon_add(_into,
                                       entry,
                                       D_DESC_POLICY_KEEP) < 0) ? -1 : 0;
        }
    }

    return held;
}

/**
 * @brief Reads the words of a tree's other .lex files that no core has into
 *        one lexicon, file by file in order by name.
 *
 * @param[in]     _session  the session.
 * @param[in,out] _tree     the tree; its domains' lexicon made.
 * @param[out]    _why      why not.
 * @param[in]     _cap      _why's size.
 * @return 0; -1 for a folder or a file not read, a line refused, or no
 *         memory, said in _why.
 */
static
int
d_internal_desc_djin_domains(
    const struct dj_desc*              _session,
    struct dj_internal_desc_djin_tree* _tree,
    char*                              _why,
    size_t                             _cap
)
{
    char   folder[D_INTERNAL_DESC_DJIN_PATH] = { 0 };
    char   path[D_INTERNAL_DESC_DJIN_PATH]   = { 0 };
    char*  names[D_INTERNAL_DESC_DJIN_FILES] = { NULL };
    long   count                             = 0;
    int    held                              = 0;

    _tree->domains = d_desc_lexicon_new(_session->language,
                                        "tree's domains");
    held           = ( (_tree->domains != NULL) &&
                       (d_desc_lexicon_set_frame_phrases(
                            _tree->domains,
                            d_desc_option_frame_phrases()) == 0) &&
                       (d_internal_desc_djin_path(folder,
                                                  sizeof(folder),
                                                  _tree->dir,
                                                  _session->language->tag,
                                                  NULL) == 0) ) ? 0 : -1;
    count          = (held == 0)
        ? d_internal_desc_djin_files(folder,
                                     names,
                                     D_INTERNAL_DESC_DJIN_FILES)
        : -1;

    // a lexicon that does not load
    if (count < 0)
    {
        (void)snprintf(_why,
                       _cap,
                       "%s: its .lex files could not be listed",
                       folder);
    }

    // each file's new words
    for (long i = 0; i < count; ++i)
    {
        struct dj_desc_lexicon* const file =
            (held == 0) ? d_desc_lexicon_new(_session->language,
                                             names[i])
                        : NULL;

        held = ( (file != NULL) &&
                 (d_internal_desc_djin_path(path,
                                            sizeof(path),
                                            _tree->dir,
                                            _session->language->tag,
                                            names[i]) == 0) &&
                 (d_internal_desc_djin_load(file,
                                            path,
                                            _why,
                                            _cap) == 0) &&
                 (d_internal_desc_djin_new_words(_tree->domains,
                                                 file,
                                                 _session,
                                                 _tree) == 0) ) ? 0 : -1;
        d_desc_lexicon_free(file);
        free(names[i]);
    }

    return ( (count >= 0) &&
             (held == 0) ) ? 0 : -1;
}

/**
 * @brief Frees what a session read of a tree; the session freed first.
 *
 * @param[in,out] _tree  the tree.
 */
static
void
d_internal_desc_djin_tree_free(
    struct dj_internal_desc_djin_tree* _tree
)
{
    d_desc_lexicon_free(_tree->core);
    d_desc_lexicon_free(_tree->domains);
    _tree->core    = NULL;
    _tree->domains = NULL;

    return;
}

/**
 * @brief A session on English that reads a tree's lexicons over the built-in
 *        ones, where a tree is named (DS51 B): its core.lex used over the
 *        built-in core, then the words of its other .lex files that no core
 *        has, used above it.
 *
 * @param[in,out] _tree  the tree: its folder, "" for none; its lexicons made.
 * @param[out]    _why   why not.
 * @param[in]     _cap   _why's size.
 * @return the session; NULL for no memory, or a tree's file not read or a
 *         line of it refused, said in _why, the tree's lexicons freed.
 */
static
struct dj_desc*
d_internal_desc_djin_session(
    struct dj_internal_desc_djin_tree* _tree,
    char*                              _why,
    size_t                             _cap
)
{
    char            path[D_INTERNAL_DESC_DJIN_PATH] = { 0 };
    struct dj_desc* session                         = d_desc_new(&dj_desc_en);
    int             held                            = (session != NULL) ? 0
                                                                        : -1;

    (void)snprintf(_why,
                   _cap,
                   (session == NULL) ? "no session on English"
                                     : "no memory, or too many lexicons");

    // the tree's core.lex, then its domains' new words
    if ( (held == 0) &&
         (_tree->dir[0] != '\0') )
    {
        _tree->core = d_desc_lexicon_new(session->language,
                                         "tree");
        held        = ( (_tree->core != NULL) &&
                        (d_internal_desc_djin_path(path,
                                                   sizeof(path),
                                                   _tree->dir,
                                                   session->language->tag,
                                                   "core.lex") == 0) &&
                        (d_internal_desc_djin_load(_tree->core,
                                                   path,
                                                   _why,
                                                   _cap) == 0) &&
                        (d_desc_use(session,
                                    _tree->core) == D_DESC_OK) &&
                        (d_internal_desc_djin_domains(session,
                                                      _tree,
                                                      _why,
                                                      _cap) == 0) &&
                        (d_desc_use(session,
                                    _tree->domains) == D_DESC_OK) ) ? 0
                                                                    : -1;
    }

    if (held != 0)
    {
        d_desc_free(session);
        d_internal_desc_djin_tree_free(_tree);
        session = NULL;
    }

    return session;
}

#endif  // D_CFG_DESC_ENGLISH


//==============================================================================
// 3.  ASKING
//==============================================================================

#if D_CFG_DESC_ENGLISH

/**
 * @brief Writes a question: its name and prompt, its choices numbered and
 *        named, and what it takes.
 *
 * @param[in] _call      the call.
 * @param[in] _question  the question.
 * @return 1 if the output took it all, else 0.
 */
static
int
d_internal_desc_djin_ask(
    const struct dj_djin_call*            _call,
    const struct dj_desc_elicit_question* _question
)
{
    char line[D_DESC_ELICIT_NAME + D_DESC_ELICIT_TEXT + 16u] = { 0 };
    int  held = 1;

    (void)snprintf(line,
                   sizeof(line),
                   "\n[%s] %s\n",
                   _question->name,
                   _question->prompt);
    held = d_internal_desc_djin_put(_call,
                                    line);

    // each choice, its number and its name
    for (size_t i = 0u;
         ( (held) &&
           (i < _question->count) );
         ++i)
    {
        (void)snprintf(line,
                       sizeof(line),
                       "  %2u. %s  (%s)\n",
                       (unsigned)(i + 1u),
                       _question->choices[i],
                       _question->choice_names[i]);
        held = d_internal_desc_djin_put(_call,
                                        line);
    }

    // what it takes
    return ( (held) &&
             (d_internal_desc_djin_put(
                  _call,
                  (_question->kind == D_DESC_ELICIT_JUDGE)
                      ? "yes or no:\n"
                  : (_question->kind == D_DESC_ELICIT_PICK)
                      ? "the numbers or names of those that hold, with "
                        "spaces, or none:\n"
                  : (_question->kind == D_DESC_ELICIT_ONE)
                      ? "one number or name:\n"
                      : "the words:\n")) ) ? 1 : 0;
}

/**
 * @brief Writes one of what the form settled: its heading, then its text, which
 *        is measured first.
 *
 * @param[in] _call     the call.
 * @param[in] _form     the form.
 * @param[in] _heading  the heading's line.
 * @param[in] _what     d_desc_elicit_line, _corpus or _row.
 * @return 1 if written; 0 for an output that refused it; -1 for no memory.
 */
static
int
d_internal_desc_djin_settled(
    const struct dj_djin_call*   _call,
    const struct dj_desc_elicit* _form,
    const char*                  _heading,
    size_t                     (*_what)(const struct dj_desc_elicit*,
                                        char*,
                                        size_t)
)
{
    char         probe[1] = { 0 };
    const size_t length   = _what(_form,
                                  probe,
                                  sizeof(probe));
    char* const  text     = (char*)malloc(length + 2u);
    int          held     = 0;

    // no memory
    if (text == NULL)
    {
        return -1;
    }

    (void)_what(_form,
                text,
                length + 1u);

    // a line's end after the text, where it has none
    if ( (length == 0u) ||
         (text[length - 1u] != '\n') )
    {
        text[length]      = '\n';
        text[length + 1u] = '\0';
    }

    held = ( (d_internal_desc_djin_put(_call,
                                       _heading)) &&
             (d_internal_desc_djin_put(_call,
                                       text)) ) ? 1 : 0;
    free(text);

    return held;
}

/**
 * @brief Asks the form's questions until it has none left, then writes the
 *        word's lexicon line, its corpus lines and its review row.
 *
 * @param[in]     _call  the call.
 * @param[in,out] _form  the form.
 * @return D_CLI_EXIT_OK once written; D_CLI_EXIT_NO where the input ended
 *         first, said; D_CLI_EXIT_TROUBLE for an output that refused a
 *         write, no memory, or a form that could not go on, said.
 */
static
int
d_internal_desc_djin_ask_all(
    const struct dj_djin_call* _call,
    struct dj_desc_elicit*     _form
)
{
    struct dj_desc_elicit_question question = { 0 };
    char answer[D_INTERNAL_DESC_DJIN_ANSWER] = { 0 };
    char why[D_INTERNAL_DESC_DJIN_WHY]       = { 0 };
    int  next = d_desc_elicit_next(_form,
                                   &question);

    // each question, until the form has none
    while (next == 1)
    {
        int read = 0;

        // a question that cannot be asked
        if (d_internal_desc_djin_ask(_call,
                                     &question) == 0)
        {
            return D_CLI_EXIT_TROUBLE;
        }

        read = d_internal_desc_djin_answer(answer,
                                           sizeof(answer));

        // the input ended, or a blank line: the word left unsettled
        if (read == 0)
        {
            d_cli_report(_call->program,
                         D_CLI_SEVERITY_ERROR,
                         "desc form: the answers ended before the word was "
                         "settled");

            return D_CLI_EXIT_NO;
        }

        // an answer not taken: why, and the question again
        if ( (read < 0) ||
             (d_desc_elicit_answer(_form,
                                   answer,
                                   why,
                                   sizeof(why)) != 0) )
        {
            char line[D_INTERNAL_DESC_DJIN_WHY + 16u] = { 0 };

            (void)snprintf(line,
                           sizeof(line),
                           "not taken: %s\n",
                           (read < 0) ? "the answer is too long" : why);

            // a line that cannot be written
            if (d_internal_desc_djin_put(_call,
                                         line) == 0)
            {
                return D_CLI_EXIT_TROUBLE;
            }
        }

        next = d_desc_elicit_next(_form,
                                  &question);
    }

    // a form that could not go on
    if (next < 0)
    {
        d_cli_report(_call->program,
                     D_CLI_SEVERITY_ERROR,
                     "desc form: the form could not check the word");

        return D_CLI_EXIT_TROUBLE;
    }

    return ( (d_internal_desc_djin_settled(_call,
                                           _form,
                                           "\n# lexicon\n",
                                           d_desc_elicit_line) == 1) &&
             (d_internal_desc_djin_settled(_call,
                                           _form,
                                           "# corpus\n",
                                           d_desc_elicit_corpus) == 1) &&
             (d_internal_desc_djin_settled(_call,
                                           _form,
                                           "# review\n",
                                           d_desc_elicit_row) == 1) )
        ? D_CLI_EXIT_OK
        : D_CLI_EXIT_TROUBLE;
}

#endif  // D_CFG_DESC_ENGLISH


//==============================================================================
// 4.  THE BATCH RUN
//==============================================================================

#if D_CFG_DESC_ENGLISH

// D_INTERNAL_DESC_DJIN_NAMES
//   constant: the most questions the form can ask of a verb, columns of the
// Verbs tab.
#define D_INTERNAL_DESC_DJIN_NAMES  160u

// D_INTERNAL_DESC_DJIN_TALLY
//   constant: the most phrases the run tallies verbs' refusals of.
#define D_INTERNAL_DESC_DJIN_TALLY  64u

// D_INTERNAL_DESC_DJIN_NONE
//   constant: no column or row.
#define D_INTERNAL_DESC_DJIN_NONE   ((size_t)-1)

// dj_internal_desc_djin_batch
//   struct: a batch run over the review Sheet (DS34 A, DS42 B): the session
// and the workbook; the Words tab and its Word and Category columns; the
// Verbs tab and its Word, Next and Line columns; what the rows came to; and
// the tally of the phrases settled verbs refuse (DS37 A).
struct dj_internal_desc_djin_batch
{
    struct dj_desc*      session;
    struct dj_desc_book* book;
    struct dj_desc_tab*  words;
    size_t               word;
    size_t               category;
    struct dj_desc_tab*  verbs;
    size_t               verb;
    size_t               next;
    size_t               line;
    size_t               rows;
    size_t               settled;
    size_t               waiting;
    char                 tally_names[D_INTERNAL_DESC_DJIN_TALLY][24];
    size_t               tally_counts[D_INTERNAL_DESC_DJIN_TALLY];
    size_t               tally_count;
};

/**
 * @brief A column of a tab by its heading in row 0, made at the tab's end
 *        where it has none.
 *
 * @param[in,out] _tab      the tab.
 * @param[in]     _heading  the heading.
 * @return the column; D_INTERNAL_DESC_DJIN_NONE for no memory.
 */
static
size_t
d_internal_desc_djin_heading(
    struct dj_desc_tab* _tab,
    const char*         _heading
)
{
    size_t column = d_desc_tab_column(_tab,
                                      _heading);

    // no such heading: a new column
    if (column == D_INTERNAL_DESC_DJIN_NONE)
    {
        column = d_desc_tab_columns(_tab);

        // a heading that cannot be set
        if (d_desc_tab_set(_tab,
                           0u,
                           column,
                           _heading) != 0)
        {
            return D_INTERNAL_DESC_DJIN_NONE;
        }
    }

    return column;
}

/**
 * @brief The row of a tab whose cell in a column is a text, past row 0.
 *
 * @param[in] _tab     the tab.
 * @param[in] _column  the column.
 * @param[in] _text    the text.
 * @param[in] _also    a second column that must hold _also_text, or
 *                     D_INTERNAL_DESC_DJIN_NONE.
 * @param[in] _also_text  its text.
 * @return the row; D_INTERNAL_DESC_DJIN_NONE for none.
 */
static
size_t
d_internal_desc_djin_find(
    const struct dj_desc_tab* _tab,
    size_t                    _column,
    const char*               _text,
    size_t                    _also,
    const char*               _also_text
)
{
    // each row after the headings, for the one with the text
    for (size_t r = 1u; r < d_desc_tab_rows(_tab); ++r)
    {
        if ( (strcmp(d_desc_tab_cell(_tab,
                                     r,
                                     _column),
                     _text) == 0) &&
             ( (_also == D_INTERNAL_DESC_DJIN_NONE) ||
               (strcmp(d_desc_tab_cell(_tab,
                                       r,
                                       _also),
                       _also_text) == 0) ) )
        {
            return r;
        }
    }

    return D_INTERNAL_DESC_DJIN_NONE;
}

/**
 * @brief The Verbs tab's columns: Word, one a question the form can ask of a
 *        verb, as a form on the first verb lists them (d_desc_elicit_names),
 *        then Next and Line; each made where the tab has none.
 *
 * @param[in,out] _batch  the run; its Verbs columns set.
 * @param[in]     _first  a verb to make the form on.
 * @return 0; -1 for a form that could not be made, or no memory.
 */
static
int
d_internal_desc_djin_columns(
    struct dj_internal_desc_djin_batch* _batch,
    const char*                         _first
)
{
    char (*names)[D_DESC_ELICIT_NAME] = (char (*)[D_DESC_ELICIT_NAME])
        calloc(D_INTERNAL_DESC_DJIN_NAMES,
               D_DESC_ELICIT_NAME);
    struct dj_desc_elicit* const form = d_desc_elicit_new(_batch->session,
                                                          dj_desc_en_elicit,
                                                          D_DESC_CATEGORY_VERB,
                                                          _first,
                                                          NULL,
                                                          0u);
    const size_t count = (form != NULL)
        ? d_desc_elicit_names(form,
                              names,
                              (names != NULL) ? D_INTERNAL_DESC_DJIN_NAMES : 0u)
        : 0u;
    int held = ( (names != NULL) &&
                 (form != NULL) &&
                 (count <= D_INTERNAL_DESC_DJIN_NAMES) ) ? 0 : -1;

    _batch->verb = (held == 0)
        ? d_internal_desc_djin_heading(_batch->verbs,
                                       "Word")
        : D_INTERNAL_DESC_DJIN_NONE;

    for (size_t i = 0u;
         ( (held == 0) &&
           (i < count) );
         ++i)
    {
        held = (d_internal_desc_djin_heading(_batch->verbs,
                                             names[i]) ==
                D_INTERNAL_DESC_DJIN_NONE) ? -1 : 0;
    }

    _batch->next = (held == 0)
        ? d_internal_desc_djin_heading(_batch->verbs,
                                       "Next")
        : D_INTERNAL_DESC_DJIN_NONE;
    _batch->line = (held == 0)
        ? d_internal_desc_djin_heading(_batch->verbs,
                                       "Line")
        : D_INTERNAL_DESC_DJIN_NONE;
    d_desc_elicit_free(form);
    free(names);

    return ( (held == 0) &&
             (_batch->verb != D_INTERNAL_DESC_DJIN_NONE) &&
             (_batch->next != D_INTERNAL_DESC_DJIN_NONE) &&
             (_batch->line != D_INTERNAL_DESC_DJIN_NONE) ) ? 0 : -1;
}

/**
 * @brief Sets the run up: the Words tab and its columns; the Verbs tab, made
 *        where the Sheet has none (DS42 B); its columns; and a row for each
 *        verb of the Words tab it has no row for, in the Words tab's order.
 *
 * @param[in,out] _batch  the run, its session and workbook open.
 * @param[out]    _why    why not.
 * @param[in]     _cap    _why's size.
 * @return 0; -1 for no Words tab or its columns, no verb, or a tab or form
 *         that could not be made.
 */
static
int
d_internal_desc_djin_setup(
    struct dj_internal_desc_djin_batch* _batch,
    char*                               _why,
    size_t                              _cap
)
{
    size_t first = D_INTERNAL_DESC_DJIN_NONE;

    _batch->words    = d_desc_book_tab(_batch->book,
                                       "Words",
                                       _why,
                                       _cap);
    _batch->word     = d_desc_tab_column(_batch->words,
                                         "Word");
    _batch->category = d_desc_tab_column(_batch->words,
                                         "Category");
    first            = ( (_batch->word != D_INTERNAL_DESC_DJIN_NONE) &&
                         (_batch->category != D_INTERNAL_DESC_DJIN_NONE) )
        ? d_internal_desc_djin_find(_batch->words,
                                    _batch->category,
                                    "verb",
                                    D_INTERNAL_DESC_DJIN_NONE,
                                    NULL)
        : D_INTERNAL_DESC_DJIN_NONE;

    if (first == D_INTERNAL_DESC_DJIN_NONE)
    {
        (void)snprintf(_why,
                       _cap,
                       "the Sheet has no Words tab with Word "
                       "and Category columns and a verb");

        return -1;
    }

    _batch->verbs = d_desc_book_add_tab(_batch->book,
                                        "Verbs",
                                        _why,
                                        _cap);

    if ( (_batch->verbs == NULL) ||
         (d_internal_desc_djin_columns(_batch,
                                       d_desc_tab_cell(_batch->words,
                                                       first,
                                                       _batch->word)) != 0) )
    {
        (void)snprintf(_why,
                       _cap,
                       "the Verbs tab could not be set up");

        return -1;
    }

    // a row for each verb the Verbs tab has none for
    for (size_t r = 1u; r < d_desc_tab_rows(_batch->words); ++r)
    {
        const char* const word = d_desc_tab_cell(_batch->words,
                                                 r,
                                                 _batch->word);

        if ( (strcmp(d_desc_tab_cell(_batch->words,
                                     r,
                                     _batch->category),
                     "verb") == 0) &&
             (word[0] != '\0') &&
             (d_internal_desc_djin_find(_batch->verbs,
                                        _batch->verb,
                                        word,
                                        D_INTERNAL_DESC_DJIN_NONE,
                                        NULL) ==
              D_INTERNAL_DESC_DJIN_NONE) &&
             (d_desc_tab_set(_batch->verbs,
                             (d_desc_tab_rows(_batch->verbs) > 0u)
                                 ? d_desc_tab_rows(_batch->verbs)
                                 : 1u,
                             _batch->verb,
                             word) != 0) )
        {
            return -1;
        }
    }

    return 0;
}

/**
 * @brief Writes a question for the Next column: why it is there, its name and
 *        prompt, and its choices numbered and named, a line each.
 *
 * @param[in] _why       why it is asked: "", or why the last answer was not
 *                       taken.
 * @param[in] _question  the question.
 * @return the text, malloc'd; NULL for no memory.
 */
static
char*
d_internal_desc_djin_next_text(
    const char*                           _why,
    const struct dj_desc_elicit_question* _question
)
{
    const size_t room = strlen(_why) + D_DESC_ELICIT_NAME +
                        D_DESC_ELICIT_TEXT + 64u + _question->count *
                        (D_DESC_ELICIT_NAME + D_DESC_ELICIT_TEXT + 16u);
    char* const  text = (char*)malloc(room);
    size_t       used = 0u;

    // no memory for the text
    if (text == NULL)
    {
        return NULL;
    }

    used = (size_t)snprintf(text,
                            room,
                            "%s%s%s: %s",
                            _why,
                            (_why[0] != '\0') ? "\n" : "",
                            _question->name,
                            _question->prompt);

    // each choice, while there is room
    for (size_t i = 0u;
         ( (i < _question->count) &&
           (used < room) );
         ++i)
    {
        used += (size_t)snprintf(text + used,
                                 room - used,
                                 "\n%u. %s (%s)",
                                 (unsigned)(i + 1u),
                                 _question->choices[i],
                                 _question->choice_names[i]);
    }

    return text;
}

/**
 * @brief Tallies the phrases a settled line refuses: each word of its
 *        refuses= field counted, a field of several words quoted and one of
 *        a single word not (DS72 A).
 *
 * @param[in,out] _batch  the run.
 * @param[in]     _line   the lexicon line.
 */
static
void
d_internal_desc_djin_tally(
    struct dj_internal_desc_djin_batch* _batch,
    const char*                         _line
)
{
    const char* at     = strstr(_line,
                                " refuses=");
    int         quoted = 0;

    // past the field's name, and past its opening quote where it has one
    if (at != NULL)
    {
        at     += 9;
        quoted  = (*at == '"');
        at     += (quoted != 0) ? 1 : 0;
    }

    // each phrase, to the closing quote; an unquoted field's one phrase
    while ( (at != NULL) &&
            (*at != '"') &&
            (*at != '\0') )
    {
        size_t length = 0u;
        size_t t      = 0u;

        while ( (at[length] != ' ') &&
                (at[length] != '"') &&
                (at[length] != '\0') )
        {
            ++length;
        }

        while ( (t < _batch->tally_count) &&
                ( (strlen(_batch->tally_names[t]) != length) ||
                  (memcmp(_batch->tally_names[t],
                          at,
                          length) != 0) ) )
        {
            ++t;
        }

        if ( (t == _batch->tally_count) &&
             (t < D_INTERNAL_DESC_DJIN_TALLY) &&
             (length < sizeof(_batch->tally_names[0])) )
        {
            memcpy(_batch->tally_names[t],
                   at,
                   length);
            _batch->tally_names[t][length] = '\0';
            _batch->tally_counts[t]        = 0u;
            ++_batch->tally_count;
        }

        _batch->tally_counts[t] += (t < _batch->tally_count) ? 1u : 0u;
        at                       = (quoted != 0)
            ? at + length + ((at[length] == ' ') ? 1u : 0u)
            : NULL;
    }

    return;
}

/**
 * @brief A settled verb written back: its line in the Verbs tab, Next
 *        emptied, and its review row's line and findings in the Words tab's
 *        Form line and Form found columns, at the verb's row there.
 *
 * @param[in,out] _batch  the run.
 * @param[in]     _row    the Verbs row.
 * @param[in]     _form   the settled form.
 * @return 0; -1 for no memory.
 */
static
int
d_internal_desc_djin_settle(
    struct dj_internal_desc_djin_batch* _batch,
    size_t                              _row,
    const struct dj_desc_elicit*        _form
)
{
    char         probe[1] = { 0 };
    const size_t line_n   = d_desc_elicit_line(_form,
                                               probe,
                                               sizeof(probe));
    const size_t row_n    = d_desc_elicit_row(_form,
                                              probe,
                                              sizeof(probe));
    char* const  line     = (char*)malloc(line_n + 1u);
    char* const  review   = (char*)malloc(row_n + 1u);
    char*        found    = NULL;
    size_t       at       = D_INTERNAL_DESC_DJIN_NONE;
    int          held     = ( (line != NULL) &&
                              (review != NULL) ) ? 0 : -1;

    if (held == 0)
    {
        (void)d_desc_elicit_line(_form,
                                 line,
                                 line_n + 1u);
        (void)d_desc_elicit_row(_form,
                                review,
                                row_n + 1u);
        found = strstr(review,
                       "found\t");
        found = ( (found != NULL) &&
                  ( (found == review) ||
                    (found[-1] == '\n') ) ) ? found + 6
                                                                 : NULL;

        // the findings: their line, ended where it ends
        if ( (found != NULL) &&
             (strchr(found,
                     '\n') != NULL) )
        {
            *strchr(found,
                    '\n') = '\0';
        }

        at    = d_internal_desc_djin_find(_batch->words,
                                          _batch->word,
                                          d_desc_tab_cell(_batch->verbs,
                                                          _row,
                                                          _batch->verb),
                                          _batch->category,
                                          "verb");
        held  = ( (d_desc_tab_set(_batch->verbs,
                                  _row,
                                  _batch->line,
                                  line) == 0) &&
                  (d_desc_tab_set(_batch->verbs,
                                  _row,
                                  _batch->next,
                                  "") == 0) ) ? 0 : -1;
    }

    // the review row, where the Words tab has the verb
    if ( (held == 0) &&
         (at != D_INTERNAL_DESC_DJIN_NONE) )
    {
        held = ( (d_desc_tab_set(_batch->words,
                                 at,
                                 d_internal_desc_djin_heading(_batch->words,
                                                              "Form line"),
                                 line) == 0) &&
                 (d_desc_tab_set(_batch->words,
                                 at,
                                 d_internal_desc_djin_heading(_batch->words,
                                                              "Form found"),
                                 (found != NULL) ? found : "") == 0) ) ? 0 : -1;
    }

    if (held == 0)
    {
        d_internal_desc_djin_tally(_batch,
                                   line);
        ++_batch->settled;
    }

    free(line);
    free(review);

    return held;
}

/**
 * @brief Writes a verb's Next, its Line emptied: the run waits on it.
 *
 * @param[in,out] _batch  the run.
 * @param[in]     _row    the Verbs row.
 * @param[in]     _next   what to write, malloc'd and freed here; NULL for no
 *                        memory.
 * @return 0; -1 for no memory.
 */
static
int
d_internal_desc_djin_wait(
    struct dj_internal_desc_djin_batch* _batch,
    size_t                              _row,
    char*                               _next
)
{
    const int held = ( (_next != NULL) &&
                       (d_desc_tab_set(_batch->verbs,
                                       _row,
                                       _batch->next,
                                       _next) == 0) &&
                       (d_desc_tab_set(_batch->verbs,
                                       _row,
                                       _batch->line,
                                       "") == 0) ) ? 0 : -1;

    free(_next);
    ++_batch->waiting;

    return held;
}

/**
 * @brief Asks a verb's form from its row: each question's answer is the cell
 *        under its name, a column made where the tab has none; the row waits
 *        at a question with no answer, at an answer not taken, or at a
 *        question asked again (the check's answers and its own disagree).
 *
 * @param[in,out] _batch  the run.
 * @param[in]     _row    the Verbs row.
 * @param[in,out] _form   the verb's form.
 * @return 0; -1 for no memory.
 */
static
int
d_internal_desc_djin_drive(
    struct dj_internal_desc_djin_batch* _batch,
    size_t                              _row,
    struct dj_desc_elicit*              _form
)
{
    struct dj_desc_elicit_question question = { 0 };
    char   asked[D_INTERNAL_DESC_DJIN_NAMES][D_DESC_ELICIT_NAME] = { 0 };
    char   why[D_INTERNAL_DESC_DJIN_WHY + 32u] = { 0 };
    size_t count = 0u;
    int    next  = d_desc_elicit_next(_form,
                                      &question);

    while (next == 1)
    {
        const size_t column = d_internal_desc_djin_heading(_batch->verbs,
                                                           question.name);
        const char*  answer = d_desc_tab_cell(_batch->verbs,
                                              _row,
                                              column);
        int          again  = 0;

        // a question asked before in this row
        for (size_t i = 0u;
             ( (i < count) &&
               (again == 0) );
             ++i)
        {
            again = (strcmp(asked[i],
                            question.name) == 0) ? 1 : 0;
        }

        if ( (column == D_INTERNAL_DESC_DJIN_NONE) ||
             (answer[0] == '\0') ||
             (again != 0) ||
             (count == D_INTERNAL_DESC_DJIN_NAMES) )
        {
            return d_internal_desc_djin_wait(
                _batch,
                _row,
                d_internal_desc_djin_next_text(
                    (again != 0)
                        ? "asked again: the check's answers and this one "
                          "disagree"
                        : "",
                    &question));
        }

        (void)snprintf(asked[count++],
                       D_DESC_ELICIT_NAME,
                       "%s",
                       question.name);
        (void)snprintf(why,
                       sizeof(why),
                       "not taken: ");

        if (d_desc_elicit_answer(_form,
                                 answer,
                                 why + 11,
                                 sizeof(why) - 11u) != 0)
        {
            return d_internal_desc_djin_wait(_batch,
                                             _row,
                                             d_internal_desc_djin_next_text(
                                                 why,
                                                 &question));
        }

        next = d_desc_elicit_next(_form,
                                  &question);
    }

    return (next == 0)
        ? d_internal_desc_djin_settle(_batch,
                                      _row,
                                      _form)
        : d_internal_desc_djin_wait(
              _batch,
              _row,
              d_internal_desc_djin_copy("the form could not check the "
                                        "word"));
}

/**
 * @brief Asks each verb of the Verbs tab, from its row.
 *
 * @param[in,out] _batch  the run, set up.
 * @return 0; -1 for no memory.
 */
static
int
d_internal_desc_djin_rows(
    struct dj_internal_desc_djin_batch* _batch
)
{
    int held = 0;

    for (size_t r = 1u;
         ( (held == 0) &&
           (r < d_desc_tab_rows(_batch->verbs)) );
         ++r)
    {
        char                   why[D_INTERNAL_DESC_DJIN_WHY] = { 0 };
        char                   word[D_DESC_ELICIT_NAME]      = { 0 };
        struct dj_desc_elicit* form                          = NULL;

        (void)snprintf(word,
                       sizeof(word),
                       "%s",
                       d_desc_tab_cell(_batch->verbs,
                                       r,
                                       _batch->verb));

        // a row with no word
        if (word[0] == '\0')
        {
            continue;
        }

        ++_batch->rows;
        form = d_desc_elicit_new(_batch->session,
                                 dj_desc_en_elicit,
                                 D_DESC_CATEGORY_VERB,
                                 word,
                                 why,
                                 sizeof(why));
        held = (form != NULL)
            ? d_internal_desc_djin_drive(_batch,
                                         r,
                                         form)
            : d_internal_desc_djin_wait(_batch,
                                        r,
                                        d_internal_desc_djin_copy(why));
        d_desc_elicit_free(form);
    }

    return held;
}

/**
 * @brief Writes what a batch run came to: its rows, settled and waiting, and
 *        how many settled verbs refuse each phrase (DS37 A's tally).
 *
 * @param[in] _call   the call.
 * @param[in] _batch  the run.
 * @return 1 if the output took it all, else 0.
 */
static
int
d_internal_desc_djin_report(
    const struct dj_djin_call*                _call,
    const struct dj_internal_desc_djin_batch* _batch
)
{
    char line[128] = { 0 };
    int  held      = 1;

    (void)snprintf(line,
                   sizeof(line),
                   "verbs: %lu, %lu settled, %lu waiting "
                   "for answers (their Next)\n",
                   (unsigned long)_batch->rows,
                   (unsigned long)_batch->settled,
                   (unsigned long)_batch->waiting);
    held = d_internal_desc_djin_put(_call,
                                    line);
    held = ( (held != 0) &&
             (_batch->tally_count > 0u) )
        ? d_internal_desc_djin_put(_call,
                                   "refused, by the settled verbs:")
        : held;

    // each tally, a line
    for (size_t t = 0u;
         ( (held != 0) &&
           (t < _batch->tally_count) );
         ++t)
    {
        (void)snprintf(line,
                       sizeof(line),
                       " %s %lu",
                       _batch->tally_names[t],
                       (unsigned long)_batch->tally_counts[t]);
        held = d_internal_desc_djin_put(_call,
                                        line);
    }

    return ( (held != 0) &&
             (_batch->tally_count > 0u) ) ? d_internal_desc_djin_put(_call,
                                                                     "\n")
                                          : held;
}

/**
 * @brief The batch run over the review Sheet (DS34 A): the Sheet read, set up
 *        (the Verbs tab, its columns and rows), each verb asked from its row,
 *        and the Sheet written whole over itself.
 *
 * @param[in]     _call  the call.
 * @param[in]     _path  the Sheet's file.
 * @param[in,out] _tree  the tree the session reads, "" for none (DS51 B).
 * @return D_CLI_EXIT_OK when every verb is settled; D_CLI_EXIT_NO when some
 *         wait for answers; D_CLI_EXIT_TROUBLE for a Sheet that could not be
 *         read, set up or written, a tree not read, or no memory, said.
 */
static
int
d_internal_desc_djin_sheet(
    const struct dj_djin_call*         _call,
    const char*                        _path,
    struct dj_internal_desc_djin_tree* _tree
)
{
    struct dj_internal_desc_djin_batch batch = { 0 };
    char   why[D_INTERNAL_DESC_DJIN_WHY]     = { 0 };
    char*  bytes = NULL;
    size_t size  = 0u;
    void*  out   = NULL;
    int    error = d_cli_read_file(_path,
                                   &bytes,
                                   &size);
    int    held  = (error == 0) ? 0 : -1;

    (void)snprintf(why,
                   sizeof(why),
                   "%s",
                   (error != 0) ? strerror(error) : "");
    batch.book    = (held == 0) ? d_desc_book_open(bytes,
                                                   size,
                                                   why,
                                                   sizeof(why)) : NULL;
    batch.session = (batch.book != NULL)
        ? d_internal_desc_djin_session(_tree,
                                       why,
                                       sizeof(why))
        : NULL;
    d_cli_free(bytes);
    held = ( (batch.session != NULL) &&
             (d_internal_desc_djin_setup(&batch,
                                         why,
                                         sizeof(why)) == 0) &&
             (d_internal_desc_djin_rows(&batch) == 0) &&
             (d_desc_book_save(batch.book,
                               &out,
                               &size,
                               why,
                               sizeof(why)) == 0) ) ? 0 : -1;
    error = (held == 0) ? d_cli_write_file(_path,
                                           out,
                                           size) : 0;
    held  = (error != 0) ? -1 : held;

    if (held != 0)
    {
        d_cli_report(_call->program,
                     D_CLI_SEVERITY_ERROR,
                     "desc form: %s: %s",
                     _path,
                     (error != 0)
                         ? strerror(error)
                         : (why[0] != '\0') ? why : "no memory");
    }

    held = ( (held == 0) &&
             (d_internal_desc_djin_report(_call,
                                          &batch) == 0) ) ? -1 : held;
    free(out);
    d_desc_free(batch.session);
    d_internal_desc_djin_tree_free(_tree);
    d_desc_book_free(batch.book);

    return (held != 0) ? D_CLI_EXIT_TROUBLE
         : (batch.waiting > 0u) ? D_CLI_EXIT_NO
                                : D_CLI_EXIT_OK;
}

#endif  // D_CFG_DESC_ENGLISH


//==============================================================================
// 5.  THE COMMAND
//==============================================================================

// dj_internal_desc_djin_args
//   struct: what `form` was given: its word and the name of its category;
// the Sheet; the tree it reads, --tree's or else desc.tree's, and whether
// --tree named it, so that the settled line goes there; the domain whose
// .lex file takes the line; and whether the line replaces the word's own.
struct dj_internal_desc_djin_args
{
    char                              word[D_DESC_ELICIT_NAME];
    char                              named[D_DESC_ELICIT_NAME];
    char                              sheet[D_INTERNAL_DESC_DJIN_PATH];
    char                              domain[D_DESC_ELICIT_NAME];
    int                               has_word;
    int                               has_named;
    int                               has_sheet;
    int                               has_tree;
    int                               has_domain;
    int                               replace;
    struct dj_internal_desc_djin_tree tree;
};

/**
 * @brief `form`'s define: its word, an operand; its category and the Sheet;
 *        and where a settled word goes: the tree, the domain, and whether it
 *        replaces the word's line (DS51 B).
 *
 * @param[in]     _program  the program; unused.
 * @param[in,out] _command  the command.
 * @return D_ARG_OK, or D_ARG_ERROR_OUT_OF_MEMORY where one was not added.
 */
static
int
d_internal_desc_djin_form_define(
    struct dj_cli_program* _program,
    struct dj_arg_command* _command
)
{
    struct dj_arg_option* const word     =
        d_arg_command_add_option(_command,
                                 D_DESC_DJIN_WORD,
                                 "the word to ask about, as a lexicon "
                                 "spells it");
    struct dj_arg_option* const category =
        d_arg_command_add_option(_command,
                                 D_DESC_DJIN_CATEGORY,
                                 "the word's category: verb, noun, "
                                 "adjective or adverb");
    struct dj_arg_option* const sheet    =
        d_arg_command_add_option(_command,
                                 D_DESC_DJIN_SHEET,
                                 "the review Sheet, an .xlsx file: ask each "
                                 "verb of its Verbs tab from its row, the "
                                 "tab made where it has none, and write "
                                 "the Sheet back");
    struct dj_arg_option* const tree     =
        d_arg_command_add_option(_command,
                                 D_DESC_DJIN_TREE,
                                 "a tree, the folder holding res/desc/: read "
                                 "its lexicons over the built-in ones, and "
                                 "write the settled line into its core.lex "
                                 "in its place");
    struct dj_arg_option* const domain   =
        d_arg_command_add_option(_command,
                                 D_DESC_DJIN_DOMAIN,
                                 "with --tree, the domain whose .lex file "
                                 "takes the line, not core.lex: "
                                 "container.stack");
    struct dj_arg_option* const replace  =
        d_arg_command_add_flag(_command,
                               D_DESC_DJIN_REPLACE,
                               "with --tree, put the line in place of the "
                               "word's own, where the file has one");

    (void)_program;

    // each added
    if ( (word == NULL) ||
         (category == NULL) ||
         (sheet == NULL) ||
         (tree == NULL) ||
         (domain == NULL) ||
         (replace == NULL) )
    {
        return D_ARG_ERROR_OUT_OF_MEMORY;
    }

    d_arg_option_set_expected_range(word,
                                    0,
                                    1);
    (void)d_arg_option_set_type_name(category,
                                     "CATEGORY");
    (void)d_arg_option_set_type_name(sheet,
                                     "FILE");
    (void)d_arg_option_set_type_name(tree,
                                     "DIR");
    (void)d_arg_option_set_type_name(domain,
                                     "DOMAIN");

    return D_ARG_OK;
}

/**
 * @brief Whether a domain's name is one a .lex file's @domain takes: words
 *        of lower-case letters, digits and '-', each starting with a letter,
 *        joined by '.'; so that it names a file in the language's folder and
 *        nothing outside it. "core" is core.lex's, and not a domain's.
 *
 * @param[in] _name  the name.
 * @return 1 when it is one; else 0.
 */
static
int
d_internal_desc_djin_domain_named(
    const char* _name
)
{
    int start = 1;

    // each word's first a letter; then letters, digits and '-'
    for (const char* at = _name; *at != '\0'; ++at)
    {
        const int letter = ( (*at >= 'a') &&
                             (*at <= 'z') ) ? 1 : 0;
        const int other  = ( ( (*at >= '0') &&
                               (*at <= '9') ) ||
                             (*at == '-') ) ? 1 : 0;

        if ( ( (start != 0) &&
               (letter == 0) ) ||
             ( (start == 0) &&
               (letter == 0) &&
               (other == 0) &&
               (*at != '.') ) )
        {
            return 0;
        }

        start = (*at == '.') ? 1 : 0;
    }

    return ( (start == 0) &&
             (strcmp(_name,
                     "core") != 0) ) ? 1 : 0;
}

/**
 * @brief Reads what `form` was given (dj_internal_desc_djin_args), the tree
 *        --tree's or else desc.tree's, and refuses what does not go
 *        together: --domain or --replace without --tree or with --sheet, and
 *        a domain that names no .lex file.
 *
 * @param[in]  _call  the call.
 * @param[out] _args  what it was given.
 * @return 0; -1 for what it refuses, said.
 */
static
int
d_internal_desc_djin_args(
    const struct dj_djin_call*         _call,
    struct dj_internal_desc_djin_args* _args
)
{
    _args->has_word   = d_internal_desc_djin_value(_call->parsed,
                                                   D_DESC_DJIN_WORD,
                                                   _args->word,
                                                   sizeof(_args->word));
    _args->has_named  = d_internal_desc_djin_value(_call->parsed,
                                                   D_DESC_DJIN_CATEGORY,
                                                   _args->named,
                                                   sizeof(_args->named));
    _args->has_sheet  = d_internal_desc_djin_value(_call->parsed,
                                                   D_DESC_DJIN_SHEET,
                                                   _args->sheet,
                                                   sizeof(_args->sheet));
    _args->has_tree   = d_internal_desc_djin_value(_call->parsed,
                                                   D_DESC_DJIN_TREE,
                                                   _args->tree.dir,
                                                   sizeof(_args->tree.dir));
    _args->has_domain = d_internal_desc_djin_value(_call->parsed,
                                                   D_DESC_DJIN_DOMAIN,
                                                   _args->domain,
                                                   sizeof(_args->domain));
    _args->replace    = (d_arg_option_count(d_arg_command_option(
        _call->parsed,
        D_DESC_DJIN_REPLACE)) > 0u) ? 1 : 0;

    // the tree desc.tree names, where --tree names none
    if (_args->has_tree == 0)
    {
        (void)snprintf(_args->tree.dir,
                       sizeof(_args->tree.dir),
                       "%s",
                       d_desc_option_tree());
    }

    // what does not go together
    const char* const why =
        ( ( (_args->has_domain != 0) ||
            (_args->replace != 0) ) &&
          ( (_args->has_tree == 0) ||
            (_args->has_sheet != 0) ) )
            ? "--domain and --replace say where a word asked about goes: "
              "with --tree, and not --sheet"
        : ( (_args->has_domain != 0) &&
            (d_internal_desc_djin_domain_named(_args->domain) == 0) )
            ? "--domain takes a domain's name, as a .lex file's @domain "
              "has it: container.stack"
            : NULL;

    if (why != NULL)
    {
        d_cli_report(_call->program,
                     D_CLI_SEVERITY_ERROR,
                     "desc form: %s",
                     why);
    }

    return (why == NULL) ? 0 : -1;
}

#if D_CFG_DESC_ENGLISH

/**
 * @brief Places a line in a .lex text (d_desc_lexicon_place), and reads the
 *        new text back whole, with the word in it.
 *
 * @param[in]  _session   the session, its language.
 * @param[in]  _args      what `form` was given.
 * @param[in]  _category  the word's category.
 * @param[in]  _text      the file's text.
 * @param[in]  _size      its size in bytes.
 * @param[in]  _line      the settled line.
 * @param[out] _out       the new text, malloc'd.
 * @param[out] _out_size  its size.
 * @param[out] _at        the line it is on, or the word's line, from 1.
 * @param[out] _why       why not.
 * @param[in]  _cap       _why's size.
 * @return 0 for a line added; 2 for a line put in place of the word's; 1 for
 *         a text that has the word, and no --replace; -1 for a line not
 *         placed, a text that does not read back with it, or no memory, said
 *         in _why.
 */
static
int
d_internal_desc_djin_place(
    const struct dj_desc*                    _session,
    const struct dj_internal_desc_djin_args* _args,
    unsigned                                 _category,
    const char*                              _text,
    size_t                                   _size,
    const char*                              _line,
    char**                                   _out,
    size_t*                                  _out_size,
    size_t*                                  _at,
    char*                                    _why,
    size_t                                   _cap
)
{
    const char* const       part   = (_args->has_domain != 0)
        ? NULL
        : D_INTERNAL_DESC_DJIN_PART;
    int                     placed = d_desc_lexicon_place(_text,
                                                          _size,
                                                          _line,
                                                          part,
                                                          D_DESC_PLACE_ADD,
                                                          _out,
                                                          _out_size,
                                                          _at,
                                                          _why,
                                                          _cap);
    struct dj_desc_lexicon* check  = NULL;

    // the word's line replaced, where it has one and --replace says so
    if ( (placed == 1) &&
         (_args->replace != 0) )
    {
        placed = (d_desc_lexicon_place(_text,
                                       _size,
                                       _line,
                                       part,
                                       D_DESC_PLACE_REPLACE,
                                       _out,
                                       _out_size,
                                       _at,
                                       _why,
                                       _cap) == 0) ? 2 : -1;
    }

    // the new text read back whole, the word in it
    check = ( (placed == 0) ||
              (placed == 2) )
        ? d_desc_lexicon_new(_session->language,
                             "check")
        : NULL;

    if ( (check != NULL) &&
         ( (d_desc_lexicon_set_frame_phrases(
                check,
                d_desc_option_frame_phrases()) != 0) ||
           (d_desc_lexicon_load(check,
                                *_out,
                                *_out_size,
                                _why,
                                _cap) != 0) ||
           (d_desc_lexicon_find(check,
                                _args->word,
                                _category) == NULL) ) )
    {
        placed = -1;
    }

    placed = ( (check == NULL) &&
               ( (placed == 0) ||
                 (placed == 2) ) ) ? -1 : placed;
    d_desc_lexicon_free(check);

    return placed;
}

/**
 * @brief Says what came of writing a settled line into a tree, and frees
 *        what the writing held.
 *
 * @param[in] _call    the call.
 * @param[in] _path    the file.
 * @param[in] _placed  as d_internal_desc_djin_place gave it.
 * @param[in] _error   0, or the errno the file's reading or writing gave.
 * @param[in] _at      the line the settled line is on, or the word's.
 * @param[in] _why     why a line was not placed.
 * @param[in] _line    the settled line, malloc'd; freed.
 * @param[in] _text    the file's old text, d_cli_read_file's; freed.
 * @param[in] _out     its new text, malloc'd; freed.
 * @return D_CLI_EXIT_OK where the file took the line and the output took
 *         what was said; else D_CLI_EXIT_TROUBLE.
 */
static
int
d_internal_desc_djin_written(
    const struct dj_djin_call* _call,
    const char*                _path,
    int                        _placed,
    int                        _error,
    size_t                     _at,
    const char*                _why,
    char*                      _line,
    char*                      _text,
    char*                      _out
)
{
    char              said[D_INTERNAL_DESC_DJIN_PATH + 32u] = { 0 };
    const char* const why    = (_why[0] != '\0') ? _why : "no memory";
    const char* const fault  = (_placed == 1) ? NULL
                             : (_error != 0)  ? strerror(_error)
                             : (_placed < 0)  ? why
                                              : NULL;
    int               status = D_CLI_EXIT_TROUBLE;

    // a file that has the word, and no --replace
    if (_placed == 1)
    {
        d_cli_report(_call->program,
                     D_CLI_SEVERITY_ERROR,
                     "desc form: %s, line %lu, has the word already; "
                     "--replace puts the new line in its place",
                     _path,
                     (unsigned long)_at);
    }
    else if (fault != NULL)
    {
        d_cli_report(_call->program,
                     D_CLI_SEVERITY_ERROR,
                     "desc form: %s: %s",
                     _path,
                     fault);
    }
    else
    {
        (void)snprintf(said,
                       sizeof(said),
                       "# %s\n%s, line %lu\n",
                       (_placed == 2) ? "replaced" : "written",
                       _path,
                       (unsigned long)_at);
        status = (d_internal_desc_djin_put(_call,
                                           said) == 1) ? D_CLI_EXIT_OK
                                                       : D_CLI_EXIT_TROUBLE;
    }

    free(_line);
    d_cli_free(_text);
    free(_out);

    return status;
}

/**
 * @brief Writes a settled word's lexicon line into the tree --tree named
 *        (DS51 B): into its core.lex's common core, or into the domain's .lex
 *        file, in its place, or with --replace in place of the word's line;
 *        the file written whole over itself once its new text reads back;
 *        then says where.
 *
 * @param[in] _call      the call.
 * @param[in] _form      the settled form.
 * @param[in] _session   the form's session.
 * @param[in] _args      what `form` was given.
 * @param[in] _category  the word's category.
 * @return D_CLI_EXIT_OK once written and said; D_CLI_EXIT_TROUBLE for a file
 *         that has the word and no --replace, a file not read or written, a
 *         line not placed or not read back, or no memory, said.
 */
static
int
d_internal_desc_djin_write(
    const struct dj_djin_call*               _call,
    const struct dj_desc_elicit*             _form,
    const struct dj_desc*                    _session,
    const struct dj_internal_desc_djin_args* _args,
    unsigned                                 _category
)
{
    char         path[D_INTERNAL_DESC_DJIN_PATH] = { 0 };
    char         name[D_DESC_ELICIT_NAME + 8u]   = { 0 };
    char         why[D_INTERNAL_DESC_DJIN_WHY]   = { 0 };
    char         probe[1]                        = { 0 };
    const size_t length                          = d_desc_elicit_line(_form,
                                                                      probe,
                                                                      1u);
    char* const  line                            = (char*)malloc(length +
                                                                 1u);
    char*        text                            = NULL;
    char*        out                             = NULL;
    size_t       size                            = 0u;
    size_t       out_size                        = 0u;
    size_t       at                              = 0u;
    int          error                           = ENOMEM;
    int          placed                          = -1;

    (void)snprintf(name,
                   sizeof(name),
                   "%s.lex",
                   (_args->has_domain != 0) ? _args->domain : "core");
    error = (d_internal_desc_djin_path(path,
                                       sizeof(path),
                                       _args->tree.dir,
                                       _session->language->tag,
                                       name) != 0) ? ENAMETOOLONG
          : (line == NULL)                         ? ENOMEM
                                                   : 0;

    // the line, its break dropped; the file; the line placed in it
    if (error == 0)
    {
        (void)d_desc_elicit_line(_form,
                                 line,
                                 length + 1u);
        line[strcspn(line,
                     "\r\n")] = '\0';
        error                 = d_cli_read_file(path,
                                                &text,
                                                &size);
    }

    placed = (error == 0)
        ? d_internal_desc_djin_place(_session,
                                     _args,
                                     _category,
                                     text,
                                     size,
                                     line,
                                     &out,
                                     &out_size,
                                     &at,
                                     why,
                                     sizeof(why))
        : -1;
    error  = ( (placed == 0) ||
               (placed == 2) ) ? d_cli_write_file(path,
                                                  out,
                                                  out_size)
                               : error;

    return d_internal_desc_djin_written(_call,
                                        path,
                                        placed,
                                        error,
                                        at,
                                        why,
                                        line,
                                        text,
                                        out);
}

/**
 * @brief The command's run on a word: a session on English that reads the
 *        tree, where one is named; a form on the word, and its questions
 *        asked; and with --tree, the settled line written into the tree.
 *
 * @param[in]     _call      the call.
 * @param[in,out] _args      what `form` was given; its tree's lexicons freed.
 * @param[in]     _category  the word's category.
 * @return as d_internal_desc_djin_ask_all, then d_internal_desc_djin_write;
 *         D_CLI_EXIT_TROUBLE for a session, a tree or a form that could not
 *         be made, said.
 */
static
int
d_internal_desc_djin_word(
    const struct dj_djin_call*         _call,
    struct dj_internal_desc_djin_args* _args,
    unsigned                           _category
)
{
    char                   why[D_INTERNAL_DESC_DJIN_WHY] = { 0 };
    struct dj_desc* const  session = d_internal_desc_djin_session(&_args->tree,
                                                                  why,
                                                                  sizeof(why));
    struct dj_desc_elicit* form    = (session != NULL)
        ? d_desc_elicit_new(session,
                            dj_desc_en_elicit,
                            _category,
                            _args->word,
                            why,
                            sizeof(why))
        : NULL;
    int                    status  = D_CLI_EXIT_TROUBLE;

    // a session, and a form on the word
    if (form == NULL)
    {
        d_cli_report(_call->program,
                     D_CLI_SEVERITY_ERROR,
                     "desc form: %s",
                     why);
    }
    else
    {
        status = d_internal_desc_djin_ask_all(_call,
                                              form);
    }

    // the settled line into the tree --tree named
    if ( (status == D_CLI_EXIT_OK) &&
         (_args->has_tree != 0) )
    {
        status = d_internal_desc_djin_write(_call,
                                            form,
                                            session,
                                            _args,
                                            _category);
    }

    d_desc_elicit_free(form);
    d_desc_free(session);
    d_internal_desc_djin_tree_free(&_args->tree);

    return status;
}

#endif  // D_CFG_DESC_ENGLISH

/**
 * @brief The command's run on the review Sheet: its checks, then the batch
 *        run, its session reading the tree where one is named.
 *
 * @param[in]     _call  the call.
 * @param[in,out] _args  what `form` was given.
 * @return as d_internal_desc_djin_sheet; D_CLI_EXIT_TROUBLE for a word given
 *         with it, a category but verb, or a build without English, said.
 */
static
int
d_internal_desc_djin_sheet_run(
    const struct dj_djin_call*         _call,
    struct dj_internal_desc_djin_args* _args
)
{
    if ( (_args->has_word != 0) ||
         ( (_args->has_named != 0) &&
           (d_internal_desc_djin_category(_args->named) !=
            D_DESC_CATEGORY_VERB) ) )
    {
        d_cli_report(_call->program,
                     D_CLI_SEVERITY_ERROR,
                     "desc form: --sheet asks about the Sheet's verbs: no "
                     "word with it, and no category but verb");

        return D_CLI_EXIT_TROUBLE;
    }

#if D_CFG_DESC_ENGLISH
    return d_internal_desc_djin_sheet(_call,
                                      _args->sheet,
                                      &_args->tree);
#else
    d_cli_report(_call->program,
                 D_CLI_SEVERITY_ERROR,
                 "desc form: this build has no English to ask in "
                 "(D_CFG_DESC_ENGLISH)");

    return D_CLI_EXIT_TROUBLE;
#endif  // D_CFG_DESC_ENGLISH
}

/**
 * @brief `form`'s run: what it was given, then the Sheet's batch run, or the
 *        word and its category by name, and the word asked about.
 *
 * @param[in,out] _call  the call.
 * @return as d_internal_desc_djin_sheet_run or d_internal_desc_djin_word;
 *         D_CLI_EXIT_TROUBLE for what it was given that does not go together,
 *         a word or category it does not take, or a build without English,
 *         each said.
 */
static
int
d_internal_desc_djin_form_run(
    struct dj_djin_call* _call
)
{
    struct dj_internal_desc_djin_args args     = { 0 };
    unsigned                          category = 0u;

    // arguments that do not read
    if (d_internal_desc_djin_args(_call,
                                  &args) != 0)
    {
        return D_CLI_EXIT_TROUBLE;
    }

    // the Sheet's run: verbs alone, and no word of its own
    if (args.has_sheet != 0)
    {
        return d_internal_desc_djin_sheet_run(_call,
                                              &args);
    }

    // the word, and its category by name
    category = (args.has_named != 0)
        ? d_internal_desc_djin_category(args.named)
        : 0u;

    // no word, or no category named
    if ( (args.has_word == 0) ||
         (args.has_named == 0) )
    {
        d_cli_report(_call->program,
                     D_CLI_SEVERITY_ERROR,
                     "desc form: a word and its category, each shorter "
                     "than %u bytes, or --sheet",
                     (unsigned)D_DESC_ELICIT_NAME);

        return D_CLI_EXIT_TROUBLE;
    }

    // a category that is none
    if (category == 0u)
    {
        d_cli_report(_call->program,
                     D_CLI_SEVERITY_ERROR,
                     "desc form: '%s' is not a category: verb, noun, "
                     "adjective or adverb",
                     args.named);

        return D_CLI_EXIT_TROUBLE;
    }

#if D_CFG_DESC_ENGLISH
    return d_internal_desc_djin_word(_call,
                                     &args,
                                     category);
#else
    d_cli_report(_call->program,
                 D_CLI_SEVERITY_ERROR,
                 "desc form: this build has no English to ask in "
                 "(D_CFG_DESC_ENGLISH)");

    return D_CLI_EXIT_TROUBLE;
#endif  // D_CFG_DESC_ENGLISH
}


//==============================================================================
// 6.  THE RECORD
//==============================================================================

// dj_internal_desc_djin_commands
//   constant: desc's commands.
static const struct dj_djin_command dj_internal_desc_djin_commands[] =
{
    D_DJIN_COMMAND(D_DESC_DJIN_FORM,
                   "ask about a word, and settle its lexicon line",
                   d_internal_desc_djin_form_define,
                   d_internal_desc_djin_form_run)
};

// dj_internal_desc_djin_record
//   variable: desc's record; its frame is set when it is asked for, since
// desc's frame is another unit's.
static struct dj_djin dj_internal_desc_djin_record =
    D_DJIN("desc",
           D_VERSION_STRING,
           "desc's natural language: its settings, and its word form",
           dj_internal_desc_djin_commands,
           sizeof(dj_internal_desc_djin_commands) /
               sizeof(dj_internal_desc_djin_commands[0]),
           NULL);

/*
d_desc_djin_record
  The static record, its frame desc's.
*/
const struct dj_djin*
d_desc_djin_record(void)
{
    dj_internal_desc_djin_record.settings = d_desc_djin();

    return &dj_internal_desc_djin_record;
}
