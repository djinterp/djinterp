/*******************************************************************************
* djinterp [tools]                                               desc_gen_main.c
*
*   desc_gen's run: it reads desc's languages under res/desc/, lays out their
* features, and makes every file gen_desc.py made, in its order - the
* layout (desc_layout.h, desc_layout.hpp), each language's pack, tables,
* constructions and questions, the specs' lines, and each module's data -
* then writes each, or, with --check, says which differ from what is there.
* Before it makes any, it holds each word of a language other than English
* to a concept (DS136 B: desc_gen_concepts.c), and refuses one that names
* none.
*
*   desc_gen [--root DIR] [--check | --update] [--report] [--selftest]
*     --root DIR  the djinterp folder, the one res/ and src/ are in; by
*                 default the current folder
*     --check     writes nothing; names each file that differs from what
*                 would be written, a file's "\r\n" read as "\n", and exits 1
*                 if any does
*     --update    writes only the files that differ, naming each: the
*                 build's step before desc compiles
*     --report    prints the layout: each language's octets, and the bits it
*                 holds, leaves unused and sees of others'
*     --selftest  lays out the three-language fixture under
*                 scripts/desc_gen_fixture/ and checks it against the
*                 layout made by hand for English, French and Latin
*     --read KIND PATH
*                 reads one file as the generator does, and says "taken",
*                 or "refused: " and why: KIND dims, lists, msg,
*                 concepts, rules (read with English's language.def),
*                 language (PATH the folder that holds a language.def), or
*                 elicit, whose logical lines it prints; the readers'
*                 differential holds these to the specs
*                 (abnf_differential.py)
*   It exits 0, 1 for a file that differs, a self-test that does or a file
* --read refuses, or 2 for data it cannot read, said on standard output
* after "desc_gen: ".
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/tools/desc_gen/desc_gen_main.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.11
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "../../../../inc/djinterp/tools/desc_gen/desc_gen.h"  // corresponding header

// std
#include <stdio.h>   // printf
#include <stdlib.h>  // qsort
#include <string.h>  // memcmp, memset, strcmp, strlen, strncmp, strrchr,
                     // strstr
// djinterp
#include "../../../../inc/djinterp/c/filesys/file_dir.h"   // d_path_resolve
#include "../../../../inc/djinterp/c/filesys/file_io.h"    // d_file_write_all
#include "../../../../inc/djinterp/c/filesys/file_stat.h"  // d_file_is_regular


/*
TABLE OF CONTENTS
=================
1.  LOADING A TREE
2.  EVERY FILE
3.  WRITING AND CHECKING
4.  THE RUN
*/


//==============================================================================
// 1.  LOADING A TREE
//==============================================================================

// D_DESC_GEN_RES
//   constant: where the languages are, under the root.
#define D_DESC_GEN_RES "res/desc"

/*
d_desc_gen_load
  Loads a tree's dimensions (features.dims), and each language its folders hold
(a folder with a language.def), in tag order.
*/
int
d_desc_gen_load(
    struct dj_desc_gen*      _gen,
    const char*              _res,
    struct dj_desc_gen_data* _data
)
{
    // folder: filled before it is read
    char                     path[D_DESC_GEN_PATH];  // filled before it is read
    char                     folder[D_DESC_GEN_PATH];
    struct dj_desc_gen_array names;  // filled before it is read
    size_t                   i    = 0u;
    int                      held = d_desc_gen_path(_gen,
                                                    path,
                                                    _res,
                                                    "features.dims");

    d_desc_gen_array_init(&_data->dims,
                          sizeof(struct dj_desc_gen_dim));
    d_desc_gen_array_init(&_data->langs,
                          sizeof(struct dj_desc_gen_lang));
    d_desc_gen_array_init(&names,
                          sizeof(const char*));
    held = (held == 0) ? d_desc_gen_read_dims(_gen,
                                              path,
                                              &_data->dims)
                       : -1;
    held = (held == 0) ? d_desc_gen_listdir(_gen,
                                            _res,
                                            &names)
                       : -1;

    // each entry that is a folder with a language.def
    for (i = 0u;
         ( (held == 0) &&
           (i < names.count) );
         ++i)
    {
        struct dj_desc_gen_lang* lang = NULL;

        held = d_desc_gen_path(_gen,
                               folder,
                               _res,
                               d_desc_gen_str(&names,
                                              i));
        held = (held == 0) ? d_desc_gen_path(_gen,
                                             path,
                                             folder,
                                             "language.def")
                           : -1;

        // not a language's
        if ( (held != 0) ||
             (d_file_is_regular(path) == 0) )
        {
            continue;
        }

        lang = (struct dj_desc_gen_lang*)d_desc_gen_push(_gen,
                                                         &_data->langs);
        held = (lang != NULL) ? d_desc_gen_read_language(_gen,
                                                         folder,
                                                         _data,
                                                         lang)
                              : -1;
    }

    return held;
}


