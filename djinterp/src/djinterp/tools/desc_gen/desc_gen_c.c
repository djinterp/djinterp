/*******************************************************************************
* djinterp [tools]                                                  desc_gen_c.c
*
*   desc_gen's C, as gen_desc.py wrote it: the feature layout
* (desc_layout.h), and each language's data - its pack (desc_<tag>_data.c),
* the tables its functions read declared (desc_<tag>_data.h), and its word
* form's questions (desc_<tag>_elicit_data.c).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/tools/desc_gen/desc_gen_c.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.11
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../inc/djinterp/tools/desc_gen/desc_gen.h"  // corresponding header

// std
#include <string.h>  // strchr, strcmp, strlen


/*
TABLE OF CONTENTS
=================
1.  PIECES
2.  THE LAYOUT
3.  A LANGUAGE'S PACK
4.  ITS TABLES AND QUESTIONS
*/


//==============================================================================
// 1.  PIECES
//==============================================================================

// D_DESC_GEN_RES
//   constant: where the languages are, under the root.
#define D_DESC_GEN_RES "res/desc"

/*
d_desc_gen_lines
  Puts lines, a NULL-ended list of them, in a text.
*/
int
d_desc_gen_lines(
    struct dj_desc_gen*      _gen,
    struct dj_desc_gen_text* _out,
    const char* const*       _lines
)
{
    size_t i    = 0u;
    int    held = 0;

    // each line
    for (i = 0u;
         ( (held == 0) &&
           (_lines[i] != NULL) );
         ++i)
    {
        held = d_desc_gen_line(_gen,
                               _out,
                               "%s",
                               _lines[i]);
    }

    return held;
}

/**
 * @brief A dimension's name in capitals.
 *
 * @param[in,out] _gen  the run's memory.
 * @param[in]     _dim  the dimension.
 * @return the name, or NULL, said.
 */
static
const char*
d_internal_desc_gen_dim_upper(
    struct dj_desc_gen*           _gen,
    const struct dj_desc_gen_dim* _dim
)
{
    return d_desc_gen_upper(_gen,
                            _dim->name,
                            D_DESC_GEN_RES "/features.dims");
}

/**
 * @brief The languages in build order, English first, each "tag (Name)",
 *        joined by ", ".
 *
 * @param[in,out] _gen    the run's memory.
 * @param[in]     _data   the tree's data.
 * @param[in]     _order  the build order (size_t).
 * @return the text, or NULL for no memory, said.
 */
static
const char*
d_internal_desc_gen_names(
    struct dj_desc_gen*             _gen,
    const struct dj_desc_gen_data*  _data,
    const struct dj_desc_gen_array* _order
)
{
    struct dj_desc_gen_text text = { NULL, 0u, 0u, 0u };
    size_t                  i    = 0u;
    int                     held = d_desc_gen_put(_gen,
                                                  &text,
                                                  "",
                                                  0u);

    // each language
    for (i = 0u;
         ( (held == 0) &&
           (i < _order->count) );
         ++i)
    {
        const struct dj_desc_gen_lang* const lang =
            d_desc_gen_lang(_data,
                            *(const size_t*)d_desc_gen_at(_order,
                                                          i));

        held = d_desc_gen_format(_gen,
                                 &text,
                                 (i > 0u) ? ", %s (%s)" : "%s (%s)",
                                 lang->tag,
                                 lang->name);
    }

    return (held == 0) ? text.data : NULL;
}


//==============================================================================
// 2.  THE LAYOUT
//==============================================================================

