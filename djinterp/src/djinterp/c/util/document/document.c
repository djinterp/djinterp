/*******************************************************************************
* djinterp [utility]                                                  document.c
*
* DDocument over the writer and the printer: its options keep their own
* copies of the indent and line end, and every destination prints the root.
* make_print_policy's choice of format is a switch.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/util/document/document.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.11
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "../../../../../inc/djinterp/c/util/document/document.h"  // corresponding header
// std
#include <stddef.h>  // size_t, NULL
#include <stdlib.h>  // malloc, free
#include <string.h>  // memcpy, memset, strlen
// djinterp
#include "../../../../../inc/djinterp/c/util/document/document_format.h"  // D_DOC_FORMAT_XML
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t


//==============================================================================
// 1.  INTERNAL
//==============================================================================

/**
 * @brief Copies a string that is never NULL after: NULL copies as empty.
 *
 * @param[in]  _text  the string, or NULL.
 * @param[out] _copy  the copy.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_document_copy(
    const char* _text,
    char**      _copy
)
{
    size_t length = 0u;

    if (_text != NULL)
    {
        length = strlen(_text);
    }

    *_copy = (char*)malloc(length + 1u);

    if (*_copy == NULL)
    {
        return 0;
    }

    if (length > 0u)
    {
        memcpy(*_copy,
               _text,
               length);
    }

    (*_copy)[length] = '\0';

    return 1;
}

/**
 * @brief Tells whether a document has a root to print.
 *
 * @param[in] _document  the document, or NULL.
 *
 * @return 1 or 0.
 */
static int32_t
d_internal_doc_document_ready(
    const struct dj_doc_document* _document
)
{
    if (_document == NULL)
    {
        return 0;
    }

    return (_document->writer.count > 0u) ? 1 : 0;
}


//==============================================================================
// 2.  THE DOCUMENT
//==============================================================================

/*
d_doc_document_init
  The options point at the defaults until a string is set.
*/
void
d_doc_document_init(
    struct dj_doc_document*           _document,
    const struct dj_doc_print_policy* _policy
)
{
    if (_document == NULL)
    {
        return;
    }

    memset(_document,
           0,
           sizeof(*_document));
    d_doc_writer_init(&_document->writer);
    d_doc_print_options_init(&_document->options);
    _document->policy = (_policy != NULL) ? _policy
                                          : d_doc_print_policy_xml();

    return;
}

/*
d_doc_document_free
  The writer, then the strings.
*/
void
d_doc_document_free(
    struct dj_doc_document* _document
)
{
    if (_document == NULL)
    {
        return;
    }

    d_doc_writer_free(&_document->writer);
    free(_document->indent);
    free(_document->newline);
    memset(_document,
           0,
           sizeof(*_document));

    return;
}

/*
d_doc_document_root
  The writer's root.
*/
int32_t
d_doc_document_root(
    struct dj_doc_document* _document,
    const char*             _name,
    struct dj_doc_cursor*   _cursor
)
{
    if (_document == NULL)
    {
        return d_doc_writer_root(NULL,
                                 _name,
                                 _cursor);
    }

    return d_doc_writer_root(&_document->writer,
                             _name,
                             _cursor);
}

/*
d_doc_document_at
  The writer's at.
*/
struct dj_doc_cursor
d_doc_document_at(
    struct dj_doc_document* _document,
    dj_index                _index
)
{
    return d_doc_writer_at((_document != NULL) ? &_document->writer
                                               : NULL,
                           _index);
}

/*
d_doc_document_writer
  The writer.
*/
const struct dj_doc_writer*
d_doc_document_writer(
    const struct dj_doc_document* _document
)
{
    if (_document == NULL)
    {
        return NULL;
    }

    return &_document->writer;
}


//==============================================================================
// 3.  OPTIONS
//==============================================================================

/*
d_doc_document_pretty
  The flag.
*/
void
d_doc_document_pretty(
    struct dj_doc_document* _document,
    int32_t                 _pretty
)
{
    if (_document == NULL)
    {
        return;
    }

    _document->options.pretty = _pretty ? 1 : 0;

    return;
}