//==============================================================================
// 2.  EVERY FILE
//==============================================================================

/**
 * @brief Orders two lists files by stem, as Python's sorted orders them.
 *
 * @param[in] _a  a lists file.
 * @param[in] _b  another.
 * @return as strcmp.
 */
static
int
d_internal_desc_gen_by_stem(
    const void* _a,
    const void* _b
)
{
    return strcmp(((const struct dj_desc_gen_lists*)_a)->stem,
                  ((const struct dj_desc_gen_lists*)_b)->stem);
}

/**
 * @brief Reads a language's lists files: each .def but language.def and
 *        elicit.def, read in name order, kept in stem order; and its
 *        number words, numbers.def's last suggest line's.
 *
 * @param[in,out] _gen     the run.
 * @param[in]     _folder  the language's folder.
 * @param[in,out] _lang    the language.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_lists(
    struct dj_desc_gen*      _gen,
    const char*              _folder,
    struct dj_desc_gen_lang* _lang
)
{
    char                     path[D_DESC_GEN_PATH];  // filled before it is read
    struct dj_desc_gen_array names;  // filled before it is read
    size_t                   i    = 0u;
    size_t                   k    = 0u;
    int                      held = 0;

    d_desc_gen_array_init(&names,
                          sizeof(const char*));
    d_desc_gen_array_init(&_lang->lists,
                          sizeof(struct dj_desc_gen_lists));
    held = d_desc_gen_listdir(_gen,
                              _folder,
                              &names);

    // each .def but language.def and elicit.def
    for (i = 0u;
         ( (held == 0) &&
           (i < names.count) );
         ++i)
    {
        const char* const         name  = d_desc_gen_str(&names,
                                                         i);
        const size_t              size  = strlen(name);
        struct dj_desc_gen_lists* lists = NULL;

        // not a lists file
        if ( (size < 4u)                    ||
             (strcmp(name + size - 4u,
                     ".def") != 0)          ||
             (strcmp(name,
                     "language.def") == 0)  ||
             (strcmp(name,
                     "elicit.def") == 0) )
        {
            continue;
        }

        lists = (struct dj_desc_gen_lists*)d_desc_gen_push(_gen,
                                                           &_lang->lists);
        held  = ( (lists != NULL) &&
                  (d_desc_gen_path(_gen,
                                   path,
                                   _folder,
                                   name) == 0) ) ? 0 : -1;

        // its stem and lines
        if (held == 0)
        {
            lists->stem = d_desc_gen_copy(_gen,
                                          name,
                                          size - 4u);
            d_desc_gen_array_init(&lists->lines,
                                  sizeof(struct dj_desc_gen_named));
            held = d_desc_gen_read_lists(_gen,
                                         path,
                                         &lists->lines);
        }
    }

    // in stem order
    if ( (held == 0) &&
         (_lang->lists.count > 1u) )
    {
        qsort(_lang->lists.items,
              _lang->lists.count,
              _lang->lists.size,
              d_internal_desc_gen_by_stem);
    }

    // its number words: numbers.def's last suggest line
    for (i = 0u;
         ( (held == 0) &&
           (i < _lang->lists.count) );
         ++i)
    {
        const struct dj_desc_gen_lists* const lists =
            (const struct dj_desc_gen_lists*)d_desc_gen_at(&_lang->lists,
                                                           i);

        // each of numbers.def's lines
        for (k = 0u;
             ( (strcmp(lists->stem,
                       "numbers") == 0) &&
               (k < lists->lines.count) );
             ++k)
        {
            struct dj_desc_gen_named* const line =
                (struct dj_desc_gen_named*)d_desc_gen_at(&lists->lines,
                                                         k);

            _lang->number_words = (strcmp(line->name,
                                          "suggest") == 0)
                                      ? &line->words
                                      : _lang->number_words;
        }
    }

    return held;
}

/**
 * @brief Checks a language's messages against the engine's: the same
 *        names, in its order; said with those missing and those not the
 *        engine's, as Python's lists print.
 *
 * @param[in,out] _gen   the run.
 * @param[in]     _lang  the language.
 * @param[in]     _keys  the engine's names.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_check_messages(
    struct dj_desc_gen*             _gen,
    const struct dj_desc_gen_lang*  _lang,
    const struct dj_desc_gen_array* _keys
)
{
    struct dj_desc_gen_text missing = { NULL, 0u, 0u, 0u };
    struct dj_desc_gen_text extra   = { NULL, 0u, 0u, 0u };
    size_t                  i       = 0u;
    size_t                  k       = 0u;
    int                     same    = (_lang->messages.count == _keys->count);

    // the same, in order
    for (i = 0u;
         ( (same != 0) &&
           (i < _keys->count) );
         ++i)
    {
        same = (strcmp(((const struct dj_desc_gen_message*)d_desc_gen_at(
                                                               &_lang->messages,
                                                               i))->key,
                       d_desc_gen_str(_keys,
                                      i)) == 0);
    }

    // the same: done
    if (same != 0)
    {
        return 0;
    }

    (void)d_desc_gen_put(_gen,
                         &missing,
                         "[",
                         1u);
    (void)d_desc_gen_put(_gen,
                         &extra,
                         "[",
                         1u);

    // each engine's name the language lacks, then each of the language's
    // the engine lacks
    for (i = 0u; i < _keys->count + _lang->messages.count; ++i)
    {
        const int         own  = (i >= _keys->count);
        const char* const name =
            own ? ((const struct dj_desc_gen_message*)d_desc_gen_at(
                &_lang->messages,
                i - _keys->count))->key
                : d_desc_gen_str(_keys,
                                 i);
        int               found = 0;

        // in the other list
        for (k = 0u; k < (own ? _keys->count : _lang->messages.count); ++k)
        {
            found |= (strcmp(name,
                             own ? d_desc_gen_str(_keys,
                                                  k)
                                 : ((const struct dj_desc_gen_message*)
                                        d_desc_gen_at(&_lang->messages,
                                                      k))->key) == 0);
        }

        // not there: listed
        if (found == 0)
        {
            struct dj_desc_gen_text* const list = own ? &extra : &missing;

            (void)d_desc_gen_format(_gen,
                                    list,
                                    (list->size > 1u) ? ", '%s'" : "'%s'",
                                    name);
        }
    }

    return d_desc_gen_fail(_gen,
                           D_DESC_GEN_RES "/%s/messages.msg: not the "
                           "engine's messages in its order (missing %s]; "
                           "not the engine's %s])",
                           _lang->tag,
                           (missing.data != NULL) ? missing.data : "[",
                           (extra.data != NULL) ? extra.data : "[");
}

/**
 * @brief Whether each verb line of a lexicon names its frames (DS129 B).
 *
 * @param[in,out] _gen    the run.
 * @param[in]     _lang   the language.
 * @param[in]     _name   the file's name, for why.
 * @param[in]     _lines  its lines (const char*).
 * @return 0, or -1 for a verb with none, said.
 */
