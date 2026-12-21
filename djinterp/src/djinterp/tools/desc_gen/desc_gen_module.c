/*******************************************************************************
* djinterp [tools]                                             desc_gen_module.c
*
*   desc_gen's C for a module and for the specs, as gen_desc.py wrote it: a
* module's pack in each language that has it, its parts in it, and the names
* of its sentences (min_stack_desc_data.h and .c, for container.stack); and
* the ABNF specs a session holds a pack to, as lines (desc_specs_data.h and
* .c).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/tools/desc_gen/desc_gen_module.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.11
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../inc/djinterp/tools/desc_gen/desc_gen.h"  // corresponding header

// std
#include <string.h>  // strcmp, strlen, strncmp
// djinterp
#include "../../../../inc/djinterp/c/filesys/file_stat.h"  // d_file_exists


/*
TABLE OF CONTENTS
=================
1.  A MODULE
2.  ITS PACK
3.  THE SPECS
*/


//==============================================================================
// 1.  A MODULE
//==============================================================================

// D_DESC_GEN_RES
//   constant: where the languages are, under the root.
#define D_DESC_GEN_RES "res/desc"

// dj_internal_desc_gen_module
//   struct: a module's data: its domain (its files' stem), where its C goes,
// its C names' prefix, its sentences' constants' prefix, the language it is
// written in first, its C++ grammar header and namespace, and its name.
struct dj_internal_desc_gen_module
{
    const char* domain;
    const char* c;
    const char* prefix;
    const char* says;
    const char* first;
    const char* hpp;
    const char* ns;
    const char* what;
};

// dj_internal_desc_gen_modules
//   constant: the modules (gen_desc.py's MODULES).
static const struct dj_internal_desc_gen_module
    dj_internal_desc_gen_modules[] =
{
    {
        "container.stack",
        "src/djinterp/c/container/stack/min_stack_desc_data",
        "dj_internal_min_stack",
        "D_INTERNAL_MIN_STACK_SAY",
        "en",
        "inc/djinterp/cpp/container/stack/min_stack_desc_grammar.hpp",
        "stack",
        "min_stack"
    },
    {
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL
    }
};