/**
 * @brief desc_layout.h's banner and head: its includes, and the layout's
 *        report in a comment.
 *
 * @param[in,out] _gen    the run.
 * @param[in]     _data   the tree's data.
 * @param[in]     _order  the build order.
 * @param[out]    _out    the file's text.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_layout_head(
    struct dj_desc_gen*             _gen,
    const struct dj_desc_gen_data*  _data,
    const struct dj_desc_gen_array* _order,
    struct dj_desc_gen_text*        _out
)
{
    static const char* const head[] =
    {
        "",
        "#ifndef DJINTERP_C_DESC_LAYOUT_H",
        "#define DJINTERP_C_DESC_LAYOUT_H 1",
        "",
        "// re_std",
        "#include \"../../../re_std/c/cstdint/dstdint.h\"  // uint8_t ... "
        "uint64_t",
        "// djinterp",
        "#include \"../../config/c/desc/cfg_desc_session.h\"  // D_CFG_DESC_*",
        "",
        "",
        "/*",
        NULL
    };
    struct dj_desc_gen_text generated = { NULL, 0u, 0u, 0u };
    const char*             paragraphs[8] = { NULL };
    const char* const       names     = d_internal_desc_gen_names(_gen,
                                                                  _data,
                                                                  _order);
    int                     held      = d_desc_gen_format(
        _gen,
        &generated,
        "%s The layout is a function of the languages built "
        "(D_CFG_DESC_*): it is made for every language desc has.",
        d_desc_gen_generated(_gen,
                             D_DESC_GEN_RES "/features.dims and each "
                             "language's language.def"));

    paragraphs[0] = "desc's feature layout: where each grammatical dimension "
                    "sits in a word's features, and each language's word. A "
                    "dimension sits at one place, coded one way, in every "
                    "language that has it; the commonest are placed first, "
                    "at the word's low octets; and a language's word is the "
                    "octets that hold its own dimensions. A dimension no "
                    "built language has is 0, as are its values, so code "
                    "that names it compiles and finds it never said.";
    paragraphs[1] = generated.data;
    paragraphs[2] = "HOW TO USE";
    paragraphs[3] = "desc_lexicon.h includes it; a word's dimension is "
                    "D_DESC_FEATURE_<DIMENSION>, its values "
                    "D_DESC_FEATURE_<VALUE>, and a language's word "
                    "D_DESC_<TAG>_FIELDS with its high and low bits "
                    "(D_DESC_AGREE). The engine holds every word in a "
                    "dj_desc_features.";
    paragraphs[4] = "OPTIONS";
    paragraphs[5] = "None.";
    paragraphs[6] = "CONFIGURATION";
    paragraphs[7] = "D_CFG_DESC_FEATURE_BITS (cfg_desc_session.h), 32 or 64: "
                    "the engine's word, by default the narrowest that holds "
                    "each built language's (D_DESC_FEATURE_BITS_NEEDED); a "
                    "build that sets it narrower is refused. The generator "
                    "reads the languages under " D_DESC_GEN_RES ", and "
                    "refuses a language whose word needs more than 64 bits.";
    held = ( (held == 0) &&
             (names != NULL) ) ? d_desc_gen_banner(_gen,
                                                   _out,
                                                   "inc/djinterp/c/desc/"
                                                   "desc_layout.h",
                                                   paragraphs,
                                                   8u)
                               : -1;
    held = (held == 0) ? d_desc_gen_lines(_gen,
                                          _out,
                                          head)
                       : -1;
    held = (held == 0) ? d_desc_gen_line(_gen,
                                         _out,
                                         "THE LAYOUT, for %s",
                                         names)
                       : -1;
    held = (held == 0) ? d_desc_gen_line(_gen,
                                         _out,
                                         "")
                       : -1;
    held = (held == 0) ? d_desc_gen_report(_gen,
                                           _data,
                                           _out)
                       : -1;

    return held;
}

/**
 * @brief desc_layout.h's first section: each dimension's number, and
 *        whether a built language has it.
 *
 * @param[in,out] _gen   the run.
 * @param[in]     _data  the tree's data.
 * @param[out]    _out   the file's text.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_layout_dims(
    struct dj_desc_gen*            _gen,
    const struct dj_desc_gen_data* _data,
    struct dj_desc_gen_text*       _out
)
{
    static const char* const head[] =
    {
        "*/",
        "",
        "",
        NULL
    };
    static const char* const notes[] =
    {
        "",
        "// D_DESC_DIMENSION_*",
        "//   constants: each dimension's number, the registry's order; a "
        "language's",
        "// layout lists each one's bits by it (dj_desc_layout).",
        NULL
    };
    static const char* const has[] =
    {
        "",
        "// D_DESC_HAS_*",
        "//   constants: 1 when a built language has the dimension.",
        NULL
    };
    size_t i    = 0u;
    int    held = d_desc_gen_lines(_gen,
                                   _out,
                                   head);

    held = (held == 0) ? d_desc_gen_rule_line(_gen,
                                              _out,
                                              "1.  THE DIMENSIONS")
                       : -1;
    held = (held == 0) ? d_desc_gen_lines(_gen,
                                          _out,
                                          notes)
                       : -1;

    // each dimension's number, then their count
    for (i = 0u;
         ( (held == 0) &&
           (i <= _data->dims.count) );
         ++i)
    {
        struct dj_desc_gen_text name = { NULL, 0u, 0u, 0u };

        held = (i < _data->dims.count)
                   ? d_desc_gen_format(_gen,
                                       &name,
                                       "D_DESC_DIMENSION_%s",
                                       d_internal_desc_gen_dim_upper(
                                           _gen,
                                           d_desc_gen_dim(_data,
                                                          i)))
                   : d_desc_gen_format(_gen,
                                       &name,
                                       "D_DESC_DIMENSIONS");
        held = (held == 0) ? d_desc_gen_line(_gen,
                                             _out,
                                             "#define %-36s %2luu",
                                             name.data,
                                             (unsigned long)i)
                           : -1;
    }

    held = (held == 0) ? d_desc_gen_lines(_gen,
                                          _out,
                                          has)
                       : -1;

    // whether a built language has each
    for (i = 0u;
         ( (held == 0) &&
           (i < _data->dims.count) );
         ++i)
    {
        struct dj_desc_gen_text name = { NULL, 0u, 0u, 0u };

        held = d_desc_gen_format(_gen,
                                 &name,
                                 "D_DESC_HAS_%s",
                                 d_internal_desc_gen_dim_upper(
                                     _gen,
                                     d_desc_gen_dim(_data,
                                                    i)));
        held = (held == 0) ? d_desc_gen_line(_gen,
                                             _out,
                                             "#define %-36s %2d",
                                             name.data,
                                             _data->places[i].placed)
                           : -1;
    }

    return held;
}

