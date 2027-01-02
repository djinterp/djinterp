/*******************************************************************************
* djinterp [tools]                                                desc_gen_cpp.c
*
*   desc_gen's C++, as gen_desc.py wrote it: the feature layout as types
* (desc_layout.hpp) - a type for each dimension with its values, a tag for
* each built language, and the traits that say what a language's word is -
* and each grammar's constructions as handles (desc_<tag>_grammar.hpp, and a
* module's), typed by their language.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/tools/desc_gen/desc_gen_cpp.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.11
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "../../../../inc/djinterp/tools/desc_gen/desc_gen.h"  // corresponding header

// std
#include <string.h>  // strchr, strlen, strrchr


/*
TABLE OF CONTENTS
=================
1.  THE DIMENSIONS
2.  THE LANGUAGES
3.  CONSTRUCTIONS
*/


//==============================================================================
// 1.  THE DIMENSIONS
//==============================================================================

// D_DESC_GEN_RES
//   constant: where the languages are, under the root.
#define D_DESC_GEN_RES "res/desc"

/**
 * @brief desc_layout.hpp's banner and head.
 *
 * @param[in,out] _gen  the run.
 * @param[out]    _out  the file's text.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_hpp_head(
    struct dj_desc_gen*      _gen,
    struct dj_desc_gen_text* _out
)
{
    static const char* const head[] =
    {
        "",
        "#ifndef DJINTERP_DESC_LAYOUT_HPP",
        "#define DJINTERP_DESC_LAYOUT_HPP 1",
        "",
        "// djinterp",
        "#include \"./desc_common.hpp\"                 // NS_DESC",
        "#include \"../../c/desc/desc_lexicon.h\"  // D_DESC_FEATURE_*",
        "",
        "",
        "NS_DJINTERP",
        "NS_DESC",
        "",
        "",
        NULL
    };
    static const char* const notes[] =
    {
        "",
        "// each dimension: its number, its bits, where they start, and its "
        "values (code",
        "// 0, none, is every dimension's \"not said\")",
        "namespace dimension",
        "{",
        NULL
    };
    const char* paragraphs[8] = { NULL };
    int         held = 0;

    paragraphs[0] = "desc's feature layout as types: a tag for each built "
                    "language, a type for each dimension with its values, "
                    "and the traits that say which dimensions and values a "
                    "language has, its word's type and its fields, from "
                    "which features<L> (desc_features.hpp) checks at compile "
                    "time what a word of L can say.";
    paragraphs[1] = d_desc_gen_generated(_gen,
                                         D_DESC_GEN_RES "/features.dims and "
                                         "each language's language.def");
    paragraphs[2] = "HOW TO USE";
    paragraphs[3] = "Include desc_features.hpp, which includes it.";
    paragraphs[4] = "OPTIONS";
    paragraphs[5] = "None.";
    paragraphs[6] = "CONFIGURATION";
    paragraphs[7] = "None.";
    held          = (paragraphs[1] != NULL)
                        ? d_desc_gen_banner(_gen,
                                            _out,
                                            "inc/djinterp/cpp/desc/"
                                            "desc_layout.hpp",
                                            paragraphs,
                                            8u)
                        : -1;
    held          = (held == 0) ? d_desc_gen_lines(_gen,
                                                   _out,
                                                   head)
                                : -1;
    held          = (held == 0) ? d_desc_gen_rule_line(_gen,
                                                       _out,
                                                       "1.  THE DIMENSIONS")
                                : -1;

    return (held == 0) ? d_desc_gen_lines(_gen,
                                          _out,
                                          notes)
                       : -1;
}

/**
 * @brief A dimension's struct: its values, its number, its bits and their
 *        shift.
 *
 * @param[in,out] _gen   the run.
 * @param[in]     _data  the tree's data, laid out.
 * @param[in]     _d     the dimension.
 * @param[out]    _out   the file's text.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_hpp_dim(
    struct dj_desc_gen*            _gen,
    const struct dj_desc_gen_data* _data,
    size_t                         _d,
    struct dj_desc_gen_text*       _out
)
{
    const struct dj_desc_gen_dim* const   dim   = d_desc_gen_dim(_data,
                                                                 _d);
    const struct dj_desc_gen_place* const place = &_data->places[_d];
    size_t                                k     = 0u;
    int                                   held  = d_desc_gen_line(
        _gen,
        _out,
        "    // %s\n    //   struct: a dimension: its values, its number, its "
        "bits and their shift.\n    struct %s\n    {\n        // value\n"
        "        //   enum: its values; none, 0, is \"not said\".\n        "
        "enum value\n        {\n            none = 0,",
        d_desc_gen_cpp_name(_gen,
                            dim->name),
        d_desc_gen_cpp_name(_gen,
                            dim->name));

    // each value, a comma after all but the last
    for (k = 0u;
         ( (held == 0) &&
           (k < dim->values.count) );
         ++k)
    {
        const struct dj_desc_gen_value* const value =
            (const struct dj_desc_gen_value*)d_desc_gen_at(&dim->values,
                                                           k);

        held = d_desc_gen_line(_gen,
                               _out,
                               "            %s = %ld%s",
                               d_desc_gen_cpp_name(_gen,
                                                   value->ident),
                               value->code,
                               (k + 1u < dim->values.count) ? "," : "");
    }

    return (held == 0)
               ? d_desc_gen_line(_gen,
                                 _out,
                                 "        };\n\n        static const "
                                 "unsigned         id    = %luu;\n        "
                                 "static const dj_desc_features mask  = "
                                 "D_DESC_FEATURE_%s;\n        static const "
                                 "unsigned         shift = %uu;\n    };\n",
                                 (unsigned long)_d,
                                 d_desc_gen_upper(_gen,
                                                  dim->name,
                                                  dim->name),
                                 place->placed ? place->shift : 0u)
               : -1;
}

/**
 * @brief desc_layout.hpp's first section: each dimension's struct, and
 *        dimension_of for each.
 *
 * @param[in,out] _gen   the run.
 * @param[in]     _data  the tree's data, laid out.
 * @param[out]    _out   the file's text.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_hpp_dims(
    struct dj_desc_gen*            _gen,
    const struct dj_desc_gen_data* _data,
    struct dj_desc_gen_text*       _out
)
{
    char*  last = NULL;
    size_t d    = 0u;
    int    held = 0;

    // each dimension's struct
    for (d = 0u;
         ( (held == 0) &&
           (d < _data->dims.count) );
         ++d)
    {
        held = d_internal_desc_gen_hpp_dim(_gen,
                                           _data,
                                           d,
                                           _out);
    }

    // the last line, an empty one after a struct, replaced
    last = (held == 0) ? strrchr(_out->data,
                                 '\n')
                       : NULL;

    // cut where it starts
    if (last != NULL)
    {
        _out->size   = (size_t)(last - _out->data);
        *last        = '\0';
    }

    held = (held == 0)
               ? d_desc_gen_line(_gen,
                                 _out,
                                 "}  // namespace dimension\n\n// "
                                 "dimension_of\n//   struct: the dimension "
                                 "a value's type is of:\n// dimension_of<"
                                 "dimension::number::value> is dimension::"
                                 "number.\ntemplate<typename Value>\nstruct "
                                 "dimension_of;\n")
               : -1;

    // dimension_of for each
    for (d = 0u;
         ( (held == 0) &&
           (d < _data->dims.count) );
         ++d)
    {
        const char* const name = d_desc_gen_cpp_name(_gen,
                                                     d_desc_gen_dim(_data,
                                                                    d)->name);

        held = d_desc_gen_line(_gen,
                               _out,
                               "// dimension_of<dimension::%s::value>\n//   "
                               "struct: dimension::%s.\ntemplate<>\nstruct "
                               "dimension_of<dimension::%s::value>\n{\n    "
                               "// type\n    //   type: the dimension.\n    "
                               "typedef dimension::%s type;\n};\n",
                               name,
                               name,
                               name,
                               name);
    }

    return held;
}


//==============================================================================
// 2.  THE LANGUAGES
//==============================================================================

/**
 * @brief A bit per code a language uses of a dimension, in hex as Python's
 *        "0x%02Xu" wrote it: two digits at least; in UINT64_C where the
 *        table is 64 bits wide (DS130 A).
 *
 * @param[in,out] _gen   the run's memory.
 * @param[in]     _dim   the dimension.
 * @param[in]     _lang  the language.
 * @param[in]     _d     the dimension's place.
 * @param[in]     _wide  nonzero for a table of uint64_t.
 * @return the constant, or NULL for no memory, said.
 */