/**
 * @brief A module's sentences' constants: each its key's place, then their
 *        count.
 *
 * @param[in,out] _gen   the run.
 * @param[in]     _mod   the module.
 * @param[in]     _keys  its sentences' keys (const char*).
 * @param[in,out] _out   the header's text.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_says(
    struct dj_desc_gen*                       _gen,
    const struct dj_internal_desc_gen_module* _mod,
    const struct dj_desc_gen_array*           _keys,
    struct dj_desc_gen_text*                  _out
)
{
    size_t i    = 0u;
    int    held = 0;

    // each sentence's constant, then their count
    for (i = 0u;
         ( (held == 0) &&
           (i <= _keys->count) );
         ++i)
    {
        struct dj_desc_gen_text name = { NULL, 0u, 0u, 0u };

        held = (i < _keys->count)
                   ? d_desc_gen_format(_gen,
                                       &name,
                                       "%s_%s",
                                       _mod->says,
                                       d_desc_gen_ident(_gen,
                                                        d_desc_gen_str(_keys,
                                                                       i),
                                                        1))
                   : d_desc_gen_format(_gen,
                                       &name,
                                       "%sS",
                                       _mod->says);
        held = (held == 0) ? d_desc_gen_line(_gen,
                                             _out,
                                             "#define %-44s %2luu",
                                             name.data,
                                             (unsigned long)i)
                           : -1;
    }

    return held;
}

/**
 * @brief A module's header: its sentences' constants, and its pack's
 *        struct and tables declared.
 *
 * @param[in,out] _gen   the run; the file kept.
 * @param[in]     _mod   the module.
 * @param[in]     _keys  its sentences' keys (const char*).
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_module_h(
    struct dj_desc_gen*                       _gen,
    const struct dj_internal_desc_gen_module* _mod,
    const struct dj_desc_gen_array*           _keys
)
{
    struct dj_desc_gen_text out           = { NULL, 0u, 0u, 0u };
    struct dj_desc_gen_text path          = { NULL, 0u, 0u, 0u };
    struct dj_desc_gen_text what          = { NULL, 0u, 0u, 0u };
    struct dj_desc_gen_text from          = { NULL, 0u, 0u, 0u };
    const char* const       base          = strrchr(_mod->c,
                                                    '/') + 1;
    const char*             guard         = NULL;
    const char*             paragraphs[2] = { NULL };
    int                     held          = d_desc_gen_format(_gen,
                                                              &path,
                                                              "%s.h",
                                                              _mod->c);

    guard = (held == 0) ? d_desc_gen_ident(_gen,
                                           path.data + 15,
                                           1)
                        : NULL;
    held  = (guard != NULL)
                ? d_desc_gen_format(_gen,
                                    &what,
                                    "%s's pack in each language desc has, "
                                    "and the names of its sentences: the "
                                    "tables %.*s.c reads.",
                                    _mod->what,
                                    (int)(strlen(base) - 5u),
                                    base)
                : -1;
    held  = (held == 0) ? d_desc_gen_format(_gen,
                                            &from,
                                            D_DESC_GEN_RES "/<tag>/%s.pack "
                                            "and its parts",
                                            _mod->domain)
                        : -1;
    paragraphs[0] = what.data;
    paragraphs[1] = (held == 0) ? d_desc_gen_generated(_gen,
                                                       from.data)
                                : NULL;
    held  = (paragraphs[1] != NULL) ? d_desc_gen_banner(_gen,
                                                        &out,
                                                        path.data,
                                                        paragraphs,
                                                        2u)
                                    : -1;
    held  = (held == 0)
                ? d_desc_gen_line(_gen,
                                  &out,
                                  "\n#ifndef DJINTERP_C_%s\n#define "
                                  "DJINTERP_C_%s 1\n\n// std\n#include "
                                  "<stddef.h>  // size_t\n\n// %s_*\n//   "
                                  "constants: what the module says besides "
                                  "what desc writes from terms, in\n// %s's "
                                  "order: each the index of its key.",
                                  guard,
                                  guard,
                                  _mod->says,
                                  _mod->domain)
                : -1;

    held  = (held == 0) ? d_internal_desc_gen_says(_gen,
                                                   _mod,
                                                   _keys,
                                                   &out)
                        : -1;

    held = (held == 0)
               ? d_desc_gen_line(_gen,
                                 &out,
                                 "\n// dj_internal_%s_tongue\n//   struct: "
                                 "the module's pack in one language, found "
                                 "by its language's tag:\n// its lines, "
                                 "NULL-ended, each part in it "
                                 "(desc_pack.abnf's pack-file).\nstruct "
                                 "dj_internal_%s_tongue\n{\n    const char*"
                                 "        tag;\n    const char* const* pack;"
                                 "\n};\n\n// %s_tongues\n//   constant: "
                                 "every built language's, ended by a NULL "
                                 "tag.\nextern const struct dj_internal_%s_"
                                 "tongue %s_tongues[];\n\n// %s_keys\n//   "
                                 "constant: each sentence's key in the "
                                 "pack's messages, by its constant.\nextern "
                                 "const char* const %s_keys[%sS];\n\n\n"
                                 "#endif  // DJINTERP_C_%s\n",
                                 _mod->what,
                                 _mod->what,
                                 _mod->prefix,
                                 _mod->what,
                                 _mod->prefix,
                                 _mod->prefix,
                                 _mod->prefix,
                                 _mod->says,
                                 guard)
               : -1;

    return (held == 0) ? d_desc_gen_add_file(_gen,
                                             path.data,
                                             &out)
                       : -1;
}


//==============================================================================
// 2.  ITS PACK
//==============================================================================

/**
 * @brief A file's lines as a pack holds them: split at each "\n", the
 *        empty text after a last "\n" left out.
 *
 * @param[in,out] _gen    the run.
 * @param[in]     _path   the file.
 * @param[out]    _lines  the lines (const char*), put at its end.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_part_lines(
    struct dj_desc_gen*       _gen,
    const char*               _path,
    struct dj_desc_gen_array* _lines
)
{
    const size_t first = _lines->count;
    const int    held  = d_desc_gen_raw_lines(_gen,
                                              _path,
                                              _lines);

    // the empty text after the last break left out
    if ( (held == 0)              &&
         (_lines->count > first)  &&
         (d_desc_gen_str(_lines,
                         _lines->count - 1u)[0] == '\0') )
    {
        _lines->count -= 1u;
    }

    return held;
}

/**
 * @brief Whether a pack's line names a part, as the pattern
 *        ^(lexicon|grammar|messages|corpus)[ \t]+([a-z0-9.\-]+)[ \t]*(#.*)?$
 *        reads it: the kind and the file.
 *
 * @param[in]  _line  the line.
 * @param[out] _kind  the kind's bytes.
 * @param[out] _file  where the file's name starts.
 * @param[out] _size  its bytes.
 * @return 1 where it names one, else 0.
 */
