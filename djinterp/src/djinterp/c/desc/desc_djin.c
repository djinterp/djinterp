/*******************************************************************************
* djinterp [desc]                                                    desc_djin.c
*
*   desc's djin record and its `form` command, declared in desc_djin.h. The
* command reads its word and category from the parse's command, opens a
* session on the word's language (English, or French with --language fr or
* desc.language; DS127 A) and a form on the word with that language's
* questions (desc_elicit.h), then asks: each
* question, its choices numbered and named, and a hint at what it takes, on
* the call's standard output; each answer a line of standard input, given to
* the form, which takes it or says why not and asks again. Once the form has
* nothing left to ask, the command writes what it settled.
*   The command keeps nothing between calls: the session and the form are
* the call's, and freed before it returns. Where a tree is named (--tree, or
* desc.tree), the session reads its res/desc/<tag>/ lexicons over the
* built-in ones (DS51 B): its core.lex, and the words of its other .lex files
* that no core has; and with --tree, the settled line is written into the
* tree's core.lex, or the --domain's .lex file, in its place. With --sheet
* and --tree, so is each settled row's line (DS74 A): one the file has as it
* is stays, a word another of the tree's files has is left to it, and while
* the file has a word with another line and no --replace, the file is not
* written. A line --replace puts in place of a word's keeps the frames its old
* line had made by hand, with a "+" mark the form does not ask about (DS116
* B). Every lexicon it reads from a file, and the file it writes read
* back, takes as many phrases a frame as desc.frame_phrases lets (DS67 A).
*   The batch run over the review Sheet (--sheet) drafts a tab for each of
* the four classes the form asks about, as the Words tab has words of it:
* Verbs, Nouns, Adjectives and Adverbs, each a row a word and a column a
* question (DS102 A); with --category, that class's tab alone.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/desc/desc_djin.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "../../../../inc/djinterp/c/desc/desc_djin.h"  // corresponding header
// std
#include <errno.h>   // errno
#include <stddef.h>  // NULL, size_t
#include <stdio.h>   // fgets, getc, snprintf, stdin
#include <stdlib.h>  // free, malloc, qsort
#include <string.h>  // memcpy, strchr, strcmp, strlen, strstr
// djinterp
#include "./desc_internal.h"  // dj_desc's core lexicon
#include "../../../../inc/djinterp/c/desc/desc_book.h"  // the Sheet
#include "../../../../inc/djinterp/c/desc/desc_elicit.h"  // the form
#include "../../../../inc/djinterp/c/desc/desc_en.h"  // English
#include "../../../../inc/djinterp/c/desc/desc_fr.h"  // French
#include "../../../../inc/djinterp/c/desc/desc_lexicon.h"  // categories
#include "../../../../inc/djinterp/c/desc/desc_options.h"  // desc's frame
#include "../../../../inc/djinterp/c/dversion.h"  // D_VERSION_STRING
#include "../../../../inc/djinterp/c/filesys/file_dir.h"  // a tree's folder
#include "../../../../inc/djinterp/c/string_fn.h"  // d_strerror_r
#include "../../../../inc/djinterp/c/util/sink_common.h"  // d_sink_emit
#include "../../../../inc/djinterp/modules/parse/c/cli/arg_parser/arg_command.h"  // commands
#include "../../../../inc/djinterp/modules/parse/c/cli/arg_parser/arg_option.h"  // options
#include "../../../../inc/djinterp/tools/cli/c/cli_io.h"  // files
#include "../../../../inc/djinterp/tools/cli/c/cli_program.h"  // reports
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t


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

/**
 * @brief Describes an error number by string_fn's portable form
 *        (d_strerror_r), since MSVC refuses strerror (DS81 A).
 *
 * @param[in]  _error     the error number.
 * @param[out] _buf       where to write the description.
 * @param[in]  _capacity  _buf's size in bytes.
 * @return _buf: the description, or "error N" where it does not fit.
 */
