/*******************************************************************************
* djinterp [utility]                                          document_printer.c
*
* DDocumentPrinter's walk over the node array: the same bytes in the same
* order, written into the sink as they are made where the C++ builds each
* escaped string first. The policies are static tables.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/util/document/document_printer.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.11
*                                                            revised: 2026.12.29
*******************************************************************************/

#include "../../../../../inc/djinterp/c/util/document/document_printer.h"  // corresponding header
// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t, NULL
#include <stdio.h>    // FILE, fwrite
#include <string.h>   // strcmp, strlen
// djinterp
#include "../../../../../inc/djinterp/c/filesys/file_open.h"  // d_file_open_stream
#include "../../text/xml_internal.h"  // d_internal_xml_letter
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t


//==============================================================================
// 1.  INTERNAL: SINKS AND ESCAPES
//==============================================================================

/**
 * @brief The string sink's write.
 *
 * @param[in] _context  the string.
 * @param[in] _data     the bytes.
 * @param[in] _length   how many.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_print_string_write(
    void*       _context,
    const char* _data,
    size_t      _length
)
{
    if (_length == 0u)
    {
        return 1;
    }

    return d_string_append_buffer((struct dj_string*)_context,
                                  _data,
                                  _length) ? 1 : 0;
}

/**
 * @brief The file sink's write.
 *
 * @param[in] _context  the stream.
 * @param[in] _data     the bytes.
 * @param[in] _length   how many.
 *
 * @return 1, or 0 when they did not all reach the stream.
 */
static int32_t
d_internal_doc_print_file_write(
    void*       _context,
    const char* _data,
    size_t      _length
)
{
    if (_length == 0u)
    {
        return 1;
    }

    return (fwrite(_data,
                   1u,
                   _length,
                   (FILE*)_context) == _length) ? 1 : 0;
}

/**
 * @brief Gives what a character is written as under either policy; it cannot
 *        fail.
 *
 * @param[in]  _text   the text; its first character is the one asked about.
 * @param[in]  _left   its length, at least 1.
 * @param[in]  _value  whether it is an attribute's value.
 * @param[in]  _xml    whether the policy is XML's.
 * @param[out] _taken  receives how many of its bytes that is.
 *
 * @return an entity, a reference or U+FFFD, or NULL for a character written as
 *         it is.
 */
static const char*
d_internal_doc_print_entity(
    const char* _text,
    size_t      _left,
    bool        _value,
    bool        _xml,
    size_t*     _taken
)
{
    *_taken = 1u;

    switch (_text[0])
    {
        case '&':
            return "&amp;";

        case '<':
            return "&lt;";

        case '>':
            return "&gt;";

        case '"':
            return (_value) ? "&quot;" : NULL;

        default:
            break;
    }

    // HTML reads the rest as it is written
    return (_xml) ? d_internal_xml_letter(_text,
                                          _left,
                                          _value,
                                          _taken)
                  : NULL;
}

/**
 * @brief Writes text escaped; runs of characters that are written as they are
 *        go whole.
 *
 * @param[in] _text    the text.
 * @param[in] _length  its length.
 * @param[in] _value   whether it is an attribute's value.
 * @param[in] _xml     whether the policy is XML's.
 * @param[in] _sink    the sink.
 *
 * @return 1, or 0 when a write failed.
 */
static int32_t
d_internal_doc_print_escape(
    const char*                     _text,
    size_t                          _length,
    bool                            _value,
    bool                            _xml,
    const struct dj_doc_print_sink* _sink
)
{
    size_t start = 0u;
    size_t taken = 1u;
    size_t i     = 0u;

    for (i = 0u; i < _length; i += taken)
    {
        const char* const entity = d_internal_doc_print_entity(_text + i,
                                                               _length - i,
                                                               _value,
                                                               _xml,
                                                               &taken);

        if (entity == NULL)
        {
            continue;
        }

        if (!_sink->write(_sink->context,
                          _text + start,
                          i - start))
        {
            return 0;
        }

        if (!_sink->write(_sink->context,
                          entity,
                          strlen(entity)))
        {
            return 0;
        }

        start = i + taken;
    }

    return _sink->write(_sink->context,
                        _text + start,
                        _length - start);
}

/**
 * @brief DXmlPrintPolicy's escape_text.
 *
 * @param[in] _context  unread.
 * @param[in] _text     the text.
 * @param[in] _length   its length.
 * @param[in] _sink     the sink.
 *
 * @return as d_internal_doc_print_escape.
 */