static
int
d_internal_desc_gen_part(
    const char* _line,
    size_t*     _kind,
    size_t*     _file,
    size_t*     _size
)
{
    static const char* const kinds[] =
    {
        "lexicon",
        "grammar",
        "messages",
        "corpus",
        NULL
    };
    size_t i  = 0u;
    size_t at = 0u;

    // a kind
    for (i = 0u; kinds[i] != NULL; ++i)
    {
        // this one
        if (strncmp(_line,
                    kinds[i],
                    strlen(kinds[i])) == 0)
        {
            break;
        }
    }

    // none, or no space or tab after it
    if ( (kinds[i] == NULL) ||
         ( (_line[strlen(kinds[i])] != ' ') &&
           (_line[strlen(kinds[i])] != '\t') ) )
    {
        return 0;
    }

    *_kind = strlen(kinds[i]);
    at     = *_kind;

    // spaces and tabs, then the file's name
    while ( (_line[at] == ' ') ||
            (_line[at] == '\t') )
    {
        ++at;
    }

    *_file = at;

    // its small letters, digits, dots and hyphens
    while ( ( (_line[at] >= 'a') &&
              (_line[at] <= 'z') )  ||
            ( (_line[at] >= '0') &&
              (_line[at] <= '9') )  ||
            (_line[at] == '.')      ||
            (_line[at] == '-') )
    {
        ++at;
    }

    *_size = at - *_file;

    // spaces and tabs, then the end or a comment
    while ( (_line[at] == ' ') ||
            (_line[at] == '\t') )
    {
        ++at;
    }

    return ( (*_size > 0u) &&
             ( (_line[at] == '\0') ||
               (_line[at] == '#') ) ) ? 1 : 0;
}