static
const char*
d_internal_desc_djin_error(
    int    _error,
    char*  _buf,
    size_t _capacity
)
{
    // a description that does not fit: the number
    if (d_strerror_r(_error,
                     _buf,
                     _capacity) != 0)
    {
        (void)snprintf(_buf,
                       _capacity,
                       "error %d",
                       _error);
    }

    return _buf;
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
    if ( (count != 1u)    ||
         (value == NULL)  ||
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
    // the input's end
    if (fgets(_out,
              (int)_capacity,
              stdin) == NULL)
    {
        return 0;
    }

    size_t length = strlen(_out);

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
// files that no core has, used above that; all of the language the session
// is on, whose res/desc/<tag>/ is read (DS127 A).
struct dj_internal_desc_djin_tree
{
    char                           dir[D_INTERNAL_DESC_DJIN_PATH];
    struct dj_desc_lexicon*        core;
    struct dj_desc_lexicon*        domains;
    const struct dj_desc_language* language;
};

// dj_internal_desc_djin_args
//   struct: what `form` was given: its word and the name of its category;
// the Sheet; the tree it reads, --tree's or else desc.tree's, and whether
// --tree named it, so that the settled line, or the Sheet's settled lines,
// go there (DS51 B, DS74 A); the domain whose .lex file takes them; whether
// a line replaces its word's own; and the word's language, --language's or
// else desc.language's (DS127 A).
struct dj_internal_desc_djin_args
{
    char                              word[D_DESC_ELICIT_NAME];
    char                              named[D_DESC_ELICIT_NAME];
    char                              language[D_DESC_ELICIT_NAME];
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
         ( (held == 0)  &&
           (i < 4u)     &&
           (parts[i] != NULL) );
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

    // the run's limit set before any line is read; an empty lexicon takes
    // any limit desc.frame_phrases lets
    (void)d_desc_lexicon_set_frame_phrases(_lexicon,
                                           d_desc_option_frame_phrases());
    int error = d_cli_read_file(_path,
                                &text,
                                &size);
    int line  = (error == 0) ? d_desc_lexicon_load(_lexicon,
                                                   text,
                                                   size,
                                                   bad,
                                                   sizeof(bad))
                             : 0;

    d_cli_free(text);

    // the file, and each of its lines
    if (error != 0)
    {
        char text[D_INTERNAL_DESC_DJIN_WHY] = { 0 };

        (void)snprintf(_why,
                       _cap,
                       "%s: %s",
                       _path,
                       d_internal_desc_djin_error(error,
                                                  text,
                                                  sizeof(text)));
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

        if ( (type != DT_DIR)       &&
             (length > 4u)          &&
             (strcmp(name + length - 4u,
                     ".lex") == 0)  &&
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
         ( (held == 0) &&
           (i < count) );
         ++i)
    {
        const struct dj_desc_entry* const entry = d_desc_lexicon_entry(_from,
                                                                       i);

        if ( (entry != NULL)                                 &&
             (d_desc_lexicon_find(_tree->core,
                                  entry->lemma,
                                  entry->category) == NULL)  &&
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

    _tree->domains = d_desc_lexicon_new(_session->language,
                                        "tree's domains");
    int  held  = ( (_tree->domains != NULL)                   &&
                   (d_desc_lexicon_set_frame_phrases(
                        _tree->domains,
                        d_desc_option_frame_phrases()) == 0)  &&
                   (d_internal_desc_djin_path(folder,
                                              sizeof(folder),
                                              _tree->dir,
                                              _session->language->tag,
                                              NULL) == 0) ) ? 0 : -1;
    long count = (held == 0)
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

        held = ( (file != NULL)                              &&
                 (d_internal_desc_djin_path(path,
                                            sizeof(path),
                                            _tree->dir,
                                            _session->language->tag,
                                            names[i]) == 0)  &&
                 (d_internal_desc_djin_load(file,
                                            path,
                                            _why,
                                            _cap) == 0)      &&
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
 * @brief The word form's questions in a session's language (DS127 A):
 *        French's for a session on French, else English's.
 *
 * @param[in] _session  the session.
 * @return the questions, elicit.def's lines.
 */
static
const char* const*
d_internal_desc_djin_questions(
    const struct dj_desc* _session
)
{
#if D_CFG_DESC_FRENCH
    // a session on French: its questions
    if (_session->language == &dj_desc_fr)
    {
        return dj_desc_fr_elicit;
    }
#else
    (void)_session;
#endif  // D_CFG_DESC_FRENCH

    return dj_desc_en_elicit;
}

/**
 * @brief A session on the tree's language, English unless --language or
 *        desc.language names French (DS127 A), that reads a tree's lexicons
 *        over the built-in ones, where a tree is named (DS51 B): its core.lex
 *        used over the built-in core, then the words of its other .lex files
 *        that no core has, used above it; given every setting desc's djin
 *        holds for a session (d_desc_option_give; DS159 A).
 *
 * @param[in,out] _tree  the tree: its folder, "" for none; its lexicons made.
 * @param[out]    _why   why not.
 * @param[in]     _cap   _why's size.
 * @return the session; NULL for no memory, a setting the session refused,
 *         or a tree's file not read or a line of it refused, said in _why,
 *         the tree's lexicons freed.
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
    struct dj_desc* session                         =
        d_desc_new((_tree->language != NULL) ? _tree->language
                                             : &dj_desc_en);
    const int       given = ( (session != NULL) &&
                              (d_desc_option_give(session) ==
                               D_DESC_OK) );
    int             held  = (given) ? 0 : -1;

    (void)snprintf(_why,
                   _cap,
                   (session == NULL) ? "no session on the word's language"
                   : (!given)        ? "a setting of desc's djin the session "
                                       "refused"
                                     : "no memory, or too many lexicons");

    // the tree's core.lex, then its domains' new words
    if ( (held == 0) &&
         (_tree->dir[0] != '\0') )
    {
        _tree->core = d_desc_lexicon_new(session->language,
                                         "tree");
        held        = ( (_tree->core != NULL)                         &&
                        (d_internal_desc_djin_path(path,
                                                   sizeof(path),
                                                   _tree->dir,
                                                   session->language->tag,
                                                   "core.lex") == 0)  &&
                        (d_internal_desc_djin_load(_tree->core,
                                                   path,
                                                   _why,
                                                   _cap) == 0)        &&
                        (d_desc_use(session,
                                    _tree->core) == D_DESC_OK)        &&
                        (d_internal_desc_djin_domains(session,
                                                      _tree,
                                                      _why,
                                                      _cap) == 0)     &&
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

/**
 * @brief The next frame of a .lex line: its value, quoted or not, after
 *        " frame=".
 *
 * @param[in]  _line   the line.
 * @param[in]  _size   its size in bytes.
 * @param[in]  _from   where to look from.
 * @param[out] _value  the value's start.
 * @param[out] _count  its size.
 * @param[out] _end    where the frame ends, past its closing quote.
 * @return 1 when there is one, else 0.
 */
static int
d_internal_desc_djin_frame_next(
    const char* _line,
    size_t      _size,
    size_t      _from,
    size_t*     _value,
    size_t*     _count,
    size_t*     _end
)
{
    static const char key[] = " frame=";
    const size_t      n     = sizeof(key) - 1u;

    // each place a frame could start
    for (size_t at = _from; at + n < _size; ++at)
    {
        // not a frame here
        if (memcmp(_line + at,
                   key,
                   n) != 0)
        {
            continue;
        }

        const int quoted = (_line[at + n] == '"');
        size_t    end    = at + n + (quoted ? 1u : 0u);

        *_value = end;

        // to its closing quote, or its first space
        while ( (end < _size) &&
                (_line[end] != (quoted ? '"' : ' ')) )
        {
            ++end;
        }

        *_count = end - *_value;
        *_end   = (quoted && (end < _size)) ? end + 1u : end;

        return 1;
    }

    return 0;
}

/**
 * @brief Whether a .lex line has a frame: the same value, quoted or not.
 *
 * @param[in] _line   the line.
 * @param[in] _frame  the frame's value.
 * @param[in] _count  its size.
 * @return 1 when it has, else 0.
 */
static int
d_internal_desc_djin_frame_has(
    const char* _line,
    const char* _frame,
    size_t      _count
)
{
    const size_t size  = strlen(_line);
    size_t       at    = 0u;
    size_t       value = 0u;
    size_t       count = 0u;

    // each of its frames, for this one
    while (d_internal_desc_djin_frame_next(_line,
                                           size,
                                           at,
                                           &value,
                                           &count,
                                           &at))
    {
        // the same
        if ( (count == _count) &&
             (memcmp(_line + value,
                     _frame,
                     _count) == 0) )
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief Whether a .lex line has a word outside its quotes, a space before it:
 *        a field, "to=bare", or how one starts, "to=".
 *
 * @param[in] _line   the line.
 * @param[in] _size   its size in bytes.
 * @param[in] _word   the word.
 * @param[in] _whole  1 for the word whole, 0 for how one starts.
 * @return 1 when it has, else 0.
 */
static int
d_internal_desc_djin_field_has(
    const char* _line,
    size_t      _size,
    const char* _word,
    int         _whole
)
{
    const size_t n      = strlen(_word);
    int          quoted = 0;

    // each byte, for the word after a space
    for (size_t i = 0; i + n < _size; ++i)
    {
        quoted ^= (_line[i] == '"');

        // it, and what ends it
        if ( (!quoted)          &&
             (_line[i] == ' ')  &&
             (memcmp(_line + i + 1u,
                     _word,
                     n) == 0)   &&
             ( (!_whole)              ||
               (i + 1u + n == _size)  ||
               (_line[i + 1u + n] == ' ') ) )
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief Whether a frame has a complement, needed or not: "comp" in "obj comp"
 *        and in "obj comp?", and not in "obj".
 *
 * @param[in] _frame  the frame's value.
 * @param[in] _count  its size.
 * @param[in] _name   the complement's name.
 * @return 1 when it has, else 0.
 */
static int
d_internal_desc_djin_frame_takes(
    const char* _frame,
    size_t      _count,
    const char* _name
)
{
    const size_t n = strlen(_name);

    // each byte, where the name starts
    for (size_t i = 0; i + n <= _count; ++i)
    {
        if ( (memcmp(_frame + i,
                     _name,
                     n) == 0)             &&
             ( (i == 0u) ||
               (_frame[i - 1u] == ' ') )  &&
             ( (i + n == _count)       ||
               (_frame[i + n] == ' ')  ||
               (_frame[i + n] == '?') ) )
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief Whether one of a .lex line's frames has a complement
 *        (d_internal_desc_djin_frame_takes).
 *
 * @param[in] _line  the line.
 * @param[in] _size  its size in bytes.
 * @param[in] _name  the complement's name.
 * @return 1 when one has, else 0.
 */
static int
d_internal_desc_djin_line_takes(
    const char* _line,
    size_t      _size,
    const char* _name
)
{
    size_t at    = 0u;
    size_t value = 0u;
    size_t count = 0u;
    int    has   = 0;

    // each of its frames, until one has
    while ( (!has) &&
            (d_internal_desc_djin_frame_next(_line,
                                             _size,
                                             at,
                                             &value,
                                             &count,
                                             &at)) )
    {
        has = d_internal_desc_djin_frame_takes(_line + value,
                                               count,
                                               _name);
    }

    return has;
}

/**
 * @brief Whether a frame was made by hand: with a mark the word form cannot
 *        ask about, or a complement the settled line has not and may not have
 *        been asked.
 *
 * @param[in] _frame  the frame's value.
 * @param[in] _count  its size.
 * @param[in] _comp   1 where its adjective may not have been asked.
 * @param[in] _to     1 where its infinitive may not have been.
 * @return 1 when it was, else 0.
 */
static int
d_internal_desc_djin_made_by_hand(
    const char* _frame,
    size_t      _count,
    int         _comp,
    int         _to
)
{
    return ( (memchr(_frame,
                     '+',
                     _count) != NULL)                        ||
             ( (_comp) &&
               (d_internal_desc_djin_frame_takes(_frame,
                                                 _count,
                                                 "comp")) )  ||
             ( (_to) &&
               (d_internal_desc_djin_frame_takes(_frame,
                                                 _count,
                                                 "to")) ) ) ? 1 : 0;
}

/**
 * @brief Puts a frame's field at the end of a line in the making: a space,
 *        frame=, and its value, quoted where it has a space.
 *
 * @param[out] _made   the line's end, with room for the field.
 * @param[in]  _frame  the frame's value.
 * @param[in]  _count  its size.
 * @return the field's size in bytes.
 */
static size_t
d_internal_desc_djin_frame_put(
    char*       _made,
    const char* _frame,
    size_t      _count
)
{
    const int    quoted = (memchr(_frame,
                                  ' ',
                                  _count) != NULL);
    const size_t name   = quoted ? 8u : 7u;

    memcpy(_made,
           quoted ? " frame=\"" : " frame=",
           name);
    memcpy(_made + name,
           _frame,
           _count);

    // its closing quote
    if (quoted)
    {
        _made[name + _count] = '"';
    }

    return name + _count + (quoted ? 1u : 0u);
}

/**
 * @brief A settled line, with what the line it puts itself in place of had
 *        made by hand (DS116 B), put after its own frames, or at its end where
 *        it has none: each frame it lacks with a mark the word form cannot ask
 *        about, a receiver said first ("to>to+", DS109 C); and, for a row of
 *        the review Sheet, which may have been answered before the form asked
 *        them, a frame with an adjective after its object, and to=bare with
 *        its frame, an infinitive said bare (DS207 A), where the settled line
 *        has none.
 *
 * @param[in] _old       the line it puts itself in place of.
 * @param[in] _old_size  its size in bytes.
 * @param[in] _line      the settled line.
 * @param[in] _asked     1 where the form has just asked, 0 for a Sheet's row.
 * @return the line, malloc'd; NULL for no memory.
 */
static char*
d_internal_desc_djin_by_hand(
    const char* _old,
    size_t      _old_size,
    const char* _line,
    int         _asked
)
{
    static const char bare_field[] = " to=bare";
    const size_t size   = strlen(_line);
    size_t       at     = 0u;
    size_t       value  = 0u;
    size_t       count  = 0u;
    size_t       after  = size;
    size_t       kept   = 0u;
    char*        made   = NULL;
    const int    comp   = ( (!_asked) &&
                            (!d_internal_desc_djin_line_takes(_line,
                                                              size,
                                                              "comp")) );
    const int    bare   = ( (!_asked)                             &&
                            (!d_internal_desc_djin_field_has(_line,
                                                             size,
                                                             "to=",
                                                             0))  &&
                            (d_internal_desc_djin_field_has(_old,
                                                            _old_size,
                                                            "to=bare",
                                                            1)) );
    const int    to     = ( (bare) &&
                            (!d_internal_desc_djin_line_takes(_line,
                                                              size,
                                                              "to")) );

    // where its own frames end
    while (d_internal_desc_djin_frame_next(_line,
                                           size,
                                           at,
                                           &value,
                                           &count,
                                           &at))
    {
        after = at;
    }

    made = (char*)malloc(size + _old_size + sizeof(bare_field));

    // no memory
    if (made == NULL)
    {
        return NULL;
    }

    memcpy(made,
           _line,
           after);
    kept = after;
    at   = 0u;

    // each frame of the old line's made by hand that the settled line lacks
    while (d_internal_desc_djin_frame_next(_old,
                                           _old_size,
                                           at,
                                           &value,
                                           &count,
                                           &at))
    {
        // the form's own, or one the settled line has: not kept
        if ( (!d_internal_desc_djin_made_by_hand(_old + value,
                                                 count,
                                                 comp,
                                                 to)) ||
             (d_internal_desc_djin_frame_has(_line,
                                             _old + value,
                                             count)) )
        {
            continue;
        }

        kept += d_internal_desc_djin_frame_put(made + kept,
                                               _old + value,
                                               count);
    }

    // the infinitive bare after its object
    if (bare)
    {
        memcpy(made + kept,
               bare_field,
               sizeof(bare_field) - 1u);
        kept += sizeof(bare_field) - 1u;
    }

    memcpy(made + kept,
           _line + after,
           size - after + 1u);

    return made;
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

    int held = ( (d_internal_desc_djin_put(_call,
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
        // a question that cannot be asked
        if (d_internal_desc_djin_ask(_call,
                                     &question) == 0)
        {
            return D_CLI_EXIT_TROUBLE;
        }

        int read = d_internal_desc_djin_answer(answer,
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
                                           d_desc_elicit_line) == 1)    &&
             (d_internal_desc_djin_settled(_call,
                                           _form,
                                           "# corpus\n",
                                           d_desc_elicit_corpus) == 1)  &&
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
//   constant: the most questions the form can ask of a word, columns of its
// class's tab.
#define D_INTERNAL_DESC_DJIN_NAMES  160u

// D_INTERNAL_DESC_DJIN_TALLY
//   constant: the most phrases the run tallies verbs' refusals of.
#define D_INTERNAL_DESC_DJIN_TALLY  64u

// D_INTERNAL_DESC_DJIN_NONE
//   constant: no column or row.
#define D_INTERNAL_DESC_DJIN_NONE   ((size_t)-1)

// D_INTERNAL_DESC_DJIN_CLASSES
//   constant: how many classes the batch run drafts a tab for.
#define D_INTERNAL_DESC_DJIN_CLASSES 4u

// dj_internal_desc_djin_class
//   struct: a class the batch run drafts a tab of the review Sheet for
// (DS102 A): its category; its name in the Words tab's Category column; its
// tab's name; and what its rows are called in what the run says.
struct dj_internal_desc_djin_class
{
    unsigned    category;
    const char* word;
    const char* tab;
    const char* rows;
};

// dj_internal_desc_djin_classes
//   constant: the classes the form asks about, in the order the run drafts
// their tabs: the verbs first, as the run drafted them alone before.
static const struct dj_internal_desc_djin_class
dj_internal_desc_djin_classes[D_INTERNAL_DESC_DJIN_CLASSES] =
{
    { D_DESC_CATEGORY_VERB, "verb", "Verbs",      "verbs"      },
    { D_DESC_CATEGORY_NOUN, "noun", "Nouns",      "nouns"      },
    { D_DESC_CATEGORY_ADJ,  "adj",  "Adjectives", "adjectives" },
    { D_DESC_CATEGORY_ADV,  "adv",  "Adverbs",    "adverbs"    }
};

// dj_internal_desc_djin_batch
//   struct: a batch run over the review Sheet (DS34 A, DS42 B, DS102 A): the
// session and the workbook; the Words tab and its Word and Category columns;
// the class being run, its tab and that tab's Word, Next and Line columns, and
// what its rows came to; each class's rows, settled and waiting, where it was
// run; and the tally of the phrases settled verbs refuse (DS37 A).
struct dj_internal_desc_djin_batch
{
    struct dj_desc*                           session;
    struct dj_desc_book*                      book;
    struct dj_desc_tab*                       words;
    size_t                                    word;
    size_t                                    category;
    const struct dj_internal_desc_djin_class* kind;
    struct dj_desc_tab*                       tab;
    size_t                                    lemma;
    size_t                                    next;
    size_t                                    line;
    size_t                                    rows;
    size_t                                    settled;
    size_t                                    waiting;
    int    ran[D_INTERNAL_DESC_DJIN_CLASSES];
    size_t done[D_INTERNAL_DESC_DJIN_CLASSES][3];  // rows, settled, waiting
    size_t                                    waiting_all;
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
 * @brief The class's tab's columns: Word, one a question the form can ask of a
 *        word of the class, as a form on its first word lists them
 *        (d_desc_elicit_names), then Next and Line; each made where the tab
 *        has none.
 *
 * @param[in,out] _batch  the run; its tab's columns set.
 * @param[in]     _first  a word of the class to make the form on.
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
    struct dj_desc_elicit* const form =
        d_desc_elicit_new(_batch->session,
                          d_internal_desc_djin_questions(_batch->session),
                          _batch->kind->category,
                          _first,
                          NULL,
                          0u);
    const size_t count = (form != NULL)
        ? d_desc_elicit_names(form,
                              names,
                              (names != NULL) ? D_INTERNAL_DESC_DJIN_NAMES : 0u)
        : 0u;
    int held = ( (names != NULL)  &&
                 (form != NULL)   &&
                 (count <= D_INTERNAL_DESC_DJIN_NAMES) ) ? 0 : -1;

    _batch->lemma = (held == 0)
        ? d_internal_desc_djin_heading(_batch->tab,
                                       "Word")
        : D_INTERNAL_DESC_DJIN_NONE;

    for (size_t i = 0u;
         ( (held == 0) &&
           (i < count) );
         ++i)
    {
        held = (d_internal_desc_djin_heading(_batch->tab,
                                             names[i]) ==
                D_INTERNAL_DESC_DJIN_NONE) ? -1 : 0;
    }

    _batch->next = (held == 0)
        ? d_internal_desc_djin_heading(_batch->tab,
                                       "Next")
        : D_INTERNAL_DESC_DJIN_NONE;
    _batch->line = (held == 0)
        ? d_internal_desc_djin_heading(_batch->tab,
                                       "Line")
        : D_INTERNAL_DESC_DJIN_NONE;
    d_desc_elicit_free(form);
    free(names);

    return ( (held == 0)                                   &&
             (_batch->lemma != D_INTERNAL_DESC_DJIN_NONE)  &&
             (_batch->next != D_INTERNAL_DESC_DJIN_NONE)   &&
             (_batch->line != D_INTERNAL_DESC_DJIN_NONE) ) ? 0 : -1;
}

/**
 * @brief Sets the run up: the Words tab and its Word and Category columns.
 *
 * @param[in,out] _batch  the run, its session and workbook open.
 * @param[out]    _why    why not.
 * @param[in]     _cap    _why's size.
 * @return 0; -1 for no Words tab or its columns, said in _why.
 */
static
int
d_internal_desc_djin_setup(
    struct dj_internal_desc_djin_batch* _batch,
    char*                               _why,
    size_t                              _cap
)
{
    _batch->words    = d_desc_book_tab(_batch->book,
                                       "Words",
                                       _why,
                                       _cap);
    _batch->word     = d_desc_tab_column(_batch->words,
                                         "Word");
    _batch->category = d_desc_tab_column(_batch->words,
                                         "Category");

    // no Words tab, or no Word or Category column
    if ( (_batch->word == D_INTERNAL_DESC_DJIN_NONE) ||
         (_batch->category == D_INTERNAL_DESC_DJIN_NONE) )
    {
        (void)snprintf(_why,
                       _cap,
                       "the Sheet has no Words tab with Word and Category "
                       "columns");

        return -1;
    }

    return 0;
}

/**
 * @brief Sets a class's tab up (DS102 A): the tab, made where the Sheet has
 *        none (DS42 B); its columns; and a row for each word of the class
 *        the Words tab has and the tab has no row for, in the Words tab's
 *        order. A class the Words tab has no word of is not run.
 *
 * @param[in,out] _batch  the run, its Words tab set up; the class's tab and
 *                        columns set, and its counts emptied.
 * @param[in]     _kind   the class.
 * @param[out]    _why    why not.
 * @param[in]     _cap    _why's size.
 * @return 1 for a class set up; 0 for one with no word; -1 for a tab or form
 *         that could not be made, or no memory, said in _why.
 */
static
int
d_internal_desc_djin_setup_class(
    struct dj_internal_desc_djin_batch*       _batch,
    const struct dj_internal_desc_djin_class* _kind,
    char*                                     _why,
    size_t                                    _cap
)
{
    const size_t first = d_internal_desc_djin_find(_batch->words,
                                                   _batch->category,
                                                   _kind->word,
                                                   D_INTERNAL_DESC_DJIN_NONE,
                                                   NULL);

    _batch->kind    = _kind;
    _batch->rows    = 0u;
    _batch->settled = 0u;
    _batch->waiting = 0u;

    // no word of the class: nothing to run
    if (first == D_INTERNAL_DESC_DJIN_NONE)
    {
        return 0;
    }

    _batch->tab = d_desc_book_add_tab(_batch->book,
                                      _kind->tab,
                                      _why,
                                      _cap);

    // the tab, or its columns, not made
    if ( (_batch->tab == NULL) ||
         (d_internal_desc_djin_columns(_batch,
                                       d_desc_tab_cell(_batch->words,
                                                       first,
                                                       _batch->word)) != 0) )
    {
        (void)snprintf(_why,
                       _cap,
                       "the %s tab could not be set up",
                       _kind->tab);

        return -1;
    }

    // a row for each word of the class the tab has none for
    for (size_t r = 1u; r < d_desc_tab_rows(_batch->words); ++r)
    {
        const char* const word = d_desc_tab_cell(_batch->words,
                                                 r,
                                                 _batch->word);

        // a word of the class with no row: one, at the tab's end
        if ( (strcmp(d_desc_tab_cell(_batch->words,
                                     r,
                                     _batch->category),
                     _kind->word) == 0)   &&
             (word[0] != '\0')            &&
             (d_internal_desc_djin_find(_batch->tab,
                                        _batch->lemma,
                                        word,
                                        D_INTERNAL_DESC_DJIN_NONE,
                                        NULL) ==
              D_INTERNAL_DESC_DJIN_NONE)  &&
             (d_desc_tab_set(_batch->tab,
                             (d_desc_tab_rows(_batch->tab) > 0u)
                                 ? d_desc_tab_rows(_batch->tab)
                                 : 1u,
                             _batch->lemma,
                             word) != 0) )
        {
            return -1;
        }
    }

    return 1;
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

    // no memory for the text
    if (text == NULL)
    {
        return NULL;
    }

    size_t used = (size_t)snprintf(text,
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
    while ( (at != NULL)  &&
            (*at != '"')  &&
            (*at != '\0') )
    {
        size_t length = 0u;
        size_t t      = 0u;

        while ( (at[length] != ' ')  &&
                (at[length] != '"')  &&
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

        if ( (t == _batch->tally_count)        &&
             (t < D_INTERNAL_DESC_DJIN_TALLY)  &&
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
 * @brief A settled word written back: its line in its class's tab, Next
 *        emptied, and its review row's line and findings in the Words tab's
 *        Form line and Form found columns, at the word's row there.
 *
 * @param[in,out] _batch  the run.
 * @param[in]     _row    the class's tab's row.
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
                                          d_desc_tab_cell(_batch->tab,
                                                          _row,
                                                          _batch->lemma),
                                          _batch->category,
                                          _batch->kind->word);
        held  = ( (d_desc_tab_set(_batch->tab,
                                  _row,
                                  _batch->line,
                                  line) == 0) &&
                  (d_desc_tab_set(_batch->tab,
                                  _row,
                                  _batch->next,
                                  "") == 0) ) ? 0 : -1;
    }

    // the review row, where the Words tab has the word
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
 * @brief Writes a word's Next, its Line emptied: the run waits on it.
 *
 * @param[in,out] _batch  the run.
 * @param[in]     _row    the class's tab's row.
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
    const int held = ( (_next != NULL)               &&
                       (d_desc_tab_set(_batch->tab,
                                       _row,
                                       _batch->next,
                                       _next) == 0)  &&
                       (d_desc_tab_set(_batch->tab,
                                       _row,
                                       _batch->line,
                                       "") == 0) ) ? 0 : -1;

    free(_next);
    ++_batch->waiting;

    return held;
}

/**
 * @brief Asks a word's form from its row: each question's answer is the cell
 *        under its name, a column made where the tab has none; the row waits
 *        at a question with no answer, at an answer not taken, or at a
 *        question asked again (the check's answers and its own disagree).
 *
 * @param[in,out] _batch  the run.
 * @param[in]     _row    the class's tab's row.
 * @param[in,out] _form   the word's form.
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
        const size_t column = d_internal_desc_djin_heading(_batch->tab,
                                                           question.name);
        const char*  answer = d_desc_tab_cell(_batch->tab,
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

        if ( (column == D_INTERNAL_DESC_DJIN_NONE)  ||
             (answer[0] == '\0')                    ||
             (again != 0)                           ||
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
 * @brief Asks each word of the class's tab, from its row.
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
           (r < d_desc_tab_rows(_batch->tab)) );
         ++r)
    {
        char why[D_INTERNAL_DESC_DJIN_WHY] = { 0 };
        char word[D_DESC_ELICIT_NAME]      = { 0 };

        (void)snprintf(word,
                       sizeof(word),
                       "%s",
                       d_desc_tab_cell(_batch->tab,
                                       r,
                                       _batch->lemma));

        // a row with no word
        if (word[0] == '\0')
        {
            continue;
        }

        ++_batch->rows;
        struct dj_desc_elicit* form =
            d_desc_elicit_new(_batch->session,
                              d_internal_desc_djin_questions(
                                  _batch->session),
                              _batch->kind->category,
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
 * @brief Writes what a batch run came to: for each class it ran, its rows,
 *        settled and waiting; then how many settled verbs refuse each phrase
 *        (DS37 A's tally).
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

    // each class run, a line
    for (size_t k = 0u;
         ( (held != 0) &&
           (k < D_INTERNAL_DESC_DJIN_CLASSES) );
         ++k)
    {
        // a class not run: nothing to say
        if (_batch->ran[k] == 0)
        {
            continue;
        }

        (void)snprintf(line,
                       sizeof(line),
                       "%s: %lu, %lu settled, %lu waiting "
                       "for answers (their Next)\n",
                       dj_internal_desc_djin_classes[k].rows,
                       (unsigned long)_batch->done[k][0],
                       (unsigned long)_batch->done[k][1],
                       (unsigned long)_batch->done[k][2]);
        held = d_internal_desc_djin_put(_call,
                                        line);
    }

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

// D_INTERNAL_DESC_DJIN_NAMED
//   constant: the most bytes of the words a batch run lists of its writing
// into a tree: those it left, and those it would not put in place.
#define D_INTERNAL_DESC_DJIN_NAMED  1024u

// dj_internal_desc_djin_into
//   struct: a batch run's settled lines written into a tree (DS74 A): the
// file's text as each line is placed, and whether it is still the text
// d_cli_read_file gave; how many lines were written as new words, put in
// place of their word's line, and found as they are; and the words left,
// since another of the tree's files has them, and those the file has with
// another line, kept for want of --replace.
struct dj_internal_desc_djin_into
{
    char*  text;
    size_t size;
    int    read;
    size_t written;
    size_t replaced;
    size_t same;
    size_t left;
    size_t kept;
    char   left_names[D_INTERNAL_DESC_DJIN_NAMED];
    char   kept_names[D_INTERNAL_DESC_DJIN_NAMED];
};

/**
 * @brief Adds a word to a list of words, one space apart; a list with no
 *        room left for it ends with " ..." once.
 *
 * @param[in,out] _names  the list, NUL-ended.
 * @param[in]     _cap    its size in bytes.
 * @param[in]     _name   the word.
 */
static
void
d_internal_desc_djin_name_add(
    char*       _names,
    size_t      _cap,
    const char* _name
)
{
    const size_t used = strlen(_names);
    const size_t need = strlen(_name) + ((used > 0u) ? 1u : 0u);

    // room for the word, and for " ..." after it
    if (used + need + 5u <= _cap)
    {
        (void)snprintf(_names + used,
                       _cap - used,
                       "%s%s",
                       (used > 0u) ? " " : "",
                       _name);
    }
    else if ( (used < 4u) ||
              (strcmp(_names + used - 4u,
                      " ...") != 0) )
    {
        (void)snprintf(_names + used,
                       _cap - used,
                       " ...");
    }

    return;
}

/**
 * @brief A line of a text: where it starts, and how long it is without its
 *        break.
 *
 * @param[in]  _text   the text.
 * @param[in]  _size   its size in bytes.
 * @param[in]  _n      the line, from 1.
 * @param[out] _start  where it starts.
 * @return its length; 0 for a line past the text's end.
 */
static
size_t
d_internal_desc_djin_line_at(
    const char* _text,
    size_t      _size,
    size_t      _n,
    size_t*     _start
)
{
    size_t at   = 0u;
    size_t line = 1u;

    // to the line's start
    while ( (at < _size) &&
            (line < _n) )
    {
        line += (_text[at] == '\n') ? 1u : 0u;
        ++at;
    }

    *_start = at;
    size_t end = at;

    // to its end
    while ( (end < _size) &&
            (_text[end] != '\n') )
    {
        ++end;
    }

    end -= ( (end > at) &&
             (_text[end - 1u] == '\r') ) ? 1u : 0u;

    return end - at;
}

/**
 * @brief The domain a .lex text's entries are in at one of its lines: the
 *        last "@domain NAME" line before it, else the core.
 *
 * @param[in]  _text  the text.
 * @param[in]  _size  its size in bytes.
 * @param[in]  _n     the line, from 1.
 * @param[out] _out   the domain's name.
 * @param[in]  _cap   _out's size.
 */
static
void
d_internal_desc_djin_domain_at(
    const char* _text,
    size_t      _size,
    size_t      _n,
    char*       _out,
    size_t      _cap
)
{
    size_t at   = 0u;
    size_t line = 1u;

    (void)snprintf(_out,
                   _cap,
                   "core");

    // each line before it
    while ( (at < _size) &&
            (line < _n) )
    {
        const char* const brk    = (const char*)memchr(_text + at,
                                                       '\n',
                                                       _size - at);
        const size_t      end    = (brk != NULL) ? (size_t)(brk - _text)
                                                 : _size;
        size_t            length = 0u;

        // an @domain line names the domain of the entries after it
        if ( (end - at > 8u) &&
             (memcmp(_text + at,
                     "@domain ",
                     8u) == 0) )
        {
            length = strcspn(_text + at + 8u,
                             " \t\r\n");
            length = (at + 8u + length > end) ? end - at - 8u : length;
            (void)snprintf(_out,
                           _cap,
                           "%.*s",
                           (int)length,
                           _text + at + 8u);
        }

        at = (brk != NULL) ? end + 1u : end;
        ++line;
    }

    return;
}

/**
 * @brief Drops a line's " domain=NAME" where NAME is the domain its place
 *        gives it already, so that it reads as the file's own lines do.
 *
 * @param[in,out] _line    the line.
 * @param[in]     _domain  the domain at its place.
 */
static
void
d_internal_desc_djin_undomain(
    char*       _line,
    const char* _domain
)
{
    char* const  at     = strstr(_line,
                                 " domain=");
    const size_t length = (at != NULL) ? strcspn(at + 8,
                                                 " ")
                                       : 0u;

    // the field, where its value is the place's domain
    if ( (at != NULL)                 &&
         (length == strlen(_domain))  &&
         (strncmp(at + 8,
                  _domain,
                  length) == 0) )
    {
        memmove(at,
                at + 8 + length,
                strlen(at + 8 + length) + 1u);
    }

    return;
}

/**
 * @brief Takes a new text for the tree's file, the old one freed as it was
 *        made.
 *
 * @param[in,out] _into  the writing.
 * @param[in]     _text  the new text, malloc'd.
 * @param[in]     _size  its size in bytes.
 */
static
void
d_internal_desc_djin_into_text(
    struct dj_internal_desc_djin_into* _into,
    char*                              _text,
    size_t                             _size
)
{
    // the text the file gave, or one made here
    if (_into->read != 0)
    {
        d_cli_free(_into->text);
    }
    else
    {
        free(_into->text);
    }

    _into->text = _text;
    _into->size = _size;
    _into->read = 0;

    return;
}

/**
 * @brief Places a settled line whose word the tree's file has: found as it
 *        is, once a domain= its place gives is dropped; put in place of the
 *        word's line with --replace; else kept, and its word listed.
 *
 * @param[in,out] _into  the writing.
 * @param[in]     _args  what `form` was given.
 * @param[in]     _word  the row's word.
 * @param[in,out] _line  its settled line, its domain= dropped here.
 * @param[in]     _at    the line, from 1, the file has the word on.
 * @param[out]    _why   why not.
 * @param[in]     _cap   _why's size.
 * @return 0; -1 for a line not placed, or no memory, said in _why.
 */
static
int
d_internal_desc_djin_into_has(
    struct dj_internal_desc_djin_into*       _into,
    const struct dj_internal_desc_djin_args* _args,
    const char*                              _word,
    char*                                    _line,
    size_t                                   _at,
    char*                                    _why,
    size_t                                   _cap
)
{
    char   domain[D_DESC_ELICIT_NAME] = { 0 };
    char*  out                        = NULL;
    size_t out_size                   = 0u;
    size_t at                         = 0u;
    size_t start                      = 0u;

    d_internal_desc_djin_domain_at(_into->text,
                                   _into->size,
                                   _at,
                                   domain,
                                   sizeof(domain));
    d_internal_desc_djin_undomain(_line,
                                  domain);
    size_t length = d_internal_desc_djin_line_at(_into->text,
                                                 _into->size,
                                                 _at,
                                                 &start);
    // the settled line, with the file's frames made by hand (DS116 B): the
    // row may have been answered before the form asked all it asks now
    char* const line = d_internal_desc_djin_by_hand(_into->text + start,
                                                    length,
                                                    _line,
                                                    0);
    int         placed = 0;

    // no memory: said
    if (line == NULL)
    {
        (void)snprintf(_why,
                       _cap,
                       "%s",
                       "no memory");

        return -1;
    }

    // the file's line, as the settled one is
    if ( (length == strlen(line)) &&
         (memcmp(_into->text + start,
                 line,
                 length) == 0) )
    {
        ++_into->same;
        free(line);

        return 0;
    }

    // another line, and no --replace: kept, and the file left as it is
    if (_args->replace == 0)
    {
        ++_into->kept;
        d_internal_desc_djin_name_add(_into->kept_names,
                                      sizeof(_into->kept_names),
                                      _word);
        free(line);

        return 0;
    }

    placed = d_desc_lexicon_place(_into->text,
                                  _into->size,
                                  line,
                                  (_args->has_domain != 0)
                                      ? NULL
                                      : D_INTERNAL_DESC_DJIN_PART,
                                  D_DESC_PLACE_REPLACE,
                                  &out,
                                  &out_size,
                                  &at,
                                  _why,
                                  _cap);
    free(line);

    // the word's line, replaced
    if (placed == 0)
    {
        ++_into->replaced;
        d_internal_desc_djin_into_text(_into,
                                       out,
                                       out_size);
    }

    return (placed == 0) ? 0 : -1;
}

/**
 * @brief Places one settled line in the text of the tree's file: where the
 *        file lacks the word, written in its place, or, with no --domain,
 *        left where another of the tree's files has the word; where the file
 *        has it, as d_internal_desc_djin_into_has says.
 *
 * @param[in,out] _into  the writing.
 * @param[in]     _args  what `form` was given.
 * @param[in]     _word  the row's word.
 * @param[in]     _category  its category.
 * @param[in]     _line  its settled line.
 * @param[out]    _why   why not.
 * @param[in]     _cap   _why's size.
 * @return 0; -1 for a line not placed, or no memory, said in _why.
 */
static
int
d_internal_desc_djin_into_row(
    struct dj_internal_desc_djin_into*       _into,
    const struct dj_internal_desc_djin_args* _args,
    const char*                              _word,
    unsigned                                 _category,
    const char*                              _line,
    char*                                    _why,
    size_t                                   _cap
)
{
    char* const line      = d_internal_desc_djin_copy(_line);
    char*       out       = NULL;
    size_t      out_size  = 0u;
    size_t      at        = 0u;
    int         placed    = (line != NULL)
        ? d_desc_lexicon_place(_into->text,
                               _into->size,
                               line,
                               (_args->has_domain != 0)
                                   ? NULL
                                   : D_INTERNAL_DESC_DJIN_PART,
                               D_DESC_PLACE_ADD,
                               &out,
                               &out_size,
                               &at,
                               _why,
                               _cap)
        : -1;
    const int   elsewhere = ( (placed == 0)                  &&
                              (_args->has_domain == 0)       &&
                              (_args->tree.domains != NULL)  &&
                              (d_desc_lexicon_find(_args->tree.domains,
                                                   _word,
                                                   _category) != NULL) )
                            ? 1 : 0;

    // a word another of the tree's files has: left; a new one: written; one
    // the file has: as it is, replaced or kept
    if (elsewhere != 0)
    {
        ++_into->left;
        d_internal_desc_djin_name_add(_into->left_names,
                                      sizeof(_into->left_names),
                                      _word);
        free(out);
    }
    else if (placed == 0)
    {
        ++_into->written;
        d_internal_desc_djin_into_text(_into,
                                       out,
                                       out_size);
    }
    else if (placed == 1)
    {
        placed = d_internal_desc_djin_into_has(_into,
                                               _args,
                                               _word,
                                               line,
                                               at,
                                               _why,
                                               _cap);
    }

    free(line);

    return (placed >= 0) ? 0 : -1;
}

/**
 * @brief Whether a row of the class's tab is settled: a word, a Line, and no
 *        Next.
 *
 * @param[in] _batch  the run.
 * @param[in] _row    the row.
 * @return 1 for a settled row, else 0.
 */
static
int
d_internal_desc_djin_is_settled(
    const struct dj_internal_desc_djin_batch* _batch,
    size_t                                    _row
)
{
    return ( (d_desc_tab_cell(_batch->tab,
                              _row,
                              _batch->lemma)[0] != '\0')  &&
             (d_desc_tab_cell(_batch->tab,
                              _row,
                              _batch->line)[0] != '\0')   &&
             (d_desc_tab_cell(_batch->tab,
                              _row,
                              _batch->next)[0] == '\0') ) ? 1 : 0;
}

/**
 * @brief Takes up a class's tab again, after the run (DS102 A): the tab, and
 *        its Word, Next and Line columns, by their headings.
 *
 * @param[in,out] _batch  the run; its class, tab and columns set.
 * @param[in]     _kind   the class.
 * @return 1 for a tab with the three columns; else 0.
 */
static
int
d_internal_desc_djin_take_up(
    struct dj_internal_desc_djin_batch*       _batch,
    const struct dj_internal_desc_djin_class* _kind
)
{
    char why[8] = { 0 };

    _batch->kind  = _kind;
    _batch->tab   = d_desc_book_tab(_batch->book,
                                    _kind->tab,
                                    why,
                                    sizeof(why));
    _batch->lemma = d_desc_tab_column(_batch->tab,
                                      "Word");
    _batch->next  = d_desc_tab_column(_batch->tab,
                                      "Next");
    _batch->line  = d_desc_tab_column(_batch->tab,
                                      "Line");

    return ( (_batch->tab != NULL)                         &&
             (_batch->lemma != D_INTERNAL_DESC_DJIN_NONE)  &&
             (_batch->next != D_INTERNAL_DESC_DJIN_NONE)   &&
             (_batch->line != D_INTERNAL_DESC_DJIN_NONE) ) ? 1 : 0;
}

/**
 * @brief Places each settled row's line, of each class's tab the run ran, in
 *        the text of the tree's file (DS74 A, DS102 A).
 *
 * @param[in,out] _batch  the run; its class taken up, tab by tab.
 * @param[in]     _args   what `form` was given.
 * @param[in,out] _into   the writing, its text the file's.
 * @param[out]    _why    why not.
 * @param[in]     _cap    _why's size.
 * @return 0; -1 for a line not placed, or no memory, said in _why.
 */
static
int
d_internal_desc_djin_into_placed(
    struct dj_internal_desc_djin_batch*      _batch,
    const struct dj_internal_desc_djin_args* _args,
    struct dj_internal_desc_djin_into*       _into,
    char*                                    _why,
    size_t                                   _cap
)
{
    int held = 0;

    // each class run, its tab taken up
    for (size_t k = 0u;
         ( (held == 0) &&
           (k < D_INTERNAL_DESC_DJIN_CLASSES) );
         ++k)
    {
        const int up = (_batch->ran[k] != 0)
            ? d_internal_desc_djin_take_up(_batch,
                                           &dj_internal_desc_djin_classes[k])
            : 0;

        // each settled row's line, placed
        for (size_t r = 1u;
             ( (up != 0)    &&
               (held == 0)  &&
               (r < d_desc_tab_rows(_batch->tab)) );
             ++r)
        {
            held = (d_internal_desc_djin_is_settled(_batch,
                                                    r) != 0)
                ? d_internal_desc_djin_into_row(_into,
                                                _args,
                                                d_desc_tab_cell(_batch->tab,
                                                                r,
                                                                _batch->lemma),
                                                _batch->kind->category,
                                                d_desc_tab_cell(_batch->tab,
                                                                r,
                                                                _batch->line),
                                                _why,
                                                _cap)
                : 0;
        }
    }

    return held;
}

/**
 * @brief Counts the settled rows, of each class's tab the run ran, whose word
 *        a lexicon has.
 *
 * @param[in,out] _batch  the run; its class taken up, tab by tab.
 * @param[in]     _check  the lexicon.
 * @return how many.
 */
static
size_t
d_internal_desc_djin_into_found(
    struct dj_internal_desc_djin_batch* _batch,
    const struct dj_desc_lexicon*       _check
)
{
    size_t found = 0u;

    // each class run, its tab taken up
    for (size_t k = 0u; k < D_INTERNAL_DESC_DJIN_CLASSES; ++k)
    {
        const int up = (_batch->ran[k] != 0)
            ? d_internal_desc_djin_take_up(_batch,
                                           &dj_internal_desc_djin_classes[k])
            : 0;

        // each settled row's word, read back
        for (size_t r = 1u;
             ( (up != 0) &&
               (r < d_desc_tab_rows(_batch->tab)) );
             ++r)
        {
            found += ( (d_internal_desc_djin_is_settled(_batch,
                                                        r) != 0) &&
                       (d_desc_lexicon_find(_check,
                                            d_desc_tab_cell(_batch->tab,
                                                            r,
                                                            _batch->lemma),
                                            _batch->kind->category) != NULL) )
                ? 1u : 0u;
        }
    }

    return found;
}

/**
 * @brief Places each settled row's line in the text of the tree's file
 *        (d_internal_desc_djin_into_placed), then reads the text back whole:
 *        every word placed in it must be there.
 *
 * @param[in,out] _batch  the run.
 * @param[in]     _args   what `form` was given.
 * @param[in,out] _into   the writing, its text the file's.
 * @param[out]    _why    why not.
 * @param[in]     _cap    _why's size.
 * @return 0; -1 for a line not placed, a text that does not read back with
 *         its words, or no memory, said in _why.
 */
static
int
d_internal_desc_djin_into_rows(
    struct dj_internal_desc_djin_batch*      _batch,
    const struct dj_internal_desc_djin_args* _args,
    struct dj_internal_desc_djin_into*       _into,
    char*                                    _why,
    size_t                                   _cap
)
{
    int held = d_internal_desc_djin_into_placed(_batch,
                                                _args,
                                                _into,
                                                _why,
                                                _cap);
    struct dj_desc_lexicon* check = ( (held == 0) &&
                                      (_into->kept == 0u) )
                                ? d_desc_lexicon_new(_batch->session->language,
                                                     "check")
                                : NULL;
    held  = ( (check != NULL)                            &&
              (d_desc_lexicon_set_frame_phrases(
                   check,
                   d_desc_option_frame_phrases()) == 0)  &&
              (d_desc_lexicon_load(check,
                                   _into->text,
                                   _into->size,
                                   _why,
                                   _cap) == 0) ) ? 0
          : (_into->kept != 0u)                   ? held
                                                  : -1;
    const size_t found = ( (check != NULL) &&
                           (held == 0) )
        ? d_internal_desc_djin_into_found(_batch,
                                          check)
        : 0u;

    d_desc_lexicon_free(check);

    // a word placed that does not read back
    if ( (check != NULL)  &&
         (held == 0)      &&
         (found != _into->written + _into->replaced + _into->same) )
    {
        (void)snprintf(_why,
                       _cap,
                       "a settled word did not read back from the new text");
        held = -1;
    }

    return held;
}

/**
 * @brief Says what came of a batch run's writing into a tree: the words kept
 *        for want of --replace, a fault, or the lines written, replaced and
 *        found the same, and the words left.
 *
 * @param[in] _call   the call.
 * @param[in] _path   the tree's file.
 * @param[in] _into   the writing.
 * @param[in] _error  0, or the errno the file's reading or writing gave.
 * @param[in] _held   0 where the file is as the lines say, else -1.
 * @param[in] _why    why not.
 * @return D_CLI_EXIT_OK where all was said and the file is as the lines say;
 *         else D_CLI_EXIT_TROUBLE.
 */
static
int
d_internal_desc_djin_into_said(
    const struct dj_djin_call*               _call,
    const char*                              _path,
    const struct dj_internal_desc_djin_into* _into,
    int                                      _error,
    int                                      _held,
    const char*                              _why
)
{
    char said[D_INTERNAL_DESC_DJIN_PATH + D_INTERNAL_DESC_DJIN_NAMED] = { 0 };
    int  put  = 0;

    // words with other lines, and no --replace; a fault; else the counts
    if ( (_error == 0) &&
         (_into->kept > 0u) )
    {
        d_cli_report(_call->program,
                     D_CLI_SEVERITY_ERROR,
                     "desc form: %s has %lu of the settled words with "
                     "another line, so it is left as it was; --replace puts "
                     "each settled line in its place: %s",
                     _path,
                     (unsigned long)_into->kept,
                     _into->kept_names);
    }
    else if (_held != 0)
    {
        char text[D_INTERNAL_DESC_DJIN_WHY] = { 0 };

        d_cli_report(_call->program,
                     D_CLI_SEVERITY_ERROR,
                     "desc form: %s: %s",
                     _path,
                     (_error != 0)       ? d_internal_desc_djin_error(
                                               _error,
                                               text,
                                               sizeof(text))
                     : (_why[0] != '\0') ? _why
                                         : "no memory");
    }
    else
    {
        (void)snprintf(said,
                       sizeof(said),
                       "# tree\n%s: %lu written, %lu replaced, %lu the "
                       "same\n%s%s%s",
                       _path,
                       (unsigned long)_into->written,
                       (unsigned long)_into->replaced,
                       (unsigned long)_into->same,
                       (_into->left > 0u)
                           ? "left, another of the tree's .lex files has "
                             "them: "
                           : "",
                       _into->left_names,
                       (_into->left > 0u) ? "\n" : "");
        put = d_internal_desc_djin_put(_call,
                                       said);
    }

    return (put == 1) ? D_CLI_EXIT_OK : D_CLI_EXIT_TROUBLE;
}

/**
 * @brief Writes a batch run's settled lines into the tree --tree named
 *        (DS74 A), as one word's form writes its line (DS51 B): into its
 *        core.lex, or the --domain's .lex file, each in its place. The file
 *        is written whole over itself once its new text reads back, and not
 *        at all while it has a settled word with another line and no
 *        --replace; then the run says what came of it.
 *
 * @param[in] _call   the call.
 * @param[in] _batch  the run, its rows asked.
 * @param[in] _args   what `form` was given.
 * @return D_CLI_EXIT_OK once written, or found as the lines say, and said;
 *         D_CLI_EXIT_TROUBLE for words kept for want of --replace, a file not
 *         read or written, a line not placed or read back, or no memory,
 *         said.
 */
static
int
d_internal_desc_djin_sheet_tree(
    const struct dj_djin_call*                _call,
    struct dj_internal_desc_djin_batch*       _batch,
    const struct dj_internal_desc_djin_args*  _args
)
{
    char                              path[D_INTERNAL_DESC_DJIN_PATH] = { 0 };
    char                              name[D_DESC_ELICIT_NAME + 8u]   = { 0 };
    char                              why[D_INTERNAL_DESC_DJIN_WHY]   = { 0 };
    struct dj_internal_desc_djin_into into                            = { 0 };

    (void)snprintf(name,
                   sizeof(name),
                   "%s.lex",
                   (_args->has_domain != 0) ? _args->domain : "core");
    into.read = 1;
    int error = (d_internal_desc_djin_path(path,
                                           sizeof(path),
                                           _args->tree.dir,
                                           _batch->session->language->tag,
                                           name) != 0)
        ? ENAMETOOLONG
        : d_cli_read_file(path,
                          &into.text,
                          &into.size);
    int held  = ( (error == 0)                                        &&
                  (d_internal_desc_djin_into_rows(_batch,
                                                  _args,
                                                  &into,
                                                  why,
                                                  sizeof(why)) == 0)  &&
                  (into.kept == 0u) ) ? 0 : -1;
    error     = ( (held == 0) &&
                  (into.written + into.replaced > 0u) )
        ? d_cli_write_file(path,
                           into.text,
                           into.size)
        : error;
    held      = (error != 0) ? -1 : held;
    int status = d_internal_desc_djin_into_said(_call,
                                                path,
                                                &into,
                                                error,
                                                held,
                                                why);

    // the text, freed as it was made
    if (into.read != 0)
    {
        d_cli_free(into.text);
    }
    else
    {
        free(into.text);
    }

    return status;
}

/**
 * @brief Runs each class the run takes (DS102 A): its tab set up
 *        (d_internal_desc_djin_setup_class) and each of its words asked from
 *        its row (d_internal_desc_djin_rows), its counts kept; a class the
 *        Words tab has no word of is not run.
 *
 * @param[in,out] _batch  the run, its Words tab set up.
 * @param[in]     _only   the one class to run, or 0 for every one.
 * @param[out]    _why    why not.
 * @param[in]     _cap    _why's size.
 * @return 0; -1 for no class run, a tab or form that could not be made, or no
 *         memory, said in _why.
 */
static
int
d_internal_desc_djin_classes_run(
    struct dj_internal_desc_djin_batch* _batch,
    unsigned                            _only,
    char*                               _why,
    size_t                              _cap
)
{
    int held = 0;
    int any  = 0;

    // each class, where it is the one asked for or every one is
    for (size_t k = 0u;
         ( (held == 0) &&
           (k < D_INTERNAL_DESC_DJIN_CLASSES) );
         ++k)
    {
        const struct dj_internal_desc_djin_class* const kind =
            &dj_internal_desc_djin_classes[k];
        const int set = ( (_only == 0u) ||
                          (_only == kind->category) )
            ? d_internal_desc_djin_setup_class(_batch,
                                               kind,
                                               _why,
                                               _cap)
            : 0;

        held = (set < 0) ? -1
             : (set > 0) ? d_internal_desc_djin_rows(_batch)
                         : 0;

        // a class run: its counts kept
        if ( (set > 0) &&
             (held == 0) )
        {
            any                  = 1;
            _batch->ran[k]       = 1;
            _batch->done[k][0]   = _batch->rows;
            _batch->done[k][1]   = _batch->settled;
            _batch->done[k][2]   = _batch->waiting;
            _batch->waiting_all += _batch->waiting;
        }
    }

    // no class with a word: nothing run
    if ( (held == 0) &&
         (any == 0) )
    {
        (void)snprintf(_why,
                       _cap,
                       "the Sheet's Words tab has no %s",
                       (_only != 0u) ? "word of that category"
                                     : "verb, noun, adjective or adverb");
        held = -1;
    }

    return held;
}

/**
 * @brief The batch run over the review Sheet (DS34 A, DS102 A): the Sheet
 *        read, set up (its Words tab), each class run
 *        (d_internal_desc_djin_classes_run), and the Sheet written whole over
 *        itself; with --tree, the settled lines written into the tree
 *        (DS74 A).
 *
 * @param[in]     _call  the call.
 * @param[in,out] _args  what `form` was given: the Sheet's file, the class
 *                       named, if one is (--category), and the tree the
 *                       session reads, "" for none (DS51 B); the tree's
 *                       lexicons freed.
 * @return D_CLI_EXIT_OK when every word is settled; D_CLI_EXIT_NO when some
 *         wait for answers; D_CLI_EXIT_TROUBLE for a Sheet that could not be
 *         read, set up or written, a tree not read or not written, or no
 *         memory, said.
 */
static
int
d_internal_desc_djin_sheet(
    const struct dj_djin_call*         _call,
    struct dj_internal_desc_djin_args* _args
)
{
    const char* const                  path  = _args->sheet;
    struct dj_internal_desc_djin_tree* tree  = &_args->tree;
    struct dj_internal_desc_djin_batch batch = { 0 };
    char   why[D_INTERNAL_DESC_DJIN_WHY]     = { 0 };
    char   text[D_INTERNAL_DESC_DJIN_WHY]    = { 0 };
    char*  bytes = NULL;
    size_t size  = 0u;
    void*  out   = NULL;
    int    error = d_cli_read_file(path,
                                   &bytes,
                                   &size);
    int    held  = (error == 0) ? 0 : -1;

    (void)snprintf(why,
                   sizeof(why),
                   "%s",
                   (error != 0) ? d_internal_desc_djin_error(error,
                                                             text,
                                                             sizeof(text))
                                : "");
    batch.book    = (held == 0) ? d_desc_book_open(bytes,
                                                   size,
                                                   why,
                                                   sizeof(why)) : NULL;
    batch.session = (batch.book != NULL)
        ? d_internal_desc_djin_session(tree,
                                       why,
                                       sizeof(why))
        : NULL;
    d_cli_free(bytes);
    const unsigned only = (_args->has_named != 0)
        ? d_internal_desc_djin_category(_args->named)
        : 0u;
    held = ( (batch.session != NULL)                               &&
             (d_internal_desc_djin_setup(&batch,
                                         why,
                                         sizeof(why)) == 0)        &&
             (d_internal_desc_djin_classes_run(&batch,
                                               only,
                                               why,
                                               sizeof(why)) == 0)  &&
             (d_desc_book_save(batch.book,
                               &out,
                               &size,
                               why,
                               sizeof(why)) == 0) ) ? 0 : -1;
    error = (held == 0) ? d_cli_write_file(path,
                                           out,
                                           size) : 0;
    held  = (error != 0) ? -1 : held;

    if (held != 0)
    {
        d_cli_report(_call->program,
                     D_CLI_SEVERITY_ERROR,
                     "desc form: %s: %s",
                     path,
                     (error != 0)
                         ? d_internal_desc_djin_error(error,
                                                      text,
                                                      sizeof(text))
                         : (why[0] != '\0') ? why : "no memory");
    }

    held = ( (held == 0) &&
             (d_internal_desc_djin_report(_call,
                                          &batch) == 0) ) ? -1 : held;

    // with --tree, the settled lines into the tree (DS74 A)
    held = ( (held == 0)             &&
             (_args->has_tree != 0)  &&
             (d_internal_desc_djin_sheet_tree(_call,
                                              &batch,
                                              _args) != D_CLI_EXIT_OK) ) ? -1
                                                                         : held;
    free(out);
    d_desc_free(batch.session);
    d_internal_desc_djin_tree_free(tree);
    d_desc_book_free(batch.book);

    return (held != 0) ? D_CLI_EXIT_TROUBLE
         : (batch.waiting_all > 0u) ? D_CLI_EXIT_NO
                                : D_CLI_EXIT_OK;
}

#endif  // D_CFG_DESC_ENGLISH


//==============================================================================
// 5.  THE COMMAND
//==============================================================================

/**
 * @brief `form`'s define: its word, an operand; its category and the Sheet;
 *        where a settled line goes, or the Sheet's settled lines: the tree,
 *        the domain, and whether a line replaces its word's (DS51 B, DS74
 *        A); and the word's language (DS127 A).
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
                                 "word of its Verbs, Nouns, Adjectives and "
                                 "Adverbs tabs from its row, or with "
                                 "--category that class's alone, each tab "
                                 "made where it has none, and write the "
                                 "Sheet back");
    struct dj_arg_option* const tree     =
        d_arg_command_add_option(_command,
                                 D_DESC_DJIN_TREE,
                                 "a tree, the folder holding res/desc/: read "
                                 "its lexicons over the built-in ones, and "
                                 "write the settled line, or with --sheet "
                                 "each settled row's, into its core.lex in "
                                 "its place");
    struct dj_arg_option* const domain   =
        d_arg_command_add_option(_command,
                                 D_DESC_DJIN_DOMAIN,
                                 "with --tree, the domain whose .lex file "
                                 "takes the lines, not core.lex: "
                                 "container.stack");
    struct dj_arg_option* const replace  =
        d_arg_command_add_flag(_command,
                               D_DESC_DJIN_REPLACE,
                               "with --tree, put a line in place of its "
                               "word's own, where the file has one");
    struct dj_arg_option* const language =
        d_arg_command_add_option(_command,
                                 D_DESC_DJIN_LANGUAGE,
                                 "the language the word is in, by its tag: "
                                 "en or fr; desc.language's by default");

    (void)_program;

    // each added
    if ( (word == NULL)      ||
         (category == NULL)  ||
         (sheet == NULL)     ||
         (tree == NULL)      ||
         (domain == NULL)    ||
         (replace == NULL)   ||
         (language == NULL) )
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
    (void)d_arg_option_set_type_name(language,
                                     "TAG");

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
             ( (start == 0)   &&
               (letter == 0)  &&
               (other == 0)   &&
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
 * @brief The language a tag names, among those desc is built with (DS127 A).
 *
 * @param[in] _tag  the tag: "en", "fr".
 * @return the language, or NULL for none built.
 */
static
const struct dj_desc_language*
d_internal_desc_djin_language(
    const char* _tag
)
{
#if D_CFG_DESC_FRENCH
    // French
    if (strcmp(_tag,
               "fr") == 0)
    {
        return &dj_desc_fr;
    }
#endif  // D_CFG_DESC_FRENCH

#if D_CFG_DESC_ENGLISH
    // English
    if (strcmp(_tag,
               "en") == 0)
    {
        return &dj_desc_en;
    }
#endif  // D_CFG_DESC_ENGLISH

    return NULL;
}

/**
 * @brief Reads what `form` was given (dj_internal_desc_djin_args), the tree
 *        --tree's or else desc.tree's, the language --language's or else
 *        desc.language's (DS127 A), and refuses what does not go together:
 *        --domain or --replace without --tree, a domain that names no .lex
 *        file, and a language desc is not built with.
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

    // the language desc.language names, where --language names none
    if (d_internal_desc_djin_value(_call->parsed,
                                   D_DESC_DJIN_LANGUAGE,
                                   _args->language,
                                   sizeof(_args->language)) == 0)
    {
        (void)snprintf(_args->language,
                       sizeof(_args->language),
                       "%s",
                       (d_desc_option_language() == D_DESC_LANGUAGE_FRENCH)
                           ? "fr"
                           : "en");
    }

    _args->tree.language = d_internal_desc_djin_language(_args->language);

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
          (_args->has_tree == 0) )
            ? "--domain and --replace say where settled lines go: with "
              "--tree"
        : ( (_args->has_domain != 0) &&
            (d_internal_desc_djin_domain_named(_args->domain) == 0) )
            ? "--domain takes a domain's name, as a .lex file's @domain "
              "has it: container.stack"
        : (_args->tree.language == NULL)
            ? "--language takes the tag of a language desc is built with: "
              "en or fr"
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

    // the word's line replaced, where it has one and --replace says so,
    // with its frames made by hand (DS116 B)
    if ( (placed == 1) &&
         (_args->replace != 0) )
    {
        size_t       start  = 0u;
        const size_t length = d_internal_desc_djin_line_at(_text,
                                                           _size,
                                                           *_at,
                                                           &start);
        char* const  line   = d_internal_desc_djin_by_hand(_text + start,
                                                           length,
                                                           _line,
                                                           1);

        placed = ( (line != NULL) &&
                   (d_desc_lexicon_place(_text,
                                         _size,
                                         line,
                                         part,
                                         D_DESC_PLACE_REPLACE,
                                         _out,
                                         _out_size,
                                         _at,
                                         _why,
                                         _cap) == 0) ) ? 2 : -1;
        free(line);
    }

    // the new text read back whole, the word in it
    struct dj_desc_lexicon* check = ( (placed == 0) ||
                                      (placed == 2) )
                                ? d_desc_lexicon_new(_session->language,
                                                     "check")
                                : NULL;

    if ( (check != NULL) &&
         ( (d_desc_lexicon_set_frame_phrases(
                check,
                d_desc_option_frame_phrases()) != 0)  ||
           (d_desc_lexicon_load(check,
                                *_out,
                                *_out_size,
                                _why,
                                _cap) != 0)           ||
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
    char              text[D_INTERNAL_DESC_DJIN_WHY] = { 0 };
    const char* const why    = (_why[0] != '\0') ? _why : "no memory";
    const char* const fault  = (_placed == 1) ? NULL
                             : (_error != 0)  ? d_internal_desc_djin_error(
                                                    _error,
                                                    text,
                                                    sizeof(text))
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
                            d_internal_desc_djin_questions(session),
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
 *         with it, a category that is none, or a build without English,
 *         said.
 */
static
int
d_internal_desc_djin_sheet_run(
    const struct dj_djin_call*         _call,
    struct dj_internal_desc_djin_args* _args
)
{
    // a word with it, or a category that is none
    if ( (_args->has_word != 0) ||
         ( (_args->has_named != 0) &&
           (d_internal_desc_djin_category(_args->named) == 0u) ) )
    {
        d_cli_report(_call->program,
                     D_CLI_SEVERITY_ERROR,
                     "desc form: --sheet asks about the Sheet's words: no "
                     "word with it, and a category, if one, of verb, noun, "
                     "adjective or adverb");

        return D_CLI_EXIT_TROUBLE;
    }

#if D_CFG_DESC_ENGLISH
    return d_internal_desc_djin_sheet(_call,
                                      _args);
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
    struct dj_internal_desc_djin_args args = { 0 };

    // arguments that do not read
    if (d_internal_desc_djin_args(_call,
                                  &args) != 0)
    {
        return D_CLI_EXIT_TROUBLE;
    }

    // the Sheet's run: its words, and no word of its own
    if (args.has_sheet != 0)
    {
        return d_internal_desc_djin_sheet_run(_call,
                                              &args);
    }

    // the word, and its category by name
    unsigned category = (args.has_named != 0)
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
