/*******************************************************************************
* djinterp [utility]                                           document_format.c
*
* The document formats' spellings and classes.
*   Each format's name and extension sit in one row of a table indexed by its
* value, so the two cannot drift apart; the aliases are a second table, read
* after the names, as the C++'s reads its canonical spellings first.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/util/document/document_format.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../../inc/djinterp/c/util/document/document_format.h"  // corresponding header
// std
#include <stddef.h>  // size_t, NULL
#include <string.h>  // memcmp, strlen
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t


// dj_internal_doc_format_row
//   struct: a format's token and its extension.
struct dj_internal_doc_format_row
{
    const char* name;
    const char* extension;
};

// dj_internal_doc_format_alias
//   struct: a token a person writes for a format, and the format.
struct dj_internal_doc_format_alias
{
    const char* token;
    int32_t     format;
};

// dj_internal_doc_formats
//   the catalogue's rows, indexed by format.
static const struct dj_internal_doc_format_row dj_internal_doc_formats[] =
{
    { "html",     ".html" },
    { "markdown", ".md"   },
    { "pdf",      ".pdf"  },
    { "tex",      ".tex"  },
    { "text",     ".txt"  },
    { "wiki",     ".wiki" },
    { "xml",      ".xml"  }
};

// dj_internal_doc_format_aliases
//   the aliases, read after the names.
static const struct dj_internal_doc_format_alias
    dj_internal_doc_format_aliases[] =
{
    { "txt",   (int32_t)D_DOC_FORMAT_TEXT     },
    { "md",    (int32_t)D_DOC_FORMAT_MARKDOWN },
    { "htm",   (int32_t)D_DOC_FORMAT_HTML     },
    { "latex", (int32_t)D_DOC_FORMAT_TEX      }
};

/**
 * @brief Tells whether a token is exactly a C string; it cannot fail.
 *
 * @param[in] _token   the token.
 * @param[in] _length  its length in bytes.
 * @param[in] _word    the string.
 *
 * @return 1 when they are the same bytes, and 0 otherwise.
 */
static int32_t
d_internal_doc_format_is(
    const char* _token,
    size_t      _length,
    const char* _word
)
{
    return ( (strlen(_word) == _length) &&
             (memcmp(_token,
                     _word,
                     _length) == 0) ) ? 1 : 0;
}

/*
d_doc_format_is_valid
  One of the seven.
*/
int32_t
d_doc_format_is_valid(
    int32_t _format
)
{
    return ( (_format >= (int32_t)D_DOC_FORMAT_HTML) &&
             (_format < (int32_t)D_DOC_FORMAT_COUNT) ) ? 1 : 0;
}

/*
d_doc_format_name
  The row's name, or text's.
*/
const char*
d_doc_format_name(
    int32_t _format
)
{
    const int32_t format = d_doc_format_is_valid(_format)
                               ? _format
                               : (int32_t)D_DOC_FORMAT_TEXT;

    return dj_internal_doc_formats[format].name;
}

/*
d_doc_format_extension
  The row's extension, or text's.
*/
const char*
d_doc_format_extension(
    int32_t _format
)
{
    const int32_t format = d_doc_format_is_valid(_format)
                               ? _format
                               : (int32_t)D_DOC_FORMAT_TEXT;

    return dj_internal_doc_formats[format].extension;
}

/*
d_doc_format_from_name
  The names first, then the aliases.
*/
int32_t
d_doc_format_from_name(
    const char* _token,
    size_t      _length,
    int32_t     _fallback
)
{
    int32_t f = 0;
    size_t  a = 0u;

    if (_token == NULL)
    {
        return _fallback;
    }

    for (f = 0; f < (int32_t)D_DOC_FORMAT_COUNT; ++f)
    {
        if (d_internal_doc_format_is(_token,
                                     _length,
                                     dj_internal_doc_formats[f].name))
        {
            return f;
        }
    }

    for (a = 0u;
         a < (sizeof(dj_internal_doc_format_aliases) /
              sizeof(dj_internal_doc_format_aliases[0]));
         ++a)
    {
        if (d_internal_doc_format_is(_token,
                                     _length,
                                     dj_internal_doc_format_aliases[a].token))
        {
            return dj_internal_doc_format_aliases[a].format;
        }
    }

    return _fallback;
}

/*
d_doc_format_from_name_z
  d_doc_format_from_name over the string's length.
*/
int32_t
d_doc_format_from_name_z(
    const char* _token,
    int32_t     _fallback
)
{
    if (_token == NULL)
    {
        return _fallback;
    }

    return d_doc_format_from_name(_token,
                                  strlen(_token),
                                  _fallback);
}

/*
d_doc_format_is_markup
  XML and HTML.
*/
int32_t
d_doc_format_is_markup(
    int32_t _format
)
{
    return ( (_format == (int32_t)D_DOC_FORMAT_XML) ||
             (_format == (int32_t)D_DOC_FORMAT_HTML) ) ? 1 : 0;
}

/*
d_doc_format_is_binary
  PDF.
*/
int32_t
d_doc_format_is_binary(
    int32_t _format
)
{
    return (_format == (int32_t)D_DOC_FORMAT_PDF) ? 1 : 0;
}