static int32_t
d_internal_doc_print_xml_text(
    const void*                     _context,
    const char*                     _text,
    size_t                          _length,
    const struct dj_doc_print_sink* _sink
)
{
    (void)_context;

    return d_internal_doc_print_escape(_text,
                                       _length,
                                       false,
                                       true,
                                       _sink);
}

/**
 * @brief DXmlPrintPolicy's escape_attribute.
 *
 * @param[in] _context  unread.
 * @param[in] _value    the value.
 * @param[in] _length   its length.
 * @param[in] _sink     the sink.
 *
 * @return as d_internal_doc_print_escape.
 */
static int32_t
d_internal_doc_print_xml_attribute(
    const void*                     _context,
    const char*                     _value,
    size_t                          _length,
    const struct dj_doc_print_sink* _sink
)
{
    (void)_context;

    return d_internal_doc_print_escape(_value,
                                       _length,
                                       true,
                                       true,
                                       _sink);
}

/**
 * @brief DHtmlPrintPolicy's escape_text.
 *
 * @param[in] _context  unread.
 * @param[in] _text     the text.
 * @param[in] _length   its length.
 * @param[in] _sink     the sink.
 *
 * @return as d_internal_doc_print_escape.
 */
static int32_t
d_internal_doc_print_html_text(
    const void*                     _context,
    const char*                     _text,
    size_t                          _length,
    const struct dj_doc_print_sink* _sink
)
{
    (void)_context;

    return d_internal_doc_print_escape(_text,
                                       _length,
                                       false,
                                       false,
                                       _sink);
}

/**
 * @brief DHtmlPrintPolicy's escape_attribute.
 *
 * @param[in] _context  unread.
 * @param[in] _value    the value.
 * @param[in] _length   its length.
 * @param[in] _sink     the sink.
 *
 * @return as d_internal_doc_print_escape.
 */
static int32_t
d_internal_doc_print_html_attribute(
    const void*                     _context,
    const char*                     _value,
    size_t                          _length,
    const struct dj_doc_print_sink* _sink
)
{
    (void)_context;

    return d_internal_doc_print_escape(_value,
                                       _length,
                                       true,
                                       false,
                                       _sink);
}

/**
 * @brief DXmlPrintPolicy's form_of: an empty element closes itself.
 *
 * @param[in] _context   unread.
 * @param[in] _name      unread.
 * @param[in] _is_empty  whether the element is empty.
 *
 * @return an enum dj_doc_element_form.
 */
static int32_t
d_internal_doc_print_xml_form(
    const void* _context,
    const char* _name,
    int32_t     _is_empty
)
{
    (void)_context;
    (void)_name;

    return _is_empty ? D_DOC_FORM_SELF_CLOSING
                     : D_DOC_FORM_PAIRED;
}

/**
 * @brief DHtmlPrintPolicy's form_of: a void element is void, any other
 *        paired, empty or not.
 *
 * @param[in] _context   unread.
 * @param[in] _name      the element's name.
 * @param[in] _is_empty  unread.
 *
 * @return an enum dj_doc_element_form.
 */
static int32_t
d_internal_doc_print_html_form(
    const void* _context,
    const char* _name,
    int32_t     _is_empty
)
{
    (void)_context;
    (void)_is_empty;

    return d_doc_html_is_void_element(_name) ? D_DOC_FORM_VOIDLIKE
                                             : D_DOC_FORM_PAIRED;
}

// dj_internal_doc_print_xml
//   constant: the XML policy.
static const struct dj_doc_print_policy dj_internal_doc_print_xml =
{
    d_internal_doc_print_xml_text,
    d_internal_doc_print_xml_attribute,
    d_internal_doc_print_xml_form,
    NULL
};

// dj_internal_doc_print_html
//   constant: the HTML policy.
static const struct dj_doc_print_policy dj_internal_doc_print_html =
{
    d_internal_doc_print_html_text,
    d_internal_doc_print_html_attribute,
    d_internal_doc_print_html_form,
    NULL
};

// dj_internal_doc_html_voids
//   constant: HTML's void elements, as html.hpp classifies them.
static const char* const dj_internal_doc_html_voids[] =
{
    "area", "base", "br", "col", "embed", "hr", "img", "input", "link",
    "meta", "param", "source", "track", "wbr"
};


//==============================================================================
// 2.  INTERNAL: THE WALK
//==============================================================================

// dj_internal_doc_printer
//   struct: one print: the tree, the options, the policy and the sink.
struct dj_internal_doc_printer
{
    const struct dj_doc_writer*        writer;
    const struct dj_doc_print_options* options;
    const struct dj_doc_print_policy*  policy;
    const struct dj_doc_print_sink*    sink;
};