static
int
d_internal_desc_gen_own_frames_in(
    struct dj_desc_gen*             _gen,
    const struct dj_desc_gen_lang*  _lang,
    const char*                     _name,
    const struct dj_desc_gen_array* _lines
)
{
    size_t k = 0u;

    // each line: a verb's names its frames
    for (k = 0u; k < _lines->count; ++k)
    {
        const char* const line = d_desc_gen_str(_lines,
                                                k);

        // a verb that names none: refused
        if ( (strncmp(line,
                      "verb ",
                      5u) == 0) &&
             (strstr(line,
                     " frame=") == NULL) )
        {
            return d_desc_gen_fail(_gen,
                                   D_DESC_GEN_RES "/%s/%s: '%.48s': a verb "
                                   "of a language other than English names "
                                   "its own frames (DS129 B)",
                                   _lang->tag,
                                   _name,
                                   line);
        }
    }

    return 0;
}

/**
 * @brief Whether each verb of a language other than English, in each of its
 *        lexicons, names its own frames, rather than any taken by its sense
 *        (DS129 B); English's, and its variants', are as their lines are.
 *
 * @param[in,out] _gen     the run.
 * @param[in]     _folder  the language's folder.
 * @param[in]     _lang    the language.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_own_frames(
    struct dj_desc_gen*            _gen,
    const char*                    _folder,
    const struct dj_desc_gen_lang* _lang
)
{
    struct dj_desc_gen_array names;  // filled before it is read
    size_t                   i    = 0u;
    int                      held = 0;

    // English, or a variant of it: none asked
    if ( (strncmp(_lang->tag,
                  "en",
                  2u) == 0) &&
         ( (_lang->tag[2] == '\0') ||
           (_lang->tag[2] == '-') ) )
    {
        return 0;
    }

    d_desc_gen_array_init(&names,
                          sizeof(const char*));
    held = d_desc_gen_listdir(_gen,
                              _folder,
                              &names);

    // each of its lexicons
    for (i = 0u;
         ( (held == 0) &&
           (i < names.count) );
         ++i)
    {
        const char* const        name = d_desc_gen_str(&names,
                                                       i);
        const size_t             size = strlen(name);
        char                     path[D_DESC_GEN_PATH];  // filled before read
        struct dj_desc_gen_array lines;  // filled before it is read

        // a file of another kind
        if ( (size < 4u) ||
             (strcmp(name + size - 4u,
                     ".lex") != 0) )
        {
            continue;
        }

        d_desc_gen_array_init(&lines,
                              sizeof(const char*));
        held = (d_desc_gen_path(_gen,
                                path,
                                _folder,
                                name) == 0)
                   ? d_desc_gen_text_lines(_gen,
                                           path,
                                           &lines)
                   : -1;
        held = (held == 0) ? d_internal_desc_gen_own_frames_in(_gen,
                                                               _lang,
                                                               name,
                                                               &lines)
                           : -1;
    }

    return held;
}

/**
 * @brief Reads the rest of a language - its morphology, lists, messages,
 *        core lexicon and grammar - and makes its pack, its tables'
 *        header, and its constructions' header.
 *
 * @param[in,out] _gen   the run.
 * @param[in]     _res   the tree's folder.
 * @param[in]     _data  the tree's data, laid out.
 * @param[in,out] _lang  the language.
 * @param[in]     _keys  the engine's messages' names.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_language(
    struct dj_desc_gen*             _gen,
    const char*                     _res,
    const struct dj_desc_gen_data*  _data,
    struct dj_desc_gen_lang*        _lang,
    const struct dj_desc_gen_array* _keys
)
{
    char folder[D_DESC_GEN_PATH];  // filled before it is read
    char path[D_DESC_GEN_PATH];  // filled before it is read
    int  held = d_desc_gen_path(_gen,
                                folder,
                                _res,
                                _lang->tag);

    d_desc_gen_array_init(&_lang->messages,
                          sizeof(struct dj_desc_gen_message));
    d_desc_gen_array_init(&_lang->message_ways,
                          sizeof(struct dj_desc_gen_message));
    d_desc_gen_array_init(&_lang->lex,
                          sizeof(const char*));
    d_desc_gen_array_init(&_lang->gram,
                          sizeof(const char*));
    held = ( (held == 0) &&
             (d_desc_gen_path(_gen,
                              path,
                              folder,
                              "morphology.rules") == 0) )
               ? d_desc_gen_read_rules(_gen,
                                       path,
                                       _lang)
               : -1;
    held = (held == 0) ? d_internal_desc_gen_lists(_gen,
                                                   folder,
                                                   _lang)
                       : -1;
    held = ( (held == 0) &&
             (d_desc_gen_path(_gen,
                              path,
                              folder,
                              "messages.msg") == 0) )
               ? d_desc_gen_read_message_ways(_gen,
                                              path,
                                              &_lang->messages,
                                              &_lang->message_ways)
               : -1;
    held = (held == 0) ? d_internal_desc_gen_check_messages(_gen,
                                                            _lang,
                                                            _keys)
                       : -1;
    held = ( (held == 0) &&
             (d_desc_gen_path(_gen,
                              path,
                              folder,
                              "core.lex") == 0) )
               ? d_desc_gen_text_lines(_gen,
                                       path,
                                       &_lang->lex)
               : -1;
    held = (held == 0) ? d_internal_desc_gen_own_frames(_gen,
                                                        folder,
                                                        _lang)
                       : -1;
    held = ( (held == 0) &&
             (d_desc_gen_path(_gen,
                              path,
                              folder,
                              "core.gram") == 0) )
               ? d_desc_gen_text_lines(_gen,
                                       path,
                                       &_lang->gram)
               : -1;
    held = (held == 0) ? d_desc_gen_write_pack_c(_gen,
                                                 _data,
                                                 _lang)
                       : -1;
    held = (held == 0) ? d_desc_gen_write_pack_h(_gen,
                                                 _lang)
                       : -1;

    return (held == 0) ? d_desc_gen_core_hpp(_gen,
                                             _lang)
                       : -1;
}

/**
 * @brief Makes every file, in gen_desc.py's order: the layout, each
 *        language's pack, tables and constructions, each language's
 *        questions, the specs, and each module's data; each word's concept
 *        checked first (DS136 B).
 *
 * @param[in,out] _gen   the run; the files kept.
 * @param[out]    _data  the tree's data.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_everything(
    struct dj_desc_gen*      _gen,
    struct dj_desc_gen_data* _data
)
{
    char                     res[D_DESC_GEN_PATH];  // filled before it is read
    char                     path[D_DESC_GEN_PATH];  // filled before it is read
    struct dj_desc_gen_array keys;  // filled before it is read
    size_t                   t    = 0u;
    int                      held = d_desc_gen_path(_gen,
                                                    res,
                                                    _gen->root,
                                                    D_DESC_GEN_RES);

    d_desc_gen_array_init(&keys,
                          sizeof(const char*));
    held = (held == 0) ? d_desc_gen_load(_gen,
                                         res,
                                         _data)
                       : -1;
    held = (held == 0) ? d_desc_gen_check_concepts(_gen,
                                                   res,
                                                   _data)
                       : -1;
    held = (held == 0) ? d_desc_gen_lay_out(_gen,
                                            _data)
                       : -1;
    held = (held == 0) ? d_desc_gen_write_layout_h(_gen,
                                                   _data)
                       : -1;
    held = (held == 0) ? d_desc_gen_write_layout_hpp(_gen,
                                                     _data)
                       : -1;
    held = (held == 0) ? d_desc_gen_engine_messages(_gen,
                                                    &keys)
                       : -1;

    // each language, in tag order: its pack, tables and constructions
    for (t = 0u;
         ( (held == 0) &&
           (t < _data->langs.count) );
         ++t)
    {
        held = d_internal_desc_gen_language(
            _gen,
            res,
            _data,
            (struct dj_desc_gen_lang*)d_desc_gen_at(&_data->langs,
                                                    t),
            &keys);
    }

    // each language's questions, where it has an elicit.def
    for (t = 0u;
         ( (held == 0) &&
           (t < _data->langs.count) );
         ++t)
    {
        const struct dj_desc_gen_lang* const lang = d_desc_gen_lang(_data,
                                                                    t);
        struct dj_desc_gen_text              rel  = { NULL, 0u, 0u, 0u };

        held = d_desc_gen_format(_gen,
                                 &rel,
                                 "%s/elicit.def",
                                 lang->tag);
        held = (held == 0) ? d_desc_gen_path(_gen,
                                             path,
                                             res,
                                             rel.data)
                           : -1;
        held = ( (held == 0) &&
                 (d_file_is_regular(path) != 0) )
                   ? d_desc_gen_write_elicit_c(_gen,
                                               lang,
                                               path)
                   : held;
    }

    held = (held == 0) ? d_desc_gen_write_specs(_gen) : -1;

    return (held == 0) ? d_desc_gen_write_module(_gen,
                                                 _data)
                       : -1;
}


//==============================================================================
// 3.  WRITING AND CHECKING
//==============================================================================

/**
 * @brief Whether a made file's text is what a file holds, the file read as
 *        Python's text mode reads it, "\r\n" and "\r" as "\n".
 *
 * @param[in,out] _gen   the run's memory.
 * @param[in]     _path  the file.
 * @param[in]     _file  the made file.
 * @return 1 where they are the same, else 0 (a file not there, not read,
 *         or not UTF-8 too).
 */