/**
 * @brief A module's pack as a session loads it (desc_pack.abnf's
 *        pack-file): its .pack's lines, each part it names put in its place
 *        as a part it holds, "== kind" and the file's lines.
 *
 * @param[in,out] _gen     the run.
 * @param[in]     _folder  the language's folder.
 * @param[in]     _domain  the module's domain.
 * @param[out]    _out     the lines (const char*), put at its end.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_pack_lines(
    struct dj_desc_gen*       _gen,
    const char*               _folder,
    const char*               _domain,
    struct dj_desc_gen_array* _out
)
{
    char                     path[D_DESC_GEN_PATH];  // filled before it is read
    struct dj_desc_gen_text  name   = { NULL, 0u, 0u, 0u };
    struct dj_desc_gen_array source;  // filled before it is read
    size_t                   i      = 0u;
    int                      held   = d_desc_gen_format(_gen,
                                                        &name,
                                                        "%s.pack",
                                                        _domain);

    d_desc_gen_array_init(&source,
                          sizeof(const char*));
    held = (held == 0) ? d_desc_gen_path(_gen,
                                         path,
                                         _folder,
                                         name.data)
                       : -1;
    held = (held == 0) ? d_internal_desc_gen_part_lines(_gen,
                                                        path,
                                                        &source)
                       : -1;

    // each line, or the part it names
    for (i = 0u;
         ( (held == 0) &&
           (i < source.count) );
         ++i)
    {
        const char* const       line  = d_desc_gen_str(&source,
                                                       i);
        struct dj_desc_gen_text head  = { NULL, 0u, 0u, 0u };
        struct dj_desc_gen_text file  = { NULL, 0u, 0u, 0u };
        size_t                  kind  = 0u;
        size_t                  at    = 0u;
        size_t                  size  = 0u;

        // a line of the pack's own
        if (d_internal_desc_gen_part(line,
                                     &kind,
                                     &at,
                                     &size) == 0)
        {
            held = d_desc_gen_push_str(_gen,
                                       _out,
                                       line);
            continue;
        }

        held = d_desc_gen_format(_gen,
                                 &head,
                                 "== %.*s",
                                 (int)kind,
                                 line);
        held = (held == 0) ? d_desc_gen_format(_gen,
                                               &file,
                                               "%.*s",
                                               (int)size,
                                               line + at)
                           : -1;
        held = (held == 0) ? d_desc_gen_push_str(_gen,
                                                 _out,
                                                 head.data)
                           : -1;
        held = (held == 0) ? d_desc_gen_path(_gen,
                                             path,
                                             _folder,
                                             file.data)
                           : -1;
        held = (held == 0) ? d_internal_desc_gen_part_lines(_gen,
                                                            path,
                                                            _out)
                           : -1;
    }

    return held;
}

/**
 * @brief Checks a language's .msg of a module against the first
 *        language's names: the same, in order.
 *
 * @param[in,out] _gen   the run.
 * @param[in]     _mod   the module.
 * @param[in]     _stem  the language's files' stem, the domain's.
 * @param[in]     _keys  the first language's names.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_same_keys(
    struct dj_desc_gen*                       _gen,
    const struct dj_internal_desc_gen_module* _mod,
    const char*                               _stem,
    const struct dj_desc_gen_array*           _keys
)
{
    struct dj_desc_gen_text  file = { NULL, 0u, 0u, 0u };
    struct dj_desc_gen_array msgs;  // filled before it is read
    size_t                   i    = 0u;
    int                      held = d_desc_gen_format(_gen,
                                                      &file,
                                                      "%s.msg",
                                                      _stem);

    d_desc_gen_array_init(&msgs,
                          sizeof(struct dj_desc_gen_message));
    held = (held == 0) ? d_desc_gen_read_messages(_gen,
                                                  file.data,
                                                  &msgs)
                       : -1;

    // names not the first language's: said
    for (i = 0u;
         ( (held == 0) &&
           (i <= msgs.count) );
         ++i)
    {
        held = ( (msgs.count == _keys->count) &&
                 ( (i == msgs.count) ||
                   (strcmp(((const struct dj_desc_gen_message*)d_desc_gen_at(
                                                                   &msgs,
                                                                   i))->key,
                           d_desc_gen_str(_keys,
                                          i)) == 0) ) )
                   ? 0
                   : d_desc_gen_fail(_gen,
                                     "%s.msg: its names are not %s's",
                                     d_desc_gen_rel(_gen,
                                                    _stem),
                                     _mod->first);
    }

    return held;
}

/**
 * @brief A language's pack of a module, where its folder has the module's
 *        .pack: its .msg's names checked against the first language's, and
 *        its lines put in the module's C.
 *
 * @param[in,out] _gen     the run.
 * @param[in]     _mod     the module.
 * @param[in]     _lang    the language.
 * @param[in]     _keys    the first language's names.
 * @param[in,out] _out     the module's C.
 * @param[out]    _has     1 where the language has the pack.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_tongue(
    struct dj_desc_gen*                       _gen,
    const struct dj_internal_desc_gen_module* _mod,
    const struct dj_desc_gen_lang*            _lang,
    const struct dj_desc_gen_array*           _keys,
    struct dj_desc_gen_text*                  _out,
    int*                                      _has
)
{
    // folder: filled before it is read
    char                     folder[D_DESC_GEN_PATH];
    char                     stem[D_DESC_GEN_PATH];  // filled before it is read
    struct dj_desc_gen_text  file = { NULL, 0u, 0u, 0u };
    struct dj_desc_gen_array lines;  // filled before it is read
    const char* const        knob = d_desc_gen_upper(_gen,
                                                     _lang->name,
                                                     _lang->tag);
    size_t                   i    = 0u;
    int                      held = d_desc_gen_path(_gen,
                                                    folder,
                                                    _gen->root,
                                                    D_DESC_GEN_RES);

    d_desc_gen_array_init(&lines,
                          sizeof(const char*));
    held = (held == 0) ? d_desc_gen_path(_gen,
                                         folder,
                                         folder,
                                         _lang->tag)
                       : -1;
    held = (held == 0) ? d_desc_gen_path(_gen,
                                         stem,
                                         folder,
                                         _mod->domain)
                       : -1;
    held = (held == 0) ? d_desc_gen_format(_gen,
                                           &file,
                                           "%s.pack",
                                           stem)
                       : -1;
    *_has = ( (held == 0) &&
              (d_file_exists(file.data) != 0) ) ? 1 : 0;

    // no pack in this language, or refused
    if ( (held != 0) ||
         (*_has == 0) )
    {
        return held;
    }

    held = d_internal_desc_gen_same_keys(_gen,
                                         _mod,
                                         stem,
                                         _keys);

    held = ( (held == 0) &&
             (knob != NULL) )
               ? d_desc_gen_line(_gen,
                                 _out,
                                 "\n#if D_CFG_DESC_%s\nstatic const char* "
                                 "const %s_%s_pack[] =\n{",
                                 knob,
                                 _mod->prefix,
                                 _lang->tag)
               : -1;
    held = (held == 0) ? d_internal_desc_gen_pack_lines(_gen,
                                                        folder,
                                                        _mod->domain,
                                                        &lines)
                       : -1;

    // each line of the pack
    for (i = 0u;
         ( (held == 0) &&
           (i < lines.count) );
         ++i)
    {
        held = d_desc_gen_line(_gen,
                               _out,
                               "    %s,",
                               d_desc_gen_c_string(_gen,
                                                   d_desc_gen_str(&lines,
                                                                  i)));
    }

    return (held == 0) ? d_desc_gen_line(_gen,
                                         _out,
                                         "    NULL\n};\n#endif  // "
                                         "D_CFG_DESC_%s",
                                         knob)
                       : -1;
}

/**
 * @brief Each language's pack of a module, where it has one, put in the
 *        module's C, and its row put in the languages' table.
 *
 * @param[in,out] _gen    the run.
 * @param[in]     _data   the tree's data.
 * @param[in]     _mod    the module.
 * @param[in]     _keys   its sentences' keys.
 * @param[in,out] _out    the module's C.
 * @param[in,out] _table  the languages' table.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_tongues(
    struct dj_desc_gen*                       _gen,
    const struct dj_desc_gen_data*            _data,
    const struct dj_internal_desc_gen_module* _mod,
    const struct dj_desc_gen_array*           _keys,
    struct dj_desc_gen_text*                  _out,
    struct dj_desc_gen_text*                  _table
)
{
    struct dj_desc_gen_array order;  // filled before it is read
    size_t                   i    = 0u;
    int                      held = 0;

    d_desc_gen_array_init(&order,
                          sizeof(size_t));
    held = d_desc_gen_built(_gen,
                            _data,
                            _mod->first,
                            &order);

    // each language's pack, where it has one, and its row
    for (i = 0u;
         ( (held == 0) &&
           (i < order.count) );
         ++i)
    {
        const struct dj_desc_gen_lang* const lang =
            d_desc_gen_lang(_data,
                            *(const size_t*)d_desc_gen_at(&order,
                                                          i));
        const char* const knob = d_desc_gen_upper(_gen,
                                                  lang->name,
                                                  lang->tag);
        int               has  = 0;

        held = (knob != NULL) ? d_internal_desc_gen_tongue(_gen,
                                                           _mod,
                                                           lang,
                                                           _keys,
                                                           _out,
                                                           &has)
                              : -1;
        held = ( (held == 0) &&
                 (has != 0) )
                   ? d_desc_gen_line(_gen,
                                     _table,
                                     "#if D_CFG_DESC_%s\n    { %s, %s_%s_pack "
                                     "},\n#endif  // D_CFG_DESC_%s",
                                     knob,
                                     d_desc_gen_c_string(_gen,
                                                         lang->tag),
                                     _mod->prefix,
                                     lang->tag,
                                     knob)
                   : held;
    }

    return held;
}

/**
 * @brief A module's C: its pack in each language that has it, the first's
 *        first, the languages' table, and its sentences' keys.
 *
 * @param[in,out] _gen   the run; the file kept.
 * @param[in]     _data  the tree's data.
 * @param[in]     _mod   the module.
 * @param[in]     _keys  its sentences' keys (const char*).
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_module_c(
    struct dj_desc_gen*                       _gen,
    const struct dj_desc_gen_data*            _data,
    const struct dj_internal_desc_gen_module* _mod,
    const struct dj_desc_gen_array*           _keys
)
{
    struct dj_desc_gen_text  out           = { NULL, 0u, 0u, 0u };
    struct dj_desc_gen_text  path          = { NULL, 0u, 0u, 0u };
    struct dj_desc_gen_text  what          = { NULL, 0u, 0u, 0u };
    struct dj_desc_gen_text  from          = { NULL, 0u, 0u, 0u };
    struct dj_desc_gen_text  table         = { NULL, 0u, 0u, 0u };
    const char*              paragraphs[2] = { NULL };
    int                      held          = d_desc_gen_format(_gen,
                                                               &path,
                                                               "%s.c",
                                                               _mod->c);

    held = (held == 0) ? d_desc_gen_format(_gen,
                                           &what,
                                           "%s's pack in each language desc "
                                           "has, its parts in it, and its "
                                           "sentences' keys.",
                                           _mod->what)
                       : -1;
    held = (held == 0) ? d_desc_gen_format(_gen,
                                           &from,
                                           D_DESC_GEN_RES "/<tag>/%s.pack "
                                           "and its parts",
                                           _mod->domain)
                       : -1;
    paragraphs[0] = what.data;
    paragraphs[1] = (held == 0) ? d_desc_gen_generated(_gen,
                                                       from.data)
                                : NULL;
    held = (paragraphs[1] != NULL) ? d_desc_gen_banner(_gen,
                                                       &out,
                                                       path.data,
                                                       paragraphs,
                                                       2u)
                                   : -1;
    held = (held == 0)
               ? d_desc_gen_line(_gen,
                                 &out,
                                 "#include \"./%s.h\"  // corresponding "
                                 "header\n#include \"../../../../../inc/"
                                 "djinterp/config/c/desc/"
                                 "cfg_desc_session.h\"  // D_CFG_DESC_*\n",
                                 strrchr(_mod->c,
                                         '/') + 1)
               : -1;
    held = (held == 0) ? d_desc_gen_line(_gen,
                                         &table,
                                         "\nconst struct dj_internal_%s_"
                                         "tongue %s_tongues[] =\n{",
                                         _mod->what,
                                         _mod->prefix)
                       : -1;
    held = (held == 0) ? d_internal_desc_gen_tongues(_gen,
                                                     _data,
                                                     _mod,
                                                     _keys,
                                                     &out,
                                                     &table)
                       : -1;
    held = (held == 0) ? d_desc_gen_line(_gen,
                                         &out,
                                         "%s\n    { NULL, NULL }\n};\n\n"
                                         "const char* const %s_keys[%sS] =\n{",
                                         table.data,
                                         _mod->prefix,
                                         _mod->says)
                       : -1;
    held = (held == 0) ? d_desc_gen_c_strings(_gen,
                                              &out,
                                              _keys,
                                              0)
                       : -1;
    held = (held == 0) ? d_desc_gen_line(_gen,
                                         &out,
                                         "};\n")
                       : -1;

    return (held == 0) ? d_desc_gen_add_file(_gen,
                                             path.data,
                                             &out)
                       : -1;
}

/*
d_desc_gen_write_module
  Makes each module's data: its sentences' names and keys (the .h) and, for each
language that has its pack, the pack it loads (desc_pack.h), its parts in it;
and its C++ grammar header.
*/
int
d_desc_gen_write_module(
    struct dj_desc_gen*            _gen,
    const struct dj_desc_gen_data* _data
)
{
    const struct dj_internal_desc_gen_module* mod  = NULL;
    int                                       held = 0;

    // each module
    for (mod = dj_internal_desc_gen_modules;
         ( (held == 0) &&
           (mod->domain != NULL) );
         ++mod)
    {
        // path: filled before it is read
        char                     path[D_DESC_GEN_PATH];
        struct dj_desc_gen_text  rel  = { NULL, 0u, 0u, 0u };
        struct dj_desc_gen_array msgs;  // filled before it is read
        struct dj_desc_gen_array keys;  // filled before it is read
        size_t                   i    = 0u;

        d_desc_gen_array_init(&msgs,
                              sizeof(struct dj_desc_gen_message));
        d_desc_gen_array_init(&keys,
                              sizeof(const char*));
        held = d_desc_gen_format(_gen,
                                 &rel,
                                 D_DESC_GEN_RES "/%s/%s.msg",
                                 mod->first,
                                 mod->domain);
        held = (held == 0) ? d_desc_gen_path(_gen,
                                             path,
                                             _gen->root,
                                             rel.data)
                           : -1;
        held = (held == 0) ? d_desc_gen_read_messages(_gen,
                                                      path,
                                                      &msgs)
                           : -1;

        // its keys
        for (i = 0u;
             ( (held == 0) &&
               (i < msgs.count) );
             ++i)
        {
            held = d_desc_gen_push_str(
                _gen,
                &keys,
                ((const struct dj_desc_gen_message*)d_desc_gen_at(&msgs,
                                                                  i))->key);
        }

        held = (held == 0) ? d_internal_desc_gen_module_h(_gen,
                                                          mod,
                                                          &keys)
                           : -1;
        held = (held == 0) ? d_internal_desc_gen_module_c(_gen,
                                                          _data,
                                                          mod,
                                                          &keys)
                           : -1;
        held = (held == 0) ? d_desc_gen_module_hpp(_gen,
                                                   _data,
                                                   mod->first,
                                                   mod->domain,
                                                   mod->hpp,
                                                   mod->ns,
                                                   mod->what)
                           : -1;
    }

    return held;
}