/**
 * @brief m_put: writes a C string; NULL writes nothing.
 *
 * @param[in] _printer  the print.
 * @param[in] _text     the string, or NULL.
 *
 * @return 1, or 0 when the write failed.
 */
static int32_t
d_internal_doc_put(
    const struct dj_internal_doc_printer* _printer,
    const char*                           _text
)
{
    if (_text == NULL)
    {
        return 1;
    }

    return _printer->sink->write(_printer->sink->context,
                                 _text,
                                 strlen(_text));
}

/**
 * @brief m_indent: a level's indent, `_depth` times, when pretty.
 *
 * @param[in] _printer  the print.
 * @param[in] _depth    the depth.
 *
 * @return 1, or 0 when a write failed.
 */
static int32_t
d_internal_doc_indent(
    const struct dj_internal_doc_printer* _printer,
    size_t                                _depth
)
{
    size_t i = 0u;

    if (!_printer->options->pretty)
    {
        return 1;
    }

    for (i = 0u; i < _depth; ++i)
    {
        if (!d_internal_doc_put(_printer,
                                _printer->options->indent))
        {
            return 0;
        }
    }

    return 1;
}

/**
 * @brief m_newline: the line end, when pretty.
 *
 * @param[in] _printer  the print.
 *
 * @return 1, or 0 when the write failed.
 */
static int32_t
d_internal_doc_newline(
    const struct dj_internal_doc_printer* _printer
)
{
    if (!_printer->options->pretty)
    {
        return 1;
    }

    return d_internal_doc_put(_printer,
                              _printer->options->newline);
}

/**
 * @brief Writes a node's text between a lead and a tail on its own line: a
 *        text node's escaped, a comment's or CDATA's as it is.
 *
 * @param[in] _printer  the print.
 * @param[in] _node     the node.
 * @param[in] _depth    its depth.
 * @param[in] _lead     what comes before, or NULL.
 * @param[in] _tail     what comes after, or NULL.
 * @param[in] _escape   whether the text is escaped.
 *
 * @return 1, or 0 when a write failed.
 */
static int32_t
d_internal_doc_line(
    const struct dj_internal_doc_printer* _printer,
    const struct dj_doc_node*             _node,
    size_t                                _depth,
    const char*                           _lead,
    const char*                           _tail,
    int32_t                               _escape
)
{
    int32_t done = 0;

    done = d_internal_doc_indent(_printer,
                                 _depth)  &&
           d_internal_doc_put(_printer,
                              _lead);

    if (done)
    {
        done = _escape
                   ? _printer->policy->escape_text(_printer->policy->context,
                                                   _node->text,
                                                   strlen(_node->text),
                                                   _printer->sink)
                   : d_internal_doc_put(_printer,
                                        _node->text);
    }

    return done                           &&
           d_internal_doc_put(_printer,
                              _tail)      &&
           d_internal_doc_newline(_printer);
}

/**
 * @brief m_print_attributes: ` name="value"` for each, the value escaped.
 *
 * @param[in] _printer  the print.
 * @param[in] _node     the element.
 *
 * @return 1, or 0 when a write failed.
 */
static int32_t
d_internal_doc_attributes(
    const struct dj_internal_doc_printer* _printer,
    const struct dj_doc_node*             _node
)
{
    const struct dj_doc_attribute* pair = NULL;
    size_t                         i    = 0u;

    for (i = 0u; i < _node->attribute_count; ++i)
    {
        pair = &_node->attributes[i];

        if ( (!d_internal_doc_put(_printer,
                                  " "))        ||
             (!d_internal_doc_put(_printer,
                                  pair->key))  ||
             (!d_internal_doc_put(_printer,
                                  "=\"")) )
        {
            return 0;
        }

        if ( (!_printer->policy->escape_attribute(_printer->policy->context,
                                                  pair->value,
                                                  strlen(pair->value),
                                                  _printer->sink)) ||
             (!d_internal_doc_put(_printer,
                                  "\"")) )
        {
            return 0;
        }
    }

    return 1;
}

/**
 * @brief Writes `</name>`.
 *
 * @param[in] _printer  the print.
 * @param[in] _name     the name.
 *
 * @return 1, or 0 when a write failed.
 */
static int32_t
d_internal_doc_close(
    const struct dj_internal_doc_printer* _printer,
    const char*                           _name
)
{
    return d_internal_doc_put(_printer,
                              "</")   &&
           d_internal_doc_put(_printer,
                              _name)  &&
           d_internal_doc_put(_printer,
                              ">");
}