static
const char*
d_internal_desc_gen_used(
    struct dj_desc_gen*            _gen,
    const struct dj_desc_gen_dim*  _dim,
    const struct dj_desc_gen_lang* _lang,
    size_t                         _d,
    int                            _wide
)
{
    struct dj_desc_gen_text out   = { NULL, 0u, 0u, 0u };
    const size_t            size  = (_dim->values.count / 8u) + 1u;
    unsigned char* const    bytes = (unsigned char*)d_desc_gen_alloc(_gen,
                                                                     size);
    size_t                  v     = 0u;
    size_t                  k     = 0u;
    size_t                  top   = 0u;
    int                     held  = (bytes != NULL) ? 0 : -1;

    // each value of the language's: its code's bit
    for (v = 0u;
         ( (held == 0)             &&
           (_lang->has[_d] != 0u)  &&
           (v < _dim->values.count) );
         ++v)
    {
        const struct dj_desc_gen_value* const value =
            (const struct dj_desc_gen_value*)d_desc_gen_at(&_dim->values,
                                                           v);

        // the language's
        for (k = 0u; k < _lang->features[_d].count; ++k)
        {
            // this one: its bit
            if (strcmp(d_desc_gen_str(&_lang->features[_d],
                                      k),
                       value->name) == 0)
            {
                bytes[(size_t)value->code / 8u] |=
                    (unsigned char)(1u << ((size_t)value->code % 8u));

                break;
            }
        }
    }

    // the highest byte set
    for (k = 0u;
         ( (held == 0) &&
           (k < size) );
         ++k)
    {
        top = (bytes[k] != 0u) ? k : top;
    }

    held = (held == 0) ? d_desc_gen_format(_gen,
                                           &out,
                                           (top > 0u) ? "%s0x%X" : "%s0x%02X",
                                           (_wide != 0) ? "UINT64_C(" : "",
                                           (unsigned)bytes[top])
                       : -1;

    // the bytes below it, two digits each
    for (k = top;
         ( (held == 0) &&
           (k > 0u) );
         --k)
    {
        held = d_desc_gen_format(_gen,
                                 &out,
                                 "%02X",
                                 (unsigned)bytes[k - 1u]);
    }

    held = (held == 0) ? d_desc_gen_put(_gen,
                                        &out,
                                        (_wide != 0) ? ")" : "u",
                                        1u)
                       : -1;

    return (held == 0) ? out.data : NULL;
}

