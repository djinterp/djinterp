/*******************************************************************************
* djinterp [tools]                                                       dscan.c
*
*   The block-end scanner: dawk's lexer over the block's text, counting the
* braces the program opens, until one closes the block, the text ends, or
* the lexer stops. What stopped the lexer, and whether the text ran out
* first, is the lexer's to say (d_awk_lexer_fault); this unit maps it onto a
* status, a code and a diagnostic.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/tools/dawk/dscan.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../inc/djinterp/tools/dawk/dscan.h"  // corresponding header
// djinterp
#include "../../../../inc/djinterp/tools/dawk/dlex.h"  // d_awk_lexer_*


//==============================================================================
// THE CODES
//==============================================================================

// dj_internal_scan_messages
//   table: each code's static text, in dj_awk_scan_diag's order; the
// lexer's own words for those it shares.
static const char* const dj_internal_scan_messages[] =
{
    "the text ends before the block's closing brace",
    "unterminated string literal",
    "unterminated regular expression",
    "unterminated escape",
    "unexpected byte",
    "out of memory"
};

/**
 * @brief The scanner's code for what stopped the lexer.
 *
 * @param[in] _fault  the lexer's error.
 * @return the scanner's code.
 */
static
enum dj_awk_scan_diag
d_internal_scan_code(
    enum dj_awk_lex_error _fault
)
{
    // each lexer fault to its diagnostic
    switch (_fault)
    {
        case D_AWK_LEX_STRING: return D_AWK_SCAN_DIAG_STRING;
        case D_AWK_LEX_REGEX:  return D_AWK_SCAN_DIAG_REGEX;
        case D_AWK_LEX_ESCAPE: return D_AWK_SCAN_DIAG_ESCAPE;
        case D_AWK_LEX_BYTE:   return D_AWK_SCAN_DIAG_BYTE;
        case D_AWK_LEX_MEMORY: return D_AWK_SCAN_DIAG_MEMORY;
        default:               return D_AWK_SCAN_DIAG_BLOCK;
    }
}

/**
 * @brief The byte offset of a line and column in the text: the line's first
 *        byte, plus the column less one, columns being bytes.
 *
 * @param[in] _text    the text.
 * @param[in] _length  the length of `_text`, in bytes.
 * @param[in] _line    the line's number.
 * @param[in] _column  the column, counted from 1.
 * @return the offset; the text's length for a position past its end.
 *
 * A position past the text's end is its end.
 */
static
size_t
d_internal_scan_offset(
    const char* _text,
    size_t      _length,
    size_t      _line,
    size_t      _column
)
{
    size_t at   = 0u;
    size_t line = 1u;

    // to the line's first byte
    while ( (line < _line) &&
            (at < _length) )
    {
        if (_text[at] == '\n')
        {
            ++line;
        }

        ++at;
    }

    at += (_column > 0u) ? (_column - 1u) : 0u;

    return (at < _length) ? at : _length;
}

/**
 * @brief A size as a span's 32-bit field, the most it holds where it is larger.
 *
 * @param[in] _value  the value.
 * @return the size; UINT32_MAX where it is larger.
 */
static
uint32_t
d_internal_scan_u32(
    size_t _value
)
{
    return (_value < (size_t)UINT32_MAX) ? (uint32_t)_value : UINT32_MAX;
}

/**
 * @brief Reports a scan that failed to the sink: its span is the end's position
 *        plus _at's place.
 *
 * @param[in,out] _diag   the sink; NULL reports nothing.
 * @param[in]     _at     the block's place in its file.
 * @param[in]     _end    the scan's end.
 * @param[in]     _words  the lexer's own words, or NULL.
 */
static
void
d_internal_scan_report(
    struct dj_parse_diag_sink*     _diag,
    const struct dj_parse_span*    _at,
    const struct dj_awk_block_end* _end,
    const char*                    _words
)
{
    struct dj_parse_diag_report report = {0};
    struct dj_parse_span        base   = { 0u, 0u, 0u, 1u, 1u };

    // no sink, no report
    if (_diag == NULL)
    {
        return;
    }

    if (_at != NULL)
    {
        base = *_at;
    }

    report.severity   = (uint8_t)( (_end->status == D_AWK_BLOCK_NO_MEMORY)
                                   ? D_PARSE_SEVERITY_FATAL
                                   : D_PARSE_SEVERITY_ERROR );
    report.flags      = (uint8_t)( (_end->status == D_AWK_BLOCK_UNCLOSED)
                                   ? D_PARSE_DIAG_FLAG_INCOMPLETE
                                   : 0u );
    report.domain     = (uint16_t)D_PARSE_DIAG_DOMAIN_AWK;
    report.code       = (uint16_t)_end->code;
    report.fact_count = 0u;
    report.pattern    = NULL;
    report.message    = _words;
    report.facts      = NULL;

    report.span.source = base.source;
    report.span.offset = d_internal_scan_u32((size_t)base.offset +
                                             _end->offset);
    report.span.length = 0u;
    report.span.line   = 0u;
    report.span.column = 0u;

    // a line and column only where the base has them
    if (base.line != 0u)
    {
        report.span.line   = d_internal_scan_u32((size_t)base.line +
                                                 _end->line - 1u);
        report.span.column =
            d_internal_scan_u32((_end->line == 1u)
                                ? ((size_t)base.column + _end->column - 1u)
                                : _end->column);
    }

    (void)d_parse_diag_report(_diag,
                              &report,
                              1u);

    return;
}

