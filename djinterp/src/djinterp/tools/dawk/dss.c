/*******************************************************************************
* djinterp [tools]                                                         dss.c
*
* DSS front end:
*   A hand-written recursive-descent parser over the declarative subset of
* djinterp-dss.peg.  Descent mirrors the grammar's ordered choice directly,
* so the file reads against the .peg line for line and a grammar change has
* one place to land.
*   Storage is a bump arena and an open-addressed intern table, both local to
* this translation unit.  The repository's dj_arena and d_string_intern do the
* same jobs better, and swapping to them is mechanical once the env include
* graph admits them; until then this file stays C11 with no dependency.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/tools/dawk/dss.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.20
*                                                            revised: 2026.12.22
*******************************************************************************/
#include "../../../../inc/djinterp/tools/dawk/dss.h"  // corresponding header
// std
#include <stdlib.h>  // malloc, realloc, free, strtod
#include <string.h>  // memcpy, memcmp, strlen
// djinterp
#include "../../../../inc/djinterp/c/text/text_intern.h"  // dj_text_intern
#include "../../../../inc/djinterp/c/util/dhash.h"  // d_hash_fnv1a32_bytes


//==============================================================================
// 1.  STORAGE
//==============================================================================

// dj_internal_vector
//   struct: a growable array of fixed-size records, addressed by index.
struct dj_internal_vector
{
    unsigned char*  data;
    size_t          stride;
    size_t          count;
    size_t          capacity;
};

// dj_internal_intern
//   struct: text to identifier.  Identifiers index `offsets`, which index
// `text`; the bucket array is open-addressed with a power-of-two mask.
struct dj_internal_intern
{
    char*      text;
    size_t     text_used;
    size_t     text_capacity;

    uint32_t*  offsets;
    size_t     count;
    size_t     capacity;

    uint32_t*  buckets;
    size_t     bucket_mask;
};

// dj_dss_sheet
//   struct: every array the parse produced, plus the intern table they
// refer into.
struct dj_dss_sheet
{
    struct dj_internal_intern  intern;

    struct dj_internal_vector  simples;
    struct dj_internal_vector  compounds;
    struct dj_internal_vector  steps;
    struct dj_internal_vector  selectors;
    struct dj_internal_vector  values;
    struct dj_internal_vector  declarations;
    struct dj_internal_vector  rules;
    struct dj_internal_vector  at_rules;
    struct dj_internal_vector  warnings;

    struct dj_text_intern*    symbols;  // borrowed; NULL until bound
};

// D_INTERNAL_COMPOUND_MAX
//   constant: how many simples a compound may hold.  A compound's simples, a
// selector's steps and a list's selectors are each gathered in a buffer of
// their own before being stored, because a pseudo-class argument parsed in
// the middle of one stores records of its own, and each run must stay
// contiguous in its table.
#define D_INTERNAL_COMPOUND_MAX 32
// D_INTERNAL_STEP_MAX
//   constant: how many steps a selector may hold, gathered as a compound's
// simples are.
#define D_INTERNAL_STEP_MAX     64
// D_INTERNAL_LIST_MAX
//   constant: how many selectors a list may hold, gathered as a compound's
// simples are.
#define D_INTERNAL_LIST_MAX     32

/**
 * @brief Appends one record, doubling the allocation when it is full.
 *
 * @param[in,out] _vector  the vector.
 * @param[in]     _record  the record.
 * @return the record's index; D_DSS_NO_INDEX when the growth failed.
 */
static
uint32_t
d_internal_vector_push(
    struct dj_internal_vector* _vector,
    const void*                _record
)
{
    // a full vector grows first
    if (_vector->count == _vector->capacity)
    {
        const size_t grown = (_vector->capacity == 0)
                           ? 32u
                           : (_vector->capacity * 2u);

        unsigned char* const data = realloc(_vector->data,
                                            grown * _vector->stride);

        // the caller reports the failure; nothing is appended
        if (!data)
        {
            return D_DSS_NO_INDEX;
        }

        _vector->data     = data;
        _vector->capacity = grown;
    }

    memcpy(_vector->data + (_vector->count * _vector->stride),
           _record,
           _vector->stride);

    const uint32_t at = (uint32_t)_vector->count;

    ++_vector->count;

    return at;
}

/**
 * @brief The stored text for an identifier.
 *
 * @param[in] _table  the table.
 * @param[in] _id     the identifier.
 * @return the text, terminated; "" for an identifier the table does not hold.
 *
 * Every stored string carries a terminator, so the result is usable as a C
 * string.
 */
static
const char*
d_internal_intern_text(
    const struct dj_internal_intern* _table,
    uint32_t                         _id
)
{
    // an id the table never gave reads as empty
    if ( (!_table->offsets)     ||
         (_id >= _table->count) )
    {
        return "";
    }

    return _table->text + _table->offsets[_id];
}

/**
 * @brief Rebuilds the bucket array at twice its size and refiles every
 *        identifier.
 *
 * @param[in,out] _table  the table.
 * @return true when refiled; false when the larger array cannot be allocated,
 *         the table left as it was.
 */
static
bool
d_internal_intern_grow(
    struct dj_internal_intern* _table
)
{
    const size_t grown = (_table->bucket_mask == 0)
                       ? 256u
                       : ((_table->bucket_mask + 1u) * 2u);

    uint32_t* const buckets = malloc(grown * sizeof(uint32_t));

    // no room for the larger table
    if (!buckets)
    {
        return false;
    }

    // every bucket empty
    for (size_t at = 0; at < grown; ++at)
    {
        buckets[at] = D_DSS_NO_INDEX;
    }

    free(_table->buckets);

    _table->buckets     = buckets;
    _table->bucket_mask = grown - 1u;

    // then every text put back where it now hashes
    for (uint32_t id = 0; id < (uint32_t)_table->count; ++id)
    {
        const char* const text = _table->text + _table->offsets[id];
        size_t            slot = d_hash_fnv1a32_bytes(D_HASH_FNV1A32_BASIS,
                                                      text,
                                                      strlen(text))
                                 & _table->bucket_mask;

        // the next free bucket
        while (_table->buckets[slot] != D_DSS_NO_INDEX)
        {
            slot = (slot + 1u) & _table->bucket_mask;
        }

        _table->buckets[slot] = id;
    }

    return true;
}

/**
 * @brief The identifier for a counted string, added when new.
 *
 * @param[in,out] _table   the table.
 * @param[in]     _text    the text.
 * @param[in]     _length  the length of `_text`, in bytes.
 * @return the identifier; D_DSS_NO_INDEX when it cannot be stored.
 *
 * Equal text always yields the same identifier, which is what lets the matcher
 * compare names as integers.
 *
 * Long as the table is grown, the text's slot found and the text stored, each a
 * few lines.
 */
static
uint32_t
d_internal_intern_add(
    struct dj_internal_intern* _table,
    const char*                _text,
    size_t                     _length
)
{
    // the first insertion sizes the table
    if ( (_table->bucket_mask == 0)        &&
         (!d_internal_intern_grow(_table)) )
    {
        return D_DSS_NO_INDEX;
    }

    // two thirds full is where open addressing starts to cluster
    if (((_table->count + 1u) * 3u) > ((_table->bucket_mask + 1u) * 2u))
    {
        // a table that cannot grow takes nothing more
        if (!d_internal_intern_grow(_table))
        {
            return D_DSS_NO_INDEX;
        }
    }

    size_t slot = d_hash_fnv1a32_bytes(D_HASH_FNV1A32_BASIS,
                                       _text,
                                       _length) & _table->bucket_mask;

    // the text's bucket, or the first free one
    while (_table->buckets[slot] != D_DSS_NO_INDEX)
    {
        const uint32_t    id    = _table->buckets[slot];
        const char* const found = _table->text + _table->offsets[id];

        // already interned: its id
        if ( (strlen(found) == _length) &&
             (memcmp(found,
                     _text,
                     _length) == 0) )
        {
            return id;
        }

        slot = (slot + 1u) & _table->bucket_mask;
    }

    if ((_table->text_used + _length + 1u) > _table->text_capacity)
    {
        size_t grown = (_table->text_capacity == 0) ? 4096u
                                                    : _table->text_capacity;

        // the text buffer doubles until the text fits
        while (grown < (_table->text_used + _length + 1u))
        {
            grown *= 2u;
        }

        char* const text = realloc(_table->text,
                                   grown);

        // no room for it
        if (!text)
        {
            return D_DSS_NO_INDEX;
        }

        _table->text          = text;
        _table->text_capacity = grown;
    }

    if (_table->count == _table->capacity)
    {
        const size_t grown = (_table->capacity == 0) ? 128u
                                                     : (_table->capacity * 2u);

        uint32_t* const offsets = realloc(_table->offsets,
                                          grown * sizeof(uint32_t));

        if (!offsets)
        {
            return D_DSS_NO_INDEX;
        }

        _table->offsets  = offsets;
        _table->capacity = grown;
    }

    const uint32_t id = (uint32_t)_table->count;

    _table->offsets[id] = (uint32_t)_table->text_used;

    memcpy(_table->text + _table->text_used,
           _text,
           _length);

    _table->text[_table->text_used + _length] = '\0';
    _table->text_used                        += _length + 1u;

    ++_table->count;

    _table->buckets[slot] = id;

    return id;
}