// forward declarations
/**
 * @brief m_print: a node by its kind.
 *
 * @param[in] _printer  the print.
 * @param[in] _index    the node's index.
 * @param[in] _depth    its depth.
 *
 * @return 1, or 0 when a write failed.
 */
static int32_t
d_internal_doc_print_node(
    const struct dj_internal_doc_printer* _printer,
    dj_index                              _index,
    size_t                                _depth
);

/**
 * @brief Writes an element's content and close: its children a level
 *        deeper, or its escaped text.
 *
 * @param[in] _printer  the print.
 * @param[in] _node     the element.
 * @param[in] _depth    its depth.
 *
 * @return 1, or 0 when a write failed.
 */
static int32_t
d_internal_doc_content(
    const struct dj_internal_doc_printer* _printer,
    const struct dj_doc_node*             _node,
    size_t                                _depth
)
{
    const char* name  = _node->name;
    dj_index    child = _node->first_child;

    if (child == D_DOC_NONE)
    {
        return _printer->policy->escape_text(_printer->policy->context,
                                             _node->text,
                                             strlen(_node->text),
                                             _printer->sink) &&
               d_internal_doc_close(_printer,
                                    name);
    }

    if (!d_internal_doc_newline(_printer))
    {
        return 0;
    }

    while (child != D_DOC_NONE)
    {
        if (!d_internal_doc_print_node(_printer,
                                       child,
                                       _depth + 1u))
        {
            return 0;
        }

        child = _printer->writer->nodes[child].next_sibling;
    }

    return d_internal_doc_indent(_printer,
                                 _depth) &&
           d_internal_doc_close(_printer,
                                name);
}

/**
 * @brief m_print_element: the open tag, then by the element's form a void
 *        end, an empty element's end, or its content and close.
 *
 * @param[in] _printer  the print.
 * @param[in] _node     the element.
 * @param[in] _depth    its depth.
 *
 * @return 1, or 0 when a write failed.
 */
static int32_t
d_internal_doc_element(
    const struct dj_internal_doc_printer* _printer,
    const struct dj_doc_node*             _node,
    size_t                                _depth
)
{
    int32_t empty = 0;
    int32_t form  = D_DOC_FORM_PAIRED;

    if ( (!d_internal_doc_indent(_printer,
                                 _depth))    ||
         (!d_internal_doc_put(_printer,
                              "<"))          ||
         (!d_internal_doc_put(_printer,
                              _node->name))  ||
         (!d_internal_doc_attributes(_printer,
                                     _node)) )
    {
        return 0;
    }

    empty = ( (_node->first_child == D_DOC_NONE) &&
              (_node->text[0] == '\0') ) ? 1 : 0;
    form  = _printer->policy->form_of(_printer->policy->context,
                                      _node->name,
                                      empty);

    if (form == D_DOC_FORM_VOIDLIKE)
    {
        return d_internal_doc_put(_printer,
                                  ">") &&
               d_internal_doc_newline(_printer);
    }

    if (empty)
    {
        if (form == D_DOC_FORM_SELF_CLOSING)
        {
            return d_internal_doc_put(_printer,
                                      "/>") &&
                   d_internal_doc_newline(_printer);
        }

        return d_internal_doc_put(_printer,
                                  ">")            &&
               d_internal_doc_close(_printer,
                                    _node->name)  &&
               d_internal_doc_newline(_printer);
    }

    return d_internal_doc_put(_printer,
                              ">")         &&
           d_internal_doc_content(_printer,
                                  _node,
                                  _depth)  &&
           d_internal_doc_newline(_printer);
}

/*
d_internal_doc_print_node
  A node by its kind: text, a comment and a CDATA section each a line of its
own, an element with what it holds a level deeper.
*/
static int32_t
d_internal_doc_print_node(
    const struct dj_internal_doc_printer* _printer,
    dj_index                              _index,
    size_t                                _depth
)
{
    const struct dj_doc_node* node = &_printer->writer->nodes[_index];

    switch (node->kind)
    {
        case D_DOC_NODE_TEXT:
            return d_internal_doc_line(_printer,
                                       node,
                                       _depth,
                                       NULL,
                                       NULL,
                                       1);

        case D_DOC_NODE_COMMENT:
            return d_internal_doc_line(_printer,
                                       node,
                                       _depth,
                                       "<!--",
                                       "-->",
                                       0);

        case D_DOC_NODE_CDATA_SECTION:
            return d_internal_doc_line(_printer,
                                       node,
                                       _depth,
                                       "<![CDATA[",
                                       "]]>",
                                       0);

        default:
            return d_internal_doc_element(_printer,
                                          node,
                                          _depth);
    }
}