/**
 * @brief The type of a language's table of used codes in the C++ layout:
 *        the narrowest that holds a bit for the highest code it uses of any
 *        dimension, and the bound below which uses() answers for a code
 *        (DS130 A); a code of 64 or more is refused, said.
 *
 * @param[in,out] _gen    the run.
 * @param[in]     _data   the tree's data, laid out.
 * @param[in]     _lang   the language.
 * @param[out]    _bound  8, 16, 32 or 64.
 * @return "uint8_t", "uint16_t", "uint32_t" or "uint64_t"; NULL, said.
 */
static
const char*
d_internal_desc_gen_used_type(
    struct dj_desc_gen*            _gen,
    const struct dj_desc_gen_data* _data,
    const struct dj_desc_gen_lang* _lang,
    unsigned*                      _bound
)
{
    long   top = 0;
    size_t d   = 0u;
    size_t v   = 0u;
    size_t k   = 0u;

    // each dimension the language has, each of its values: the highest used
    for (d = 0u; d < _data->dims.count; ++d)
    {
        const struct dj_desc_gen_dim* const dim = d_desc_gen_dim(_data,
                                                                 d);

        // each value of the dimension's
        for (v = 0u;
             ( (_lang->has[d] != 0u) &&
               (v < dim->values.count) );
             ++v)
        {
            const struct dj_desc_gen_value* const value =
                (const struct dj_desc_gen_value*)d_desc_gen_at(&dim->values,
                                                               v);

            // the language's: the highest so far
            for (k = 0u; k < _lang->features[d].count; ++k)
            {
                top = ( (value->code > top) &&
                        (strcmp(d_desc_gen_str(&_lang->features[d],
                                               k),
                                value->name) == 0) ) ? value->code : top;
            }
        }
    }

    *_bound = (top < 8)  ? 8u
            : (top < 16) ? 16u
            : (top < 32) ? 32u
                         : 64u;

    // past any table's bits: said
    if (top >= 64)
    {
        (void)d_desc_gen_fail(_gen,
                              "%s: a code of %ld, past the 63 the C++ "
                              "layout's table of used codes holds",
                              _lang->tag,
                              top);

        return NULL;
    }

    return (top < 8)  ? "uint8_t"
         : (top < 16) ? "uint16_t"
         : (top < 32) ? "uint32_t"
                      : "uint64_t";
}

