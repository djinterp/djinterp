/*******************************************************************************
* djinterp [parsegen]                                            abnf_internal.h
*
*   What the ABNF frontend's files share and nothing else sees: the reader's
* state, and the entry the checks use to add a core rule.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/parsegen/c/abnf_internal.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_C_PARSEGEN_ABNF_INTERNAL_H
#define DJINTERP_C_PARSEGEN_ABNF_INTERNAL_H 1

// djinterp
#include "../../../../../inc/djinterp/modules/parsegen/c/abnf.h"  // the ABNF front end

#if defined(INT64_MAX)


// D_INTERNAL_ABNF_NAME
//   macro: the longest rule name any cap may allow.
#define D_INTERNAL_ABNF_NAME        1024u

// D_INTERNAL_ABNF_ERRORS
//   macro: how many syntax errors one spec reports before it stops telling.
#define D_INTERNAL_ABNF_ERRORS      64u

// D_INTERNAL_ABNF_NESTING
//   macro: how deeply groups and options may nest; each adds a few levels of
// expression, and the grammar's own depth cap is D_PARSEGEN_MAX_DEPTH.
#define D_INTERNAL_ABNF_NESTING     (D_PARSEGEN_MAX_DEPTH / 4u)

// dj_parsegen_internal_abnf
//   struct: one spec being read. `stack` holds the members of the sequences
// and choices being built, nested ones above their parents'; `bytes` is
// where a literal's text is put together.
struct dj_parsegen_internal_abnf
{
    struct dj_parsegen_grammar* g;
    struct dj_parse_diag_sink*  diag;
    const char*                 text;
    size_t                      length;
    size_t                      at;
    uint32_t                    source;
    uint32_t                    flags;
    uint32_t                    max_rules;
    uint32_t                    max_name;
    uint32_t                    depth;
    uint32_t                    errors;
    int                         failed;
    int                         reserved;
    int32_t*                    stack;
    uint32_t                    stack_count;
    uint32_t                    stack_capacity;
    char*                       bytes;
    uint32_t                    bytes_capacity;
    uint32_t                    bytes_count;
    char                        name[D_INTERNAL_ABNF_NAME + 1u];
};

D_EXTERN_C_BEGIN

/**
 * @brief Defines the core rule a name gives, if it is one (RFC 5234, Appendix
 *        B), as ABNF read under the source "abnf-core".
 *
 * @param[in,out] _grammar  the grammar.
 * @param[in]     _name     the rule's name, in lower case.
 * @param[in,out] _diag     the sink.
 * @return 1 if it was defined; 0 if the name is no core rule; -1 on failure.
 */
int
d_parsegen_abnf_internal_core(
    struct dj_parsegen_grammar* _grammar,
    const char*                 _name,
    struct dj_parse_diag_sink*  _diag
);

/**
 * @brief Reports a problem at a byte range of a text, with its line and column.
 *
 * @param[in,out] _diag      the sink.
 * @param[in]     _severity  the severity.
 * @param[in]     _code      a dj_parsegen_abnf_diag code.
 * @param[in]     _text      the text, or NULL for no line and column.
 * @param[in]     _source    the text's source.
 * @param[in]     _offset    the range's start.
 * @param[in]     _length    its length.
 * @param[in]     _message   the message.
 */
void
d_parsegen_abnf_internal_report(
    struct dj_parse_diag_sink* _diag,
    int                        _severity,
    int                        _code,
    const char*                _text,
    uint32_t                   _source,
    size_t                     _offset,
    size_t                     _length,
    const char*                _message
);

/**
 * @brief The line and column of a byte of a text, from 1; a line ends at LF.
 *
 * @param[in]  _text    the text.
 * @param[in]  _offset  the byte.
 * @param[out] _line    receives the line.
 * @param[out] _column  receives the column, in bytes.
 */
void
d_parsegen_abnf_internal_line(
    const char* _text,
    size_t      _offset,
    uint32_t*   _line,
    uint32_t*   _column
);

D_EXTERN_C_END

#endif  // defined(INT64_MAX)


#endif  // DJINTERP_C_PARSEGEN_ABNF_INTERNAL_H