/*
d_doc_document_indent
  The copy replaces the document's own.
*/
int32_t
d_doc_document_indent(
    struct dj_doc_document* _document,
    const char*             _indent
)
{
    char* copy = NULL;

    if (_document == NULL)
    {
        return 0;
    }

    if (!d_internal_doc_document_copy(_indent,
                                      &copy))
    {
        return 0;
    }

    free(_document->indent);
    _document->indent         = copy;
    _document->options.indent = copy;

    return 1;
}

/*
d_doc_document_set_options
  Both strings are copied before either replaces the document's.
*/
int32_t
d_doc_document_set_options(
    struct dj_doc_document*            _document,
    const struct dj_doc_print_options* _options
)
{
    char* indent  = NULL;
    char* newline = NULL;

    if ( (_document == NULL) ||
         (_options == NULL) )
    {
        return 0;
    }

    if ( (!d_internal_doc_document_copy(_options->indent,
                                        &indent)) ||
         (!d_internal_doc_document_copy(_options->newline,
                                        &newline)) )
    {
        free(indent);

        return 0;
    }

    free(_document->indent);
    free(_document->newline);
    _document->indent          = indent;
    _document->newline         = newline;
    _document->options.indent  = indent;
    _document->options.newline = newline;
    _document->options.pretty  = _options->pretty ? 1 : 0;

    return 1;
}

/*
d_doc_document_options
  The options.
*/
const struct dj_doc_print_options*
d_doc_document_options(
    const struct dj_doc_document* _document
)
{
    if (_document == NULL)
    {
        return NULL;
    }

    return &_document->options;
}


//==============================================================================
// 4.  DESTINATIONS
//==============================================================================

/*
d_doc_document_to_string
  The root, node 0.
*/
int32_t
d_doc_document_to_string(
    const struct dj_doc_document* _document,
    struct dj_string*             _out
)
{
    if (!d_internal_doc_document_ready(_document))
    {
        return 0;
    }

    return d_doc_print_to_string(&_document->writer,
                                 0,
                                 &_document->options,
                                 _document->policy,
                                 _out);
}

/*
d_doc_document_to_sink
  The root, node 0.
*/
int32_t
d_doc_document_to_sink(
    const struct dj_doc_document*   _document,
    const struct dj_doc_print_sink* _sink
)
{
    if (!d_internal_doc_document_ready(_document))
    {
        return 0;
    }

    return d_doc_print(&_document->writer,
                       0,
                       &_document->options,
                       _document->policy,
                       _sink);
}

/*
d_doc_document_to_file
  The root, node 0.
*/
int32_t
d_doc_document_to_file(
    const struct dj_doc_document* _document,
    const char*                   _path
)
{
    if (!d_internal_doc_document_ready(_document))
    {
        return 0;
    }

    return d_doc_print_to_file(&_document->writer,
                               0,
                               _path,
                               &_document->options,
                               _document->policy);
}


//==============================================================================
// 5.  FORMATS
//==============================================================================

/*
d_doc_print_policy_for
  XML alone, as make_print_policy's switch.
*/
const struct dj_doc_print_policy*
d_doc_print_policy_for(
    int32_t _format
)
{
    if (_format == D_DOC_FORMAT_XML)
    {
        return d_doc_print_policy_xml();
    }

    return NULL;
}

/*
d_doc_document_init_for
  A document of the format's policy, or none.
*/
int32_t
d_doc_document_init_for(
    struct dj_doc_document* _document,
    int32_t                 _format
)
{
    const struct dj_doc_print_policy* policy = NULL;

    if (_document == NULL)
    {
        return 0;
    }

    policy = d_doc_print_policy_for(_format);

    if (policy == NULL)
    {
        memset(_document,
               0,
               sizeof(*_document));

        return 0;
    }

    d_doc_document_init(_document,
                        policy);

    return 1;
}