//==============================================================================
// 2.  SCANNING
//==============================================================================

// dj_internal_parser
//   struct: the cursor over the sheet text, the sheet being built, and the
// error slot that a failure fills.
struct dj_internal_parser
{
    const char*          text;
    size_t               length;
    size_t               at;
    uint32_t             line;
    uint32_t             line_start;

    struct dj_dss_sheet* sheet;
    struct dj_dss_error* error;
    bool                 failed;
    uint8_t              dialect;  // dj_dss_dialect
};

/**
 * @brief Records the first failure and its position.
 *
 * @param[in,out] _parser   the parser.
 * @param[in]     _message  the message.
 * @return false, always, for the caller to return.
 *
 * Later failures are ignored so that the report names the place the parse
 * actually went wrong rather than the place it finally gave up.
 */
static
bool
d_internal_fail(
    struct dj_internal_parser* _parser,
    const char*                _message
)
{
    // the first failure is the one reported
    if (!_parser->failed)
    {
        _parser->failed = true;

        // with its line and column, where asked
        if (_parser->error)
        {
            _parser->error->line    = _parser->line;
            _parser->error->column  = (uint32_t)(_parser->at
                                                 - _parser->line_start) + 1u;
            _parser->error->message = _message;
        }
    }

    return false;
}

/**
 * @brief Whether a character may begin a CSSNAME: a letter or an underscore,
 *        and no digit.
 *
 * @param[in] _c  the character.
 * @return true if so; false otherwise.
 *
 * That is the rule that keeps a subsystem such as /3d from being spelled as a
 * type selector, and it is enforced here rather than discovered later.
 */
static
bool
d_internal_is_name_start(
    char _c
)
{
    return ( ( (_c >= 'A') &&
               (_c <= 'Z') )  ||
             ( (_c >= 'a') &&
               (_c <= 'z') )  ||
             (_c == '_') );
}

/**
 * @brief Whether a character may continue a CSSNAME: one that may begin it, or
 *        a digit.
 *
 * @param[in] _c  the character.
 * @return true if so; false otherwise.
 */
static
bool
d_internal_is_name_char(
    char _c
)
{
    return ( (d_internal_is_name_start(_c)) ||
             ( (_c >= '0') &&
               (_c <= '9') ) );
}

/**
 * @brief Consumes blanks, newlines and `#` comments.
 *
 * @param[in,out] _parser  the parser.
 *
 * Newlines are counted so that a declaration can name its own line in a report.
 */
static
void
d_internal_skip(
    struct dj_internal_parser* _parser
)
{
    // blanks and comments, to the next token
    while (_parser->at < _parser->length)
    {
        const char c = _parser->text[_parser->at];

        if ( (c == ' ')   ||
             (c == '\t')  ||
             (c == '\r') )
        {
            ++_parser->at;
        }
        else if (c == '\n')
        {
            ++_parser->at;
            ++_parser->line;
            _parser->line_start = (uint32_t)_parser->at;
        }
        else if ( (c == '#')                              &&
                  (_parser->dialect == D_DSS_DIALECT_DSS) )
        {
            // DSS comments run to the line's end
            while ( (_parser->at < _parser->length) &&
                    (_parser->text[_parser->at] != '\n') )
            {
                ++_parser->at;
            }
        }
        else if ( (c == '/')                               &&
                  (_parser->dialect == D_DSS_DIALECT_CSS)  &&
                  (_parser->at + 1u < _parser->length)     &&
                  (_parser->text[_parser->at + 1u] == '*') )
        {
            // a CSS comment, which may span lines
            _parser->at += 2u;

            while ( (_parser->at + 1u < _parser->length) &&
                    ( (_parser->text[_parser->at] != '*') ||
                      (_parser->text[_parser->at + 1u] != '/') ) )
            {
                // lines are still counted inside a comment
                if (_parser->text[_parser->at] == '\n')
                {
                    ++_parser->line;
                    _parser->line_start = (uint32_t)(_parser->at + 1u);
                }

                ++_parser->at;
            }

            _parser->at = (_parser->at + 2u <= _parser->length)
                          ? (_parser->at + 2u)
                          : _parser->length;
        }
        else
        {
            break;
        }
    }

    return;
}

/**
 * @brief The character at the cursor, or NUL at the end of input.
 *
 * @param[in,out] _parser  the parser.
 * @return the character; NUL at the end of input.
 */
static
char
d_internal_peek(
    const struct dj_internal_parser* _parser
)
{
    // past the end reads as NUL
    if (_parser->at >= _parser->length)
    {
        return '\0';
    }

    return _parser->text[_parser->at];
}

/**
 * @brief Consumes a literal when it is present and reports whether it was.
 *
 * @param[in,out] _parser   the parser.
 * @param[in]     _literal  the literal.
 * @return true when it was present and consumed; false otherwise.
 */
static
bool
d_internal_eat(
    struct dj_internal_parser* _parser,
    const char*                _literal
)
{
    const size_t length = strlen(_literal);

    // too few characters left
    if ((_parser->at + length) > _parser->length)
    {
        return false;
    }

    // not the literal
    if (memcmp(_parser->text + _parser->at,
               _literal,
               length) != 0)
    {
        return false;
    }

    _parser->at += length;

    return true;
}

/**
 * @brief Reads a CSSNAME: a name start followed by name characters, with
 *        internal hyphens permitted only when a name character follows.
 *
 * @param[in,out] _parser  the parser.
 * @return the interned identifier; D_DSS_NO_INDEX when no name is present.
 */
static
uint32_t
d_internal_name(
    struct dj_internal_parser* _parser
)
{
    // no name starts here
    if (!d_internal_is_name_start(d_internal_peek(_parser)))
    {
        return D_DSS_NO_INDEX;
    }

    const size_t start = _parser->at;

    ++_parser->at;

    // the name's characters
    while (_parser->at < _parser->length)
    {
        const char c = _parser->text[_parser->at];

        if (d_internal_is_name_char(c))
        {
            ++_parser->at;
        }
        else if ( (c == '-')                              &&
                  ((_parser->at + 1u) < _parser->length)  &&
                  (d_internal_is_name_char(_parser->text[_parser->at + 1u])) )
        {
            _parser->at += 2u;
        }
        else
        {
            break;
        }
    }

    return d_internal_intern_add(&_parser->sheet->intern,
                                 _parser->text + start,
                                 _parser->at - start);
}

/**
 * @brief Reads a double-quoted STRING and interns its body with escapes
 *        resolved to the escaped character, which is what the grammar's `Escape
 *        <- "\\" .` means.
 *
 * @param[in,out] _parser  the parser.
 * @return the interned identifier; D_DSS_NO_INDEX when no string is present or
 *         it is not closed.
 */
static
uint32_t
d_internal_string(
    struct dj_internal_parser* _parser
)
{
    // no string starts here
    if (d_internal_peek(_parser) != '"')
    {
        return D_DSS_NO_INDEX;
    }

    ++_parser->at;

    const size_t start = _parser->at;

    char*  body     = NULL;
    size_t used     = 0;
    size_t capacity = 0;

    // to the closing quote
    while (_parser->at < _parser->length)
    {
        char c = _parser->text[_parser->at];

        // the closing quote ends it
        if (c == '"')
        {
            ++_parser->at;

            const uint32_t id = d_internal_intern_add(&_parser->sheet->intern,
                                                      body ? body
                                                           : (_parser->text
                                                              + start),
                                                      used);
            free(body);

            return id;
        }

        // a backslash takes the character after it as it is
        if (c == '\\')
        {
            ++_parser->at;

            // a backslash at the very end has nothing to take
            if (_parser->at >= _parser->length)
            {
                break;
            }

            c = _parser->text[_parser->at];
        }

        // a full body grows first
        if (used == capacity)
        {
            const size_t grown = (capacity == 0) ? 32u : (capacity * 2u);

            char* const data = realloc(body,
                                       grown);

            if (!data)
            {
                free(body);
                (void)d_internal_fail(_parser,
                                      "out of memory in string");

                return D_DSS_NO_INDEX;
            }

            body     = data;
            capacity = grown;
        }

        body[used] = c;
        ++used;
        ++_parser->at;
    }

    free(body);

    (void)d_internal_fail(_parser,
                          "unterminated string");

    return D_DSS_NO_INDEX;
}


//==============================================================================
// 3.  PARSING
//==============================================================================