/**
 * @brief Puts an item in a table's text: after ", ", or on a new line of 12
 *        spaces where the line, its comma counted, would pass 80.
 *
 * @param[in,out] _gen   the run's memory.
 * @param[in,out] _text  the table's text.
 * @param[in]     _item  the item; NULL for no memory, said.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_item(
    struct dj_desc_gen*      _gen,
    struct dj_desc_gen_text* _text,
    const char*              _item
)
{
    const char* const nl   = (_text->size > 0u) ? strrchr(_text->data,
                                                          '\n')
                                                : NULL;
    // the line's length so far: a new line holds its 12 spaces
    const size_t      line = (nl != NULL)
                                 ? (size_t)(_text->data + _text->size - nl - 1)
                                 : 12u + _text->size;

    if (_item == NULL)
    {
        return -1;
    }

    if (_text->size == 0u)
    {
        return d_desc_gen_format(_gen,
                                 _text,
                                 "%s",
                                 _item);
    }

    return d_desc_gen_format(_gen,
                             _text,
                             (line + 2u + strlen(_item) + 1u > 80u)
                                 ? ",\n            %s"
                                 : ", %s",
                             _item);
}

/**
 * @brief A language's two tables in its traits: each dimension's bits in
 *        its words (or 0u), and the codes it uses of each.
 *
 * @param[in,out] _gen   the run.
 * @param[in]     _data  the tree's data, laid out.
 * @param[in]     _lang  the language.
 * @param[in]     _wide  nonzero where the codes used are a uint64_t's.
 * @param[out]    _bits  the bits, joined by ", " and laid to 80.
 * @param[out]    _used  the codes used, joined by ", " and laid to 80.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_trait_tables(
    struct dj_desc_gen*            _gen,
    const struct dj_desc_gen_data* _data,
    const struct dj_desc_gen_lang* _lang,
    int                            _wide,
    struct dj_desc_gen_text*       _bits,
    struct dj_desc_gen_text*       _used
)
{
    size_t d    = 0u;
    int    held = 0;

    // each dimension's bits, and the codes used of it
    for (d = 0u;
         ( (held == 0) &&
           (d < _data->dims.count) );
         ++d)
    {
        const struct dj_desc_gen_dim* const dim  = d_desc_gen_dim(_data,
                                                                  d);
        struct dj_desc_gen_text             item = { NULL, 0u, 0u, 0u };

        held = (_lang->has[d] != 0u)
                   ? d_desc_gen_format(_gen,
                                       &item,
                                       "D_DESC_FEATURE_%s",
                                       d_desc_gen_upper(_gen,
                                                        dim->name,
                                                        dim->name))
                   : d_desc_gen_format(_gen,
                                       &item,
                                       "0u");
        held = (held == 0) ? d_internal_desc_gen_item(_gen,
                                                      _bits,
                                                      item.data)
                           : -1;
        held = (held == 0)
                   ? d_internal_desc_gen_item(_gen,
                                              _used,
                                              d_internal_desc_gen_used(_gen,
                                                                       dim,
                                                                       _lang,
                                                                       d,
                                                                       _wide))
                   : -1;
    }

    return held;
}

/**
 * @brief A language's traits' functions: its tag and its name, and the two
 *        that say its dimensions' bits and which codes it uses.
 *
 * @param[in,out] _gen   the run.
 * @param[in]     _lang  the language.
 * @param[in]     _bits  each dimension's bits, laid as a table's items.
 * @param[in]     _used  the codes used of each, laid as a table's items.
 * @param[in]     _type  their table's type (DS130 A).
 * @param[in]     _bound the codes it answers for are below it.
 * @param[in]     _dims  how many dimensions.
 * @param[out]    _out   the file's text.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_trait_functions(
    struct dj_desc_gen*            _gen,
    const struct dj_desc_gen_lang* _lang,
    const char*                    _bits,
    const char*                    _used,
    const char*                    _type,
    unsigned                       _bound,
    size_t                         _dims,
    struct dj_desc_gen_text*       _out
)
{
    int held = d_desc_gen_line(_gen,
                               _out,
                               "\n    /**\n     * @brief The language's tag.\n"
                               "     *\n     * @return \"%s\".\n     */\n"
                               "    static const char*\n    tag()\n    {\n"
                               "        return \"%s\";\n    }\n\n    /**\n"
                               "     * @brief The language's name.\n     *\n"
                               "     * @return \"%s\".\n     */\n    static "
                               "const char*\n    name()\n    {\n        "
                               "return \"%s\";\n    }\n",
                               _lang->tag,
                               _lang->tag,
                               _lang->name,
                               _lang->name);

    held = (held == 0)
               ? d_desc_gen_line(_gen,
                                 _out,
                                 "    /**\n     * @brief A dimension's bits in "
                                 "its words.\n     *\n     * @param[in] "
                                 "_dimension  the dimension, D_DESC_DIMENSION_"
                                 "*.\n     * @return its bits; 0 where it has "
                                 "none.\n     */\n    static dj_desc_features"
                                 "\n    dimension_bits(\n        unsigned "
                                 "_dimension\n    )\n    {\n        static "
                                 "const dj_desc_features bits[%lu] =\n        "
                                 "{\n            %s\n        };\n\n        "
                                 "return (_dimension < %luu) ? bits[_dimension]"
                                 " : 0u;\n    }\n",
                                 (unsigned long)_dims,
                                 _bits,
                                 (unsigned long)_dims)
               : -1;

    return (held == 0)
               ? d_desc_gen_line(_gen,
                                 _out,
                                 "    /**\n     * @brief Whether its words "
                                 "use a value of a dimension: a bit per\n     "
                                 "*        code, by dimension.\n     *\n     * "
                                 "@param[in] _dimension  the dimension, "
                                 "D_DESC_DIMENSION_*.\n     * @param[in] _code"
                                 "       the value's code.\n     * @return "
                                 "true when they do.\n     */\n    static bool"
                                 "\n    uses(\n        unsigned _dimension,\n"
                                 "        unsigned _code\n    )\n    {\n    "
                                 "    static const %s used[%lu] =\n      "
                                 "  {\n            %s\n        };\n\n        "
                                 "return (_dimension < %luu) && (_code < %uu)"
                                 " &&\n               ((used[_dimension] >> "
                                 "_code) & 1u);\n    }\n",
                                 _type,
                                 (unsigned long)_dims,
                                 _used,
                                 (unsigned long)_dims,
                                 _bound)
               : -1;
}