static
int
d_internal_desc_gen_same(
    struct dj_desc_gen*            _gen,
    const char*                    _path,
    const struct dj_desc_gen_file* _file
)
{
    char   why[D_DESC_GEN_WHY];  // filled before it is read
    char*  text = NULL;
    size_t size = 0u;
    int    same = 0;

    // read as text; a fault here is a difference, and not the run's
    memcpy(why,
           _gen->why,
           sizeof(why));
    same = ( (d_file_is_regular(_path) != 0)  &&
             (d_desc_gen_read(_gen,
                              _path,
                              &text,
                              &size) == 0)    &&
             (size == _file->size)            &&
             (memcmp(text,
                     _file->text,
                     size) == 0) );
    memcpy(_gen->why,
           why,
           sizeof(why));

    return same;
}

/**
 * @brief Writes a made file, its folder made where it is not there, its
 *        lines broken by "\n".
 *
 * @param[in,out] _gen   the run.
 * @param[in]     _path  the file.
 * @param[in]     _file  the made file.
 * @return 0, or -1 for a file not written, said.
 */
static
int
d_internal_desc_gen_write(
    struct dj_desc_gen*            _gen,
    char*                          _path,
    const struct dj_desc_gen_file* _file
)
{
    char* const slash = strrchr(_path,
                                '/');
    int         held  = 0;

    // its folder, made
    if (slash != NULL)
    {
        *slash = '\0';
        held   = d_dir_create_parents(_path,
                                      0755u);
        *slash = '/';
    }

    held = (held == 0) ? d_file_write_all(_path,
                                          _file->text,
                                          _file->size)
                       : -1;

    return (held == 0) ? 0 : d_desc_gen_fail(_gen,
                                             "%s: not written",
                                             _file->path);
}