// forward declarations
/**
 * @brief Reads one or more terms, appended contiguously, so a run is a first
 *        index and a count.
 *
 * @param[in,out] _parser     the parser.
 * @param[out]    _out_first  receives the first term's index.
 * @param[out]    _out_count  receives how many terms there are.
 * @return true when read; false otherwise, the parser failed.
 */
static
bool
d_internal_value_list(
    struct dj_internal_parser* _parser,
    uint32_t*                  _out_first,
    uint32_t*                  _out_count
);

/**
 * @brief Reads comma-separated selectors - relative ones, each with an optional
 *        leading combinator, inside :has() - and stores them as one contiguous
 *        run.
 *
 * @param[in,out] _parser     the parser.
 * @param[in]     _relative   whether the selectors are relative.
 * @param[out]    _out_first  receives the first selector's index.
 * @param[out]    _out_count  receives how many selectors there are.
 * @return true when read; false otherwise, the parser failed.
 */
static
bool
d_internal_selector_list(
    struct dj_internal_parser* _parser,
    bool                       _relative,
    uint32_t*                  _out_first,
    uint32_t*                  _out_count
);

/**
 * @brief Reads a DECIMAL with an optional magnitude suffix.
 *
 * @param[in,out] _parser      the parser.
 * @param[out]    _out_number  receives the number, its suffix applied.
 * @return true when one was read; false otherwise.
 *
 * The suffix multiplies rather than annotating, so [size>=4k] compares against
 * 4096.
 */
static
bool
d_internal_number(
    struct dj_internal_parser* _parser,
    double*                    _out_number
)
{
    const char* const start = _parser->text + _parser->at;
    char*             end   = NULL;

    const double parsed = strtod(start,
                                 &end);

    // nothing numeric at the cursor
    if (end == start)
    {
        return false;
    }

    _parser->at += (size_t)(end - start);

    double scale = 1.0;

    // a suffix scales the number: k, M, G
    switch (d_internal_peek(_parser))
    {
        case 'k': case 'K': scale = 1024.0;                      break;
        case 'm': case 'M': scale = 1024.0 * 1024.0;             break;
        case 'g': case 'G': scale = 1024.0 * 1024.0 * 1024.0;    break;
        default:                                                 break;
    }

    // a suffix binds only when no name character follows it
    if (scale != 1.0)
    {
        const size_t next = _parser->at + 1u;

        // a suffix only where no name goes on after it
        if ( (next >= _parser->length) ||
             (!d_internal_is_name_char(_parser->text[next])) )
        {
            ++_parser->at;
        }
        else
        {
            scale = 1.0;
        }
    }

    *_out_number = parsed * scale;

    return true;
}

/**
 * @brief Reads `[name]` or `[name OP value]`.
 *
 * @param[in,out] _parser      the parser.
 * @param[out]    _out_simple  receives the attribute selector.
 * @return true when read; false on a malformed one, the parser failed.
 *
 * Operators are tried longest first, so `>=` is never read as `>` followed by a
 * value beginning with `=`.
 *
 * Long as an attribute selector's name, operator, value and flag are each read
 * in turn.
 */
static
bool
d_internal_attribute(
    struct dj_internal_parser* _parser,
    struct dj_dss_simple*      _out_simple
)
{
    d_internal_skip(_parser);

    const uint32_t name = d_internal_name(_parser);

    // an attribute selector names its attribute
    if (name == D_DSS_NO_INDEX)
    {
        return d_internal_fail(_parser,
                               "attribute name expected");
    }

    _out_simple->kind  = D_DSS_SIMPLE_ATTRIBUTE;
    _out_simple->name  = name;
    _out_simple->op    = D_DSS_ATTR_PRESENCE;
    _out_simple->value = D_DSS_NO_INDEX;

    d_internal_skip(_parser);

    // [name] alone: the attribute is there
    if (d_internal_eat(_parser,
                       "]"))
    {
        return true;
    }

    static const struct
    {
        const char* spelling;
        uint8_t     op;
    }
    operators[] =
    {
        { "^=", D_DSS_ATTR_PREFIX        },
        { "$=", D_DSS_ATTR_SUFFIX        },
        { "*=", D_DSS_ATTR_SUBSTRING     },
        { "~=", D_DSS_ATTR_WORD          },
        { "|=", D_DSS_ATTR_LANG          },
        { "==", D_DSS_ATTR_EQUAL         },
        { "!=", D_DSS_ATTR_NOT_EQUAL     },
        { ">=", D_DSS_ATTR_GREATER_EQUAL },
        { "<=", D_DSS_ATTR_LESS_EQUAL    },
        { "=",  D_DSS_ATTR_EQUAL         },
        { ">",  D_DSS_ATTR_GREATER       },
        { "<",  D_DSS_ATTR_LESS          }
    };

    bool matched = false;

    // the operators, longest first
    for (size_t which = 0;
         which < (sizeof(operators) / sizeof(operators[0]));
         ++which)
    {
        if (d_internal_eat(_parser,
                           operators[which].spelling))
        {
            // ==, !=, <, <=, > and >= are DSS's; CSS has none of them
            const bool css_has = ( (which < 5u) ||
                                   (strcmp(operators[which].spelling,
                                           "=")
                                    == 0) );

            // CSS has only its own operators
            if ( (_parser->dialect == D_DSS_DIALECT_CSS) &&
                 (!css_has) )
            {
                return d_internal_fail(_parser,
                                       "attribute operator is not CSS");
            }

            _out_simple->op = operators[which].op;
            matched         = true;
            break;
        }
    }

    // no operator known
    if (!matched)
    {
        return d_internal_fail(_parser,
                               "attribute operator expected");
    }

    d_internal_skip(_parser);

    const char lead = d_internal_peek(_parser);

    // the value: a string, a number or a name
    if (lead == '"')
    {
        _out_simple->value = d_internal_string(_parser);

        if (_out_simple->value == D_DSS_NO_INDEX)
        {
            return false;
        }
    }
    else if ( ( (lead >= '0') &&
                (lead <= '9') )  ||
              (lead == '-')      ||
              (lead == '+') )
    {
        if (!d_internal_number(_parser,
                               &_out_simple->number))
        {
            return d_internal_fail(_parser,
                                   "attribute number expected");
        }

        _out_simple->numeric = true;
    }
    else
    {
        _out_simple->value = d_internal_name(_parser);

        if (_out_simple->value == D_DSS_NO_INDEX)
        {
            return d_internal_fail(_parser,
                                   "attribute value expected");
        }
    }

    d_internal_skip(_parser);

    // the selector ends at ]
    if (!d_internal_eat(_parser,
                        "]"))
    {
        return d_internal_fail(_parser,
                               "']' expected");
    }

    return true;
}

/**
 * @brief Records a warning at the parse position.
 *
 * @param[in,out] _parser   the parser.
 * @param[in]     _message  the message.
 *
 * A warning that cannot be stored is dropped: it is advice, and running out of
 * memory for it must not fail the sheet.
 */
static
void
d_internal_warn(
    struct dj_internal_parser* _parser,
    const char*                _message
)
{
    struct dj_dss_warning warning = {0};

    warning.line    = _parser->line;
    warning.column  = (uint32_t)(_parser->at - _parser->line_start) + 1u;
    warning.message = _message;

    (void)d_internal_vector_push(&_parser->sheet->warnings,
                                 &warning);

    return;
}

/**
 * @brief Reads the argument of :nth-child: `odd`, `even`, an integer, or An+B
 *        with either part optional and spaces around the sign, as Selectors
 *        Level 4 writes it.
 *
 * @param[in,out] _parser  the parser.
 * @param[out]    _out_a   receives A.
 * @param[out]    _out_b   receives B.
 * @return true when read; false on a malformed one, the parser failed.
 *
 * `n` alone is 1n+0.
 *
 * Long as An+B's sign, number, `n` and offset are each read in turn.
 */