/**
 * @brief A language's traits: its word's type, its functions
 *        (d_internal_desc_gen_trait_functions), and its fields; then
 *        has_dimension for each dimension it has.
 *
 * @param[in,out] _gen   the run.
 * @param[in]     _data  the tree's data, laid out.
 * @param[in]     _t     the language.
 * @param[out]    _out   the file's text.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_traits(
    struct dj_desc_gen*            _gen,
    const struct dj_desc_gen_data* _data,
    size_t                         _t,
    struct dj_desc_gen_text*       _out
)
{
    const struct dj_desc_gen_lang* const lang = d_desc_gen_lang(_data,
                                                                _t);
    const char* const       name  = d_desc_gen_cpp_name(_gen,
                                                        lang->name);
    const char* const       tag   = d_desc_gen_upper(_gen,
                                                     lang->tag,
                                                     lang->tag);
    struct dj_desc_gen_text bits  = { NULL, 0u, 0u, 0u };
    struct dj_desc_gen_text used  = { NULL, 0u, 0u, 0u };
    const size_t            dims  = _data->dims.count;
    unsigned                bound = 0u;
    const char* const       type  = d_internal_desc_gen_used_type(_gen,
                                                                  _data,
                                                                  lang,
                                                                  &bound);
    size_t                  d     = 0u;
    int                     held  = ( (name != NULL)  &&
                                      (tag != NULL)   &&
                                      (type != NULL) ) ? 0 : -1;

    held = (held == 0) ? d_internal_desc_gen_trait_tables(_gen,
                                                          _data,
                                                          lang,
                                                          (bound == 64u),
                                                          &bits,
                                                          &used)
                       : -1;
    held = (held == 0)
               ? d_desc_gen_line(_gen,
                                 _out,
                                 "// language_traits<lang::%s>\n//   struct: "
                                 "what %s's word is.\ntemplate<>\nstruct "
                                 "language_traits<lang::%s>\n{\n    // "
                                 "storage\n    //   type: the word, "
                                 "D_DESC_%s_OCTETS octets.\n    typedef %s "
                                 "storage;",
                                 name,
                                 lang->name,
                                 name,
                                 tag,
                                 d_desc_gen_word_type(_data->words[_t].octets))
               : -1;
    held = (held == 0)
               ? d_internal_desc_gen_trait_functions(
                     _gen,
                     lang,
                     (bits.data != NULL) ? bits.data : "",
                     (used.data != NULL) ? used.data : "",
                     type,
                     bound,
                     dims,
                     _out)
               : -1;
    held = (held == 0)
               ? d_desc_gen_line(_gen,
                                 _out,
                                 "    static const dj_desc_features fields = "
                                 "D_DESC_%s_FIELDS;\n    static const "
                                 "dj_desc_features hi     = D_DESC_%s_HI;\n"
                                 "    static const dj_desc_features lo     = "
                                 "D_DESC_%s_LO;\n    static const unsigned  "
                                 "       octets = D_DESC_%s_OCTETS;\n};\n",
                                 tag,
                                 tag,
                                 tag,
                                 tag)
               : -1;

    // has_dimension for each dimension it has
    for (d = 0u;
         ( (held == 0) &&
           (d < dims) );
         ++d)
    {
        const char* const dim = d_desc_gen_cpp_name(_gen,
                                                    d_desc_gen_dim(_data,
                                                                   d)->name);

        held = (lang->has[d] != 0u)
                   ? d_desc_gen_line(_gen,
                                     _out,
                                     "// has_dimension<lang::%s, dimension::%s>"
                                     "\n//   struct: %s's words say %s.\n"
                                     "template<>\nstruct has_dimension<lang::"
                                     "%s, dimension::%s>\n{\n    static const "
                                     "bool value = true;\n};\n",
                                     name,
                                     dim,
                                     lang->name,
                                     dim,
                                     name,
                                     dim)
                   : 0;
    }

    return held;
}

/*
d_desc_gen_write_layout_hpp
  Makes desc_layout.hpp: the feature layout as types - a tag for each built
language, a type for each dimension with its values, and the traits that say
what a language's word is.
*/
int
d_desc_gen_write_layout_hpp(
    struct dj_desc_gen*            _gen,
    const struct dj_desc_gen_data* _data
)
{
    struct dj_desc_gen_text  out  = { NULL, 0u, 0u, 0u };
    struct dj_desc_gen_array order;  // filled before it is read
    size_t                   i    = 0u;
    int                      held = d_internal_desc_gen_hpp_head(_gen,
                                                                 &out);

    d_desc_gen_array_init(&order,
                          sizeof(size_t));
    held = (held == 0) ? d_internal_desc_gen_hpp_dims(_gen,
                                                      _data,
                                                      &out)
                       : -1;
    held = (held == 0) ? d_desc_gen_built(_gen,
                                          _data,
                                          "en",
                                          &order)
                       : -1;
    held = (held == 0) ? d_desc_gen_line(_gen,
                                         &out,
                                         "")
                       : -1;
    held = (held == 0) ? d_desc_gen_rule_line(_gen,
                                              &out,
                                              "2.  THE LANGUAGES")
                       : -1;
    held = (held == 0) ? d_desc_gen_line(_gen,
                                         &out,
                                         "\n// lang::*\n//   structs: desc's "
                                         "languages as types, each a tag: "
                                         "features<lang::english>.\n"
                                         "namespace lang\n{")
                       : -1;

    // each language's tag
    for (i = 0u;
         ( (held == 0) &&
           (i < order.count) );
         ++i)
    {
        const struct dj_desc_gen_lang* const lang =
            d_desc_gen_lang(_data,
                            *(const size_t*)d_desc_gen_at(&order,
                                                          i));

        held = d_desc_gen_line(_gen,
                               &out,
                               "    // %s\n    //   struct: %s, as a tag.\n"
                               "    struct %s {};",
                               d_desc_gen_cpp_name(_gen,
                                                   lang->name),
                               lang->name,
                               d_desc_gen_cpp_name(_gen,
                                                   lang->name));
    }

    held = (held == 0)
               ? d_desc_gen_line(_gen,
                                 &out,
                                 "}  // namespace lang\n\n// language_traits"
                                 "\n//   struct: what a language's word is. "
                                 "Defined for a language desc has,\n// and "
                                 "for no other type.\ntemplate<typename "
                                 "Language>\nstruct language_traits;\n\n// "
                                 "has_dimension\n//   struct: whether a "
                                 "language's words say a dimension.\n"
                                 "template<typename Language,\n         "
                                 "typename Dimension>\nstruct has_dimension\n"
                                 "{\n    static const bool value = false;\n"
                                 "};\n")
               : -1;

    // each language's traits
    for (i = 0u;
         ( (held == 0) &&
           (i < order.count) );
         ++i)
    {
        held = d_internal_desc_gen_traits(_gen,
                                          _data,
                                          *(const size_t*)d_desc_gen_at(&order,
                                                                        i),
                                          &out);
    }

    held = (held == 0) ? d_desc_gen_line(_gen,
                                         &out,
                                         "\nNS_END  // desc\nNS_END  // "
                                         "djinterp\n\n\n#endif  // "
                                         "DJINTERP_DESC_LAYOUT_HPP\n")
                       : -1;

    return (held == 0) ? d_desc_gen_add_file(_gen,
                                             "inc/djinterp/cpp/desc/"
                                             "desc_layout.hpp",
                                             &out)
                       : -1;
}


//==============================================================================
// 3.  CONSTRUCTIONS
//==============================================================================

/**
 * @brief A construction's line for its comment: its words joined by one
 *        space, cut to 71 characters and "..." past 74.
 *
 * @param[in,out] _gen   the run's memory.
 * @param[in]     _line  the line.
 * @return the comment's text, or NULL for no memory, said.
 */