/**
 * @brief Writes each made file, or only each that differs, or, to check,
 *        names each that differs.
 *
 * @param[in,out] _gen   the run.
 * @param[in]     _mode  0 to write each; 1 to check, writing nothing; 2 to
 *                       write each that differs.
 * @return 0; 1 where a file differs, checked; -1 for one not written, said.
 */
static
int
d_internal_desc_gen_files(
    struct dj_desc_gen* _gen,
    int                 _mode
)
{
    char   path[D_DESC_GEN_PATH];  // filled before it is read
    size_t i      = 0u;
    int    status = 0;

    // each made file, in order
    for (i = 0u;
         ( (status >= 0) &&
           (i < _gen->files.count) );
         ++i)
    {
        const struct dj_desc_gen_file* const file =
            (const struct dj_desc_gen_file*)d_desc_gen_at(&_gen->files,
                                                          i);

        // its path, past the room: refused
        if (d_desc_gen_path(_gen,
                            path,
                            _gen->root,
                            file->path) != 0)
        {
            return -1;
        }

        // the same, checked or updated: nothing to do
        if ( (_mode != 0) &&
             (d_internal_desc_gen_same(_gen,
                                       path,
                                       file) != 0) )
        {
            continue;
        }

        // checked: the difference named
        if (_mode == 1)
        {
            printf("differs: %s\n",
                   file->path);
            status = 1;

            continue;
        }

        status = (d_internal_desc_gen_write(_gen,
                                            path,
                                            file) == 0) ? status : -1;

        // written: said
        if (status >= 0)
        {
            printf("wrote %s\n",
                   file->path);
        }
    }

    return status;
}