static
bool
d_internal_nth(
    struct dj_internal_parser* _parser,
    int32_t*                   _out_a,
    int32_t*                   _out_b
)
{
    long a = 0;
    long b = 0;

    d_internal_skip(_parser);

    // odd: 2n+1
    if (d_internal_eat(_parser,
                       "odd"))
    {
        *_out_a = 2;
        *_out_b = 1;

        return true;
    }

    // even: 2n
    if (d_internal_eat(_parser,
                       "even"))
    {
        *_out_a = 2;
        *_out_b = 0;

        return true;
    }

    const char* const text   = _parser->text;
    long              sign   = 1;
    bool              has_n  = false;
    bool              digits = false;
    long              value  = 0;

    // the leading sign and number, which is A if an `n` follows, else B
    if ( (d_internal_peek(_parser) == '+') ||
         (d_internal_peek(_parser) == '-') )
    {
        sign = (text[_parser->at] == '-') ? -1 : 1;
        ++_parser->at;
    }

    while ( (_parser->at < _parser->length)  &&
            (text[_parser->at] >= '0')       &&
            (text[_parser->at] <= '9')       &&
            (value < 100000) )
    {
        value  = (value * 10) + (text[_parser->at] - '0');
        digits = true;
        ++_parser->at;
    }

    if ( (_parser->at < _parser->length) &&
         ( (text[_parser->at] == 'n') ||
           (text[_parser->at] == 'N') ) )
    {
        has_n = true;
        a     = sign * (digits ? value : 1);
        ++_parser->at;
    }
    else if (digits)
    {
        b = sign * value;
    }
    else
    {
        return d_internal_fail(_parser,
                               "An+B expected");
    }

    // after An, an optional signed B
    if (has_n)
    {
        d_internal_skip(_parser);

        const char op = d_internal_peek(_parser);

        // the sign before b
        if ( (op == '+') ||
             (op == '-') )
        {
            ++_parser->at;
            d_internal_skip(_parser);

            value  = 0;
            digits = false;

            while ( (_parser->at < _parser->length)  &&
                    (text[_parser->at] >= '0')       &&
                    (text[_parser->at] <= '9')       &&
                    (value < 100000) )
            {
                value  = (value * 10) + (text[_parser->at] - '0');
                digits = true;
                ++_parser->at;
            }

            // a sign with no number after it
            if (!digits)
            {
                return d_internal_fail(_parser,
                                       "B expected after the sign");
            }

            b = (op == '-') ? -value : value;
        }
    }

    *_out_a = (int32_t)a;
    *_out_b = (int32_t)b;

    return true;
}

/**
 * @brief Reads the parenthesized argument of a functional pseudo-class: a
 *        selector list for :not and :is, a relative one for :has, An+B for
 *        :nth-child and :nth-last-child.
 *
 * @param[in,out] _parser  the parser.
 * @param[in,out] _simple  the pseudo-class; its arguments stored.
 * @return true when read; false otherwise, the parser failed.
 *
 * Any other name taking an argument is refused here, where the sheet's author
 * can see it, rather than matching nothing later.
 */
static
bool
d_internal_pseudo_arguments(
    struct dj_internal_parser* _parser,
    struct dj_dss_simple*      _simple
)
{
    const char* const name = d_internal_intern_text(&_parser->sheet->intern,
                                                    _simple->name);
    bool              good = false;

    ++_parser->at;

    // :not, :is and :has take selectors
    if ( (strcmp(name,
                 "not") == 0)  ||
         (strcmp(name,
                 "is")  == 0)  ||
         (strcmp(name,
                 "has") == 0) )
    {
        good = d_internal_selector_list(_parser,
                                        (strcmp(name,
                                                "has") == 0),
                                        &_simple->first_argument,
                                        &_simple->argument_count);
    }
    else if ( (strcmp(name,
                      "nth-child")      == 0) ||
              (strcmp(name,
                      "nth-last-child") == 0) )
    {
        good = d_internal_nth(_parser,
                              &_simple->nth_a,
                              &_simple->nth_b);
    }
    else
    {
        return d_internal_fail(_parser,
                               "this pseudo-class takes no argument");
    }

    if (!good)
    {
        return false;
    }

    d_internal_skip(_parser);

    // the arguments end at )
    if (!d_internal_eat(_parser,
                        ")"))
    {
        return d_internal_fail(_parser,
                               "`)` expected");
    }

    return true;
}

/**
 * @brief Reads one or more simple selectors with no whitespace between them.
 *
 * @param[in,out] _parser        the parser.
 * @param[out]    _out_compound  receives the compound's index.
 * @return true when one was read; false otherwise.
 *
 * The universal selector is only legal first, which the grammar implies by
 * making every other simple a suffix.  The simples are gathered and stored
 * together at the end, because a pseudo-class argument stores simples of its
 * own and a compound's must be one contiguous run.
 *
 * Long as each part of a compound selector - type, class, id, attribute,
 * pseudo-class - is read in turn.
 */
static
bool
d_internal_compound(
    struct dj_internal_parser* _parser,
    uint32_t*                  _out_compound
)
{
    struct dj_dss_simple   gathered[D_INTERNAL_COMPOUND_MAX] = {0};
    struct dj_dss_compound compound                          = {0};
    uint32_t               count                             = 0;

    // simple selector by simple selector
    while (!_parser->failed)
    {
        struct dj_dss_simple simple = {0};

        memset(&simple,
               0,
               sizeof(simple));

        simple.value          = D_DSS_NO_INDEX;
        simple.name           = D_DSS_NO_INDEX;
        simple.first_argument = D_DSS_NO_INDEX;

        const char lead = d_internal_peek(_parser);

        // * matches any node
        if (lead == '*')
        {
            ++_parser->at;
            simple.kind = D_DSS_SIMPLE_UNIVERSAL;
        }
        else if (lead == '.')
        {
            ++_parser->at;
            simple.kind = D_DSS_SIMPLE_CLASS;
            simple.name = d_internal_name(_parser);

            if (simple.name == D_DSS_NO_INDEX)
            {
                return d_internal_fail(_parser,
                                       "class name expected");
            }
        }
        else if (lead == '[')
        {
            ++_parser->at;

            if (!d_internal_attribute(_parser,
                                      &simple))
            {
                return false;
            }
        }
        else if (lead == ':')
        {
            ++_parser->at;

            simple.kind = D_DSS_SIMPLE_PSEUDO_CLASS;

            if (d_internal_peek(_parser) == ':')
            {
                ++_parser->at;
                simple.kind = D_DSS_SIMPLE_PSEUDO_ELEMENT;
            }

            simple.name = d_internal_name(_parser);

            if (simple.name == D_DSS_NO_INDEX)
            {
                return d_internal_fail(_parser,
                                       "pseudo name expected");
            }

            // a functional pseudo-class: its argument follows at once
            if ( (_parser->at < _parser->length)      &&
                 (_parser->text[_parser->at] == '(')  &&
                 (!d_internal_pseudo_arguments(_parser,
                                               &simple)) )
            {
                return false;
            }
        }
        else if (d_internal_is_name_start(lead))
        {
            simple.kind = D_DSS_SIMPLE_TYPE;
            simple.name = d_internal_name(_parser);
        }
        else
        {
            break;
        }

        // a compound with too many parts
        if (count == (uint32_t)D_INTERNAL_COMPOUND_MAX)
        {
            return d_internal_fail(_parser,
                                   "compound too long");
        }

        gathered[count] = simple;
        ++count;
    }

    // a compound with none
    if (count == 0)
    {
        return d_internal_fail(_parser,
                               "selector expected");
    }

    compound.first_simple = (uint32_t)_parser->sheet->simples.count;
    compound.simple_count = count;

    // the parts into the sheet, in order
    for (uint32_t at = 0; at < count; ++at)
    {
        if (d_internal_vector_push(&_parser->sheet->simples,
                                   &gathered[at])
            == D_DSS_NO_INDEX)
        {
            return d_internal_fail(_parser,
                                   "out of memory");
        }
    }

    *_out_compound = d_internal_vector_push(&_parser->sheet->compounds,
                                            &compound);

    return (*_out_compound != D_DSS_NO_INDEX);
}

/**
 * @brief Reads a chain of compounds joined by combinators.
 *
 * @param[in,out] _parser        the parser.
 * @param[out]    _out_selector  receives the selector's index.
 * @return true when one was read; false otherwise.
 *
 * A run of whitespace is a descendant combinator only when a compound follows
 * it, which is what keeps `banner > rule {` from reading the brace as a
 * compound.  Steps are gathered and stored together, for the same reason as a
 * compound's simples. Whitespace followed by an attribute selector - `a[x] [y]`
 * - parses as a descendant combinator and asks for a `[y]` inside the `a[x]`,
 * which is almost never meant: a compound was broken across a line.  The parser
 * warns; writing `*[y]` says the descendant is intended and silences it.
 *
 * Long as each compound and combinator of a selector is read in turn,
 * whitespace told apart from a descendant.
 */