static
const char*
d_internal_desc_gen_comment(
    struct dj_desc_gen* _gen,
    const char*         _line
)
{
    struct dj_desc_gen_array words;  // filled before it is read
    struct dj_desc_gen_text  text  = { NULL, 0u, 0u, 0u };
    size_t                   i     = 0u;
    size_t                   bytes = 0u;
    int                      held  = 0;

    d_desc_gen_array_init(&words,
                          sizeof(const char*));
    held = d_desc_gen_split(_gen,
                            _line,
                            &words);
    held = (held == 0) ? d_desc_gen_put(_gen,
                                        &text,
                                        "",
                                        0u)
                       : -1;

    // the words, joined by one space
    for (i = 0u;
         ( (held == 0) &&
           (i < words.count) );
         ++i)
    {
        held = d_desc_gen_format(_gen,
                                 &text,
                                 (i > 0u) ? " %s" : "%s",
                                 d_desc_gen_str(&words,
                                                i));
    }

    // past 74 characters: its first 71 and "..."
    if ( (held == 0) &&
         (d_desc_gen_chars(text.data,
                           text.size) > 74u) )
    {
        // the first 71 characters' bytes
        for (i = 0u; i < 71u; ++i)
        {
            bytes += d_desc_gen_char_size(text.data,
                                          text.size,
                                          bytes);
        }

        text.size = bytes;
        held      = d_desc_gen_put(_gen,
                                   &text,
                                   "...",
                                   3u);
    }

    return (held == 0) ? text.data : NULL;
}

/**
 * @brief Opens or closes a grammar header's namespaces: "en", or
 *        "en::stack" as two.
 *
 * @param[in,out] _gen    the run's memory.
 * @param[in,out] _out    the file's text.
 * @param[in]     _space  the namespace.
 * @param[in]     _open   1 to open them, 0 to close them.
 * @return 0, or -1 for no memory, said.
 */
static
int
d_internal_desc_gen_namespaces(
    struct dj_desc_gen*      _gen,
    struct dj_desc_gen_text* _out,
    const char*              _space,
    int                      _open
)
{
    const char* const inner = strchr(_space,
                                     ':');

    // two to open
    if ( (inner != NULL) &&
         (_open != 0) )
    {
        return d_desc_gen_line(_gen,
                               _out,
                               "namespace %.*s {\nnamespace %s {\n",
                               (int)(inner - _space),
                               _space,
                               inner + 2);
    }

    // two to close
    if (inner != NULL)
    {
        return d_desc_gen_line(_gen,
                               _out,
                               "\n}  // namespace %s\n}  // namespace %.*s",
                               inner + 2,
                               (int)(inner - _space),
                               _space);
    }

    return d_desc_gen_line(_gen,
                           _out,
                           (_open != 0) ? "namespace %s {\n"
                                        : "\n}  // namespace %s",
                           _space);
}

/**
 * @brief A construction's handle: its name as a C++ one, its module's prefix
 *        off.
 *
 * @param[in,out] _gen   the run.
 * @param[in]     _gram  the construction.
 * @return the name, or NULL, said.
 */
static
const char*
d_internal_desc_gen_handle(
    struct dj_desc_gen*            _gen,
    const struct dj_desc_gen_gram* _gram
)
{
    const char* const colon = strrchr(_gram->name,
                                      ':');

    return d_desc_gen_cpp_name(_gen,
                               (colon != NULL) ? (colon + 1)
                                               : _gram->name);
}