/**
 * @brief The size of what --read's kind reads into: a message, a named list
 *        or a line.
 *
 * @param[in] _kind  the kind.
 * @return the size of one of its items.
 */
static
size_t
d_internal_desc_gen_read_size(
    const char* _kind
)
{
    size_t size = sizeof(struct dj_desc_gen_line);

    // messages and lists: their own items
    if (strcmp(_kind,
               "msg") == 0)
    {
        size = sizeof(struct dj_desc_gen_message);
    }
    else if (strcmp(_kind,
                    "lists") == 0)
    {
        size = sizeof(struct dj_desc_gen_named);
    }

    return size;
}

/**
 * @brief Reads a language's folder, or a rules file, as the generator does:
 *        the dimensions first; for rules, English's language before them.
 *
 * @param[in,out] _gen   the run.
 * @param[in]     _kind  language or rules.
 * @param[in]     _path  the language's folder, or the rules file.
 * @param[in,out] _data  the data read: its dimensions.
 * @param[out]    _lang  the language read.
 * @return 0 taken; else refused, said.
 */
static
int
d_internal_desc_gen_read_lang(
    struct dj_desc_gen*      _gen,
    const char*              _kind,
    const char*              _path,
    struct dj_desc_gen_data* _data,
    struct dj_desc_gen_lang* _lang
)
{
    char where[D_DESC_GEN_PATH];  // filled before it is read
    int  held = d_desc_gen_path(_gen,
                                where,
                                _gen->root,
                                D_DESC_GEN_RES "/features.dims");

    held = (held == 0) ? d_desc_gen_read_dims(_gen,
                                              where,
                                              &_data->dims)
                       : -1;

    // a language: its folder
    if ( (held == 0) &&
         (strcmp(_kind,
                 "language") == 0) )
    {
        held = d_desc_gen_read_language(_gen,
                                        _path,
                                        _data,
                                        _lang);
    }
    // rules: English's language, then the rules
    else if (held == 0)
    {
        held = d_desc_gen_path(_gen,
                               where,
                               _gen->root,
                               D_DESC_GEN_RES "/en");
        held = (held == 0) ? d_desc_gen_read_language(_gen,
                                                      where,
                                                      _data,
                                                      _lang)
                           : -1;
        held = (held == 0) ? d_desc_gen_read_rules(_gen,
                                                   _path,
                                                   _lang)
                           : -1;
    }

    return held;
}