static
bool
d_internal_selector(
    struct dj_internal_parser* _parser,
    uint32_t*                  _out_selector
)
{
    struct dj_dss_step     gathered[D_INTERNAL_STEP_MAX] = {0};
    struct dj_dss_selector selector                      = {0};
    uint32_t               count                         = 0;

    d_internal_skip(_parser);

    // a selector starts with a compound
    if (!d_internal_compound(_parser,
                             &selector.head))
    {
        return false;
    }

    // then combinators and compounds, while there are any
    while (!_parser->failed)
    {
        const size_t   mark      = _parser->at;
        const uint32_t mark_line = _parser->line;

        d_internal_skip(_parser);

        struct dj_dss_step step = {0};

        step.combinator = D_DSS_COMBINATOR_DESCENDANT;

        // > is a child; the others a sibling or a descendant
        if (d_internal_eat(_parser,
                           ">"))
        {
            step.combinator = D_DSS_COMBINATOR_CHILD;
        }
        else if (d_internal_eat(_parser,
                                (_parser->dialect == D_DSS_DIALECT_CSS)
                                ? "~" : "..."))
        {
            step.combinator = D_DSS_COMBINATOR_SIBLING;
        }
        else if (d_internal_eat(_parser,
                                "+"))
        {
            step.combinator = D_DSS_COMBINATOR_ADJACENT;
        }
        else if (mark == _parser->at)
        {
            break;      // no whitespace and no combinator: the chain ended
        }

        d_internal_skip(_parser);

        const char lead = d_internal_peek(_parser);

        // a brace, comma or closing parenthesis after whitespace ends the
        // selector, not a step
        if ( (step.combinator == D_DSS_COMBINATOR_DESCENDANT) &&
             ( (lead == '{')  ||
               (lead == ',')  ||
               (lead == ')')  ||
               (lead == '\0') ) )
        {
            _parser->at   = mark;
            _parser->line = mark_line;
            break;
        }

        // `a[x] [y]`: a compound broken by whitespace, almost certainly
        if ( (step.combinator == D_DSS_COMBINATOR_DESCENDANT) &&
             (lead == '[') )
        {
            d_internal_warn(_parser,
                            "whitespace before `[` is a descendant "
                            "combinator; write `*[` if that is meant");
        }

        if (!d_internal_compound(_parser,
                                 &step.compound))
        {
            return false;
        }

        if (count == (uint32_t)D_INTERNAL_STEP_MAX)
        {
            return d_internal_fail(_parser,
                                   "selector too long");
        }

        gathered[count] = step;
        ++count;
    }

    selector.first_step = (uint32_t)_parser->sheet->steps.count;
    selector.step_count = count;
    selector.leading    = D_DSS_COMBINATOR_DESCENDANT;

    for (uint32_t at = 0; at < count; ++at)
    {
        if (d_internal_vector_push(&_parser->sheet->steps,
                                   &gathered[at])
            == D_DSS_NO_INDEX)
        {
            return d_internal_fail(_parser,
                                   "out of memory");
        }
    }

    *_out_selector = d_internal_vector_push(&_parser->sheet->selectors,
                                            &selector);

    return (*_out_selector != D_DSS_NO_INDEX);
}

/**
 * @brief Reads comma-separated selectors - relative ones, each with an optional
 *        leading combinator, inside :has() - and stores them as one contiguous
 *        run.
 *
 * @param[in,out] _parser     the parser.
 * @param[in]     _relative   whether the selectors are relative.
 * @param[out]    _out_first  receives the first selector's index.
 * @param[out]    _out_count  receives how many selectors there are.
 * @return true when read; false otherwise, the parser failed.
 *
 * Each selector is stored as it is read, and nested lists store theirs in
 * between, so the list's records are copied to the end once all are read.
 */
static
bool
d_internal_selector_list(
    struct dj_internal_parser* _parser,
    bool                       _relative,
    uint32_t*                  _out_first,
    uint32_t*                  _out_count
)
{
    uint32_t read[D_INTERNAL_LIST_MAX]    = {0};
    uint8_t  leading[D_INTERNAL_LIST_MAX] = {0};
    uint32_t count                        = 0;

    // selector by selector
    while (!_parser->failed)
    {
        uint8_t combinator = D_DSS_COMBINATOR_DESCENDANT;

        d_internal_skip(_parser);

        // a relative selector may open with its combinator
        if (_relative)
        {
            combinator = d_internal_eat(_parser,
                                        ">")   ? D_DSS_COMBINATOR_CHILD
                       : d_internal_eat(
                           _parser,
                           (_parser->dialect == D_DSS_DIALECT_CSS)
                           ? "~" : "...")      ? D_DSS_COMBINATOR_SIBLING
                       : d_internal_eat(_parser,
                                        "+")   ? D_DSS_COMBINATOR_ADJACENT
                                                        : combinator;
        }

        if (count == (uint32_t)D_INTERNAL_LIST_MAX)
        {
            return d_internal_fail(_parser,
                                   "selector list too long");
        }

        if (!d_internal_selector(_parser,
                                 &read[count]))
        {
            return false;
        }

        leading[count] = combinator;
        ++count;

        d_internal_skip(_parser);

        // the list ends without a comma
        if (!d_internal_eat(_parser,
                            ","))
        {
            break;
        }
    }

    *_out_first = (uint32_t)_parser->sheet->selectors.count;
    *_out_count = count;

    // the selectors into the sheet, in order
    for (uint32_t at = 0; at < count; ++at)
    {
        struct dj_dss_selector copy =
            *(const struct dj_dss_selector*)(
                _parser->sheet->selectors.data +
                (read[at] * _parser->sheet->selectors.stride));

        copy.leading = leading[at];

        if (d_internal_vector_push(&_parser->sheet->selectors,
                                   &copy)
            == D_DSS_NO_INDEX)
        {
            return d_internal_fail(_parser,
                                   "out of memory");
        }
    }

    return !_parser->failed;
}

/**
 * @brief Reads one declaration term.
 *
 * @param[in,out] _parser       the parser.
 * @param[out]    _out_value    receives the term.
 * @param[out]    _out_present  receives whether there was one.
 * @return true when read, or none is there; false on a malformed one, the
 *         parser failed.
 *
 * A CSSNAME followed by `(` is a function and its arguments are a further value
 * list, which is the only recursion here and is bounded by the source's own
 * nesting.
 *
 * Long as each kind of value - a number, a string, a keyword, a call - is read
 * in turn.
 */
static
bool
d_internal_value(
    struct dj_internal_parser* _parser,
    struct dj_dss_value*       _out_value,
    bool*                      _out_present
)
{
    d_internal_skip(_parser);

    struct dj_dss_value value = {0};

    memset(&value,
           0,
           sizeof(value));

    value.text      = D_DSS_NO_INDEX;
    value.first_arg = D_DSS_NO_INDEX;

    const char lead = d_internal_peek(_parser);

    *_out_present = true;

    // a value: a string, a number, a name, or a call
    if (lead == '"')
    {
        value.kind = D_DSS_VALUE_STRING;
        value.text = d_internal_string(_parser);

        if (value.text == D_DSS_NO_INDEX)
        {
            return false;
        }
    }
    else if (lead == ',')
    {
        ++_parser->at;
        value.kind = D_DSS_VALUE_COMMA;
    }
    else if (lead == '!')
    {
        ++_parser->at;
        value.kind = D_DSS_VALUE_FLAG;
        value.text = d_internal_name(_parser);

        if (value.text == D_DSS_NO_INDEX)
        {
            return d_internal_fail(_parser,
                                   "flag name expected");
        }

        // CSS knows one flag
        if ( (_parser->dialect == D_DSS_DIALECT_CSS) &&
             (strcmp(d_dss_text(_parser->sheet,
                                value.text),
                     "important")
              != 0) )
        {
            return d_internal_fail(_parser,
                                   "only !important is CSS");
        }
    }
    else if ( (lead >= '0') &&
              (lead <= '9') )
    {
        value.kind = D_DSS_VALUE_NUMBER;

        if (!d_internal_number(_parser,
                               &value.number))
        {
            return d_internal_fail(_parser,
                                   "number expected");
        }
    }
    else if (d_internal_is_name_start(lead))
    {
        const uint32_t name = d_internal_name(_parser);

        if (name == D_DSS_NO_INDEX)
        {
            return d_internal_fail(_parser,
                                   "value expected");
        }

        value.kind = D_DSS_VALUE_IDENT;
        value.text = name;

        // a name immediately followed by '(' is a call, not a keyword
        if (d_internal_peek(_parser) == '(')
        {
            ++_parser->at;

            value.kind = D_DSS_VALUE_FUNCTION;

            d_internal_skip(_parser);

            // a call with no arguments
            if (d_internal_peek(_parser) == ')')
            {
                ++_parser->at;
                value.first_arg = D_DSS_NO_INDEX;
                value.arg_count = 0;
            }
            else
            {
                if (!d_internal_value_list(_parser,
                                           &value.first_arg,
                                           &value.arg_count))
                {
                    return false;
                }

                d_internal_skip(_parser);

                // a call's arguments end at )
                if (!d_internal_eat(_parser,
                                    ")"))
                {
                    return d_internal_fail(_parser,
                                           "')' expected");
                }
            }
        }
    }
    else
    {
        *_out_present = false;

        return true;
    }

    // the caller places the record: a function's arguments have already been
    // appended by the time it returns, so appending it here would interleave
    // them into the enclosing list's range
    *_out_value = value;

    return true;
}

/**
 * @brief Reads one or more terms, appended contiguously, so a run is a first
 *        index and a count.
 *
 * @param[in,out] _parser     the parser.
 * @param[out]    _out_first  receives the first term's index.
 * @param[out]    _out_count  receives how many terms there are.
 * @return true when read; false otherwise, the parser failed.
 *
 * Values are appended contiguously, so a run is a first index and a count; a
 * nested call therefore has to complete before the caller records its own
 * range, which the recursion already guarantees.
 *
 * Long as the terms are read to the declaration's end into a list of their own,
 * then appended as one run.
 */