//==============================================================================
// 3.  SINKS
//==============================================================================

/*
d_doc_print_string_sink
  Appends.
*/
struct dj_doc_print_sink
d_doc_print_string_sink(
    struct dj_string* _out
)
{
    struct dj_doc_print_sink sink = { NULL, NULL };

    sink.write   = d_internal_doc_print_string_write;
    sink.context = _out;

    return sink;
}

/*
d_doc_print_file_sink
  fwrite.
*/
struct dj_doc_print_sink
d_doc_print_file_sink(
    FILE* _file
)
{
    struct dj_doc_print_sink sink = { NULL, NULL };

    sink.write   = d_internal_doc_print_file_write;
    sink.context = _file;

    return sink;
}


//==============================================================================
// 4.  POLICIES
//==============================================================================

/*
d_doc_print_policy_xml
  The static XML table.
*/
const struct dj_doc_print_policy*
d_doc_print_policy_xml(
    void
)
{
    return &dj_internal_doc_print_xml;
}

/*
d_doc_print_policy_html
  The static HTML table.
*/
const struct dj_doc_print_policy*
d_doc_print_policy_html(
    void
)
{
    return &dj_internal_doc_print_html;
}

/*
d_doc_html_is_void_element
  Case-sensitive, as html_kind_from_name.
*/
int32_t
d_doc_html_is_void_element(
    const char* _name
)
{
    const size_t count = sizeof(dj_internal_doc_html_voids) /
                         sizeof(dj_internal_doc_html_voids[0]);
    size_t       i     = 0u;

    if (_name == NULL)
    {
        return 0;
    }

    for (i = 0u; i < count; ++i)
    {
        if (strcmp(_name,
                   dj_internal_doc_html_voids[i]) == 0)
        {
            return 1;
        }
    }

    return 0;
}


//==============================================================================
// 5.  OPTIONS
//==============================================================================

// d_doc_print_options_init is document_printer_options.c's.


//==============================================================================
// 6.  PRINTING
//==============================================================================

/*
d_doc_print
  Defaults fill a NULL options or policy.
*/
int32_t
d_doc_print(
    const struct dj_doc_writer*        _writer,
    dj_index                           _node,
    const struct dj_doc_print_options* _options,
    const struct dj_doc_print_policy*  _policy,
    const struct dj_doc_print_sink*    _sink
)
{
    struct dj_internal_doc_printer printer  = { NULL, NULL, NULL, NULL };
    struct dj_doc_print_options    defaults = { NULL, NULL, 0 };

    if ( (_sink == NULL) ||
         (_sink->write == NULL) )
    {
        return 0;
    }

    if (d_doc_writer_node(_writer,
                          _node) == NULL)
    {
        return 0;
    }

    d_doc_print_options_init(&defaults);
    printer.writer  = _writer;
    printer.options = (_options != NULL) ? _options
                                         : &defaults;
    printer.policy  = (_policy != NULL) ? _policy
                                        : &dj_internal_doc_print_xml;
    printer.sink    = _sink;

    return d_internal_doc_print_node(&printer,
                                     _node,
                                     0u);
}

/*
d_doc_print_to_string
  Through the string sink.
*/
int32_t
d_doc_print_to_string(
    const struct dj_doc_writer*        _writer,
    dj_index                           _node,
    const struct dj_doc_print_options* _options,
    const struct dj_doc_print_policy*  _policy,
    struct dj_string*                  _out
)
{
    struct dj_doc_print_sink sink = { NULL, NULL };

    if (_out == NULL)
    {
        return 0;
    }

    sink = d_doc_print_string_sink(_out);

    return d_doc_print(_writer,
                       _node,
                       _options,
                       _policy,
                       &sink);
}

/*
d_doc_print_to_file
  The close counts, as fclose's does.
*/
int32_t
d_doc_print_to_file(
    const struct dj_doc_writer*        _writer,
    dj_index                           _node,
    const char*                        _path,
    const struct dj_doc_print_options* _options,
    const struct dj_doc_print_policy*  _policy
)
{
    struct dj_doc_print_sink sink    = { NULL, NULL };
    FILE*                    file    = NULL;
    int32_t                  printed = 0;

    if (_path == NULL)
    {
        return 0;
    }

    file = d_file_open_stream(_path,
                              "wb");

    if (file == NULL)
    {
        return 0;
    }

    sink    = d_doc_print_file_sink(file);
    printed = d_doc_print(_writer,
                          _node,
                          _options,
                          _policy,
                          &sink);

    if (d_file_close_stream(file) != 0)
    {
        return 0;
    }

    return printed;
}