/**
 * @brief Fills a scan's end from a lexer that stopped short of the closing
 *        brace: at the text's end, the block UNCLOSED; at an error, UNCLOSED
 *        where the text ran out first and LEXICAL where it did not, or
 *        NO_MEMORY.
 *
 * @param[in]  _lexer   the lexer.
 * @param[in]  _text    the text.
 * @param[in]  _length  the length of `_text`, in bytes.
 * @param[out] _end     receives the scan's end.
 * @return the lexer's own words; NULL at the text's end.
 */
static
const char*
d_internal_scan_stopped(
    const struct dj_awk_lexer* _lexer,
    const char*                _text,
    size_t                     _length,
    struct dj_awk_block_end*   _end
)
{
    bool                        incomplete = false;
    const enum dj_awk_lex_error fault      = d_awk_lexer_fault(_lexer,
                                                               &incomplete);

    _end->line   = d_awk_lexer_line(_lexer);
    _end->column = d_awk_lexer_column(_lexer);
    _end->offset = d_internal_scan_offset(_text,
                                          _length,
                                          _end->line,
                                          _end->column);
    _end->code   = d_internal_scan_code(fault);

    // a lexer out of memory is no fault of the text
    if (fault == D_AWK_LEX_MEMORY)
    {
        _end->status = D_AWK_BLOCK_NO_MEMORY;
    }
    else if ( (fault != D_AWK_LEX_OK) &&
              (!incomplete) )
    {
        _end->status = D_AWK_BLOCK_LEXICAL;
    }
    else
    {
        _end->status = D_AWK_BLOCK_UNCLOSED;
    }

    return d_awk_lexer_error(_lexer);
}


//==============================================================================
// THE SCANNER
//==============================================================================

/*
d_awk_scan_block
  A closing brace at depth 0 ends the block; an opening one deepens it, as a
program's own blocks do. The lexer's end of text with no error, after a
comment say, is the block's text running out.
*/
bool
d_awk_scan_block(
    const char*                 _text,
    size_t                      _length,
    const struct dj_parse_span* _at,
    struct dj_parse_diag_sink*  _diag,
    struct dj_awk_block_end*    _out
)
{
    const char* const       text  = (_text != NULL) ? _text : "";
    struct dj_awk_block_end end   = {0};
    struct dj_awk_token     token = {0};
    struct dj_awk_lexer*    lexer = NULL;
    const char*             words = NULL;
    size_t                  depth = 0u;

    // parameter validation first
    if ( (_text == NULL) &&
         (_length > 0u) )
    {
        return false;
    }

    end.status  = D_AWK_BLOCK_UNCLOSED;
    end.code    = D_AWK_SCAN_DIAG_BLOCK;
    end.offset  = _length;
    end.line    = 0u;
    end.column  = 0u;
    end.message = NULL;

    lexer = d_awk_lexer_new(text,
                            _length,
                            NULL);

    if (lexer == NULL)
    {
        end.status = D_AWK_BLOCK_NO_MEMORY;
        end.code   = D_AWK_SCAN_DIAG_MEMORY;
        end.offset = 0u;
        end.line   = 1u;
        end.column = 1u;
    }
    else
    {
        // token by token, counting braces
        while (d_awk_lexer_next(lexer,
                                &token))
        {
            if (token.kind == D_AWK_TOK_LBRACE)
            {
                ++depth;
            }
            else if (token.kind == D_AWK_TOK_RBRACE)
            {
                // the brace that closes the block is one at depth 0
                if (depth == 0u)
                {
                    end.status = D_AWK_BLOCK_CLOSED;
                    end.line   = token.line;
                    end.column = token.column;
                    end.offset = d_internal_scan_offset(text,
                                                        _length,
                                                        token.line,
                                                        token.column);
                    break;
                }

                --depth;
            }
        }

        // the lexer stopped: at the text's end, or at an error
        if (end.status != D_AWK_BLOCK_CLOSED)
        {
            words = d_internal_scan_stopped(lexer,
                                            text,
                                            _length,
                                            &end);
        }
    }

    if (end.status != D_AWK_BLOCK_CLOSED)
    {
        end.message = dj_internal_scan_messages[end.code];
        d_internal_scan_report(_diag,
                               _at,
                               &end,
                               (words != NULL) ? words : end.message);
    }

    // the lexer's words are its own, so the report is made before it goes
    d_awk_lexer_free(lexer);

    if (_out != NULL)
    {
        *_out = end;
    }

    return (end.status == D_AWK_BLOCK_CLOSED);
}