static
bool
d_internal_value_list(
    struct dj_internal_parser* _parser,
    uint32_t*                  _out_first,
    uint32_t*                  _out_count
)
{
    struct dj_dss_value* terms    = NULL;
    uint32_t             count    = 0;
    uint32_t             capacity = 0;

    // value by value, to the declaration's end
    while (!_parser->failed)
    {
        d_internal_skip(_parser);

        const char lead = d_internal_peek(_parser);

        // the declaration ends
        if ( (lead == ';')  ||
             (lead == '}')  ||
             (lead == ')')  ||
             (lead == '\0') )
        {
            break;
        }

        bool                present = false;
        struct dj_dss_value term    = {0};

        if (!d_internal_value(_parser,
                              &term,
                              &present))
        {
            free(terms);

            return false;
        }

        // no more values
        if (!present)
        {
            break;
        }

        // a full list grows first
        if (count == capacity)
        {
            const uint32_t grown = (capacity == 0) ? 8u : (capacity * 2u);

            struct dj_dss_value* const data =
                realloc(terms,
                        grown * sizeof(struct dj_dss_value));

            if (!data)
            {
                free(terms);

                return d_internal_fail(_parser,
                                       "out of memory");
            }

            terms    = data;
            capacity = grown;
        }

        terms[count] = term;
        ++count;
    }

    // a declaration needs a value
    if (count == 0)
    {
        free(terms);

        return d_internal_fail(_parser,
                               "declaration value expected");
    }

    // every nested argument is already in the array, so the terms appended
    // now form one contiguous run.  A declaration's range therefore covers
    // exactly its own top-level terms, and a function's range exactly its
    // own arguments, however deeply they nest.
    const uint32_t first = (uint32_t)_parser->sheet->values.count;

    for (uint32_t at = 0; at < count; ++at)
    {
        if (d_internal_vector_push(&_parser->sheet->values,
                                   &terms[at])
            == D_DSS_NO_INDEX)
        {
            free(terms);

            return d_internal_fail(_parser,
                                   "out of memory");
        }
    }

    free(terms);

    *_out_first = first;
    *_out_count = count;

    return true;
}

/**
 * @brief Reads `property : value...` with the grammar's own lookahead: a
 *        CSSNAME, optional blanks, a colon that is not a second colon.
 *
 * @param[in,out] _parser       the parser.
 * @param[out]    _out_present  receives whether there was one.
 * @return true when read, or none is there; false on a malformed one, the
 *         parser failed.
 *
 * Anything else is left for the caller to try as a rule.
 */
static
bool
d_internal_declaration(
    struct dj_internal_parser* _parser,
    bool*                      _out_present
)
{
    d_internal_skip(_parser);

    const size_t   mark      = _parser->at;
    const uint32_t mark_line = _parser->line;

    *_out_present = false;

    const uint32_t property = d_internal_name(_parser);

    // no property name: not a declaration, so nothing read
    if (property == D_DSS_NO_INDEX)
    {
        _parser->at   = mark;
        _parser->line = mark_line;

        return true;
    }

    while ( (_parser->at < _parser->length) &&
            ((_parser->text[_parser->at] == ' ') ||
             (_parser->text[_parser->at] == '\t')) )
    {
        ++_parser->at;
    }

    // a colon makes it a declaration; a second colon makes it a selector
    if ( (d_internal_peek(_parser) != ':') ||
         ( ((_parser->at + 1u) < _parser->length) &&
           (_parser->text[_parser->at + 1u] == ':') ) )
    {
        _parser->at   = mark;
        _parser->line = mark_line;

        return true;
    }

    ++_parser->at;

    struct dj_dss_declaration declaration = {0};

    declaration.property = property;
    declaration.line     = mark_line;

    if (!d_internal_value_list(_parser,
                               &declaration.first_value,
                               &declaration.value_count))
    {
        return false;
    }

    d_internal_skip(_parser);

    // the terminator may be omitted before a closing brace
    if ( (!d_internal_eat(_parser,
                          ";"))            &&
         (d_internal_peek(_parser) != '}') )
    {
        return d_internal_fail(_parser,
                               "';' expected after declaration");
    }

    if (d_internal_vector_push(&_parser->sheet->declarations,
                               &declaration)
        == D_DSS_NO_INDEX)
    {
        return d_internal_fail(_parser,
                               "out of memory");
    }

    *_out_present = true;

    return true;
}

/**
 * @brief Reads a declaration block.
 *
 * @param[in,out] _parser     the parser.
 * @param[out]    _out_first  receives the first declaration's index.
 * @param[out]    _out_count  receives how many declarations there are.
 * @return true when read; false otherwise, the parser failed.
 *
 * Statements are part of the grammar but not of this subset, so a block that
 * holds one is rejected with its own message rather than a generic parse
 * failure.
 */
static
bool
d_internal_block(
    struct dj_internal_parser* _parser,
    uint32_t*                  _out_first,
    uint32_t*                  _out_count
)
{
    // a block opens with {
    if (!d_internal_eat(_parser,
                        "{"))
    {
        return d_internal_fail(_parser,
                               "'{' expected");
    }

    *_out_first = (uint32_t)_parser->sheet->declarations.count;
    *_out_count = 0;

    // declaration by declaration, to }
    while (!_parser->failed)
    {
        d_internal_skip(_parser);

        // stray semicolons are allowed
        if (d_internal_eat(_parser,
                           ";"))
        {
            continue;
        }

        // } closes the block
        if (d_internal_peek(_parser) == '}')
        {
            ++_parser->at;

            return true;
        }

        // the sheet ended inside the block
        if (_parser->at >= _parser->length)
        {
            return d_internal_fail(_parser,
                                   "'}' expected");
        }

        bool present = false;

        if (!d_internal_declaration(_parser,
                                    &present))
        {
            return false;
        }

        // something that is no declaration
        if (!present)
        {
            return d_internal_fail(_parser,
                                   "awk statements are not accepted in this "
                                   "subset");
        }

        ++(*_out_count);
    }

    return false;
}

/**
 * @brief Reads `@name prelude? ( block | ';' )`.
 *
 * @param[in,out] _parser  the parser.
 * @return true when read; false otherwise, the parser failed.
 *
 * The prelude is kept verbatim as interned text because its meaning belongs to
 * whoever registered the at-rule, not to the parser.
 */
static
bool
d_internal_at_rule(
    struct dj_internal_parser* _parser
)
{
    struct dj_dss_at_rule at_rule = {0};

    at_rule.line      = _parser->line;
    at_rule.prelude   = D_DSS_NO_INDEX;
    at_rule.has_block = false;

    at_rule.first_declaration = 0;
    at_rule.declaration_count = 0;

    at_rule.name = d_internal_name(_parser);

    // @ is followed by the rule's name
    if (at_rule.name == D_DSS_NO_INDEX)
    {
        return d_internal_fail(_parser,
                               "at-rule name expected");
    }

    while ( (_parser->at < _parser->length) &&
            ((_parser->text[_parser->at] == ' ') ||
             (_parser->text[_parser->at] == '\t')) )
    {
        ++_parser->at;
    }

    const size_t prelude_start = _parser->at;

    // the prelude runs to { or ;
    while ( (_parser->at < _parser->length)      &&
            (_parser->text[_parser->at] != '{')  &&
            (_parser->text[_parser->at] != ';')  &&
            (_parser->text[_parser->at] != '\n') )
    {
        ++_parser->at;
    }

    size_t prelude_length = _parser->at - prelude_start;

    // its blanks at the end aside
    while ( (prelude_length > 0) &&
            ((_parser->text[prelude_start + prelude_length - 1u] == ' ') ||
             (_parser->text[prelude_start + prelude_length - 1u] == '\t')) )
    {
        --prelude_length;
    }

    if (prelude_length > 0)
    {
        at_rule.prelude = d_internal_intern_add(&_parser->sheet->intern,
                                                _parser->text + prelude_start,
                                                prelude_length);
    }

    d_internal_skip(_parser);

    // an at-rule with a block
    if (d_internal_peek(_parser) == '{')
    {
        at_rule.has_block = true;

        if (!d_internal_block(_parser,
                              &at_rule.first_declaration,
                              &at_rule.declaration_count))
        {
            return false;
        }
    }
    else
    {
        (void)d_internal_eat(_parser,
                             ";");
    }

    return (d_internal_vector_push(&_parser->sheet->at_rules,
                                   &at_rule)
            != D_DSS_NO_INDEX);
}

/**
 * @brief Reads a comma-separated selector list followed by a declaration block.
 *
 * @param[in,out] _parser  the parser.
 * @return true when read; false otherwise, the parser failed.
 */