/**
 * @brief Refuses a grammar two of whose constructions have one handle: C++
 *        has no name defined twice, and a style prefers a line by its name.
 *
 * @param[in,out] _gen      the run.
 * @param[in]     _grams    the constructions (dj_desc_gen_gram).
 * @param[in]     _sources  the .gram's path under the root.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_handles_once(
    struct dj_desc_gen*             _gen,
    const struct dj_desc_gen_array* _grams,
    const char*                     _sources
)
{
    struct dj_desc_gen_array names;  // filled before it is read
    size_t                   i = 0u;
    size_t                   j = 0u;

    d_desc_gen_array_init(&names,
                          sizeof(const char*));

    // each handle, against the ones before it
    for (i = 0u;
         i < _grams->count;
         ++i)
    {
        const struct dj_desc_gen_gram* const gram =
            (const struct dj_desc_gen_gram*)d_desc_gen_at(_grams,
                                                          i);
        const char* const name = d_internal_desc_gen_handle(_gen,
                                                            gram);

        // no name, or no memory: said
        if ( (name == NULL) ||
             (d_desc_gen_push_str(_gen,
                                  &names,
                                  name) != 0) )
        {
            return -1;
        }

        // one of them has it already: refused
        for (j = 0u;
             j < i;
             ++j)
        {
            // this one
            if (strcmp(d_desc_gen_str(&names,
                                      j),
                       name) == 0)
            {
                return d_desc_gen_fail(_gen,
                                       "%s: two constructions are named %s, "
                                       "which is one name in C++: name one "
                                       "of them otherwise",
                                       _sources,
                                       gram->name);
            }
        }
    }

    return 0;
}

/*
d_desc_gen_write_grammar_hpp
  Makes a grammar's constructions as handles: each a construction's name and
category, typed by its language.
*/
int
d_desc_gen_write_grammar_hpp(
    struct dj_desc_gen*             _gen,
    const char*                     _path,
    const char*                     _guard,
    const char*                     _what,
    const char*                     _language,
    const char*                     _space,
    const struct dj_desc_gen_array* _grams,
    const char* const*              _includes,
    const char*                     _sources
)
{
    struct dj_desc_gen_text out   = { NULL, 0u, 0u, 0u };
    struct dj_desc_gen_text what  = { NULL, 0u, 0u, 0u };
    const char*             paragraphs[8] = { NULL };
    size_t                  i     = 0u;
    int                     held  = d_desc_gen_format(
        _gen,
        &what,
        "%s as handles: each a construction's name and category, typed by "
        "its language, so that naming one that is not there, or one of "
        "another language's, is a compile error and not a preference that "
        "never applies.",
        _what);

    held = (held == 0) ? d_internal_desc_gen_handles_once(_gen,
                                                          _grams,
                                                          _sources)
                       : -1;
    paragraphs[0] = what.data;
    paragraphs[1] = (held == 0) ? d_desc_gen_generated(_gen,
                                                       _sources)
                                : NULL;
    paragraphs[2] = "HOW TO USE";
    paragraphs[3] = "DPreferences<lang::english> prefer(en::d_the); "
                    "style.prefer(prefer).";
    paragraphs[4] = "OPTIONS";
    paragraphs[5] = "None.";
    paragraphs[6] = "CONFIGURATION";
    paragraphs[7] = "None.";
    held = (paragraphs[1] != NULL) ? d_desc_gen_banner(_gen,
                                                       &out,
                                                       _path,
                                                       paragraphs,
                                                       8u)
                                   : -1;
    held = (held == 0)
               ? d_desc_gen_line(_gen,
                                 &out,
                                 "\n#ifndef %s\n#define %s 1\n\n// djinterp\n"
                                 "%s\n%s\n\n\nNS_DJINTERP\nNS_DESC\n",
                                 _guard,
                                 _guard,
                                 _includes[0],
                                 _includes[1])
               : -1;
    held = (held == 0) ? d_internal_desc_gen_namespaces(_gen,
                                                        &out,
                                                        _space,
                                                        1)
                       : -1;

    // each construction: its line, and its handle
    for (i = 0u;
         ( (held == 0) &&
           (i < _grams->count) );
         ++i)
    {
        const struct dj_desc_gen_gram* const gram =
            (const struct dj_desc_gen_gram*)d_desc_gen_at(_grams,
                                                          i);

        held = d_desc_gen_line(_gen,
                               &out,
                               "    // %s\n    static const DConstruction<"
                               "lang::%s> %s = { \"%s\", \"%s\" };",
                               d_internal_desc_gen_comment(_gen,
                                                           gram->line),
                               _language,
                               d_internal_desc_gen_handle(_gen,
                                                          gram),
                               gram->name,
                               gram->category);
    }

    held = (held == 0) ? d_internal_desc_gen_namespaces(_gen,
                                                        &out,
                                                        _space,
                                                        0)
                       : -1;
    held = (held == 0) ? d_desc_gen_line(_gen,
                                         &out,
                                         "\nNS_END  // desc\nNS_END  // "
                                         "djinterp\n\n\n#endif  // %s\n",
                                         _guard)
                       : -1;

    return (held == 0) ? d_desc_gen_add_file(_gen,
                                             _path,
                                             &out)
                       : -1;
}

/*
d_desc_gen_core_hpp
  Makes a language's core constructions as handles (desc_<tag>_grammar.hpp),
from its core.gram.
*/
int
d_desc_gen_core_hpp(
    struct dj_desc_gen*            _gen,
    const struct dj_desc_gen_lang* _lang
)
{
    struct dj_desc_gen_text  path     = { NULL, 0u, 0u, 0u };
    struct dj_desc_gen_text  guard    = { NULL, 0u, 0u, 0u };
    struct dj_desc_gen_text  what     = { NULL, 0u, 0u, 0u };
    struct dj_desc_gen_text  from     = { NULL, 0u, 0u, 0u };
    struct dj_desc_gen_text  layout   = { NULL, 0u, 0u, 0u };
    struct dj_desc_gen_array grams;  // filled before it is read
    const char*              includes[2] = { NULL };
    const char* const        name     = d_desc_gen_cpp_name(_gen,
                                                            _lang->name);
    int                      held     = (name != NULL) ? 0 : -1;

    d_desc_gen_array_init(&grams,
                          sizeof(struct dj_desc_gen_gram));
    held = (held == 0) ? d_desc_gen_format(_gen,
                                           &from,
                                           D_DESC_GEN_RES "/%s/core.gram",
                                           _lang->tag)
                       : -1;
    held = (held == 0) ? d_desc_gen_constructions(_gen,
                                                  &_lang->gram,
                                                  from.data,
                                                  &grams)
                       : -1;
    held = (held == 0) ? d_desc_gen_format(_gen,
                                           &path,
                                           "inc/djinterp/cpp/desc/desc_%s_"
                                           "grammar.hpp",
                                           _lang->tag)
                       : -1;
    held = (held == 0) ? d_desc_gen_format(_gen,
                                           &guard,
                                           "DJINTERP_DESC_%s_GRAMMAR_HPP",
                                           d_desc_gen_upper(_gen,
                                                            _lang->tag,
                                                            _lang->tag))
                       : -1;
    held = (held == 0) ? d_desc_gen_format(_gen,
                                           &what,
                                           "%s's core constructions "
                                           "(core.gram)",
                                           _lang->name)
                       : -1;
    held = (held == 0) ? d_desc_gen_format(_gen,
                                           &layout,
                                           "#include \"./desc_layout.hpp\"  "
                                           "// lang::%s",
                                           name)
                       : -1;
    includes[0] = layout.data;
    includes[1] = "#include \"./desc_style.hpp\"   // DConstruction";

    return (held == 0) ? d_desc_gen_write_grammar_hpp(_gen,
                                                      path.data,
                                                      guard.data,
                                                      what.data,
                                                      name,
                                                      _lang->tag,
                                                      &grams,
                                                      includes,
                                                      from.data)
                       : -1;
}