//==============================================================================
// 3.  THE SPECS
//==============================================================================

// D_DESC_GEN_SPECS
//   constant: where the specs are, under the root.
#define D_DESC_GEN_SPECS "res/abnf/desc"

// dj_internal_desc_gen_spec
//   struct: a spec whose reader holds a pack to it (L48 B, L49 A): its
// format, the rule its file is, and its file.
struct dj_internal_desc_gen_spec
{
    const char* format;
    const char* start;
    const char* file;
};

// dj_internal_desc_gen_specs
//   constant: the specs, the pack's own first, then its parts'.
static const struct dj_internal_desc_gen_spec dj_internal_desc_gen_specs[] =
{
    { "pack",   "pack-file",   "desc_pack.abnf"   },
    { "lex",    "lex-file",    "desc_lex.abnf"    },
    { "gram",   "gram-file",   "desc_gram.abnf"   },
    { "msg",    "msg-file",    "desc_msg.abnf"    },
    { "corpus", "corpus-file", "desc_corpus.abnf" },
    { NULL,     NULL,          NULL               }
};

/**
 * @brief Makes desc_specs_data.h: the spec's struct, and the specs'
 *        table, declared.
 *
 * @param[in,out] _gen  the run; the file kept.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_specs_h(
    struct dj_desc_gen* _gen
)
{
    struct dj_desc_gen_text out           = { NULL, 0u, 0u, 0u };
    const char*             paragraphs[2] = { NULL };
    int                     held          = 0;

    paragraphs[0] = "The ABNF specs a session holds a pack to (desc_pack.h): "
                    "the pack's own and its parts', each as the lines of its "
                    "text, which desc_pack.c makes a reader of when a pack's "
                    "text is first read (L48 B, L49 A).";
    paragraphs[1] = d_desc_gen_generated(_gen,
                                         D_DESC_GEN_SPECS "/desc_{pack,lex,"
                                         "gram,msg,corpus}.abnf");
    held          = (paragraphs[1] != NULL)
                        ? d_desc_gen_banner(_gen,
                                            &out,
                                            "src/djinterp/c/desc/"
                                            "desc_specs_data.h",
                                            paragraphs,
                                            2u)
                        : -1;
    held          = (held == 0)
                        ? d_desc_gen_line(_gen,
                                          &out,
                                          "\n#ifndef DJINTERP_C_DESC_DESC_"
                                          "SPECS_DATA_H\n#define DJINTERP_C_"
                                          "DESC_DESC_SPECS_DATA_H 1\n\n// "
                                          "std\n#include <stddef.h>  // NULL"
                                          "\n\n// dj_internal_desc_spec\n//"
                                          "   struct: a spec: the format it "
                                          "is of, the rule a file of it is, "
                                          "and its\n// lines, NULL-ended.\n"
                                          "struct dj_internal_desc_spec\n{\n"
                                          "    const char*          format;\n"
                                          "    const char*          start;\n"
                                          "    const char* const*   lines;\n"
                                          "};\n\n// dj_internal_desc_specs\n"
                                          "//   constant: every spec a pack "
                                          "is read by, the pack's first, "
                                          "ended by a NULL\n// format.\n"
                                          "extern const struct "
                                          "dj_internal_desc_spec "
                                          "dj_internal_desc_specs[];\n\n\n"
                                          "#endif  // DJINTERP_C_DESC_DESC_"
                                          "SPECS_DATA_H\n")
                        : -1;

    return (held == 0) ? d_desc_gen_add_file(_gen,
                                             "src/djinterp/c/desc/"
                                             "desc_specs_data.h",
                                             &out)
                       : -1;
}

/**
 * @brief Puts a spec's table: each of its lines but its comment lines (a
 *        line whose first mark is ;), which the readers made from them skip
 *        anyway, and its blank lines at its end.
 *
 * @param[in,out] _gen   the run.
 * @param[in]     _spec  the spec.
 * @param[in,out] _out   the C.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_spec(
    struct dj_desc_gen*                     _gen,
    const struct dj_internal_desc_gen_spec* _spec,
    struct dj_desc_gen_text*                _out
)
{
    char                     path[D_DESC_GEN_PATH];  // filled before it is read
    struct dj_desc_gen_text  rel   = { NULL, 0u, 0u, 0u };
    struct dj_desc_gen_array raw;  // filled before it is read
    size_t                   last  = 0u;
    size_t                   i     = 0u;
    int                      held  = d_desc_gen_format(_gen,
                                                       &rel,
                                                       D_DESC_GEN_SPECS "/%s",
                                                       _spec->file);

    d_desc_gen_array_init(&raw,
                          sizeof(const char*));
    held = (held == 0) ? d_desc_gen_path(_gen,
                                         path,
                                         _gen->root,
                                         rel.data)
                       : -1;
    held = (held == 0) ? d_desc_gen_raw_lines(_gen,
                                              path,
                                              &raw)
                       : -1;

    // the last line kept: past the last that is not blank and not a comment
    for (i = 0u;
         ( (held == 0) &&
           (i < raw.count) );
         ++i)
    {
        const char* const line = d_desc_gen_str(&raw,
                                                i);
        const char* const bare = d_desc_gen_strip(_gen,
                                                  line,
                                                  1,
                                                  1);

        held = (bare != NULL) ? 0 : -1;
        last = ( (held == 0)       &&
                 (line[0] != ';')  &&
                 (bare[0] != '\0') ) ? (i + 1u) : last;
    }

    held = (held == 0) ? d_desc_gen_line(_gen,
                                         _out,
                                         "// %s\nstatic const char* const "
                                         "dj_internal_desc_spec_%s[] =\n{",
                                         _spec->file,
                                         _spec->format)
                       : -1;

    // each line kept but the comments
    for (i = 0u;
         ( (held == 0) &&
           (i < last) );
         ++i)
    {
        const char* const line = d_desc_gen_str(&raw,
                                                i);

        held = (line[0] != ';') ? d_desc_gen_line(_gen,
                                                  _out,
                                                  "    %s,",
                                                  d_desc_gen_c_string(_gen,
                                                                      line))
                                : 0;
    }

    return (held == 0) ? d_desc_gen_line(_gen,
                                         _out,
                                         "    NULL\n};\n")
                       : -1;
}

/*
d_desc_gen_write_specs
  Makes desc_specs_data.h and .c: the specs a session reads a pack by, as lines.
*/
int
d_desc_gen_write_specs(
    struct dj_desc_gen* _gen
)
{
    const struct dj_internal_desc_gen_spec* spec          = NULL;
    struct dj_desc_gen_text                 out           = { 0 };
    const char*                             paragraphs[2] = { NULL };
    int                                     held          = 0;

    // the header first
    held = d_internal_desc_gen_specs_h(_gen);

    paragraphs[0] = "The ABNF specs a session holds a pack to, as lines.";
    paragraphs[1] = (held == 0)
                        ? d_desc_gen_generated(_gen,
                                               D_DESC_GEN_SPECS "/desc_{pack,"
                                               "lex,gram,msg,corpus}.abnf")
                        : NULL;
    held = (paragraphs[1] != NULL) ? d_desc_gen_banner(_gen,
                                                       &out,
                                                       "src/djinterp/c/desc/"
                                                       "desc_specs_data.c",
                                                       paragraphs,
                                                       2u)
                                   : -1;
    held = (held == 0) ? d_desc_gen_line(_gen,
                                         &out,
                                         "#include \"./desc_specs_data.h\"  "
                                         "// corresponding header\n")
                       : -1;

    // each spec's lines
    for (spec = dj_internal_desc_gen_specs;
         ( (held == 0) &&
           (spec->format != NULL) );
         ++spec)
    {
        held = d_internal_desc_gen_spec(_gen,
                                        spec,
                                        &out);
    }

    held = (held == 0) ? d_desc_gen_line(_gen,
                                         &out,
                                         "const struct dj_internal_desc_spec "
                                         "dj_internal_desc_specs[] =\n{")
                       : -1;

    // each spec's row
    for (spec = dj_internal_desc_gen_specs;
         ( (held == 0) &&
           (spec->format != NULL) );
         ++spec)
    {
        held = d_desc_gen_line(_gen,
                               &out,
                               "    { %s, %s, dj_internal_desc_spec_%s },",
                               d_desc_gen_c_string(_gen,
                                                   spec->format),
                               d_desc_gen_c_string(_gen,
                                                   spec->start),
                               spec->format);
    }

    held = (held == 0) ? d_desc_gen_line(_gen,
                                         &out,
                                         "    { NULL, NULL, NULL }\n};\n")
                       : -1;

    return (held == 0) ? d_desc_gen_add_file(_gen,
                                             "src/djinterp/c/desc/"
                                             "desc_specs_data.c",
                                             &out)
                       : -1;
}