/**
 * @brief One dimension's lines of desc_layout.h's second section: its
 *        languages, its bits, and each value its width reaches.
 *
 * @param[in,out] _gen   the run.
 * @param[in]     _data  the tree's data.
 * @param[in]     _d     the dimension.
 * @param[out]    _out   the file's text.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_layout_dim(
    struct dj_desc_gen*            _gen,
    const struct dj_desc_gen_data* _data,
    size_t                         _d,
    struct dj_desc_gen_text*       _out
)
{
    const struct dj_desc_gen_dim* const   dim   = d_desc_gen_dim(_data,
                                                                 _d);
    const struct dj_desc_gen_place* const place = &_data->places[_d];
    struct dj_desc_gen_text               who   = { NULL, 0u, 0u, 0u };
    struct dj_desc_gen_text               name  = { NULL, 0u, 0u, 0u };
    const unsigned                        width = place->placed ? place->width
                                                                : 0u;
    const unsigned                        shift = place->placed ? place->shift
                                                                : 0u;
    size_t                                i     = 0u;
    int                                   held  = d_desc_gen_put(_gen,
                                                                 &who,
                                                                 "",
                                                                 0u);

    // its languages, or none
    for (i = 0u;
         ( (held == 0) &&
           (i < place->users.count) );
         ++i)
    {
        held = d_desc_gen_format(
            _gen,
            &who,
            (i > 0u) ? ", %s" : "%s",
            d_desc_gen_lang(_data,
                            *(const size_t*)d_desc_gen_at(&place->users,
                                                          i))->tag);
    }

    held = (held == 0) ? d_desc_gen_format(_gen,
                                           &name,
                                           "D_DESC_FEATURE_%s",
                                           d_internal_desc_gen_dim_upper(_gen,
                                                                         dim))
                       : -1;
    held = (held == 0)
               ? d_desc_gen_line(_gen,
                                 _out,
                                 "\n// %s: %s\n#define %-36s %s",
                                 dim->name,
                                 (who.size > 0u) ? who.data
                                                 : "no built language",
                                 name.data,
                                 d_desc_gen_hexu(
                                     _gen,
                                     (((uint64_t)1u << width) - 1u) << shift))
               : -1;

    // each value its width reaches
    for (i = 0u;
         ( (held == 0) &&
           (i < dim->values.count) );
         ++i)
    {
        const struct dj_desc_gen_value* const value =
            (const struct dj_desc_gen_value*)d_desc_gen_at(&dim->values,
                                                           i);
        struct dj_desc_gen_text               id    = { NULL, 0u, 0u, 0u };

        // past its width: left out
        if ( (width > 0u) &&
             ((unsigned long)value->code >= (1ul << width)) )
        {
            continue;
        }

        held = d_desc_gen_format(_gen,
                                 &id,
                                 "D_DESC_FEATURE_%s",
                                 value->ident);
        held = (held == 0)
                   ? d_desc_gen_line(_gen,
                                     _out,
                                     "#define     %-32s %s",
                                     id.data,
                                     d_desc_gen_hexu(
                                         _gen,
                                         (width > 0u)
                                             ? ((uint64_t)value->code << shift)
                                             : 0u))
                   : -1;
    }

    _out->lines += (held == 0) ? 2u : 0u;

    return held;
}

/**
 * @brief One language's lines of desc_layout.h's third section: its word's
 *        bits, high and low bits, octets and width, and its type.
 *
 * @param[in,out] _gen   the run.
 * @param[in]     _data  the tree's data.
 * @param[in]     _t     the language.
 * @param[out]    _out   the file's text.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_layout_word(
    struct dj_desc_gen*            _gen,
    const struct dj_desc_gen_data* _data,
    size_t                         _t,
    struct dj_desc_gen_text*       _out
)
{
    static const char* const parts[] =
    {
        "FIELDS",
        "HI",
        "LO",
        "OCTETS",
        "BITS"
    };
    const struct dj_desc_gen_lang* const lang = d_desc_gen_lang(_data,
                                                                _t);
    const struct dj_desc_gen_word* const w    = &_data->words[_t];
    const char* const                    tag  = d_desc_gen_upper(_gen,
                                                                 lang->tag,
                                                                 lang->tag);
    size_t                               i    = 0u;
    int                                  held = (tag != NULL) ? 0 : -1;

    held = (held == 0) ? d_desc_gen_line(_gen,
                                         _out,
                                         "")
                       : -1;
    held = (held == 0) ? d_desc_gen_line(_gen,
                                         _out,
                                         "// %s",
                                         lang->name)
                       : -1;

    // each constant
    for (i = 0u;
         ( (held == 0) &&
           (i < 5u) );
         ++i)
    {
        struct dj_desc_gen_text name  = { NULL, 0u, 0u, 0u };
        struct dj_desc_gen_text value = { NULL, 0u, 0u, 0u };
        const uint64_t          bits  = (i == 0u) ? w->fields
                                      : (i == 1u) ? w->hi
                                                  : w->lo;

        held = d_desc_gen_format(_gen,
                                 &name,
                                 "D_DESC_%s_%s",
                                 tag,
                                 parts[i]);
        held = (held == 0)
                   ? ( (i < 3u) ? d_desc_gen_format(_gen,
                                                    &value,
                                                    "%s",
                                                    d_desc_gen_hexu(_gen,
                                                                    bits))
                                : d_desc_gen_format(_gen,
                                                    &value,
                                                    "%uu",
                                                    (i == 3u) ? w->octets
                                                              : w->bits) )
                   : -1;
        held = (held == 0) ? d_desc_gen_line(_gen,
                                             _out,
                                             "#define %-36s %s",
                                             name.data,
                                             value.data)
                           : -1;
    }

    return (held == 0) ? d_desc_gen_line(_gen,
                                         _out,
                                         "typedef %s dj_desc_%s_features;",
                                         d_desc_gen_word_type(w->octets),
                                         lang->tag)
                       : -1;
}

// dj_internal_desc_gen_width_notes
//   constant: lines of desc_layout.h.
static const char* const dj_internal_desc_gen_width_notes[] =
{
    "",
    "// D_DESC_FEATURE_BITS_NEEDED",
    "//   constant: the narrowest feature word, 32 or 64 bits, that "
    "holds every",
    "// built language's word (D_CFG_DESC_<LANGUAGE>): "
    "D_CFG_DESC_FEATURE_BITS's",
    "// default.",
    NULL
};

// dj_internal_desc_gen_width_tail
//   constant: lines of desc_layout.h.
static const char* const dj_internal_desc_gen_width_tail[] =
{
    "    #define D_DESC_FEATURE_BITS_NEEDED 64",
    "#else",
    "    #define D_DESC_FEATURE_BITS_NEEDED 32",
    "#endif",
    "",
    "#ifndef D_CFG_DESC_FEATURE_BITS",
    "    #define D_CFG_DESC_FEATURE_BITS D_DESC_FEATURE_BITS_NEEDED",
    "#endif",
    "",
    "#if (D_CFG_DESC_FEATURE_BITS != 32) && "
    "(D_CFG_DESC_FEATURE_BITS != 64)",
    "    #error \"D_CFG_DESC_FEATURE_BITS must be 32 or 64\"",
    "#endif",
    "#if (D_CFG_DESC_FEATURE_BITS < D_DESC_FEATURE_BITS_NEEDED)",
    "    #error \"D_CFG_DESC_FEATURE_BITS is narrower than a built "
    "language\"",
    "#endif",
    "#if (D_CFG_DESC_FEATURE_BITS == 64) && (RE_STD_HAS_INT64 != 1)",
    "    #error \"D_CFG_DESC_FEATURE_BITS 64 needs uint64_t\"",
    "#endif",
    "",
    "// dj_desc_features",
    "//   type: the engine's feature word, D_CFG_DESC_FEATURE_BITS "
    "wide: what",
    "// every entry, form, slot and agreement holds; a language's own "
    "word (above)",
    "// may be narrower.",
    "#if (D_CFG_DESC_FEATURE_BITS == 64)",
    "    typedef uint64_t dj_desc_features;",
    "#else",
    "    typedef uint32_t dj_desc_features;",
    "#endif",
    "",
    "",
    "#endif  // DJINTERP_C_DESC_LAYOUT_H",
    "",
    NULL
};

/**
 * @brief desc_layout.h's fourth section: the engine's feature word, as
 *        wide as D_CFG_DESC_FEATURE_BITS, by default the narrowest that
 *        holds every built language's word, and a build that sets it too
 *        narrow refused.
 *
 * @param[in,out] _gen    the run.
 * @param[in]     _data   the tree's data.
 * @param[in]     _order  the build order.
 * @param[out]    _out    the file's text.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_layout_width(
    struct dj_desc_gen*             _gen,
    const struct dj_desc_gen_data*  _data,
    const struct dj_desc_gen_array* _order,
    struct dj_desc_gen_text*        _out
)
{
    struct dj_desc_gen_text need = { NULL, 0u, 0u, 0u };
    size_t                  i    = 0u;
    int                     held = d_desc_gen_format(_gen,
                                                     &need,
                                                     "#if ");

    // each built language's test, joined by || on lines of their own
    for (i = 0u;
         ( (held == 0) &&
           (i < _order->count) );
         ++i)
    {
        const struct dj_desc_gen_lang* const lang =
            d_desc_gen_lang(_data,
                            *(const size_t*)d_desc_gen_at(_order,
                                                          i));

        held = d_desc_gen_format(_gen,
                                 &need,
                                 "%s(D_CFG_DESC_%s && (D_DESC_%s_BITS > 32))",
                                 (i > 0u) ? " || \\\n     " : "",
                                 d_desc_gen_upper(_gen,
                                                  lang->name,
                                                  lang->tag),
                                 d_desc_gen_upper(_gen,
                                                  lang->tag,
                                                  lang->tag));
    }

    held = ( (held == 0) &&
             (_order->count == 0u) ) ? d_desc_gen_format(_gen,
                                                         &need,
                                                         "0")
                                     : held;
    held = (held == 0) ? d_desc_gen_line(_gen,
                                         _out,
                                         "\n")
                       : -1;
    _out->lines += (held == 0) ? 1u : 0u;
    held = (held == 0) ? d_desc_gen_rule_line(_gen,
                                              _out,
                                              "4.  THE ENGINE'S WORD")
                       : -1;
    held = (held == 0) ? d_desc_gen_lines(_gen,
                                          _out,
                                          dj_internal_desc_gen_width_notes)
                       : -1;
    held = (held == 0) ? d_desc_gen_line(_gen,
                                         _out,
                                         "%s",
                                         need.data)
                       : -1;

    return (held == 0) ? d_desc_gen_lines(_gen,
                                          _out,
                                          dj_internal_desc_gen_width_tail)
                       : -1;
}

// dj_internal_desc_gen_layout_words
//   constant: lines of desc_layout.h.
static const char* const dj_internal_desc_gen_layout_words[] =
{
    "",
    "// D_DESC_<TAG>_*, dj_desc_<tag>_features",
    "//   constants and types: a language's word: the bits its fields "
    "hold, each",
    "// field's high bit and the rest, its octets, and the narrowest "
    "type that holds",
    "// it.",
    NULL
};

// dj_internal_desc_gen_layout_where
//   constant: lines of desc_layout.h.
static const char* const dj_internal_desc_gen_layout_where[] =
{
    "",
    "// D_DESC_FEATURE_*",
    "//   constants: each dimension's bits, then each of its values in "
    "them; a value",
    "// no built language's width reaches is left out, and a dimension "
    "no built",
    "// language has is 0 with all its values.",
    NULL
};

/*
d_desc_gen_write_layout_h
  Makes desc_layout.h: the feature layout, each dimension's place, each
language's word, and the engine's.
*/
int
d_desc_gen_write_layout_h(
    struct dj_desc_gen*            _gen,
    const struct dj_desc_gen_data* _data
)
{
    struct dj_desc_gen_text  out  = { NULL, 0u, 0u, 0u };
    struct dj_desc_gen_array order;  // filled before it is read
    size_t                   i    = 0u;
    int                      held = 0;

    d_desc_gen_array_init(&order,
                          sizeof(size_t));
    held = d_desc_gen_built(_gen,
                            _data,
                            "en",
                            &order);
    held = (held == 0) ? d_internal_desc_gen_layout_head(_gen,
                                                         _data,
                                                         &order,
                                                         &out)
                       : -1;
    held = (held == 0) ? d_internal_desc_gen_layout_dims(_gen,
                                                         _data,
                                                         &out)
                       : -1;
    held = (held == 0) ? d_desc_gen_line(_gen,
                                         &out,
                                         "\n")
                       : -1;
    out.lines += 1u;
    held = (held == 0) ? d_desc_gen_rule_line(_gen,
                                              &out,
                                              "2.  WHERE THEY SIT")
                       : -1;
    held = (held == 0) ? d_desc_gen_lines(_gen,
                                          &out,
                                          dj_internal_desc_gen_layout_where)
                       : -1;

    // each dimension's place
    for (i = 0u;
         ( (held == 0) &&
           (i < _data->dims.count) );
         ++i)
    {
        held = d_internal_desc_gen_layout_dim(_gen,
                                              _data,
                                              i,
                                              &out);
    }

    held = (held == 0) ? d_desc_gen_line(_gen,
                                         &out,
                                         "\n")
                       : -1;
    out.lines += 1u;
    held = (held == 0) ? d_desc_gen_rule_line(_gen,
                                              &out,
                                              "3.  EACH LANGUAGE'S WORD")
                       : -1;
    held = (held == 0) ? d_desc_gen_lines(_gen,
                                          &out,
                                          dj_internal_desc_gen_layout_words)
                       : -1;

    // each language's word, in build order
    for (i = 0u;
         ( (held == 0) &&
           (i < order.count) );
         ++i)
    {
        held = d_internal_desc_gen_layout_word(
            _gen,
            _data,
            *(const size_t*)d_desc_gen_at(&order,
                                          i),
            &out);
    }

    held = (held == 0) ? d_internal_desc_gen_layout_width(_gen,
                                                          _data,
                                                          &order,
                                                          &out)
                       : -1;

    return (held == 0) ? d_desc_gen_add_file(_gen,
                                             "inc/djinterp/c/desc/"
                                             "desc_layout.h",
                                             &out)
                       : -1;
}