/**
 * @brief A module's constructions, from its first language's .gram, each
 *        named "domain:name".
 *
 * @param[in,out] _gen     the run.
 * @param[in]     _rel     the .gram's path under the root.
 * @param[in]     _domain  the module's domain.
 * @param[out]    _grams   the constructions (dj_desc_gen_gram).
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_module_grams(
    struct dj_desc_gen*       _gen,
    const char*               _rel,
    const char*               _domain,
    struct dj_desc_gen_array* _grams
)
{
    char                     path[D_DESC_GEN_PATH];  // filled before it is read
    struct dj_desc_gen_array lines;  // filled before it is read
    size_t                   i    = 0u;
    int                      held = d_desc_gen_path(_gen,
                                                    path,
                                                    _gen->root,
                                                    _rel);

    d_desc_gen_array_init(&lines,
                          sizeof(const char*));
    held = (held == 0) ? d_desc_gen_text_lines(_gen,
                                               path,
                                               &lines)
                       : -1;
    held = (held == 0) ? d_desc_gen_constructions(_gen,
                                                  &lines,
                                                  _rel,
                                                  _grams)
                       : -1;

    // each construction named "domain:name"
    for (i = 0u;
         ( (held == 0) &&
           (i < _grams->count) );
         ++i)
    {
        struct dj_desc_gen_gram* const gram =
            (struct dj_desc_gen_gram*)d_desc_gen_at(_grams,
                                                    i);
        struct dj_desc_gen_text        name = { NULL, 0u, 0u, 0u };

        held       = d_desc_gen_format(_gen,
                                       &name,
                                       "%s:%s",
                                       _domain,
                                       gram->name);
        gram->name = name.data;
    }

    return held;
}

/*
d_desc_gen_module_hpp
  Makes a module's constructions as handles, from its first language's .gram,
each named "domain:name".
*/
int
d_desc_gen_module_hpp(
    struct dj_desc_gen*            _gen,
    const struct dj_desc_gen_data* _data,
    const char*                    _first,
    const char*                    _domain,
    const char*                    _hpp,
    const char*                    _ns,
    const char*                    _what
)
{
    struct dj_desc_gen_text        rel    = { NULL, 0u, 0u, 0u };
    struct dj_desc_gen_text        guard  = { NULL, 0u, 0u, 0u };
    struct dj_desc_gen_text        what   = { NULL, 0u, 0u, 0u };
    struct dj_desc_gen_text        space  = { NULL, 0u, 0u, 0u };
    struct dj_desc_gen_text        layout = { NULL, 0u, 0u, 0u };
    struct dj_desc_gen_array       grams;  // filled before it is read
    const struct dj_desc_gen_lang* lang   = NULL;
    const char*                    includes[2] = { NULL };
    size_t                         i      = 0u;
    int                            held   = 0;

    d_desc_gen_array_init(&grams,
                          sizeof(struct dj_desc_gen_gram));

    // the first language
    for (i = 0u; i < _data->langs.count; ++i)
    {
        lang = (strcmp(d_desc_gen_lang(_data,
                                       i)->tag,
                       _first) == 0) ? d_desc_gen_lang(_data,
                                                       i)
                                     : lang;
    }

    held = (lang != NULL) ? d_desc_gen_format(_gen,
                                              &rel,
                                              D_DESC_GEN_RES "/%s/%s.gram",
                                              _first,
                                              _domain)
                          : d_desc_gen_fail(_gen,
                                            "%s: no language %s, which the "
                                            "module is written in first",
                                            _domain,
                                            _first);
    held = (held == 0) ? d_internal_desc_gen_module_grams(_gen,
                                                          rel.data,
                                                          _domain,
                                                          &grams)
                       : -1;

    held = (held == 0) ? d_desc_gen_format(_gen,
                                           &guard,
                                           "DJINTERP_%s",
                                           d_desc_gen_ident(
                                               _gen,
                                               _hpp + strlen("inc/djinterp/"
                                                             "cpp/"),
                                               1))
                       : -1;
    held = (held == 0) ? d_desc_gen_format(_gen,
                                           &what,
                                           "%s's %s constructions (%s.gram)",
                                           _what,
                                           lang->name,
                                           _domain)
                       : -1;
    held = (held == 0) ? d_desc_gen_format(_gen,
                                           &space,
                                           "%s::%s",
                                           _first,
                                           _ns)
                       : -1;
    held = (held == 0) ? d_desc_gen_format(_gen,
                                           &layout,
                                           "#include \"../../desc/"
                                           "desc_layout.hpp\"  // lang::%s",
                                           d_desc_gen_cpp_name(_gen,
                                                               lang->name))
                       : -1;
    includes[0] = layout.data;
    includes[1] = "#include \"../../desc/desc_style.hpp\"   // DConstruction";

    return (held == 0) ? d_desc_gen_write_grammar_hpp(
                             _gen,
                             _hpp,
                             guard.data,
                             what.data,
                             d_desc_gen_cpp_name(_gen,
                                                 lang->name),
                             space.data,
                             &grams,
                             includes,
                             rel.data)
                       : -1;
}