/**
 * @brief Reads one file of a kind as the generator does (--read), and says
 *        "taken" or "refused: why"; for elicit, its logical lines instead.
 *
 * @param[in,out] _gen   the run.
 * @param[in]     _kind  dims, lists, msg, concepts, rules, language or
 *                       elicit.
 * @param[in]     _path  the file; for language, its folder.
 * @return 0 taken; 1 refused, said; -1 for a kind not known, said.
 */
static
int
d_internal_desc_gen_read_one(
    struct dj_desc_gen* _gen,
    const char*         _kind,
    const char*         _path
)
{
    struct dj_desc_gen_data  data;  // filled before it is read
    struct dj_desc_gen_lang  lang;  // filled before it is read
    struct dj_desc_gen_array out;  // filled before it is read
    size_t                   i    = 0u;
    int                      held = 0;

    memset(&data,
           0,
           sizeof(data));
    d_desc_gen_array_init(&data.dims,
                          sizeof(struct dj_desc_gen_dim));
    d_desc_gen_array_init(&out,
                          d_internal_desc_gen_read_size(_kind));

    // the kind's reader
    if (strcmp(_kind,
               "dims") == 0)
    {
        held = d_desc_gen_read_dims(_gen,
                                    _path,
                                    &data.dims);
    }
    else if ( (strcmp(_kind,
                      "language") == 0) ||
              (strcmp(_kind,
                      "rules") == 0) )
    {
        held = d_internal_desc_gen_read_lang(_gen,
                                             _kind,
                                             _path,
                                             &data,
                                             &lang);
    }
    else if (strcmp(_kind,
                    "lists") == 0)
    {
        held = d_desc_gen_read_lists(_gen,
                                     _path,
                                     &out);
    }
    else if (strcmp(_kind,
                    "msg") == 0)
    {
        held = d_desc_gen_read_messages(_gen,
                                        _path,
                                        &out);
    }
    else if (strcmp(_kind,
                    "concepts") == 0)
    {
        held = d_desc_gen_read_concepts(_gen,
                                        _path,
                                        &out);
    }
    else if (strcmp(_kind,
                    "elicit") == 0)
    {
        held = d_desc_gen_logical(_gen,
                                  _path,
                                  &out);

        // its logical lines, one a line
        for (i = 0u;
             ( (held == 0) &&
               (i < out.count) );
             ++i)
        {
            printf("%s\n",
                   ((const struct dj_desc_gen_line*)d_desc_gen_at(&out,
                                                                  i))->text);
        }

        return (held == 0) ? 0 : 1;
    }
    else
    {
        return d_desc_gen_fail(_gen,
                               "--read: no kind %s",
                               _kind);
    }

    // taken, or refused and why
    if (held == 0)
    {
        printf("taken\n");
    }
    else
    {
        printf("refused: %s\n",
               _gen->why);
    }

    return (held == 0) ? 0 : 1;
}


//==============================================================================
// 4.  THE RUN
//==============================================================================