static
bool
d_internal_style_rule(
    struct dj_internal_parser* _parser
)
{
    struct dj_dss_rule rule = {0};

    rule.line           = _parser->line;
    rule.layer          = 0;

    // the list is stored contiguously however its selectors nest
    if (!d_internal_selector_list(_parser,
                                  false,
                                  &rule.first_selector,
                                  &rule.selector_count))
    {
        return false;
    }

    d_internal_skip(_parser);

    if (!d_internal_block(_parser,
                          &rule.first_declaration,
                          &rule.declaration_count))
    {
        return false;
    }

    return (d_internal_vector_push(&_parser->sheet->rules,
                                   &rule)
            != D_DSS_NO_INDEX);
}


//==============================================================================
// 4.  ENTRY POINTS
//==============================================================================

/**
 * @brief Resolves a pseudo-class name once, at parse, so the matcher switches
 *        on an integer instead of comparing text for every node.
 *
 * @param[in] _name  the name.
 * @return the kind; D_DSS_PSEUDO_UNKNOWN for a name the matcher lacks.
 */
static
uint8_t
d_internal_pseudo_kind(
    const char* _name
)
{
    static const struct
    {
        const char* name;
        uint8_t     kind;
    }
    known[] =
    {
        { "first-child",    D_DSS_PSEUDO_FIRST_CHILD    },
        { "last-child",     D_DSS_PSEUDO_LAST_CHILD     },
        { "only-child",     D_DSS_PSEUDO_ONLY_CHILD     },
        { "first-of-type",  D_DSS_PSEUDO_FIRST_OF_TYPE  },
        { "last-of-type",   D_DSS_PSEUDO_LAST_OF_TYPE   },
        { "nth-child",      D_DSS_PSEUDO_NTH_CHILD      },
        { "nth-last-child", D_DSS_PSEUDO_NTH_LAST_CHILD },
        { "not",            D_DSS_PSEUDO_NOT            },
        { "is",             D_DSS_PSEUDO_IS             },
        { "has",            D_DSS_PSEUDO_HAS            }
    };

    // the pseudo-classes this version knows
    for (size_t at = 0u; at < (sizeof(known) / sizeof(known[0])); ++at)
    {
        if (strcmp(_name,
                   known[at].name) == 0)
        {
            return known[at].kind;
        }
    }

    return D_DSS_PSEUDO_UNKNOWN;
}

/**
 * @brief CSS specificity of one selector: attributes, classes and
 *        pseudo-classes count in the middle place, types and pseudo-elements in
 *        the last; :is, :not and :has count as their most specific argument
 *        (Selectors 4).
 *
 * @param[in] _sheet     the sheet.
 * @param[in] _selector  the selector's index.
 * @param[in] _depth     how deep in pseudo-class arguments it stands, which
 *                       bounds the recursion.
 * @return the specificity, its places packed ten bits apart.
 *
 * DSS has no id selector, so the first place is always zero.  Each place
 * saturates at 1023.
 */
static
uint32_t
d_internal_specificity(
    const struct dj_dss_sheet* _sheet,
    uint32_t                   _selector,
    uint32_t                   _depth
)
{
    const struct dj_dss_selector* const selector = d_dss_selector_at(_sheet,
                                                                     _selector);

    // no selector, or one nested too deep to follow
    if ( (!selector)    ||
         (_depth > 64u) )
    {
        return 0u;
    }

    uint32_t b = 0u;
    uint32_t c = 0u;

    // the head compound, then each step's
    for (uint32_t part = 0u; part <= selector->step_count; ++part)
    {
        const uint32_t compound_index = (part == 0u)
            ? selector->head
            : d_dss_step_at(_sheet,
                            selector->first_step + part - 1u)
                  ->compound;
        const struct dj_dss_compound* const compound =
            d_dss_compound_at(_sheet,
                              compound_index);

        for (uint32_t k = 0u;
             ( (compound)                   &&
               (k < compound->simple_count) );
             ++k)
        {
            const struct dj_dss_simple* const simple =
                d_dss_simple_at(_sheet,
                                compound->first_simple + k);

            // types and pseudo-elements count in the last place
            if ( (simple->kind == D_DSS_SIMPLE_TYPE) ||
                 (simple->kind == D_DSS_SIMPLE_PSEUDO_ELEMENT) )
            {
                ++c;
            }
            else if (simple->argument_count > 0u)
            {
                uint32_t best = 0u;

                // the most specific argument stands for the whole
                for (uint32_t arg = 0u; arg < simple->argument_count; ++arg)
                {
                    const uint32_t inner =
                        d_internal_specificity(_sheet,
                                               simple->first_argument + arg,
                                               _depth + 1u);

                    best = (inner > best) ? inner : best;
                }

                b += (best >> 10) & 0x3FFu;
                c += best & 0x3FFu;
            }
            else if (simple->kind != D_DSS_SIMPLE_UNIVERSAL)
            {
                ++b;
            }
        }
    }

    b = (b > 0x3FFu) ? 0x3FFu : b;
    c = (c > 0x3FFu) ? 0x3FFu : c;

    return (b << 10) | c;
}

/**
 * @brief The facts a parsed sheet can know without a symbol table: each
 *        pseudo-class's kind and each selector's specificity.
 *
 * @param[in] _sheet  the sheet.
 *
 * Symbols start unbound.
 */
static
void
d_internal_finish(
    struct dj_dss_sheet* _sheet
)
{
    for (size_t at = 0u; at < _sheet->simples.count; ++at)
    {
        struct dj_dss_simple* const simple = (struct dj_dss_simple*)
            (_sheet->simples.data + (at * _sheet->simples.stride));

        simple->symbol = D_DSS_NO_INDEX;
        simple->pseudo = (simple->kind == D_DSS_SIMPLE_PSEUDO_CLASS)
                         ? d_internal_pseudo_kind(d_dss_text(_sheet,
                                                             simple->name))
                         : (uint8_t)D_DSS_PSEUDO_UNKNOWN;
    }

    for (size_t at = 0u; at < _sheet->declarations.count; ++at)
    {
        ((struct dj_dss_declaration*)
            (_sheet->declarations.data +
             (at * _sheet->declarations.stride)))->symbol = D_DSS_NO_INDEX;
    }

    for (size_t at = 0u; at < _sheet->selectors.count; ++at)
    {
        ((struct dj_dss_selector*)
            (_sheet->selectors.data + (at * _sheet->selectors.stride)))
            ->specificity = d_internal_specificity(_sheet,
                                                   (uint32_t)at,
                                                   0u);
    }

    return;
}

/*
d_dss_bind
  Every name a matcher or cascade compares - types, attribute names,
pseudo-class names, properties - gets its symbol in the shared table.  A
sheet binds once; binding again to another table rebinds it.
*/
bool
d_dss_bind(
    struct dj_dss_sheet*   _sheet,
    struct dj_text_intern* _symbols
)
{
    if ( (!_sheet)   ||
         (!_symbols) )
    {
        return false;
    }

    for (size_t at = 0u; at < _sheet->simples.count; ++at)
    {
        struct dj_dss_simple* const simple = (struct dj_dss_simple*)
            (_sheet->simples.data + (at * _sheet->simples.stride));

        // named parts get their symbol
        if ( (simple->kind != D_DSS_SIMPLE_UNIVERSAL) &&
             (simple->name != D_DSS_NO_INDEX) )
        {
            const char* const name = d_dss_text(_sheet,
                                                simple->name);

            simple->symbol = d_text_intern_add(_symbols,
                                               name,
                                               strlen(name));

            // a name no symbol has
            if (simple->symbol == D_TEXT_INTERN_NONE)
            {
                return false;
            }
        }
    }

    for (size_t at = 0u; at < _sheet->declarations.count; ++at)
    {
        struct dj_dss_declaration* const declaration =
            (struct dj_dss_declaration*)
            (_sheet->declarations.data + (at * _sheet->declarations.stride));
        const char* const property = d_dss_text(_sheet,
                                                declaration->property);

        declaration->symbol = d_text_intern_add(_symbols,
                                                property,
                                                strlen(property));

        if (declaration->symbol == D_TEXT_INTERN_NONE)
        {
            return false;
        }
    }

    _sheet->symbols = _symbols;

    return true;
}

/*
d_dss_symbols
  The table the sheet interns its names in.
*/
struct dj_text_intern*
d_dss_symbols(
    const struct dj_dss_sheet* _sheet
)
{
    return _sheet ? _sheet->symbols : NULL;
}

/*
d_dss_parse
  The DSS dialect; see d_dss_parse_ex.
*/
struct dj_dss_sheet*
d_dss_parse(
    const char*          _text,
    size_t               _length,
    struct dj_dss_error* _out_error
)
{
    return d_dss_parse_ex(_text,
                          _length,
                          NULL,
                          _out_error);
}

/*
d_dss_parse_ex
  A recursive-descent parse of the grammar, one rule or at-rule at a time; on
failure the partly built sheet is released, so a caller never sees half a parse,
and `_out_error` says where and why.
*/
struct dj_dss_sheet*
d_dss_parse_ex(
    const char*                  _text,
    size_t                       _length,
    const struct dj_dss_options* _options,
    struct dj_dss_error*         _out_error
)
{
    // parameter validation first
    if (!_text)
    {
        return NULL;
    }

    if (_out_error)
    {
        _out_error->line    = 0;
        _out_error->column  = 0;
        _out_error->message = NULL;
    }

    struct dj_dss_sheet* const sheet = calloc(1u,
                                              sizeof(*sheet));

    if (!sheet)
    {
        return NULL;
    }

    sheet->simples.stride      = sizeof(struct dj_dss_simple);
    sheet->compounds.stride    = sizeof(struct dj_dss_compound);
    sheet->steps.stride        = sizeof(struct dj_dss_step);
    sheet->selectors.stride    = sizeof(struct dj_dss_selector);
    sheet->values.stride       = sizeof(struct dj_dss_value);
    sheet->declarations.stride = sizeof(struct dj_dss_declaration);
    sheet->rules.stride        = sizeof(struct dj_dss_rule);
    sheet->at_rules.stride     = sizeof(struct dj_dss_at_rule);
    sheet->warnings.stride     = sizeof(struct dj_dss_warning);

    struct dj_internal_parser parser = {0};

    parser.text       = _text;
    parser.length     = _length;
    parser.at         = 0;
    parser.line       = 1;
    parser.line_start = 0;
    parser.sheet      = sheet;
    parser.error      = _out_error;
    parser.failed     = false;
    parser.dialect    = _options ? _options->dialect
                                 : (uint8_t)D_DSS_DIALECT_DSS;

    // rule by rule, to the end of the sheet
    while (!parser.failed)
    {
        d_internal_skip(&parser);

        // the end: the sheet is finished
        if (parser.at >= parser.length)
        {
            d_internal_finish(sheet);

            return sheet;
        }

        // @ starts an at-rule; anything else a style rule
        if (d_internal_eat(&parser,
                           "@"))
        {
            (void)d_internal_at_rule(&parser);
        }
        else
        {
            (void)d_internal_style_rule(&parser);
        }
    }

    d_dss_free(sheet);

    return NULL;
}

/*
d_dss_warning_count
  Reports how many warnings the parse recorded.
*/
size_t
d_dss_warning_count(
    const struct dj_dss_sheet* _sheet
)
{
    return _sheet ? _sheet->warnings.count : 0u;
}

/*
d_dss_warning_at
  Reports one recorded warning, or NULL past the end.
*/
const struct dj_dss_warning*
d_dss_warning_at(
    const struct dj_dss_sheet* _sheet,
    size_t                     _at
)
{
    if ( (!_sheet) ||
         (_at >= _sheet->warnings.count) )
    {
        return NULL;
    }

    return (const struct dj_dss_warning*)(_sheet->warnings.data +
                                          (_at * _sheet->warnings.stride));
}

/*
d_dss_free
  Releases the sheet and everything it owns.
*/
void
d_dss_free(
    struct dj_dss_sheet* _sheet
)
{
    if (_sheet)
    {
        free(_sheet->intern.text);
        free(_sheet->intern.offsets);
        free(_sheet->intern.buckets);

        free(_sheet->simples.data);
        free(_sheet->compounds.data);
        free(_sheet->steps.data);
        free(_sheet->selectors.data);
        free(_sheet->values.data);
        free(_sheet->declarations.data);
        free(_sheet->rules.data);
        free(_sheet->at_rules.data);
        free(_sheet->warnings.data);

        free(_sheet);
    }

    return;
}

/**
 * @brief The record at an index.
 *
 * @param[in] _vector  the vector.
 * @param[in] _at      the index.
 * @return the record; NULL when the index is out of range.
 */
static
const void*
d_internal_at(
    const struct dj_internal_vector* _vector,
    uint32_t                         _at
)
{
    if (_at >= _vector->count)
    {
        return NULL;
    }

    return _vector->data + ((size_t)_at * _vector->stride);
}

/*
d_dss_rule_count
  A missing sheet holds none.
*/
size_t
d_dss_rule_count(
    const struct dj_dss_sheet* _sheet
)
{
    return _sheet ? _sheet->rules.count : 0u;
}

/*
d_dss_rule_at
  Bounds-checked, as d_internal_at checks it.
*/
const struct dj_dss_rule*
d_dss_rule_at(
    const struct dj_dss_sheet* _sheet,
    size_t                     _at
)
{
    return _sheet ? d_internal_at(&_sheet->rules,
                                  (uint32_t)_at) : NULL;
}

/*
d_dss_at_rule_count
  A missing sheet holds none.
*/
size_t
d_dss_at_rule_count(
    const struct dj_dss_sheet* _sheet
)
{
    return _sheet ? _sheet->at_rules.count : 0u;
}

/*
d_dss_at_rule_at
  Bounds-checked, as d_internal_at checks it.
*/
const struct dj_dss_at_rule*
d_dss_at_rule_at(
    const struct dj_dss_sheet* _sheet,
    size_t                     _at
)
{
    return _sheet ? d_internal_at(&_sheet->at_rules,
                                  (uint32_t)_at) : NULL;
}

/*
d_dss_selector_at
  Bounds-checked, as d_internal_at checks it.
*/
const struct dj_dss_selector*
d_dss_selector_at(
    const struct dj_dss_sheet* _sheet,
    uint32_t                   _at
)
{
    return _sheet ? d_internal_at(&_sheet->selectors,
                                  _at) : NULL;
}

/*
d_dss_compound_at
  Bounds-checked, as d_internal_at checks it.
*/
const struct dj_dss_compound*
d_dss_compound_at(
    const struct dj_dss_sheet* _sheet,
    uint32_t                   _at
)
{
    return _sheet ? d_internal_at(&_sheet->compounds,
                                  _at) : NULL;
}

/*
d_dss_step_at
  Bounds-checked, as d_internal_at checks it.
*/
const struct dj_dss_step*
d_dss_step_at(
    const struct dj_dss_sheet* _sheet,
    uint32_t                   _at
)
{
    return _sheet ? d_internal_at(&_sheet->steps,
                                  _at) : NULL;
}

/*
d_dss_simple_at
  Bounds-checked, as d_internal_at checks it.
*/
const struct dj_dss_simple*
d_dss_simple_at(
    const struct dj_dss_sheet* _sheet,
    uint32_t                   _at
)
{
    return _sheet ? d_internal_at(&_sheet->simples,
                                  _at) : NULL;
}

/*
d_dss_declaration_at
  Bounds-checked, as d_internal_at checks it.
*/
const struct dj_dss_declaration*
d_dss_declaration_at(
    const struct dj_dss_sheet* _sheet,
    uint32_t                   _at
)
{
    return _sheet ? d_internal_at(&_sheet->declarations,
                                  _at) : NULL;
}

/*
d_dss_value_at
  Bounds-checked, as d_internal_at checks it.
*/
const struct dj_dss_value*
d_dss_value_at(
    const struct dj_dss_sheet* _sheet,
    uint32_t                   _at
)
{
    return _sheet ? d_internal_at(&_sheet->values,
                                  _at) : NULL;
}

/*
d_dss_set_rule_layer
  Sets a rule's cascade layer rank.  Higher ranks win.
*/
bool
d_dss_set_rule_layer(
    struct dj_dss_sheet* _sheet,
    size_t               _at,
    uint32_t             _layer
)
{
    if ( (!_sheet)                    ||
         (_at >= _sheet->rules.count) )
    {
        return false;
    }

    ((struct dj_dss_rule*)_sheet->rules.data)[_at].layer = _layer;

    return true;
}

/*
d_dss_outranks
  Reports whether rule `_a` beats rule `_b` for a property both declare: the
higher layer wins, and within a layer the earlier rule does.  With every
layer at zero - which is what the driver leaves them as unless layers are in
force - this is exactly first match wins.  Every lookup that picks one
declaration goes through here, so there is one definition of "wins".
*/
bool
d_dss_outranks(
    const struct dj_dss_sheet* _sheet,
    size_t                     _a,
    size_t                     _b
)
{
    const struct dj_dss_rule* const a = d_dss_rule_at(_sheet,
                                                      _a);
    const struct dj_dss_rule* const b = d_dss_rule_at(_sheet,
                                                      _b);

    if ( (!a) ||
         (!b) )
    {
        return (a != NULL);
    }

    // a later layer outranks an earlier one
    if (a->layer != b->layer)
    {
        return (a->layer > b->layer);
    }

    return (_a < _b);
}

/*
d_dss_text
  The interned text, as d_internal_intern_text gives it.
*/
const char*
d_dss_text(
    const struct dj_dss_sheet* _sheet,
    uint32_t                   _id
)
{
    return _sheet ? d_internal_intern_text(&_sheet->intern,
                                           _id) : "";
}