/**
 * @brief Reads the command line: --root DIR (or --root=DIR), --check,
 *        --report, --selftest, --update.
 *
 * @param[in]  _argc   the arguments' count.
 * @param[in]  _argv   the arguments.
 * @param[out] _root   the root given, or ".".
 * @param[out] _flags  bit 0 --check, bit 1 --report, bit 2 --selftest,
 *                     bit 3 --update.
 * @param[out] _read   --read's kind and path, or NULLs.
 * @return 0, or -1 for an argument not known, said on standard output.
 */
static
int
d_internal_desc_gen_args(
    int          _argc,
    char**       _argv,
    const char** _root,
    unsigned*    _flags,
    const char** _read
)
{
    static const char* const flags[] =
    {
        "--check",
        "--report",
        "--selftest",
        "--update",
        NULL
    };
    int    i = 0;
    size_t k = 0u;

    *_root  = ".";
    *_flags = 0u;
    _read[0] = NULL;
    _read[1] = NULL;

    // each argument
    for (i = 1; i < _argc; ++i)
    {
        // --read KIND PATH
        if ( (strcmp(_argv[i],
                     "--read") == 0) &&
             (i + 2 < _argc) )
        {
            _read[0] = _argv[++i];
            _read[1] = _argv[++i];
            continue;
        }

        // --root DIR, --root=DIR
        if ( (strcmp(_argv[i],
                     "--root") == 0) &&
             (i + 1 < _argc) )
        {
            *_root = _argv[++i];
            continue;
        }

        if (strncmp(_argv[i],
                    "--root=",
                    7u) == 0)
        {
            *_root = _argv[i] + 7;
            continue;
        }

        // a flag
        for (k = 0u; flags[k] != NULL; ++k)
        {
            // this one
            if (strcmp(_argv[i],
                       flags[k]) == 0)
            {
                *_flags |= 1u << k;
                break;
            }
        }

        // not known: said, with the usage
        if (flags[k] == NULL)
        {
            printf("desc_gen: %s is not an argument; usage: desc_gen "
                   "[--root DIR] [--check | --update] [--report] "
                   "[--selftest]\n",
                   _argv[i]);

            return -1;
        }
    }

    return 0;
}

/*
main
  desc_gen: makes desc's data into C and C++, by the arguments. It exits 0;
1 for a file that differs, a self-test that does, or a file --read refuses;
2 for data not read or a file not written, said.
*/
int
main(
    int    _argc,
    char** _argv
)
{
    static struct dj_desc_gen gen = { 0 };
    struct dj_desc_gen_data   data;  // filled before it is read
    struct dj_desc_gen_text   report = { NULL, 0u, 0u, 0u };
    const char*               root   = NULL;
    const char*               read[2] = { NULL };
    unsigned                  flags  = 0u;
    int                       status = 0;

    memset(&data,
           0,
           sizeof(data));
    d_desc_gen_array_init(&gen.files,
                          sizeof(struct dj_desc_gen_file));

    // the arguments, and the root as a full path
    if ( (d_internal_desc_gen_args(_argc,
                                   _argv,
                                   &root,
                                   &flags,
                                   read) != 0) ||
         (d_path_resolve(root,
                         gen.root,
                         sizeof(gen.root)) == NULL) )
    {
        printf("desc_gen: %s: no such folder\n",
               (root != NULL) ? root : "");

        return 2;
    }

    // one file read, the self-test, the made files, or the report
    if (read[0] != NULL)
    {
        status = d_internal_desc_gen_read_one(&gen,
                                              read[0],
                                              read[1]);
    }
    else if ( (flags & 4u) != 0u)
    {
        status = d_desc_gen_selftest(&gen);
    }
    else
    {
        status = d_internal_desc_gen_everything(&gen,
                                                &data);
        status = ( (status == 0) &&
                   ( (flags & 2u) != 0u) )
                     ? d_desc_gen_report(&gen,
                                         &data,
                                         &report)
                     : status;

        // reported: printed
        if ( (status == 0) &&
             ( (flags & 2u) != 0u) )
        {
            printf("%s\n",
                   (report.data != NULL) ? report.data : "");
        }
        else if (status == 0)
        {
            status = d_internal_desc_gen_files(&gen,
                                               ( (flags & 1u) != 0u) ? 1
                                             : ( (flags & 8u) != 0u) ? 2
                                                                     : 0);
        }
    }

    // stopped: said
    if (status < 0)
    {
        printf("desc_gen: %s\n",
               gen.why);
        status = 2;
    }

    d_desc_gen_free(&gen);

    return status;
}
