/*******************************************************************************
* djinterp [utility]                                                    dregex.c
*
*   Definitions for the non-inline declarations in dregex.h.
*     A pattern is parsed to an index-addressed tree, lowered by Thompson
* construction to a flat instruction program, and run by parallel NFA
* simulation.  Every live thread carries the offset at which it started, and
* threads are deduplicated per instruction per input position, which yields
* leftmost-longest semantics directly: the smallest surviving start wins, and
* among threads sharing that start the latest reported end wins.
*     Capture groups use a second execution path rather than a change to the
* simulation.  The simulation fixes the overall extent; GNU regex's walk then
* divides that one window into groups, over an automaton built from the parse
* tree as GNU's compiler builds its own (section 7), so the groups are gawk's.
* A pattern whose automaton would be too large keeps the bounded backtracking
* pass of section 6.  The fast path is untouched and pays nothing for the
* feature, which is how gawk separates its own matcher from its submatch
* engine.
*     Section 7 follows GNU regex's source, function for function. Its notice
* and its licence are in docs/gnu_regex_license.txt, and have to go with this
* file.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/util/dregex.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.19
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "../../../../inc/djinterp/c/util/dregex.h"  // corresponding header
// std
#include <ctype.h>   // isalpha, isdigit, isspace and the other class tests
#include <limits.h>  // CHAR_BIT
#include <stdlib.h>  // malloc, calloc, realloc, free
#include <string.h>  // memset, memcpy, memcmp, strncmp
// djinterp
#include "../../../../inc/djinterp/c/dckdint.h"  // d_ckd_add, d_ckd_mul


//==============================================================================
// 1.  INTERNAL TYPES
//==============================================================================

// 1.1    Instruction program
//------------------------------------------------------------------------------
// 1.1.1
// dj_internal_op
//   enum: opcode of one compiled instruction.  CHAR, ANY and CLASS consume a
//   byte; BOL and EOL assert a position; SPLIT and JMP are control flow; SAVE
//   marks a group boundary; MARK records the offset at which one iteration of
//   a repetition began, LOOP resets that repetition's iteration count, and
//   PROGRESS either takes the back-edge, diverts to the loop exit in `x`, or
//   fails, according to whether the iteration consumed and whether any earlier
//   one did; MATCH reports the end of a candidate match.
enum dj_internal_op
{
    D_INTERNAL_OP_CHAR = 0,
    D_INTERNAL_OP_ANY,
    D_INTERNAL_OP_CLASS,
    D_INTERNAL_OP_BOL,
    D_INTERNAL_OP_EOL,
    D_INTERNAL_OP_SPLIT,
    D_INTERNAL_OP_JMP,
    D_INTERNAL_OP_SAVE,
    D_INTERNAL_OP_LOOP,
    D_INTERNAL_OP_MARK,
    D_INTERNAL_OP_PROGRESS,
    D_INTERNAL_OP_MATCH
};

// 1.1.2
// dj_internal_inst
//   struct: one compiled instruction.  `x` and `y` are absolute program
//   addresses, used by SPLIT and JMP; `value` holds the literal byte for CHAR,
//   the class index for CLASS, the slot number for SAVE, where group `n`
//   occupies slots `2n` and `2n + 1`, and the loop number for LOOP, MARK and
//   PROGRESS, where loop `k` occupies marks `2k` and `2k + 1` past the slots.
struct dj_internal_inst
{
    enum dj_internal_op op;
    int                 value;
    int                 x;
    int                 y;
};

// 1.2    Pattern tree
//------------------------------------------------------------------------------
// 1.2.1
// dj_internal_node_kind
//   enum: kind of one parse-tree node.  Repetition is uniform: `*`, `+`, `?`
//   and `{n,m}` all become REP with a bound pair, where a negative maximum
//   denotes an unbounded repetition.
enum dj_internal_node_kind
{
    D_INTERNAL_NODE_EMPTY = 0,
    D_INTERNAL_NODE_CHAR,
    D_INTERNAL_NODE_ANY,
    D_INTERNAL_NODE_CLASS,
    D_INTERNAL_NODE_BOL,
    D_INTERNAL_NODE_EOL,
    D_INTERNAL_NODE_CAT,
    D_INTERNAL_NODE_ALT,
    D_INTERNAL_NODE_GROUP,
    D_INTERNAL_NODE_REP
};

// 1.2.2
// dj_internal_node
//   struct: one parse-tree node.  Children are indices into the node pool
//   rather than pointers, so the whole tree is freed in one call and survives
//   reallocation of the pool.
//     A pattern of many pieces or branches leans to the left, one CAT or ALT
//   deeper for each, so what goes over the tree goes down that side in a loop
//   and comes back up by `above`; it calls itself only for what stands to the
//   right, in a group or under a repetition, as `height` counts.
struct dj_internal_node
{
    enum dj_internal_node_kind kind;
    int                        value;   // byte, class index, or group number
    int                        left;
    int                        right;
    int                        above;   // the CAT or ALT it is the left of
    int                        height;  // groups and repetitions, nested
    int                        min;
    int                        max;     // negative denotes unbounded
};

// 1.3    Execution state
//------------------------------------------------------------------------------
// 1.3.1
// dj_internal_list
//   struct: one thread list.  Parallel arrays hold the program counter and the
//   subject offset at which each thread began matching.
struct dj_internal_list
{
    int*   pc;
    size_t count;
    size_t* starts;
};

// forward declarations
struct dj_internal_walk;  // defined in 7.1.10; 1.3.2's pattern holds one

// 1.3.2
// dj_regex
//   struct: a compiled pattern together with the scratch buffers its
//   simulation needs.  The buffers are sized at compile time and reused, so
//   matching performs no allocation.  `walk` is GNU's automaton for the
//   pattern's groups, or NULL.
struct dj_regex
{
    struct dj_internal_inst* program;
    size_t                   program_count;
    unsigned char*           classes;      // class_count blocks of 32 bytes
    size_t                   class_count;
    size_t                   group_count;
    size_t                   loop_count;
    struct dj_internal_list  list_a;
    struct dj_internal_list  list_b;
    unsigned*                seen;
    unsigned                 generation;
    int*                     stack;
    struct dj_internal_walk* walk;
};

// 1.4    Parser state
//------------------------------------------------------------------------------
// 1.4.1
// dj_internal_parser
//   struct: cursor and output pools used while parsing a pattern.  `status`
//   latches the first error, after which every production returns immediately.
struct dj_internal_parser
{
    const char*              pattern;
    size_t                   position;
    size_t                   length;
    struct dj_internal_node* nodes;
    size_t                   node_count;
    size_t                   node_capacity;
    unsigned char*           classes;
    size_t                   class_count;
    size_t                   class_capacity;
    int                      group_count;
    enum dj_regex_status     status;
};

// 1.4.2
// dj_internal_emitter
//   struct: growable instruction buffer used while lowering the parse tree.
struct dj_internal_emitter
{
    struct dj_internal_inst* program;
    size_t                   count;
    size_t                   capacity;
    int                      loop_count;
    enum dj_regex_status     status;
};


//==============================================================================
// 2.  CHARACTER CLASSES
//==============================================================================

/**
 * @brief Sets the bit for one byte in a 32-byte class bitmap.
 *
 * @param[in,out] _bitmap  the bitmap to modify.
 * @param[in]     _byte    the byte whose bit to set.
 */
static
void
d_internal_class_set(
    unsigned char* _bitmap,
    unsigned char  _byte
)
{
    _bitmap[_byte >> 3] |= (unsigned char)(1u << (_byte & 7u));

    return;
}

/**
 * @brief Reports whether a byte is a member of a class bitmap.
 *
 * @param[in] _bitmap  the bitmap to query.
 * @param[in] _byte    the byte to test.
 * @return true if the byte is a member; false otherwise.
 */
static
bool
d_internal_class_test(
    const unsigned char* _bitmap,
    unsigned char        _byte
)
{
    return ((_bitmap[_byte >> 3] & (unsigned char)(1u << (_byte & 7u))) != 0);
}

/**
 * @brief Adds every member of a POSIX named class to a bitmap.
 *
 * @note The ctype predicates are passed an unsigned value, since passing a
 *       plain `char` is undefined for negative values.
 *
 * @param[in,out] _bitmap  the bitmap to modify.
 * @param[in]     _name    the class name, without the enclosing `[:` and `:]`.
 * @param[in]     _length  length of the name in bytes.
 * @return true if the name is a recognized class; false otherwise.
 */
static
bool
d_internal_class_add_named(
    unsigned char* _bitmap,
    const char*    _name,
    size_t         _length
)
{
    // parameter validation first
    if ( (!_bitmap)  ||
         (!_name)    ||
         (_length == 0) )
    {
        return false;
    }

    // resolve the name once, then apply the matching predicate to all bytes
    int kind = -1;

    static const char* const names[] =
    {
        "alpha", "digit", "alnum", "upper", "lower", "space",
        "blank", "punct", "print", "graph", "cntrl", "xdigit"
    };

    // find the index of the requested class
    for (size_t index = 0; index < (sizeof(names) / sizeof(names[0])); ++index)
    {
        if ( (strlen(names[index]) == _length) &&
             (strncmp(names[index],
                      _name,
                      _length) == 0) )
        {
            kind = (int)index;
            break;
        }
    }

    // reject an unknown class name
    if (kind < 0)
    {
        return false;
    }

    // test every byte value against the selected predicate
    for (int byte = 0; byte < 256; ++byte)
    {
        bool member = false;

        switch (kind)
        {
            case 0:  member = (isalpha(byte)  != 0); break;
            case 1:  member = (isdigit(byte)  != 0); break;
            case 2:  member = (isalnum(byte)  != 0); break;
            case 3:  member = (isupper(byte)  != 0); break;
            case 4:  member = (islower(byte)  != 0); break;
            case 5:  member = (isspace(byte)  != 0); break;
            case 6:  member = ( (byte == ' ') ||
                                (byte == '\t') ); break;
            case 7:  member = (ispunct(byte)  != 0); break;
            case 8:  member = (isprint(byte)  != 0); break;
            case 9:  member = (isgraph(byte)  != 0); break;
            case 10: member = (iscntrl(byte)  != 0); break;
            default: member = (isxdigit(byte) != 0); break;
        }

        // record the byte when the predicate accepts it
        if (member)
        {
            d_internal_class_set(_bitmap,
                                 (unsigned char)byte);
        }
    }

    return true;
}


//==============================================================================
// 3.  PARSER
//==============================================================================
// recursive descent over POSIX ERE.  Precedence runs alternation, then
// concatenation, then repetition, then atoms.  An error latches in the parser
// status and every production unwinds without further consumption.

// forward declarations
/**
 * @brief Parses one or more concatenations separated by `|`.
 *
 * @param[in,out] _parser  the parser positioned at the start of the expression.
 * @return The index of the resulting node, or -1 on failure.
 */
static
int
d_internal_parse_alternation(
    struct dj_internal_parser* _parser
);

/**
 * @brief Lowers one parse-tree node and its children into the program.
 *
 * @param[in] _emitter  the emitter to extend.
 * @param[in] _nodes    the parse-tree pool.
 * @param[in] _index    the index of the node to lower.
 * @return true if the node lowered successfully; false otherwise.
 */
static
bool
d_internal_compile_node(
    struct dj_internal_emitter*    _emitter,
    const struct dj_internal_node* _nodes,
    int                            _index
);

/**
 * @brief Appends a node to the parse-tree pool.
 *
 * @param[in,out] _parser  the parser whose pool to extend.
 * @param[in]     _kind    the kind of node to append.
 * @return The index of the new node, or -1 on failure.
 */
static
int
d_internal_node_new(
    struct dj_internal_parser* _parser,
    enum dj_internal_node_kind _kind
)
{
    // grow the pool when it is full
    if (_parser->node_count == _parser->node_capacity)
    {
        size_t capacity = 16;
        size_t bytes    = 0;

        // the pool doubles; abandon parsing where a size would wrap
        if ( ( (_parser->node_capacity != 0) &&
               (d_ckd_mul(&capacity,
                          _parser->node_capacity,
                          2u)) ) ||
             (d_ckd_mul(&bytes,
                        capacity,
                        sizeof(struct dj_internal_node))) )
        {
            _parser->status = D_REGEX_ERR_MEMORY;

            return -1;
        }

        struct dj_internal_node* grown = realloc(_parser->nodes,
                                                 bytes);

        // abandon parsing when the pool cannot grow
        if (!grown)
        {
            _parser->status = D_REGEX_ERR_MEMORY;

            return -1;
        }

        _parser->nodes         = grown;
        _parser->node_capacity = capacity;
    }

    struct dj_internal_node* node = &_parser->nodes[_parser->node_count];

    node->kind   = _kind;
    node->value  = 0;
    node->left   = -1;
    node->right  = -1;
    node->above  = -1;
    node->height = 0;
    node->min    = 0;
    node->max    = 0;

    return (int)(_parser->node_count++);
}

/**
 * @brief Appends a node that joins two others: a concatenation or an
 *        alternation.
 *
 * @param[in,out] _parser  the parser whose pool to extend.
 * @param[in]     _kind    D_INTERNAL_NODE_CAT or D_INTERNAL_NODE_ALT.
 * @param[in]     _left    what comes first.
 * @param[in]     _right   what comes after it.
 * @return The index of the new node, or -1 on failure.
 */
static
int
d_internal_node_join(
    struct dj_internal_parser* _parser,
    enum dj_internal_node_kind _kind,
    int                        _left,
    int                        _right
)
{
    const int node = d_internal_node_new(_parser,
                                         _kind);

    // propagate a pool-growth failure
    if (node < 0)
    {
        return -1;
    }

    struct dj_internal_node* const nodes = _parser->nodes;

    nodes[node].left   = _left;
    nodes[node].right  = _right;
    nodes[node].height = (nodes[_left].height > nodes[_right].height)
                         ? nodes[_left].height
                         : nodes[_right].height;
    nodes[_left].above = node;

    return node;
}

/**
 * @brief Appends a node that holds another: a group or a repetition.
 *
 * @note One call nests in another for each of these when the tree is read, so
 *       no more than D_REGEX_NEST_MAX may hold one another.
 *
 * @param[in,out] _parser  the parser whose pool to extend.
 * @param[in]     _kind    D_INTERNAL_NODE_GROUP or D_INTERNAL_NODE_REP.
 * @param[in]     _inner   what the node holds.
 * @return The index of the new node, or -1 on failure.
 */
static
int
d_internal_node_hold(
    struct dj_internal_parser* _parser,
    enum dj_internal_node_kind _kind,
    int                        _inner
)
{
    const int node = d_internal_node_new(_parser,
                                         _kind);

    // propagate a pool-growth failure
    if (node < 0)
    {
        return -1;
    }

    _parser->nodes[node].left   = _inner;
    _parser->nodes[node].height = _parser->nodes[_inner].height + 1;

    // a pattern nested deeper than the constant allows is refused
    if (_parser->nodes[node].height > D_REGEX_NEST_MAX)
    {
        _parser->status = D_REGEX_ERR_RANGE;

        return -1;
    }

    return node;
}

/**
 * @brief Appends a zeroed 32-byte class bitmap to the parser's class pool.
 *
 * @param[in,out] _parser  the parser whose class pool to extend.
 * @return The index of the new bitmap, or -1 on failure.
 */
static
int
d_internal_class_new(
    struct dj_internal_parser* _parser
)
{
    // grow the pool when it is full
    if (_parser->class_count == _parser->class_capacity)
    {
        size_t capacity = 4;
        size_t bytes    = 0;

        // the pool doubles; abandon parsing where a size would wrap
        if ( ( (_parser->class_capacity != 0) &&
               (d_ckd_mul(&capacity,
                          _parser->class_capacity,
                          2u)) ) ||
             (d_ckd_mul(&bytes,
                        capacity,
                        32u)) )
        {
            _parser->status = D_REGEX_ERR_MEMORY;

            return -1;
        }

        unsigned char* grown = realloc(_parser->classes,
                                       bytes);

        // abandon parsing when the pool cannot grow
        if (!grown)
        {
            _parser->status = D_REGEX_ERR_MEMORY;

            return -1;
        }

        _parser->classes        = grown;
        _parser->class_capacity = capacity;
    }

    memset(&_parser->classes[_parser->class_count * 32u],
           0,
           32u);

    return (int)(_parser->class_count++);
}

/**
 * @brief Returns the byte at the cursor without consuming it.
 *
 * @param[in] _parser  the parser to inspect.
 * @return The byte at the cursor, or -1 at end of pattern.
 */
static
int
d_internal_peek(
    const struct dj_internal_parser* _parser
)
{
    // report end of input rather than reading past the pattern
    if (_parser->position >= _parser->length)
    {
        return -1;
    }

    return (int)(unsigned char)_parser->pattern[_parser->position];
}

/**
 * @brief Consumes the byte following a backslash and resolves it to a literal
 *        value.
 *
 * @note awk resolves the C escapes in regular-expression context, and a
 *       backslash before any other byte yields that byte.  `\b` is a backspace,
 *       not a word boundary, which POSIX ERE does not define.
 *
 * @param[in,out] _parser  the parser positioned just after the backslash.
 * @return The resolved byte value, or -1 when the pattern ends after the
 *         backslash.
 */
static
int
d_internal_parse_escape_byte(
    struct dj_internal_parser* _parser
)
{
    const int next = d_internal_peek(_parser);

    // a trailing backslash is a syntax error
    if (next < 0)
    {
        _parser->status = D_REGEX_ERR_SYNTAX;

        return -1;
    }

    _parser->position++;

    // resolve the C escapes; any other byte stands for itself
    switch (next)
    {
        case 'n': return '\n';
        case 't': return '\t';
        case 'r': return '\r';
        case 'f': return '\f';
        case 'v': return '\v';
        case 'a': return '\a';
        case 'b': return '\b';
        default:  break;
    }

    // an octal escape takes up to three digits
    if ( (next >= '0') &&
         (next <= '7') )
    {
        int value = next - '0';

        for (int taken = 0; taken < 2; ++taken)
        {
            const int digit = d_internal_peek(_parser);

            // stop at the first byte that is not an octal digit
            if ( (digit < '0') ||
                 (digit > '7') )
            {
                break;
            }

            value = (value * 8) + (digit - '0');
            _parser->position++;
        }

        return (value & 0xFF);
    }

    return next;
}

/**
 * @brief Parses a bracketed sub-expression of a bracket expression - a named
 *        class [:name:], a collating element [.c.] or an equivalence class
 *        [=c=] - when one starts at the parser's position, and adds its members
 *        to the set.
 *
 * @param[in,out] _parser  the parser positioned at a '[' inside a bracket
 *                         expression.
 * @param[in,out] _bitmap  the set being built.
 * @return 1 when a sub-expression was read and added; 0 when none starts here,
 *         the position unchanged; -1 on failure, with the parser's status set.
 */
static
int
d_internal_parse_bracket_sub(
    struct dj_internal_parser* _parser,
    unsigned char*             _bitmap
)
{
    const int kind = (_parser->position + 1 < _parser->length)
                   ? (int)_parser->pattern[_parser->position + 1]
                   : -1;

    // only ':', '.' and '=' introduce a bracketed sub-expression
    if ( (kind != ':')  &&
         (kind != '.')  &&
         (kind != '=') )
    {
        return 0;
    }

    const char        terminator[3] = { (char)kind, ']', '\0' };
    const char* const found         =
        strstr(&_parser->pattern[_parser->position + 2],
               terminator);

    // an unterminated sub-expression is a literal bracket
    if (!found)
    {
        return 0;
    }

    const char* const body        = &_parser->pattern[_parser->position + 2];
    const size_t      body_length = (size_t)(found - body);

    // a named class expands; the other forms add one byte
    if (kind == ':')
    {
        // reject a class name the implementation lacks
        if (!d_internal_class_add_named(_bitmap,
                                        body,
                                        body_length))
        {
            _parser->status = D_REGEX_ERR_SYNTAX;

            return -1;
        }
    }
    else if (body_length >= 1)
    {
        d_internal_class_set(_bitmap,
                             (unsigned char)body[0]);
    }

    _parser->position = (size_t)(found - _parser->pattern) + 2u;

    return 1;
}

/**
 * @brief Parses one member of a bracket expression - a byte, escaped or not, or
 *        a range of them - and adds it to the set.
 *
 * @param[in,out] _parser  the parser positioned at the member.
 * @param[in,out] _bitmap  the set being built.
 * @return 0 when the member was added; -1 on failure, with the parser's status
 *         set where the member itself is malformed.
 */
static
int
d_internal_parse_bracket_member(
    struct dj_internal_parser* _parser,
    unsigned char*             _bitmap
)
{
    int current = d_internal_peek(_parser);

    // resolve the member, honouring a backslash escape
    if (current == '\\')
    {
        _parser->position++;
        current = d_internal_parse_escape_byte(_parser);

        // propagate a malformed escape
        if (current < 0)
        {
            return -1;
        }
    }
    else
    {
        _parser->position++;
    }

    const int follow = d_internal_peek(_parser);

    // a hyphen that is not last introduces a range
    if ( (follow == '-')                            &&
         (_parser->position + 1 < _parser->length)  &&
         (_parser->pattern[_parser->position + 1] != ']') )
    {
        _parser->position++;  // consume '-'

        int upper = d_internal_peek(_parser);

        // resolve the upper bound, honouring a backslash escape
        if (upper == '\\')
        {
            _parser->position++;
            upper = d_internal_parse_escape_byte(_parser);
        }
        else
        {
            _parser->position++;
        }

        // reject an inverted or malformed range
        if ( (upper < 0) ||
             (upper < current) )
        {
            _parser->status = D_REGEX_ERR_SYNTAX;

            return -1;
        }

        // add every byte in the inclusive range
        for (int byte = current; byte <= upper; ++byte)
        {
            d_internal_class_set(_bitmap,
                                 (unsigned char)byte);
        }

        return 0;
    }

    d_internal_class_set(_bitmap,
                         (unsigned char)current);

    return 0;
}

/**
 * @brief Parses a bracket expression and produces a CLASS node.
 *
 * @param[in,out] _parser  the parser positioned at the opening bracket.
 * @return The index of the new node, or -1 on failure.
 */
static
int
d_internal_parse_bracket(
    struct dj_internal_parser* _parser
)
{
    _parser->position++;  // consume '['

    const int class_index = d_internal_class_new(_parser);

    // abandon parsing when the class pool could not grow
    if (class_index < 0)
    {
        return -1;
    }

    unsigned char* bitmap  = &_parser->classes[(size_t)class_index * 32u];
    bool           negated = false;

    // a leading caret negates the whole set
    if (d_internal_peek(_parser) == '^')
    {
        negated = true;
        _parser->position++;
    }

    bool first = true;

    // members are read until the closing bracket, which is literal if first
    while (true)
    {
        const int current = d_internal_peek(_parser);

        // an unterminated bracket expression is a syntax error
        if (current < 0)
        {
            _parser->status = D_REGEX_ERR_SYNTAX;

            return -1;
        }

        // the closing bracket ends the expression unless it is the first byte
        if ( (current == ']') &&
             (!first) )
        {
            _parser->position++;
            break;
        }

        first = false;

        // a named class, collating element or equivalence class
        if (current == '[')
        {
            const int sub = d_internal_parse_bracket_sub(_parser,
                                                         bitmap);

            // a sub-expression read, or a failure in one
            if (sub != 0)
            {
                if (sub < 0)
                {
                    return -1;
                }

                continue;
            }
        }

        // any other member: a byte or a range
        if (d_internal_parse_bracket_member(_parser,
                                            bitmap) < 0)
        {
            return -1;
        }
    }

    // invert the membership of a negated set
    if (negated)
    {
        for (size_t index = 0; index < 32u; ++index)
        {
            bitmap[index] = (unsigned char)(~bitmap[index]);
        }
    }

    const int node = d_internal_node_new(_parser,
                                         D_INTERNAL_NODE_CLASS);

    // propagate a pool-growth failure
    if (node < 0)
    {
        return -1;
    }

    _parser->nodes[node].value = class_index;

    return node;
}

/**
 * @brief Reads one bound of an interval: the digits at the parser's position.
 *
 * @param[in,out] _parser  the parser, moved past the digits it read.
 * @param[out]    _value   the bound; 0 where there are no digits.
 * @return 1 where it read a bound, 0 where no digit stands there, -1 where
 *         the bound passes D_REGEX_DUP_MAX.
 */
static
int
d_internal_parse_bound(
    struct dj_internal_parser* _parser,
    int*                       _value
)
{
    int read = 0;

    *_value = 0;

    while (true)
    {
        const int digit = d_internal_peek(_parser);

        // stop at the first byte that is not a digit
        if ( (digit < '0') ||
             (digit > '9') )
        {
            return read;
        }

        *_value = (*_value * 10) + (digit - '0');
        read    = 1;
        _parser->position++;

        // a bound beyond the expansion limit
        if (*_value > D_REGEX_DUP_MAX)
        {
            return -1;
        }
    }
}

/**
 * @brief Attempts to read a `{n,m}` interval at the cursor.
 *
 * @note A brace that does not introduce a well-formed interval is not an error:
 *       the caller falls back to treating it as a literal byte, which is what
 *       awk implementations do in practice.
 *
 * @param[in,out] _parser   the parser positioned at the opening brace.
 * @param[out]    _out_min  receives the lower bound.
 * @param[out]    _out_max  receives the upper bound, or -1 when unbounded.
 * @return true if a well-formed interval was read and consumed; false
 *         otherwise, with the cursor unchanged.
 *
 * Long as an interval's lower bound, its comma, its upper bound and its close
 * are each read and checked in turn.
 */
static
bool
d_internal_parse_interval(
    struct dj_internal_parser* _parser,
    int*                       _out_min,
    int*                       _out_max
)
{
    const size_t saved   = _parser->position;
    int          minimum = 0;
    int          maximum = -1;

    _parser->position++;  // consume '{'

    // the lower bound, which an interval must state
    int read = d_internal_parse_bound(_parser,
                                      &minimum);

    // reject a bound beyond the expansion limit
    if (read < 0)
    {
        _parser->status = D_REGEX_ERR_RANGE;
    }

    if (read <= 0)
    {
        _parser->position = saved;

        return false;
    }

    // a comma introduces an optional upper bound
    if (d_internal_peek(_parser) == ',')
    {
        _parser->position++;

        read = d_internal_parse_bound(_parser,
                                      &maximum);

        // reject a bound beyond the expansion limit
        if (read < 0)
        {
            _parser->position = saved;
            _parser->status   = D_REGEX_ERR_RANGE;

            return false;
        }

        maximum = (read > 0) ? maximum : -1;
    }
    else
    {
        maximum = minimum;
    }

    // the interval must close with a brace
    if (d_internal_peek(_parser) != '}')
    {
        _parser->position = saved;

        return false;
    }

    _parser->position++;

    // reject an inverted range
    if ( (maximum >= 0) &&
         (maximum < minimum) )
    {
        _parser->status = D_REGEX_ERR_RANGE;

        return false;
    }

    *_out_min = minimum;
    *_out_max = maximum;

    return true;
}

/**
 * @brief Parses a parenthesised group, which contains a full alternation and
 *        captures; groups are numbered by their opening parenthesis.
 *
 * @param[in,out] _parser  the parser positioned at the opening parenthesis.
 * @return The index of the new GROUP node, or -1 on failure.
 */
static
int
d_internal_parse_group(
    struct dj_internal_parser* _parser
)
{
    // groups are numbered by opening parenthesis, so claim the number now
    if (_parser->group_count >= D_REGEX_GROUP_MAX)
    {
        _parser->status = D_REGEX_ERR_RANGE;

        return -1;
    }

    const int number = ++_parser->group_count;

    _parser->position++;

    const int inner = d_internal_parse_alternation(_parser);

    // propagate a failure from the nested expression
    if (inner < 0)
    {
        return -1;
    }

    // the group must close
    if (d_internal_peek(_parser) != ')')
    {
        _parser->status = D_REGEX_ERR_SYNTAX;

        return -1;
    }

    _parser->position++;

    const int node = d_internal_node_hold(_parser,
                                          D_INTERNAL_NODE_GROUP,
                                          inner);

    // propagate a failure to hold it
    if (node < 0)
    {
        return -1;
    }

    _parser->nodes[node].value = number;

    return node;
}

/**
 * @brief Parses a literal atom: a byte, or an escape standing for one.
 *
 * @param[in,out] _parser  the parser positioned at the atom.
 * @return The index of the new CHAR node, or -1 on failure.
 */
static
int
d_internal_parse_literal(
    struct dj_internal_parser* _parser
)
{
    int literal = d_internal_peek(_parser);

    // a backslash introduces an escape; anything else stands for itself
    if (literal == '\\')
    {
        _parser->position++;
        literal = d_internal_parse_escape_byte(_parser);

        // propagate a malformed escape
        if (literal < 0)
        {
            return -1;
        }
    }
    else
    {
        _parser->position++;
    }

    const int node = d_internal_node_new(_parser,
                                         D_INTERNAL_NODE_CHAR);

    // propagate a pool-growth failure
    if (node < 0)
    {
        return -1;
    }

    _parser->nodes[node].value = literal;

    return node;
}

/**
 * @brief Parses a single atom: a group, a bracket expression, an anchor, a
 *        wildcard, an escape, or a literal byte.
 *
 * @param[in,out] _parser  the parser positioned at the atom.
 * @return The index of the new node, or -1 on failure.
 */
static
int
d_internal_parse_atom(
    struct dj_internal_parser* _parser
)
{
    const int current = d_internal_peek(_parser);

    // an atom cannot begin at end of pattern
    if (current < 0)
    {
        _parser->status = D_REGEX_ERR_SYNTAX;

        return -1;
    }

    switch (current)
    {
        // a parenthesised group contains a full alternation and captures
        case '(':
            return d_internal_parse_group(_parser);

        // a bracket expression produces a class
        case '[':
            return d_internal_parse_bracket(_parser);

        // a quantifier with nothing to repeat, or an unbalanced closing
        // parenthesis, is a syntax error
        case '*':
        case '+':
        case '?':
        case ')':
            _parser->status = D_REGEX_ERR_SYNTAX;

            return -1;

        // the remaining single-byte atoms map directly to node kinds
        case '.':
            _parser->position++;

            return d_internal_node_new(_parser,
                                       D_INTERNAL_NODE_ANY);

        case '^':
            _parser->position++;

            return d_internal_node_new(_parser,
                                       D_INTERNAL_NODE_BOL);

        case '$':
            _parser->position++;

            return d_internal_node_new(_parser,
                                       D_INTERNAL_NODE_EOL);

        default:
            return d_internal_parse_literal(_parser);
    }
}

/**
 * @brief Parses an atom together with any repetition operators applied to it.
 *
 * @param[in,out] _parser  the parser positioned at the atom.
 * @return The index of the resulting node, or -1 on failure.
 */
static
int
d_internal_parse_repeat(
    struct dj_internal_parser* _parser
)
{
    int result = d_internal_parse_atom(_parser);

    // propagate a failure from the atom
    if (result < 0)
    {
        return -1;
    }

    // repetition operators associate left and may be stacked
    while (true)
    {
        const int current = d_internal_peek(_parser);
        int       minimum = 0;
        int       maximum = -1;

        // decide which repetition, if any, applies here
        if (current == '*')
        {
            _parser->position++;
            minimum = 0;
            maximum = -1;
        }
        else if (current == '+')
        {
            _parser->position++;
            minimum = 1;
            maximum = -1;
        }
        else if (current == '?')
        {
            _parser->position++;
            minimum = 0;
            maximum = 1;
        }
        else if (current == '{')
        {
            // a brace that is not an interval is a literal, handled elsewhere
            if (!d_internal_parse_interval(_parser,
                                           &minimum,
                                           &maximum))
            {
                break;
            }
        }
        else
        {
            break;
        }

        const int node = d_internal_node_hold(_parser,
                                              D_INTERNAL_NODE_REP,
                                              result);

        // propagate a failure to hold it
        if (node < 0)
        {
            return -1;
        }

        _parser->nodes[node].min = minimum;
        _parser->nodes[node].max = maximum;
        result                   = node;
    }

    return result;
}

/**
 * @brief Parses a sequence of repeated atoms up to `|`, `)` or end of pattern.
 *
 * @param[in,out] _parser  the parser positioned at the start of the sequence.
 * @return The index of the resulting node, or -1 on failure.
 */
static
int
d_internal_parse_concat(
    struct dj_internal_parser* _parser
)
{
    int result = -1;

    // accumulate pieces until a terminator is reached
    while (true)
    {
        const int current = d_internal_peek(_parser);

        // stop at end of pattern or at either terminator
        if ( (current < 0)     ||
             (current == '|')  ||
             (current == ')') )
        {
            break;
        }

        const int piece = d_internal_parse_repeat(_parser);

        // propagate a failure from the piece
        if (piece < 0)
        {
            return -1;
        }

        // the first piece becomes the result; later pieces concatenate
        if (result < 0)
        {
            result = piece;
        }
        else
        {
            result = d_internal_node_join(_parser,
                                          D_INTERNAL_NODE_CAT,
                                          result,
                                          piece);

            // propagate a pool-growth failure
            if (result < 0)
            {
                return -1;
            }
        }
    }

    // an empty branch matches the empty string
    if (result < 0)
    {
        result = d_internal_node_new(_parser,
                                     D_INTERNAL_NODE_EMPTY);
    }

    return result;
}

/*
d_internal_parse_alternation
  Folds the branches to the left, a|b|c as ALT(ALT(a, b), c), so the earlier
branch is always the left child, the one the compiled split tries first. A
group's body is parsed by this function again, through the atom parser, so it
recurses once for each level of parentheses.
*/
static
int
d_internal_parse_alternation(
    struct dj_internal_parser* _parser
)
{
    int result = d_internal_parse_concat(_parser);

    // propagate a failure from the first branch
    if (result < 0)
    {
        return -1;
    }

    // fold each further branch into a left-leaning alternation
    while (d_internal_peek(_parser) == '|')
    {
        _parser->position++;

        const int branch = d_internal_parse_concat(_parser);

        // propagate a failure from the branch
        if (branch < 0)
        {
            return -1;
        }

        result = d_internal_node_join(_parser,
                                      D_INTERNAL_NODE_ALT,
                                      result,
                                      branch);

        // propagate a pool-growth failure
        if (result < 0)
        {
            return -1;
        }
    }

    return result;
}


//==============================================================================
// 4.  COMPILER
//==============================================================================
// thompson construction.  Each node lowers to a contiguous block of
// instructions whose entry point is the first address emitted, so control flow
// needs only forward patching of SPLIT and JMP targets.

/**
 * @brief Appends one instruction to the program under construction.
 *
 * @param[in,out] _emitter  the emitter to extend.
 * @param[in]     _op       the opcode to append.
 * @return The address of the new instruction, or -1 on failure.
 */
static
int
d_internal_emit(
    struct dj_internal_emitter* _emitter,
    enum dj_internal_op         _op
)
{
    // grow the buffer when it is full
    if (_emitter->count == _emitter->capacity)
    {
        size_t capacity = 32;
        size_t bytes    = 0;

        // the buffer doubles; abandon compilation where a size would wrap
        if ( ( (_emitter->capacity != 0) &&
               (d_ckd_mul(&capacity,
                          _emitter->capacity,
                          2u)) ) ||
             (d_ckd_mul(&bytes,
                        capacity,
                        sizeof(struct dj_internal_inst))) )
        {
            _emitter->status = D_REGEX_ERR_MEMORY;

            return -1;
        }

        struct dj_internal_inst* grown = realloc(_emitter->program,
                                                 bytes);

        // abandon compilation when the buffer cannot grow
        if (!grown)
        {
            _emitter->status = D_REGEX_ERR_MEMORY;

            return -1;
        }

        _emitter->program  = grown;
        _emitter->capacity = capacity;
    }

    struct dj_internal_inst* inst = &_emitter->program[_emitter->count];

    inst->op    = _op;
    inst->value = 0;
    inst->x     = 0;
    inst->y     = 0;

    return (int)(_emitter->count++);
}

/**
 * @brief Lowers `_count` copies of a repetition's body, one after another.
 *
 * @param[in] _emitter  the emitter to extend.
 * @param[in] _nodes    the parse-tree pool.
 * @param[in] _body     the index of the body.
 * @param[in] _count    how many copies; none when not positive.
 * @return true if every copy lowered; false otherwise.
 */
static
bool
d_internal_compile_copies(
    struct dj_internal_emitter*    _emitter,
    const struct dj_internal_node* _nodes,
    int                            _body,
    int                            _count
)
{
    for (int copy = 0; copy < _count; ++copy)
    {
        // abandon compilation when a copy fails to lower
        if (!d_internal_compile_node(_emitter,
                                     _nodes,
                                     _body))
        {
            return false;
        }
    }

    return true;
}

/**
 * @brief Lowers the loop of an unbounded repetition with a zero lower bound: a
 *        loop around an optional body.
 *
 * @param[in,out] _emitter  the emitter to extend.
 * @param[in]     _nodes    the parse-tree pool.
 * @param[in]     _body     the index of the body.
 * @param[in]     _loop     the loop's counter.
 * @return true if the loop lowered; false otherwise.
 */
static
bool
d_internal_compile_star(
    struct dj_internal_emitter*    _emitter,
    const struct dj_internal_node* _nodes,
    int                            _body,
    int                            _loop
)
{
    const int reset = d_internal_emit(_emitter,
                                      D_INTERNAL_OP_LOOP);
    const int split = d_internal_emit(_emitter,
                                      D_INTERNAL_OP_SPLIT);
    const int mark  = d_internal_emit(_emitter,
                                      D_INTERNAL_OP_MARK);

    // propagate a buffer-growth failure
    if ( (reset < 0)  ||
         (split < 0)  ||
         (mark < 0) )
    {
        return false;
    }

    _emitter->program[reset].value = _loop;
    _emitter->program[reset].x     = 0;
    _emitter->program[split].x     = split + 1;
    _emitter->program[mark].value  = _loop;

    // abandon compilation when the body fails to lower
    if (!d_internal_compile_node(_emitter,
                                 _nodes,
                                 _body))
    {
        return false;
    }

    const int check = d_internal_emit(_emitter,
                                      D_INTERNAL_OP_PROGRESS);
    const int jump  = d_internal_emit(_emitter,
                                      D_INTERNAL_OP_JMP);

    // propagate a buffer-growth failure
    if ( (check < 0) ||
         (jump < 0) )
    {
        return false;
    }

    _emitter->program[check].value = _loop;
    _emitter->program[jump].x      = split;
    _emitter->program[split].y     = (int)_emitter->count;
    _emitter->program[check].x     = (int)_emitter->count;

    return true;
}

/**
 * @brief Lowers the loop of an unbounded repetition with a lower bound of at
 *        least one: the body, then a branch back to it.
 *
 * @param[in,out] _emitter  the emitter to extend.
 * @param[in]     _nodes    the parse-tree pool.
 * @param[in]     _body     the index of the body.
 * @param[in]     _loop     the loop's counter.
 * @return true if the loop lowered; false otherwise.
 */
static
bool
d_internal_compile_plus(
    struct dj_internal_emitter*    _emitter,
    const struct dj_internal_node* _nodes,
    int                            _body,
    int                            _loop
)
{
    const int reset = d_internal_emit(_emitter,
                                      D_INTERNAL_OP_LOOP);
    const int entry = (int)_emitter->count;
    const int mark  = d_internal_emit(_emitter,
                                      D_INTERNAL_OP_MARK);

    // propagate a buffer-growth failure
    if ( (reset < 0) ||
         (mark < 0) )
    {
        return false;
    }

    _emitter->program[reset].value = _loop;
    _emitter->program[reset].x     = 0;
    _emitter->program[mark].value  = _loop;

    // abandon compilation when the body fails to lower
    if (!d_internal_compile_node(_emitter,
                                 _nodes,
                                 _body))
    {
        return false;
    }

    const int check = d_internal_emit(_emitter,
                                      D_INTERNAL_OP_PROGRESS);
    const int split = d_internal_emit(_emitter,
                                      D_INTERNAL_OP_SPLIT);

    // propagate a buffer-growth failure
    if ( (check < 0) ||
         (split < 0) )
    {
        return false;
    }

    // PROGRESS precedes the exit branch deliberately.  Deferring the exit
    // first would give it an undo mark taken after this iteration's writes,
    // so an empty final iteration would survive the backtrack and be
    // reported in place of the last one that consumed.
    _emitter->program[check].value = _loop;
    _emitter->program[check].x     = (int)_emitter->count;
    _emitter->program[split].x     = entry;
    _emitter->program[split].y     = (int)_emitter->count;

    return true;
}

/**
 * @brief Lowers one optional copy of a bounded repetition's body behind its own
 *        split, and reports the split and the progress check, both of which
 *        leave to the shared exit once its address is known.
 *
 * @param[in,out] _emitter    the emitter to extend.
 * @param[in]     _nodes      the parse-tree pool.
 * @param[in]     _body       the index of the body.
 * @param[in]     _bound      the repetition's counter.
 * @param[out]    _out_split  receives the copy's split.
 * @param[out]    _out_check  receives the copy's progress check.
 * @return true if the copy lowered; false otherwise.
 */
static
bool
d_internal_compile_optional_copy(
    struct dj_internal_emitter*    _emitter,
    const struct dj_internal_node* _nodes,
    int                            _body,
    int                            _bound,
    int*                           _out_split,
    int*                           _out_check
)
{
    const int split = d_internal_emit(_emitter,
                                      D_INTERNAL_OP_SPLIT);

    // propagate a buffer-growth failure
    if (split < 0)
    {
        return false;
    }

    const int mark = d_internal_emit(_emitter,
                                     D_INTERNAL_OP_MARK);

    // propagate a buffer-growth failure
    if (mark < 0)
    {
        return false;
    }

    _emitter->program[split].x    = split + 1;
    _emitter->program[mark].value = _bound;

    // abandon compilation when the body fails to lower
    if (!d_internal_compile_node(_emitter,
                                 _nodes,
                                 _body))
    {
        return false;
    }

    const int check = d_internal_emit(_emitter,
                                      D_INTERNAL_OP_PROGRESS);

    // propagate a buffer-growth failure
    if (check < 0)
    {
        return false;
    }

    _emitter->program[check].value = _bound;
    *_out_split                    = split;
    *_out_check                    = check;

    return true;
}

/**
 * @brief Lowers the optional copies of a bounded repetition, after its
 *        mandatory ones.
 *
 * @note The optional copies follow the same rule as an unbounded repetition: an
 *       empty copy is kept only when no copy consumed.  The mandatory copies
 *       seed the count, so /(b{0,0}[^c]?){1,2}/ does not let an empty second
 *       copy overwrite what the first one captured.
 *
 * @param[in,out] _emitter   the emitter to extend.
 * @param[in]     _nodes     the parse-tree pool.
 * @param[in]     _body      the index of the body.
 * @param[in]     _min       the mandatory copies already lowered.
 * @param[in]     _optional  how many optional copies; at least one.
 * @return true if every copy lowered; false otherwise.
 */
static
bool
d_internal_compile_optional(
    struct dj_internal_emitter*    _emitter,
    const struct dj_internal_node* _nodes,
    int                            _body,
    int                            _min,
    int                            _optional
)
{
    const int bound = _emitter->loop_count++;
    const int reset = d_internal_emit(_emitter,
                                      D_INTERNAL_OP_LOOP);
    int*      exits = NULL;
    size_t    bytes = 0;

    // propagate a buffer-growth failure
    if (reset < 0)
    {
        return false;
    }

    _emitter->program[reset].value = bound;
    _emitter->program[reset].x     = _min;

    // two patches a copy; abandon compilation where the size would wrap
    if (d_ckd_mul(&bytes,
                  (size_t)_optional,
                  2u * sizeof(*exits)))
    {
        _emitter->status = D_REGEX_ERR_MEMORY;

        return false;
    }

    exits = malloc(bytes);

    // abandon compilation when the patch list cannot be held
    if (!exits)
    {
        _emitter->status = D_REGEX_ERR_MEMORY;

        return false;
    }

    // emit each optional copy behind its own split
    for (int copy = 0; copy < _optional; ++copy)
    {
        // abandon compilation when a copy fails to lower
        if (!d_internal_compile_optional_copy(_emitter,
                                              _nodes,
                                              _body,
                                              bound,
                                              &exits[copy * 2],
                                              &exits[(copy * 2) + 1]))
        {
            free(exits);

            return false;
        }
    }

    // every optional copy leaves to the instruction after the last one, by its
    // split when the copy is skipped and by its check when the copy was empty
    for (int copy = 0; copy < _optional; ++copy)
    {
        const int split = exits[copy * 2];
        const int check = exits[(copy * 2) + 1];

        _emitter->program[split].y = (int)_emitter->count;
        _emitter->program[check].x = (int)_emitter->count;
    }

    free(exits);

    return true;
}

/**
 * @brief Lowers a repetition node by replicating its body.
 *
 * @note An unbounded repetition emits `min - 1` copies of the body followed by
 *       a loop, and a bounded one emits `min` copies followed by `max - min`
 *       optional copies whose exits all patch to the same address.
 *
 * @param[in,out] _emitter  the emitter to extend.
 * @param[in]     _nodes    the parse-tree pool.
 * @param[in]     _index    the index of the repetition node.
 * @return true if the body lowered successfully; false otherwise.
 */
static
bool
d_internal_compile_repeat(
    struct dj_internal_emitter*    _emitter,
    const struct dj_internal_node* _nodes,
    int                            _index
)
{
    const struct dj_internal_node* node = &_nodes[_index];
    const int                      body = node->left;
    const int                      min  = node->min;
    const int                      max  = node->max;

    // an unbounded repetition: the copies that precede its loop, then the loop
    if (max < 0)
    {
        // abandon compilation when a copy fails to lower
        if (!d_internal_compile_copies(_emitter,
                                       _nodes,
                                       body,
                                       min - 1))
        {
            return false;
        }

        const int loop = _emitter->loop_count++;

        return (min == 0)
                   ? d_internal_compile_star(_emitter,
                                             _nodes,
                                             body,
                                             loop)
                   : d_internal_compile_plus(_emitter,
                                             _nodes,
                                             body,
                                             loop);
    }

    // a bounded one: the mandatory copies, then the optional ones
    if (!d_internal_compile_copies(_emitter,
                                   _nodes,
                                   body,
                                   min))
    {
        return false;
    }

    return (max > min)
               ? d_internal_compile_optional(_emitter,
                                             _nodes,
                                             body,
                                             min,
                                             max - min)
               : true;
}

/**
 * @brief Lowers a leaf - a byte, a class, the wildcard or an anchor - to its
 *        one instruction.
 *
 * @param[in,out] _emitter  the emitter to extend.
 * @param[in]     _node     the leaf.
 * @return true if the leaf lowered successfully; false otherwise.
 */
static
bool
d_internal_compile_leaf(
    struct dj_internal_emitter*    _emitter,
    const struct dj_internal_node* _node
)
{
    enum dj_internal_op op = D_INTERNAL_OP_ANY;

    // map the leaf kind onto its opcode
    if (_node->kind == D_INTERNAL_NODE_CHAR)
    {
        op = D_INTERNAL_OP_CHAR;
    }
    else if (_node->kind == D_INTERNAL_NODE_CLASS)
    {
        op = D_INTERNAL_OP_CLASS;
    }
    else if (_node->kind == D_INTERNAL_NODE_BOL)
    {
        op = D_INTERNAL_OP_BOL;
    }
    else if (_node->kind == D_INTERNAL_NODE_EOL)
    {
        op = D_INTERNAL_OP_EOL;
    }

    const int address = d_internal_emit(_emitter,
                                        op);

    // propagate a buffer-growth failure
    if (address < 0)
    {
        return false;
    }

    _emitter->program[address].value = _node->value;

    return true;
}

/**
 * @brief Lowers a capturing group: its body between the two SAVE instructions
 *        that record where the group starts and ends.
 *
 * @param[in,out] _emitter  the emitter to extend.
 * @param[in]     _nodes    the parse-tree pool.
 * @param[in]     _node     the group.
 * @return true if the group lowered successfully; false otherwise.
 */
static
bool
d_internal_compile_group(
    struct dj_internal_emitter*    _emitter,
    const struct dj_internal_node* _nodes,
    const struct dj_internal_node* _node
)
{
    const int open = d_internal_emit(_emitter,
                                     D_INTERNAL_OP_SAVE);

    // propagate a buffer-growth failure
    if (open < 0)
    {
        return false;
    }

    _emitter->program[open].value = _node->value * 2;

    // abandon compilation when the body fails to lower
    if (!d_internal_compile_node(_emitter,
                                 _nodes,
                                 _node->left))
    {
        return false;
    }

    const int close = d_internal_emit(_emitter,
                                      D_INTERNAL_OP_SAVE);

    // propagate a buffer-growth failure
    if (close < 0)
    {
        return false;
    }

    _emitter->program[close].value = (_node->value * 2) + 1;

    return true;
}

/**
 * @brief Lowers a concatenation: its pieces, in order.
 *
 * @param[in,out] _emitter  the emitter to extend.
 * @param[in]     _nodes    the parse-tree pool.
 * @param[in]     _index    the index of the last piece's node, which stands
 *                          over the others.
 * @return true if every piece lowered successfully; false otherwise.
 */
static
bool
d_internal_compile_concatenation(
    struct dj_internal_emitter*    _emitter,
    const struct dj_internal_node* _nodes,
    int                            _index
)
{
    int at = _index;

    // down to the first piece
    while (_nodes[at].kind == D_INTERNAL_NODE_CAT)
    {
        at = _nodes[at].left;
    }

    bool lowered = d_internal_compile_node(_emitter,
                                           _nodes,
                                           at);

    // and back up, a piece at each node
    while ( (lowered) &&
            (at != _index) )
    {
        at      = _nodes[at].above;
        lowered = d_internal_compile_node(_emitter,
                                          _nodes,
                                          _nodes[at].right);
    }

    return lowered;
}

/**
 * @brief Lowers an alternation: for each branch but the last a split, to that
 *        branch or on to the next, and a jump past the rest from its end.
 *
 * @note The tree leans to the left, so the splits come first, the last
 *       branch's the outermost: the one at `first + depth` chooses between
 *       what is left of the node that many down from the top and its right.
 *
 * @param[in,out] _emitter  the emitter to extend.
 * @param[in]     _nodes    the parse-tree pool.
 * @param[in]     _index    the index of the last branch's node, which stands
 *                          over the others.
 * @return true if every branch lowered successfully; false otherwise.
 */
static
bool
d_internal_compile_alternation(
    struct dj_internal_emitter*    _emitter,
    const struct dj_internal_node* _nodes,
    int                            _index
)
{
    int at    = _index;
    int split = -1;

    // down to the first branch, a split at each node
    while (_nodes[at].kind == D_INTERNAL_NODE_ALT)
    {
        split = d_internal_emit(_emitter,
                                D_INTERNAL_OP_SPLIT);

        // propagate a buffer-growth failure
        if (split < 0)
        {
            return false;
        }

        _emitter->program[split].x = split + 1;
        at                         = _nodes[at].left;
    }

    // abandon compilation when the first branch fails to lower
    if (!d_internal_compile_node(_emitter,
                                 _nodes,
                                 at))
    {
        return false;
    }

    // and back up, a branch at each node, its split the one before the last
    for (; at != _index; --split)
    {
        const int jump = d_internal_emit(_emitter,
                                         D_INTERNAL_OP_JMP);

        // propagate a buffer-growth failure
        if (jump < 0)
        {
            return false;
        }

        at                         = _nodes[at].above;
        _emitter->program[split].y = (int)_emitter->count;

        // abandon compilation when the branch fails to lower
        if (!d_internal_compile_node(_emitter,
                                     _nodes,
                                     _nodes[at].right))
        {
            return false;
        }

        _emitter->program[jump].x = (int)_emitter->count;
    }

    return true;
}

/*
d_internal_compile_node
  A dispatch on the node's kind; the default is D_INTERNAL_NODE_REP, the one
kind not named, which d_internal_compile_repeat lowers. A new kind of node needs
its case here, or it is taken for a repetition.
*/
static
bool
d_internal_compile_node(
    struct dj_internal_emitter*    _emitter,
    const struct dj_internal_node* _nodes,
    int                            _index
)
{
    const struct dj_internal_node* node = &_nodes[_index];

    switch (node->kind)
    {
        case D_INTERNAL_NODE_EMPTY:
            return true;

        case D_INTERNAL_NODE_CHAR:
        case D_INTERNAL_NODE_CLASS:
        case D_INTERNAL_NODE_ANY:
        case D_INTERNAL_NODE_BOL:
        case D_INTERNAL_NODE_EOL:
            return d_internal_compile_leaf(_emitter,
                                           node);

        case D_INTERNAL_NODE_CAT:
            return d_internal_compile_concatenation(_emitter,
                                                    _nodes,
                                                    _index);

        case D_INTERNAL_NODE_GROUP:
            return d_internal_compile_group(_emitter,
                                            _nodes,
                                            node);

        case D_INTERNAL_NODE_ALT:
            return d_internal_compile_alternation(_emitter,
                                                  _nodes,
                                                  _index);

        default:
            return d_internal_compile_repeat(_emitter,
                                             _nodes,
                                             _index);
    }
}


//==============================================================================
// 5.  SIMULATION
//==============================================================================
// A thread is a program counter paired with the offset at which it began.
// Threads are deduplicated per instruction per input position; because carried
// threads are added before the freshly seeded one, the surviving duplicate is
// always the leftmost, which is exactly the POSIX tie-break.

/**
 * @brief Adds a thread and its epsilon closure to a list.
 *
 * @note The closure is walked with an explicit stack rather than by recursion,
 *       since a pathological pattern could otherwise exhaust the call stack.
 *
 * @param[in,out] _regex       the pattern being run; supplies the stack and
 *                             seen buffers.
 * @param[in,out] _list        the list to extend.
 * @param[in]     _pc          the program counter at which to enter.
 * @param[in]     _start       the offset at which the thread began matching.
 * @param[in]     _position    the current offset in the subject.
 * @param[in]     _length      the length of the subject.
 * @param[in]     _generation  the stamp identifying this list at this position.
 */
static
void
d_internal_add_thread(
    struct dj_regex*         _regex,
    struct dj_internal_list* _list,
    int                      _pc,
    size_t                   _start,
    size_t                   _position,
    size_t                   _length,
    unsigned                 _generation
)
{
    size_t top = 0;

    _regex->stack[top++] = _pc;

    // walk the closure until no pending entry remains
    while (top > 0)
    {
        const int address = _regex->stack[--top];

        // a program counter already reached here needs no second thread
        if (_regex->seen[address] == _generation)
        {
            continue;
        }

        _regex->seen[address] = _generation;

        const struct dj_internal_inst* inst = &_regex->program[address];

        switch (inst->op)
        {
            case D_INTERNAL_OP_JMP:
            {
                _regex->stack[top++] = inst->x;
                break;
            }

            case D_INTERNAL_OP_SAVE:
            case D_INTERNAL_OP_LOOP:
            case D_INTERNAL_OP_MARK:
            {
                // group and loop bookkeeping belongs to the capture pass
                _regex->stack[top++] = address + 1;
                break;
            }

            case D_INTERNAL_OP_PROGRESS:
            {
                // the simulation has no per-thread offset to test, so both
                // successors are admitted.  That is sound: an empty iteration
                // changes no language, and a thread reaches a program counter
                // at most once per input position, so it still cannot spin.
                _regex->stack[top++] = inst->x;
                _regex->stack[top++] = address + 1;
                break;
            }

            case D_INTERNAL_OP_SPLIT:
            {
                _regex->stack[top++] = inst->y;
                _regex->stack[top++] = inst->x;
                break;
            }

            case D_INTERNAL_OP_BOL:
            {
                // the anchor holds only at the start of the subject
                if (_position == 0)
                {
                    _regex->stack[top++] = address + 1;
                }

                break;
            }

            case D_INTERNAL_OP_EOL:
            {
                // the anchor holds only at the end of the subject
                if (_position == _length)
                {
                    _regex->stack[top++] = address + 1;
                }

                break;
            }

            default:
            {
                _list->pc[_list->count]     = address;
                _list->starts[_list->count] = _start;
                _list->count++;
                break;
            }
        }
    }

    return;
}

/**
 * @brief Records every thread of a list that has reached the accepting
 *        instruction, keeping the leftmost start, and the longest extent within
 *        it.
 *
 * @param[in]     _regex       the compiled pattern.
 * @param[in]     _list        the threads at this position.
 * @param[in]     _position    the input position the threads have reached.
 * @param[in,out] _found       whether a match is held; set when one is
 *                             recorded.
 * @param[in,out] _best_start  the held match's start; updated.
 * @param[in,out] _best_end    the held match's end; updated.
 */
static
void
d_internal_run_accept(
    const struct dj_regex*         _regex,
    const struct dj_internal_list* _list,
    size_t                         _position,
    bool*                          _found,
    size_t*                        _best_start,
    size_t*                        _best_end
)
{
    for (size_t index = 0; index < _list->count; ++index)
    {
        const struct dj_internal_inst* inst =
            &_regex->program[_list->pc[index]];

        // only the accepting instruction reports a match
        if (inst->op != D_INTERNAL_OP_MATCH)
        {
            continue;
        }

        const size_t start = _list->starts[index];

        // keep the leftmost start, and the longest extent within it
        if ( (!*_found)              ||
             (start < *_best_start)  ||
             ( (start == *_best_start) &&
               (_position > *_best_end) ) )
        {
            *_found      = true;
            *_best_start = start;
            *_best_end   = _position;
        }
    }

    return;
}

/**
 * @brief Steps every thread of a list that consumes the byte at a position into
 *        the next list, which it empties first.
 *
 * @param[in,out] _regex     the compiled pattern.
 * @param[in]     _current   the threads at this position.
 * @param[in,out] _next      receives the threads at the next.
 * @param[in]     _byte      the byte at this position.
 * @param[in]     _position  the position.
 * @param[in]     _length    the length of the subject.
 */
static
void
d_internal_run_step(
    struct dj_regex*               _regex,
    const struct dj_internal_list* _current,
    struct dj_internal_list*       _next,
    unsigned char                  _byte,
    size_t                         _position,
    size_t                         _length
)
{
    _regex->generation++;
    _next->count = 0;

    for (size_t index = 0; index < _current->count; ++index)
    {
        const int                      address = _current->pc[index];
        const struct dj_internal_inst* inst    = &_regex->program[address];
        bool                           consume = false;

        // decide whether this instruction accepts the byte
        if (inst->op == D_INTERNAL_OP_CHAR)
        {
            consume = (inst->value == (int)_byte);
        }
        else if (inst->op == D_INTERNAL_OP_ANY)
        {
            consume = true;
        }
        else if (inst->op == D_INTERNAL_OP_CLASS)
        {
            const unsigned char* bitmap =
                &_regex->classes[(size_t)inst->value * 32u];

            consume = d_internal_class_test(bitmap,
                                            _byte);
        }

        // carry the thread forward when the byte is accepted
        if (consume)
        {
            d_internal_add_thread(_regex,
                                  _next,
                                  address + 1,
                                  _current->starts[index],
                                  _position + 1,
                                  _length,
                                  _regex->generation);
        }
    }

    return;
}

/**
 * @brief Executes the program over a subject and reports the best match.
 *
 * @param[in,out] _regex       the compiled pattern.
 * @param[in]     _text        the subject bytes.
 * @param[in]     _length      the length of the subject.
 * @param[in]     _from        the offset at which to begin.
 * @param[in]     _anchored    when true, only a match beginning at `_from` is
 *                             accepted.
 * @param[out]    _out_start   receives the offset of the match.
 * @param[out]    _out_length  receives the length of the match.
 * @return true if a match was found; false otherwise.
 */
static
bool
d_internal_run(
    struct dj_regex* _regex,
    const char*      _text,
    size_t           _length,
    size_t           _from,
    bool             _anchored,
    size_t*          _out_start,
    size_t*          _out_length
)
{
    struct dj_internal_list* current = &_regex->list_a;
    struct dj_internal_list* next    = &_regex->list_b;

    current->count = 0;
    next->count    = 0;

    bool   found      = false;
    size_t best_start = 0;
    size_t best_end   = 0;

    _regex->generation++;

    d_internal_add_thread(_regex,
                          current,
                          0,
                          _from,
                          _from,
                          _length,
                          _regex->generation);

    // advance one input position per iteration, including the end position
    for (size_t position = _from; ; ++position)
    {
        // record any thread that has reached the accepting instruction
        d_internal_run_accept(_regex,
                              current,
                              position,
                              &found,
                              &best_start,
                              &best_end);

        // the end position admits no further transition
        if (position == _length)
        {
            break;
        }

        // step every thread that consumes the byte at this position
        d_internal_run_step(_regex,
                            current,
                            next,
                            (unsigned char)_text[position],
                            position,
                            _length);

        struct dj_internal_list* const swap = current;

        current = next;
        next    = swap;

        // seed a later start only while no match has been established
        if ( (!found) &&
             (!_anchored) )
        {
            d_internal_add_thread(_regex,
                                  current,
                                  0,
                                  position + 1,
                                  position + 1,
                                  _length,
                                  _regex->generation);
        }

        // nothing further can improve on an established match, and an
        // anchored run cannot recover once every thread has died
        if ( (current->count == 0) &&
             ( (found) ||
               (_anchored) ) )
        {
            break;
        }
    }

    // report the extent only when a match was established
    if (!found)
    {
        return false;
    }

    *_out_start  = best_start;
    *_out_length = best_end - best_start;

    return true;
}


//==============================================================================
// 6.  CAPTURE PASS
//==============================================================================
// the second execution path for a pattern too large for GNU's walk (section
// 7).  Its input is a window already fixed by the simulation, so it never
// decides where the match is - only how the groups divide it.  Anchoring both
// ends discards most candidate parses before they are built, and the step
// budget bounds what remains.

// 6.1    Backtracking state
//------------------------------------------------------------------------------
// 6.1.1
// dj_internal_undo
//   struct: one entry of the trail that restores a mark on backtracking.  A
//   mark is either a capture slot or a loop back-edge guard; the two share one
//   array so that a single trail unwinds both.
struct dj_internal_undo
{
    size_t index;
    size_t value;
};

// 6.1.2
// dj_internal_choice
//   struct: one deferred alternative, together with the trail mark to unwind
//   to before it is taken.
struct dj_internal_choice
{
    int    pc;
    size_t position;
    size_t undo_mark;
};

// 6.1.3
// dj_internal_capture_state
//   struct: the buffers one capturing pass needs.  `marks` holds the capture
//   slots followed by an entry offset and an iteration count per repetition.
//   All are allocated per call rather than held on the pattern, since
//   capturing is the slow path and the fast path must not carry its cost.
struct dj_internal_capture_state
{
    size_t*                    marks;
    size_t*                    best;
    struct dj_internal_undo*   undo;
    size_t                     undo_count;
    size_t                     undo_capacity;
    struct dj_internal_choice* choice;
    size_t                     choice_count;
    size_t                     choice_capacity;
};

// 6.2    The pass's steps
//------------------------------------------------------------------------------
// dj_internal_step
//   enum: what one instruction of the capture pass did: the parse goes on,
// the branch failed, a parse completed, or the pass ran out of room.
enum dj_internal_step
{
    D_INTERNAL_STEP_ON     = 0,
    D_INTERNAL_STEP_FAIL   = 1,
    D_INTERNAL_STEP_DONE   = 2,
    D_INTERNAL_STEP_BUDGET = 3
};

/**
 * @brief Writes a mark, first recording the value it displaces on the trail, so
 *        a backtrack can restore it.
 *
 * @param[in,out] _state  the per-call backtracking buffers.
 * @param[in]     _index  the mark to write.
 * @param[in]     _value  its new value.
 * @return true if the mark was written; false if the trail is full.
 */
static
bool
d_internal_capture_trail(
    struct dj_internal_capture_state* _state,
    size_t                            _index,
    size_t                            _value
)
{
    // the trail must be able to hold the displaced value
    if (_state->undo_count >= _state->undo_capacity)
    {
        return false;
    }

    _state->undo[_state->undo_count].index = _index;
    _state->undo[_state->undo_count].value = _state->marks[_index];
    _state->undo_count++;

    _state->marks[_index] = _value;

    return true;
}

/**
 * @brief Steps a consuming instruction - a byte, the wildcard or a class - over
 *        the byte at the position, within the window.
 *
 * @param[in] _regex     the compiled pattern.
 * @param[in] _inst      the instruction.
 * @param[in] _text      the subject bytes.
 * @param[in] _end       the offset at which the window ends.
 * @param[in] _pc        the program counter; advanced on success.
 * @param[in] _position  the input position; advanced on success.
 * @return D_INTERNAL_STEP_ON when the byte was consumed, D_INTERNAL_STEP_FAIL
 *         otherwise.
 */
static
enum dj_internal_step
d_internal_capture_consume(
    const struct dj_regex*         _regex,
    const struct dj_internal_inst* _inst,
    const char*                    _text,
    size_t                         _end,
    int*                           _pc,
    size_t*                        _position
)
{
    // nothing is left in the window to consume
    if (*_position >= _end)
    {
        return D_INTERNAL_STEP_FAIL;
    }

    const unsigned char byte = (unsigned char)_text[*_position];
    bool                fail = false;

    // decide whether this instruction accepts the byte
    if (_inst->op == D_INTERNAL_OP_CHAR)
    {
        fail = ((int)byte != _inst->value);
    }
    else if (_inst->op == D_INTERNAL_OP_CLASS)
    {
        const unsigned char* bitmap =
            &_regex->classes[(size_t)_inst->value * 32u];

        fail = (!d_internal_class_test(bitmap,
                                       byte));
    }

    // consume the byte when it was accepted
    if (fail)
    {
        return D_INTERNAL_STEP_FAIL;
    }

    (*_pc)++;
    (*_position)++;

    return D_INTERNAL_STEP_ON;
}

/**
 * @brief Steps a repetition's PROGRESS check: an iteration that consumed takes
 *        the back-edge and counts; an empty iteration is kept only when it is
 *        the only one.
 *
 * @note GNU regex reports group 1 of /(a{0,1})*b/ against "b" as an empty match
 *       at offset zero, but reports (a?)* against "aa" as (1,1) - the trailing
 *       empty iteration is discarded once an earlier one consumed.  Diverting
 *       keeps the writes; failing unwinds them.
 *
 * @param[in]     _state     the per-call backtracking buffers.
 * @param[in]     _inst      the PROGRESS instruction.
 * @param[in]     _pairs     the marks the capture slots take, before the loops'
 *                           own.
 * @param[in,out] _pc        the program counter.
 * @param[in]     _position  the input position.
 * @return D_INTERNAL_STEP_ON, D_INTERNAL_STEP_FAIL, or D_INTERNAL_STEP_BUDGET
 *         when the trail is full.
 */
static
enum dj_internal_step
d_internal_capture_progress(
    struct dj_internal_capture_state* _state,
    const struct dj_internal_inst*    _inst,
    size_t                            _pairs,
    int*                              _pc,
    size_t                            _position
)
{
    const size_t base    = _pairs + ((size_t)_inst->value * 2u);
    const size_t entered = _state->marks[base];
    const size_t taken   = _state->marks[base + 1u];

    // an iteration that consumed takes the back-edge, and counts
    if (_position != entered)
    {
        // the trail must be able to hold the displaced value
        if (!d_internal_capture_trail(_state,
                                      base + 1u,
                                      taken + 1u))
        {
            return D_INTERNAL_STEP_BUDGET;
        }

        (*_pc)++;

        return D_INTERNAL_STEP_ON;
    }

    // an empty iteration is kept only when it is the only one
    if (taken == 0u)
    {
        *_pc = _inst->x;

        return D_INTERNAL_STEP_ON;
    }

    return D_INTERNAL_STEP_FAIL;
}

/**
 * @brief Takes a split's first branch, keeping its second for backtracking.
 *
 * @param[in,out] _state     the per-call backtracking buffers.
 * @param[in]     _inst      the split.
 * @param[in,out] _pc        receives the first branch's program counter.
 * @param[in]     _position  the input position, where the second resumes.
 * @return D_INTERNAL_STEP_ON, or D_INTERNAL_STEP_BUDGET where no room is left
 *         to keep the second branch.
 */
static
enum dj_internal_step
d_internal_capture_split(
    struct dj_internal_capture_state* _state,
    const struct dj_internal_inst*    _inst,
    int*                              _pc,
    size_t                            _position
)
{
    // the deferred branch is kept for backtracking
    if (_state->choice_count >= _state->choice_capacity)
    {
        return D_INTERNAL_STEP_BUDGET;
    }

    _state->choice[_state->choice_count].pc        = _inst->y;
    _state->choice[_state->choice_count].position  = _position;
    _state->choice[_state->choice_count].undo_mark = _state->undo_count;
    _state->choice_count++;
    *_pc = _inst->x;

    return D_INTERNAL_STEP_ON;
}

/**
 * @brief Steps one instruction of the capture pass.
 *
 * @param[in,out] _regex     the compiled pattern.
 * @param[in,out] _state     the per-call backtracking buffers.
 * @param[in]     _pairs     the marks the capture slots take, before the loops'
 *                           own.
 * @param[in]     _text      the subject bytes.
 * @param[in]     _length    the length of the subject.
 * @param[in]     _end       the offset at which the window ends.
 * @param[in,out] _pc        the program counter.
 * @param[in,out] _position  the input position.
 * @return What the instruction did (dj_internal_step).
 *
 * Long as a dispatch on the instruction is: each opcode of the capture pass
 * stepped in a few lines.
 */
static
enum dj_internal_step
d_internal_capture_step(
    struct dj_regex*                  _regex,
    struct dj_internal_capture_state* _state,
    size_t                            _pairs,
    const char*                       _text,
    size_t                            _length,
    size_t                            _end,
    int*                              _pc,
    size_t*                           _position
)
{
    const struct dj_internal_inst* inst = &_regex->program[*_pc];

    switch (inst->op)
    {
        case D_INTERNAL_OP_CHAR:
        case D_INTERNAL_OP_ANY:
        case D_INTERNAL_OP_CLASS:
            return d_internal_capture_consume(_regex,
                                              inst,
                                              _text,
                                              _end,
                                              _pc,
                                              _position);

        // the anchors hold only at the subject's start and end
        case D_INTERNAL_OP_BOL:
        case D_INTERNAL_OP_EOL:
            if (*_position != ((inst->op == D_INTERNAL_OP_BOL) ? 0u : _length))
            {
                return D_INTERNAL_STEP_FAIL;
            }

            (*_pc)++;

            return D_INTERNAL_STEP_ON;

        // a group's edge, and a repetition's bookkeeping: LOOP clears the
        // iteration count, MARK records where this iteration began
        case D_INTERNAL_OP_SAVE:
        case D_INTERNAL_OP_LOOP:
        case D_INTERNAL_OP_MARK:
        {
            const size_t index =
                (inst->op == D_INTERNAL_OP_SAVE)
                    ? (size_t)inst->value
                    : _pairs + ((size_t)inst->value * 2u) +
                      ((inst->op == D_INTERNAL_OP_LOOP) ? 1u : 0u);
            const size_t value = (inst->op == D_INTERNAL_OP_LOOP)
                               ? (size_t)inst->x
                               : *_position;

            // the trail must be able to hold the displaced value
            if (!d_internal_capture_trail(_state,
                                          index,
                                          value))
            {
                return D_INTERNAL_STEP_BUDGET;
            }

            (*_pc)++;

            return D_INTERNAL_STEP_ON;
        }

        case D_INTERNAL_OP_PROGRESS:
            return d_internal_capture_progress(_state,
                                               inst,
                                               _pairs,
                                               _pc,
                                               *_position);

        case D_INTERNAL_OP_JMP:
            *_pc = inst->x;

            return D_INTERNAL_STEP_ON;

        case D_INTERNAL_OP_SPLIT:
            return d_internal_capture_split(_state,
                                            inst,
                                            _pc,
                                            *_position);

        default:
            // the first parse that ends exactly where it must is the answer
            return (*_position == _end) ? D_INTERNAL_STEP_DONE
                                        : D_INTERNAL_STEP_FAIL;
    }
}

/**
 * @brief Takes the most recent deferred branch, restoring every mark written
 *        since it was deferred.
 *
 * @param[in,out] _state     the per-call backtracking buffers.
 * @param[in,out] _pc        receives the branch's program counter.
 * @param[in,out] _position  receives the branch's input position.
 * @return true if a branch was taken; false if nothing remains to try.
 */
static
bool
d_internal_capture_backtrack(
    struct dj_internal_capture_state* _state,
    int*                              _pc,
    size_t*                           _position
)
{
    // the exploration is complete when nothing remains to try
    if (_state->choice_count == 0)
    {
        return false;
    }

    _state->choice_count--;

    const struct dj_internal_choice* entry =
        &_state->choice[_state->choice_count];

    // restore every mark written since the branch was deferred
    while (_state->undo_count > entry->undo_mark)
    {
        _state->undo_count--;
        _state->marks[_state->undo[_state->undo_count].index] =
            _state->undo[_state->undo_count].value;
    }

    *_pc       = entry->pc;
    *_position = entry->position;

    return true;
}

/**
 * @brief Assigns capture groups within a window whose extent is already known,
 *        for a pattern too large for GNU's walk.
 *
 * @note The assignment rule follows GNU's, not strict POSIX's, where the two
 *       differ most.  POSIX says each subexpression matches the longest string
 *       consistent with the whole match, which would give /(a|ab)(b?)/ on "ab"
 *       the groups ("ab", ""); GNU regex reports ("a", "b"), preferring the
 *       earlier alternative.  So the first parse found under greedy,
 *       left-first exploration wins.  GNU's own walk, section 7, also differs
 *       from that rule where GNU's automaton orders a branch otherwise, and in
 *       bounded repetitions; this pass keeps the rule.
 *       CAUTION: An iteration of a repetition that consumes nothing must not
 *       take the back-edge, which is what makes the pattern (a?)* on "aa"
 *       report (1,1).  The compiler brackets each repetition body with MARK and
 *       PROGRESS so the test is per iteration rather than per address; nesting
 *       therefore works, and the fast path treats both as epsilon transitions.
 *
 * @param[in]     _regex   the compiled pattern.
 * @param[in,out] _state   the per-call backtracking buffers.
 * @param[in]     _text    the subject bytes.
 * @param[in]     _length  the length of the subject.
 * @param[in]     _start   the offset at which the match begins.
 * @param[in]     _end     the offset at which the match ends.
 * @return D_REGEX_OK when a parse of the window was completed, and
 *         D_REGEX_ERR_BUDGET when the step budget ran out before any was.
 */
static
enum dj_regex_status
d_internal_capture(
    struct dj_regex*                  _regex,
    struct dj_internal_capture_state* _state,
    const char*                       _text,
    size_t                            _length,
    size_t                            _start,
    size_t                            _end
)
{
    const size_t pairs = (_regex->group_count + 1u) * 2u;
    const size_t total = pairs + (_regex->loop_count * 2u);

    // slots occupy the low marks and each repetition owns two of the rest, so
    // a single trail unwinds captures and loop bookkeeping together
    for (size_t mark = 0; mark < total; ++mark)
    {
        _state->marks[mark] = D_REGEX_NO_MATCH;
    }

    _state->marks[0]     = _start;
    _state->undo_count   = 0;
    _state->choice_count = 0;

    size_t position = _start;
    int    pc       = 0;

    // explore until a parse completes, or the alternatives or budget run out
    for (size_t steps = 0; steps < (size_t)D_REGEX_BACKTRACK_MAX; ++steps)
    {
        const enum dj_internal_step step = d_internal_capture_step(_regex,
                                                                   _state,
                                                                   pairs,
                                                                   _text,
                                                                   _length,
                                                                   _end,
                                                                   &pc,
                                                                   &position);

        // a completed parse is the answer
        if (step == D_INTERNAL_STEP_DONE)
        {
            _state->marks[1] = position;
            memcpy(_state->best,
                   _state->marks,
                   pairs * sizeof(*_state->best));

            return D_REGEX_OK;
        }

        // the trail or the choices are full
        if (step == D_INTERNAL_STEP_BUDGET)
        {
            return D_REGEX_ERR_BUDGET;
        }

        // take the most recent deferred branch when the current one died
        if ( (step == D_INTERNAL_STEP_FAIL) &&
             (!d_internal_capture_backtrack(_state,
                                            &pc,
                                            &position)) )
        {
            break;
        }
    }

    return D_REGEX_ERR_BUDGET;
}


//==============================================================================
// 7.  SUBMATCH WALK
//==============================================================================
//   GNU regex, which gawk is built on, divides a match into groups by walking
// its own automaton once the match is known.  This section builds that
// automaton from the parse tree as GNU's compiler builds it (regcomp.c:
// parse_dup_op, optimize_subexps, lower_subexps, calc_first, calc_next,
// link_nfa_nodes, calc_eclosure), and walks it as GNU's matcher walks it
// (regexec.c: the state log, sift_states_backward, set_regs).  The
// automaton's order decides every choice the walk makes, so it is built to be
// GNU's node for node: a branch is preferred by the lower node index, and
// GNU numbers its nodes in postorder.
//   It was written on 2026-12-22 after regcomp.c and regexec.c as the GNU C
// Library 2.39 has them, Copyright (C) 2002-2024 Free Software Foundation,
// Inc., and is under their licence, the LGPL, version 2.1 or later:
// docs/gnu_regex_license.txt.

// 7.1    The automaton
//------------------------------------------------------------------------------
// 7.1.1
// D_INTERNAL_WALK_BOL
//   constant: the constraint a `^` puts on the nodes its closure reaches, GNU's
// PREV_NEWLINE_CONSTRAINT: a node bearing it is kept only where the subject
// begins.
#define D_INTERNAL_WALK_BOL  0x1u

// 7.1.2
// D_INTERNAL_WALK_EOL
//   constant: the constraint a `$` puts on the nodes its closure reaches, GNU's
// NEXT_NEWLINE_CONSTRAINT: a node bearing it consumes nothing, and halts only
// where the subject ends.
#define D_INTERNAL_WALK_EOL  0x2u

// 7.1.3
// D_INTERNAL_WALK_NODES_MAX
//   constant: the most nodes a walk automaton holds, clones included.  A
// pattern whose automaton would pass it keeps the backtracking pass of section
// 6.
#define D_INTERNAL_WALK_NODES_MAX  8192

// 7.1.4
// D_INTERNAL_WALK_DEPTH_MAX
//   constant: the most closures that are worked out one inside another, as
// those of a?b?c? are, one for each.  A pattern that needs more keeps the
// backtracking pass too, rather than run a thread's stack out.
#define D_INTERNAL_WALK_DEPTH_MAX  2048

// 7.1.5
// D_INTERNAL_WALK_WORK_MAX
//   constant: the most items the closures of one automaton may merge, each
// merge counting one more.  A closure that met itself is worked out again each
// time it is needed, so repetitions of repeated empty pieces, one inside
// another, would take twice as long with each.  A pattern that would pass it
// keeps the backtracking pass too.
#define D_INTERNAL_WALK_WORK_MAX  ((size_t)1u << 26)

// 7.1.6
// D_INTERNAL_WALK_WORD_BITS
//   constant: the nodes one word of a node set holds.
#define D_INTERNAL_WALK_WORD_BITS  (sizeof(size_t) * CHAR_BIT)

// 7.1.7
// dj_internal_walk_kind
//   enum: kind of one node of GNU's tree or automaton.  CHAR, ANY and CLASS
// consume a byte; END halts and consumes nothing; OPEN, CLOSE, ALT, STAR and
// ANCHOR are epsilon nodes, in that order; CAT and GROUP occur in the tree
// alone, GROUP before it is lowered to OPEN, its body and CLOSE.
enum dj_internal_walk_kind
{
    D_INTERNAL_WALK_CHAR = 0,
    D_INTERNAL_WALK_ANY,
    D_INTERNAL_WALK_CLASS,
    D_INTERNAL_WALK_END,
    D_INTERNAL_WALK_OPEN,
    D_INTERNAL_WALK_CLOSE,
    D_INTERNAL_WALK_ALT,
    D_INTERNAL_WALK_STAR,
    D_INTERNAL_WALK_ANCHOR,
    D_INTERNAL_WALK_CAT,
    D_INTERNAL_WALK_GROUP
};

// 7.1.8
// dj_internal_walk_tree
//   struct: one node of GNU's parse tree, as its compiler shapes it.  `value`
// holds the byte, the class index, the group number or the anchor's
// constraint; `first` and `node` are the automaton nodes it enters first and
// is, `node` being -1 for CAT.  `optional` marks a group in an optional copy,
// GNU's opt_subexp; `copied` marks a node a bounded repetition copied, GNU's
// duplicated.  `above` is the node whose left child it is, or -1: a pass goes
// down the left side in a loop, as deep as the pattern is long, and back up by
// it.
struct dj_internal_walk_tree
{
    enum dj_internal_walk_kind kind;
    int                        value;
    int                        left;
    int                        right;
    int                        above;
    int                        first;
    int                        node;
    bool                       optional;
    bool                       copied;
};

// 7.1.9
// dj_internal_walk_node
//   struct: one node of GNU's automaton.  `next` follows a consuming node;
// `edest` holds an epsilon node's one or two destinations in ascending order,
// which is the order the walk prefers them in; `origin` is the node a clone
// copies, or -1.  `constraint` holds the D_INTERNAL_WALK_ bits of the anchors
// whose closure the node is in.
struct dj_internal_walk_node
{
    enum dj_internal_walk_kind kind;
    int                        value;
    unsigned                   constraint;
    int                        next;
    int                        edest[2];
    int                        edests;
    int                        origin;
    bool                       optional;
    bool                       copied;
};

// 7.1.10
// dj_internal_walk
//   struct: a pattern's walk automaton.  `closure_at` and `inverse_at` hold
// node_count + 1 offsets into `closure` and `inverse`: each node's epsilon
// closure, and the nodes whose closure holds it, both ascending.  `reported`
// maps each group to the group whose extent it reports, as GNU's subexp_map
// does for a group that is the whole of another; `plural` says the pattern
// has an alternation or a star, without which GNU walks the unsifted log.
// `words` is a node set's width, and `line_start` the set of the nodes that
// bear D_INTERNAL_WALK_BOL.
struct dj_internal_walk
{
    struct dj_internal_walk_node* nodes;
    size_t                        node_count;
    size_t                        words;
    size_t*                       line_start;
    size_t*                       closure_at;
    int*                          closure;
    size_t*                       inverse_at;
    int*                          inverse;
    int                           init;
    bool                          plural;
    int                           reported[D_REGEX_GROUP_MAX + 1];
};

// 7.1.11
// dj_internal_walk_set
//   struct: one node's epsilon closure while it is built.  `status` is 0 for a
// closure not yet worked out, -1 for one being worked out, and 1 for one that
// is done, the meanings GNU gives a closure's element count of 0 and -1.
struct dj_internal_walk_set
{
    int* items;
    int  count;
    int  status;
};

// 7.1.12
// dj_internal_walk_builder
//   struct: the pools building a walk automaton uses.  `parsed` is the parse
// tree it is built from; `tree` is GNU's; `sets` runs parallel to the
// automaton's nodes.  `depth` counts the closures being worked out, and `work`
// the items they have merged.  `failed` latches a failure, after which every
// step returns at once.
struct dj_internal_walk_builder
{
    const struct dj_internal_node* parsed;
    struct dj_internal_walk_tree*  tree;
    size_t                         tree_count;
    size_t                         tree_capacity;
    struct dj_internal_walk*       walk;
    size_t                         node_capacity;
    struct dj_internal_walk_set*   sets;
    int                            depth;
    size_t                         work;
    bool                           failed;
};

// 7.2    GNU's tree
//------------------------------------------------------------------------------
/**
 * @brief Gives a node of GNU's tree its left child, and the child the node
 *        above it.
 *
 * @param[in,out] _builder  the builder.
 * @param[in]     _index    the node.
 * @param[in]     _left     its left child, or -1.
 */
static
void
d_internal_walk_set_left(
    struct dj_internal_walk_builder* _builder,
    int                              _index,
    int                              _left
)
{
    _builder->tree[_index].left = _left;

    if (_left >= 0)
    {
        _builder->tree[_left].above = _index;
    }

    return;
}

/**
 * @brief Adds one node to GNU's tree.
 *
 * @param[in,out] _builder  the builder; `failed` is set when the pool cannot
 *                          grow.
 * @param[in]     _kind     the node's kind.
 * @param[in]     _left     its left child, or -1.
 * @param[in]     _right    its right child, or -1.
 * @return the new node's index, or -1 on failure.
 */
static
int
d_internal_walk_tree_new(
    struct dj_internal_walk_builder* _builder,
    enum dj_internal_walk_kind       _kind,
    int                              _left,
    int                              _right
)
{
    // a latched failure stops every later step
    if (_builder->failed)
    {
        return -1;
    }

    // the pool doubles when it is full, past the automaton's own bound never
    if (_builder->tree_count == _builder->tree_capacity)
    {
        const size_t capacity = (_builder->tree_capacity == 0)
                              ? 64u
                              : (_builder->tree_capacity * 2u);

        // a tree past the bound would give an automaton past it too
        if (capacity > ((size_t)D_INTERNAL_WALK_NODES_MAX * 4u))
        {
            _builder->failed = true;

            return -1;
        }

        struct dj_internal_walk_tree* grown =
            realloc(_builder->tree,
                    capacity * sizeof(*grown));

        // the pool keeps its old block when growing fails
        if (!grown)
        {
            _builder->failed = true;

            return -1;
        }

        _builder->tree          = grown;
        _builder->tree_capacity = capacity;
    }

    const int index = (int)_builder->tree_count++;

    _builder->tree[index].kind     = _kind;
    _builder->tree[index].value    = 0;
    _builder->tree[index].right    = _right;
    _builder->tree[index].above    = -1;
    _builder->tree[index].first    = -1;
    _builder->tree[index].node     = -1;
    _builder->tree[index].optional = false;
    _builder->tree[index].copied   = false;
    d_internal_walk_set_left(_builder,
                             index,
                             _left);

    return index;
}

/**
 * @brief The end of a subtree's left side: the first of its nodes in postorder,
 *        but for what stands to that one's right.
 *
 * @param[in] _builder  the builder.
 * @param[in] _index    the subtree's root.
 * @return the node with no left child, which may be the root.
 */
static
int
d_internal_walk_leftmost(
    const struct dj_internal_walk_builder* _builder,
    int                                    _index
)
{
    int at = _index;

    while (_builder->tree[at].left >= 0)
    {
        at = _builder->tree[at].left;
    }

    return at;
}

/**
 * @brief Copies a subtree, as GNU's duplicate_tree does: every node of the
 *        copy keeps its kind and value, and is marked copied.
 *
 * @note GNU makes each node of the copy anew, which clears its optional mark:
 *       of x{1,3}'s copies only the first optional one, the one marked, keeps
 *       it, so (a?){1,3} against "aa" reports the last copy's empty match,
 *       (2,0).
 *
 * @param[in,out] _builder  the builder.
 * @param[in]     _index    the subtree's root.
 * @return the copy's root, or -1 on failure.
 */
static
int
d_internal_walk_copy(
    struct dj_internal_walk_builder* _builder,
    int                              _index
)
{
    int at   = d_internal_walk_leftmost(_builder,
                                        _index);
    int copy = -1;

    // up the left side: each copy takes the one below it for its left child
    while (!_builder->failed)
    {
        const int right = (_builder->tree[at].right < 0)
                        ? -1
                        : d_internal_walk_copy(_builder,
                                               _builder->tree[at].right);

        copy = d_internal_walk_tree_new(_builder,
                                        _builder->tree[at].kind,
                                        copy,
                                        right);

        // a failure below or here has latched already
        if (copy < 0)
        {
            break;
        }

        _builder->tree[copy].value  = _builder->tree[at].value;
        _builder->tree[copy].copied = true;

        if (at == _index)
        {
            return copy;
        }

        at = _builder->tree[at].above;
    }

    return -1;
}

/**
 * @brief Marks every group numbered `_group` in a subtree optional, as GNU's
 *        mark_opt_subexp does for the copy a repetition may skip.
 *
 * @param[in,out] _builder  the builder.
 * @param[in]     _index    the subtree's root, or -1.
 * @param[in]     _group    the group's number.
 */
static
void
d_internal_walk_mark(
    struct dj_internal_walk_builder* _builder,
    int                              _index,
    int                              _group
)
{
    // down the left side, and into each node's right
    for (int at = _index; at >= 0; at = _builder->tree[at].left)
    {
        // only the group itself, wherever it is copied, is marked
        if ( (_builder->tree[at].kind == D_INTERNAL_WALK_GROUP) &&
             (_builder->tree[at].value == _group) )
        {
            _builder->tree[at].optional = true;
        }

        d_internal_walk_mark(_builder,
                             _builder->tree[at].right,
                             _group);
    }

    return;
}

/**
 * @brief Writes a repetition out as GNU's parse_dup_op does.
 *
 * @note x{n,m} becomes n copies of x, then an optional part: x* for an
 *       unbounded maximum, else ((x?)x)?, one copy deeper for each copy past
 *       n + 1.  The first copy is x itself; every other is marked copied, and
 *       the first optional copy's group, when x is one, optional.  So is that
 *       of the last copy every match takes, when there is an optional part
 *       and n is 2 or more, as GNU's marking climbs from the copy it is given
 *       to the one beside it: ((b|)|[ab]){2,3} against "ba" reports (0,1) for
 *       group 2.  x{0} is nothing at all.
 *
 * @param[in,out] _builder  the builder.
 * @param[in]     _element  the repeated subtree, or -1 for nothing.
 * @param[in]     _minimum  the least count.
 * @param[in]     _maximum  the greatest count, negative for none.
 * @return the repetition's root; -1 for nothing, or on failure.
 */
static
int
d_internal_walk_repeat(
    struct dj_internal_walk_builder* _builder,
    int                              _element,
    int                              _minimum,
    int                              _maximum
)
{
    // a repetition of nothing, or none of something, is nothing
    if ( (_element < 0) ||
         ( (_minimum == 0) &&
           (_maximum == 0) ) )
    {
        return -1;
    }

    int element  = _element;
    int mandated = -1;

    // the copies every match takes come first, the element itself the first
    if (_minimum > 0)
    {
        mandated = element;

        for (int copy = 2; copy <= _minimum; ++copy)
        {
            element  = d_internal_walk_copy(_builder,
                                            element);
            mandated = d_internal_walk_tree_new(_builder,
                                                D_INTERNAL_WALK_CAT,
                                                mandated,
                                                element);
        }

        // an exact count has no optional part
        if (_minimum == _maximum)
        {
            return mandated;
        }

        const int last = element;

        element = d_internal_walk_copy(_builder,
                                       element);

        // the last of two or more mandated copies is marked beside the first
        // optional one
        if ( (_minimum >= 2)  &&
             (element >= 0)   &&
             (_builder->tree[last].kind == D_INTERNAL_WALK_GROUP) )
        {
            d_internal_walk_mark(_builder,
                                 last,
                                 _builder->tree[last].value);
        }
    }

    // the first optional copy's group may be skipped
    if ( (element >= 0) &&
         (_builder->tree[element].kind == D_INTERNAL_WALK_GROUP) )
    {
        d_internal_walk_mark(_builder,
                             element,
                             _builder->tree[element].value);
    }

    int optional = d_internal_walk_tree_new(_builder,
                                            (_maximum < 0)
                                                ? D_INTERNAL_WALK_STAR
                                                : D_INTERNAL_WALK_ALT,
                                            element,
                                            -1);

    // each further optional copy nests the ones before it
    for (int copy = _minimum + 2; copy <= _maximum; ++copy)
    {
        element  = d_internal_walk_copy(_builder,
                                        element);
        optional = d_internal_walk_tree_new(_builder,
                                            D_INTERNAL_WALK_CAT,
                                            optional,
                                            element);
        optional = d_internal_walk_tree_new(_builder,
                                            D_INTERNAL_WALK_ALT,
                                            optional,
                                            -1);
    }

    // the mandated copies precede the optional part
    if (mandated >= 0)
    {
        return d_internal_walk_tree_new(_builder,
                                        D_INTERNAL_WALK_CAT,
                                        mandated,
                                        optional);
    }

    return optional;
}

/**
 * @brief Gives a parse-tree leaf its node in GNU's tree.
 *
 * @param[in,out] _builder  the builder.
 * @param[in]     _parsed   the leaf.
 * @return the new node, or -1 on failure.
 */
static
int
d_internal_walk_leaf(
    struct dj_internal_walk_builder* _builder,
    const struct dj_internal_node*   _parsed
)
{
    enum dj_internal_walk_kind kind  = D_INTERNAL_WALK_CHAR;
    int                        value = _parsed->value;

    // each leaf kind has its own node kind; an anchor its constraint
    if (_parsed->kind == D_INTERNAL_NODE_ANY)
    {
        kind = D_INTERNAL_WALK_ANY;
    }
    else if (_parsed->kind == D_INTERNAL_NODE_CLASS)
    {
        kind = D_INTERNAL_WALK_CLASS;
    }
    else if (_parsed->kind == D_INTERNAL_NODE_BOL)
    {
        kind  = D_INTERNAL_WALK_ANCHOR;
        value = (int)D_INTERNAL_WALK_BOL;
    }
    else if (_parsed->kind == D_INTERNAL_NODE_EOL)
    {
        kind  = D_INTERNAL_WALK_ANCHOR;
        value = (int)D_INTERNAL_WALK_EOL;
    }

    const int node = d_internal_walk_tree_new(_builder,
                                              kind,
                                              -1,
                                              -1);

    // the pool's failure has latched
    if (node >= 0)
    {
        _builder->tree[node].value = value;
    }

    return node;
}

/**
 * @brief Converts a parse subtree to GNU's tree, as GNU's parser would have
 *        built it from the same pattern.
 *
 * @note GNU has no empty node: an empty branch, or x{0}, is nothing, which a
 *       concatenation drops and an alternation keeps as a missing child.
 *
 * @param[in,out] _builder  the builder.
 * @param[in]     _index    the parse subtree's root.
 * @return GNU's subtree; -1 for nothing, or on failure.
 */
static
int
d_internal_walk_convert(
    struct dj_internal_walk_builder* _builder,
    int                              _index
);

/**
 * @brief Converts a parse node that joins nothing: a leaf, a group, or a
 *        repetition.
 *
 * @param[in,out] _builder  the builder.
 * @param[in]     _parsed   the node, neither CAT nor ALT.
 * @return GNU's subtree; -1 for nothing, or on failure.
 */
static
int
d_internal_walk_convert_one(
    struct dj_internal_walk_builder* _builder,
    const struct dj_internal_node*   _parsed
)
{
    // each kind of parse node becomes GNU's shape for it
    switch (_parsed->kind)
    {
        case D_INTERNAL_NODE_EMPTY:
            return -1;

        case D_INTERNAL_NODE_GROUP:
        {
            const int body  = d_internal_walk_convert(_builder,
                                                      _parsed->left);
            const int group = d_internal_walk_tree_new(_builder,
                                                       D_INTERNAL_WALK_GROUP,
                                                       body,
                                                       -1);

            // the pool's failure has latched
            if (group >= 0)
            {
                _builder->tree[group].value = _parsed->value;
            }

            return group;
        }

        case D_INTERNAL_NODE_REP:
            return d_internal_walk_repeat(
                _builder,
                d_internal_walk_convert(_builder,
                                        _parsed->left),
                _parsed->min,
                _parsed->max);

        default:
            return d_internal_walk_leaf(_builder,
                                        _parsed);
    }
}

/*
d_internal_walk_convert
  Down the left side to the first piece or branch, and back up, so that GNU's
nodes are made in the order a pass that called itself would make them.
*/
static
int
d_internal_walk_convert(
    struct dj_internal_walk_builder* _builder,
    int                              _index
)
{
    const struct dj_internal_node* const parsed = _builder->parsed;
    int                                  at     = _index;

    while ( (parsed[at].kind == D_INTERNAL_NODE_CAT) ||
            (parsed[at].kind == D_INTERNAL_NODE_ALT) )
    {
        at = parsed[at].left;
    }

    int tree = d_internal_walk_convert_one(_builder,
                                           &parsed[at]);

    // each node up joins what there is so far to its right
    while (at != _index)
    {
        at = parsed[at].above;

        const int right = d_internal_walk_convert(_builder,
                                                  parsed[at].right);

        // nothing on either side of a concatenation leaves the other alone
        if (parsed[at].kind == D_INTERNAL_NODE_ALT)
        {
            tree = d_internal_walk_tree_new(_builder,
                                            D_INTERNAL_WALK_ALT,
                                            tree,
                                            right);
        }
        else if ( (tree >= 0) &&
                  (right >= 0) )
        {
            tree = d_internal_walk_tree_new(_builder,
                                            D_INTERNAL_WALK_CAT,
                                            tree,
                                            right);
        }
        else
        {
            tree = (tree < 0) ? right : tree;
        }
    }

    return tree;
}

/**
 * @brief Folds a group whose body is another group into it, top down, as GNU's
 *        optimize_subexps does: the inner group reports the outer one's
 *        extent, and only the outer one is kept.
 *
 * @note GNU visits each node once, so of (((x))) it folds the second group into
 *       the first and keeps the third.
 *
 * @param[in,out] _builder  the builder.
 * @param[in]     _index    the subtree's root, or -1.
 */
static
void
d_internal_walk_fold(
    struct dj_internal_walk_builder* _builder,
    int                              _index
)
{
    // down the left side, and into each node's right
    for (int at = _index; at >= 0; at = _builder->tree[at].left)
    {
        const int left = _builder->tree[at].left;

        // a group that is the whole body of a group reports the outer one
        if ( (_builder->tree[at].kind == D_INTERNAL_WALK_GROUP)  &&
             (left >= 0)                                         &&
             (_builder->tree[left].kind == D_INTERNAL_WALK_GROUP) )
        {
            const int inner = _builder->tree[left].value;

            _builder->walk->reported[inner] =
                _builder->walk->reported[_builder->tree[at].value];
            d_internal_walk_set_left(_builder,
                                     at,
                                     _builder->tree[left].left);
        }

        d_internal_walk_fold(_builder,
                             _builder->tree[at].right);
    }

    return;
}

/**
 * @brief Lowers one group to its opening node, its body and its closing node,
 *        as GNU's lower_subexp does.
 *
 * @note The two new nodes keep the group's optional mark but are never marked
 *       copied, as GNU's are made new rather than copied.
 *
 * @param[in,out] _builder  the builder.
 * @param[in]     _group    the group.
 * @return the lowered subtree, or -1 on failure.
 */
static
int
d_internal_walk_lower_group(
    struct dj_internal_walk_builder* _builder,
    int                              _group
)
{
    const int  body     = _builder->tree[_group].left;
    const int  number   = _builder->tree[_group].value;
    const bool optional = _builder->tree[_group].optional;
    const int  open     = d_internal_walk_tree_new(_builder,
                                                   D_INTERNAL_WALK_OPEN,
                                                   -1,
                                                   -1);
    const int  close    = d_internal_walk_tree_new(_builder,
                                                   D_INTERNAL_WALK_CLOSE,
                                                   -1,
                                                   -1);

    // the pool's failure has latched
    if ( (open < 0) ||
         (close < 0) )
    {
        return -1;
    }

    _builder->tree[open].value     = number;
    _builder->tree[open].optional  = optional;
    _builder->tree[close].value    = number;
    _builder->tree[close].optional = optional;

    const int tail = (body < 0)
                   ? close
                   : d_internal_walk_tree_new(_builder,
                                              D_INTERNAL_WALK_CAT,
                                              body,
                                              close);

    return d_internal_walk_tree_new(_builder,
                                    D_INTERNAL_WALK_CAT,
                                    open,
                                    tail);
}

/**
 * @brief Replaces each child of a node that is a group by its lowered form.
 *
 * @param[in,out] _builder  the builder.
 * @param[in]     _index    the node, whose children's own children are lowered.
 */
static
void
d_internal_walk_lower_children(
    struct dj_internal_walk_builder* _builder,
    int                              _index
)
{
    const int left  = _builder->tree[_index].left;
    const int right = _builder->tree[_index].right;

    if ( (left >= 0) &&
         (_builder->tree[left].kind == D_INTERNAL_WALK_GROUP) )
    {
        const int lowered = d_internal_walk_lower_group(_builder,
                                                        left);

        d_internal_walk_set_left(_builder,
                                 _index,
                                 lowered);
    }

    // the same for the right child
    if ( (right >= 0) &&
         (_builder->tree[right].kind == D_INTERNAL_WALK_GROUP) )
    {
        const int lowered = d_internal_walk_lower_group(_builder,
                                                        right);

        _builder->tree[_index].right = lowered;
    }

    return;
}

/**
 * @brief Lowers every group below a node, bottom up, as GNU's lower_subexps
 *        does.
 *
 * @param[in,out] _builder  the builder.
 * @param[in]     _index    the subtree's root, or -1; never a group itself.
 */
static
void
d_internal_walk_lower(
    struct dj_internal_walk_builder* _builder,
    int                              _index
)
{
    // an absent child lowers nothing
    if (_index < 0)
    {
        return;
    }

    int at = d_internal_walk_leftmost(_builder,
                                      _index);

    // up the left side; the node above is asked for before a child changes
    while (!_builder->failed)
    {
        const int above = _builder->tree[at].above;

        d_internal_walk_lower(_builder,
                              _builder->tree[at].right);
        d_internal_walk_lower_children(_builder,
                                       at);

        if (at == _index)
        {
            break;
        }

        at = above;
    }

    return;
}

// 7.3    GNU's automaton
//------------------------------------------------------------------------------
/**
 * @brief Adds one node to the automaton, with an empty closure beside it.
 *
 * @param[in,out] _builder  the builder; `failed` is set past the bound or when
 *                          a pool cannot grow.
 * @param[in]     _kind     the node's kind.
 * @param[in]     _value    its byte, class, group or constraint.
 * @return the new node's index, or -1 on failure.
 */
static
int
d_internal_walk_node_new(
    struct dj_internal_walk_builder* _builder,
    enum dj_internal_walk_kind       _kind,
    int                              _value
)
{
    struct dj_internal_walk* walk = _builder->walk;

    // a latched failure stops every later step; the bound stops growth
    if ( (_builder->failed) ||
         (walk->node_count >= (size_t)D_INTERNAL_WALK_NODES_MAX) )
    {
        _builder->failed = true;

        return -1;
    }

    // both pools double together when full
    if (walk->node_count == _builder->node_capacity)
    {
        const size_t capacity = (_builder->node_capacity == 0)
                              ? 64u
                              : (_builder->node_capacity * 2u);
        struct dj_internal_walk_node* nodes =
            realloc(walk->nodes,
                    capacity * sizeof(*nodes));

        // the node pool keeps its old block when growing fails
        if (nodes)
        {
            walk->nodes = nodes;
        }

        struct dj_internal_walk_set* sets =
            realloc(_builder->sets,
                    capacity * sizeof(*sets));

        // the set pool likewise
        if (sets)
        {
            _builder->sets = sets;
        }

        // either failure stops the build
        if ( (!nodes) ||
             (!sets) )
        {
            _builder->failed = true;

            return -1;
        }

        _builder->node_capacity = capacity;
    }

    const int index = (int)walk->node_count++;

    walk->nodes[index].kind       = _kind;
    walk->nodes[index].value      = _value;
    walk->nodes[index].constraint = 0;
    walk->nodes[index].next       = -1;
    walk->nodes[index].edest[0]   = -1;
    walk->nodes[index].edest[1]   = -1;
    walk->nodes[index].edests     = 0;
    walk->nodes[index].origin     = -1;
    walk->nodes[index].optional   = false;
    walk->nodes[index].copied     = false;
    _builder->sets[index].items   = NULL;
    _builder->sets[index].count   = 0;
    _builder->sets[index].status  = 0;

    return index;
}

/**
 * @brief Gives a node of the tree its automaton node, but for CAT, which is
 *        entered where its left side is.
 *
 * @param[in,out] _builder  the builder.
 * @param[in]     _index    the node, its children numbered.
 */
static
void
d_internal_walk_number_one(
    struct dj_internal_walk_builder* _builder,
    int                              _index
)
{
    struct dj_internal_walk_tree* const node = &_builder->tree[_index];

    // a concatenation is entered where its left side is
    if (node->kind == D_INTERNAL_WALK_CAT)
    {
        node->first = _builder->tree[node->left].first;

        return;
    }

    node->node  = d_internal_walk_node_new(_builder,
                                           node->kind,
                                           node->value);
    node->first = node->node;

    // the pool's failure has latched
    if (node->node < 0)
    {
        return;
    }

    struct dj_internal_walk_node* const made =
        &_builder->walk->nodes[node->node];

    made->optional   = node->optional;
    made->copied     = node->copied;
    made->constraint = (node->kind == D_INTERNAL_WALK_ANCHOR)
                     ? (unsigned)node->value
                     : 0u;

    return;
}

/**
 * @brief Numbers the tree's nodes in postorder, giving each but CAT its
 *        automaton node, as GNU's calc_first does.
 *
 * @param[in,out] _builder  the builder.
 * @param[in]     _index    the subtree's root, or -1.
 */
static
void
d_internal_walk_number(
    struct dj_internal_walk_builder* _builder,
    int                              _index
)
{
    // an absent child numbers nothing
    if (_index < 0)
    {
        return;
    }

    int at = d_internal_walk_leftmost(_builder,
                                      _index);

    // up the left side, each node after what stands to its right
    while (!_builder->failed)
    {
        d_internal_walk_number(_builder,
                               _builder->tree[at].right);
        d_internal_walk_number_one(_builder,
                                   at);

        if (at == _index)
        {
            break;
        }

        at = _builder->tree[at].above;
    }

    return;
}

/**
 * @brief Puts a destination into an epsilon node's ascending set, as GNU's
 *        re_node_set_insert does; a destination it holds already is kept once.
 *
 * @param[in,out] _node  the epsilon node.
 * @param[in]     _dest  the destination.
 * @return true, or false when the node holds two destinations already.
 */
static
bool
d_internal_walk_insert(
    struct dj_internal_walk_node* _node,
    int                           _dest
)
{
    // a destination held already needs no second place
    for (int held = 0; held < _node->edests; ++held)
    {
        if (_node->edest[held] == _dest)
        {
            return true;
        }
    }

    // no node of GNU's has more than two
    if (_node->edests >= 2)
    {
        return false;
    }

    _node->edest[_node->edests++] = _dest;

    // the set stays ascending
    if ( (_node->edests == 2) &&
         (_node->edest[0] > _node->edest[1]) )
    {
        const int lower = _node->edest[1];

        _node->edest[1] = _node->edest[0];
        _node->edest[0] = lower;
    }

    return true;
}

/**
 * @brief Links one automaton node, as GNU's link_nfa_nodes does.
 *
 * @param[in,out] _builder      the builder.
 * @param[in]     _node         its node in the tree, not CAT.
 * @param[in]     _left_first   where its left child is entered; what follows
 *                              the node where it has none.
 * @param[in]     _right_first  the same of its right child.
 * @param[in]     _next         the automaton node after it; -1 for none.
 */
static
void
d_internal_walk_link_one(
    struct dj_internal_walk_builder*    _builder,
    const struct dj_internal_walk_tree* _node,
    int                                 _left_first,
    int                                 _right_first,
    int                                 _next
)
{
    struct dj_internal_walk_node* const made =
        &_builder->walk->nodes[_node->node];

    // a star's body returns to the star, which leaves for what follows
    if ( (_node->kind == D_INTERNAL_WALK_STAR) ||
         (_node->kind == D_INTERNAL_WALK_ALT) )
    {
        _builder->walk->plural = true;
        (void)d_internal_walk_insert(made,
                                     _left_first);
        (void)d_internal_walk_insert(made,
                                     (_node->kind == D_INTERNAL_WALK_STAR)
                                         ? _next
                                         : _right_first);
    }
    // the other epsilon nodes go on to what follows them
    else if (_node->kind >= D_INTERNAL_WALK_OPEN)
    {
        (void)d_internal_walk_insert(made,
                                     _next);
    }
    // a consuming node goes on to it after its byte; the end goes nowhere
    else if (_node->kind != D_INTERNAL_WALK_END)
    {
        made->next = _next;
    }

    return;
}

/**
 * @brief Links the tree's nodes top down, as GNU's calc_next and
 *        link_nfa_nodes do: each node learns what follows it, and each
 *        automaton node gets its destinations.
 *
 * @param[in,out] _builder  the builder, every node numbered.
 * @param[in]     _index    the subtree's root, or -1.
 * @param[in]     _next     the automaton node after the subtree; -1 for none.
 */
static
void
d_internal_walk_link(
    struct dj_internal_walk_builder* _builder,
    int                              _index,
    int                              _next
)
{
    int at   = _index;
    int next = _next;

    // down the left side, and into each node's right
    while ( (at >= 0) &&
            (!_builder->failed) )
    {
        const struct dj_internal_walk_tree* const node        =
            &_builder->tree[at];
        const int                                 left_first  =
            (node->left < 0) ? next : _builder->tree[node->left].first;
        const int                                 right_first =
            (node->right < 0) ? next : _builder->tree[node->right].first;

        d_internal_walk_link(_builder,
                             node->right,
                             next);

        // children learn what follows them: of a concatenation its right
        // side, of a star the star itself
        if (node->kind == D_INTERNAL_WALK_CAT)
        {
            next = right_first;
        }
        else
        {
            d_internal_walk_link_one(_builder,
                                     node,
                                     left_first,
                                     right_first,
                                     next);
            next = (node->kind == D_INTERNAL_WALK_STAR) ? node->node : next;
        }

        at = node->left;
    }

    return;
}

// 7.4    Epsilon closures
//------------------------------------------------------------------------------
/**
 * @brief Clones a node under a constraint, as GNU's duplicate_node does: the
 *        clone is marked copied, records its origin, and bears the constraint
 *        with its origin's own.
 *
 * @param[in,out] _builder     the builder.
 * @param[in]     _origin      the node to clone.
 * @param[in]     _constraint  the constraint the clone bears.
 * @return the clone, or -1 on failure.
 */
static
int
d_internal_walk_clone(
    struct dj_internal_walk_builder* _builder,
    int                              _origin,
    unsigned                         _constraint
)
{
    const struct dj_internal_walk_node origin = _builder->walk->nodes[_origin];
    const int clone = d_internal_walk_node_new(_builder,
                                               origin.kind,
                                               origin.value);

    // the pool's failure has latched
    if (clone < 0)
    {
        return -1;
    }

    struct dj_internal_walk_node* made = &_builder->walk->nodes[clone];

    made->constraint = _constraint | origin.constraint;
    made->optional   = origin.optional;
    made->copied     = true;
    made->origin     = _origin;
    made->next       = origin.next;

    return clone;
}

/**
 * @brief Finds a clone of a node already bearing a constraint, as GNU's
 *        search_duplicated_node does: from the last node down, while the nodes
 *        are copied ones.
 *
 * @param[in] _builder     the builder.
 * @param[in] _origin      the node cloned.
 * @param[in] _constraint  the constraint the clone must bear.
 * @return the clone, or -1 when there is none.
 */
static
int
d_internal_walk_find_clone(
    const struct dj_internal_walk_builder* _builder,
    int                                    _origin,
    unsigned                               _constraint
)
{
    const struct dj_internal_walk* walk = _builder->walk;

    // the clones follow every node of the tree's, the copied run's last
    for (int index = (int)walk->node_count - 1;
         (index > 0) && (walk->nodes[index].copied);
         --index)
    {
        if ( (walk->nodes[index].origin == _origin) &&
             (walk->nodes[index].constraint == _constraint) )
        {
            return index;
        }
    }

    return -1;
}

/**
 * @brief Gives a cloned branch the clone of the branch's first destination, as
 *        GNU's duplicate_node_closure does: a clone under the same constraint
 *        is reused, which ends a loop; a new one has its closure cloned too.
 *
 * @param[in,out] _builder     the builder.
 * @param[in]     _first       the branch's first destination.
 * @param[in]     _clone       the cloned branch.
 * @param[in]     _root        the constrained node the duplication began at.
 * @param[in]     _constraint  the constraint the clones bear.
 * @return true, or false on failure.
 */
static
bool
d_internal_walk_duplicate_first(
    struct dj_internal_walk_builder* _builder,
    int                              _first,
    int                              _clone,
    int                              _root,
    unsigned                         _constraint
);

/**
 * @brief Clones the epsilon closure below a constrained node, as GNU's
 *        duplicate_node_closure does, so every node the constraint reaches
 *        bears it.
 *
 * @note The first call passes the constrained node as both original and
 *       clone, so its own destinations are replaced by clones.  A path back to
 *       the root ties to the root's destination; a second branch's first
 *       destination reuses a clone it finds, to end a loop.
 *
 * @param[in,out] _builder     the builder.
 * @param[in]     _original    the node whose destinations are cloned.
 * @param[in]     _clone       the node that takes the clones.
 * @param[in]     _root        the constrained node the duplication began at.
 * @param[in]     _constraint  the constraint the clones bear.
 * @return true, or false on failure.
 */
static
bool
d_internal_walk_duplicate(
    struct dj_internal_walk_builder* _builder,
    int                              _original,
    int                              _clone,
    int                              _root,
    unsigned                         _constraint
)
{
    int      original   = _original;
    int      clone      = _clone;
    unsigned constraint = _constraint;

    // follow the closure down its first destinations
    while (!_builder->failed)
    {
        struct dj_internal_walk_node* nodes = _builder->walk->nodes;
        const int                     count = nodes[original].edests;
        const int                     first = nodes[original].edest[0];
        const int                     other = nodes[original].edest[1];

        // a node with no destination keeps its origin's next
        if (count == 0)
        {
            nodes[clone].next = nodes[original].next;

            return true;
        }

        nodes[clone].edests = 0;

        // a path back to the root ties to the root's own destination
        if ( (count == 1)         &&
             (original == _root)  &&
             (clone != original) )
        {
            return d_internal_walk_insert(&nodes[clone],
                                          first);
        }

        int dest = -1;

        // one destination is cloned under the constraints met so far
        if (count == 1)
        {
            constraint |= nodes[original].constraint;
            dest        = d_internal_walk_clone(_builder,
                                                first,
                                                constraint);
        }
        // a branch's first destination first, then its second, which the
        // walk goes on below
        else
        {
            // the first's clone is reused, or made with its closure
            if (!d_internal_walk_duplicate_first(_builder,
                                                 first,
                                                 clone,
                                                 _root,
                                                 constraint))
            {
                return false;
            }

            original = other;
            dest     = d_internal_walk_clone(_builder,
                                             other,
                                             constraint);
        }

        // the new clone joins the node, and the walk goes on below it
        if ( (dest < 0) ||
             (!d_internal_walk_insert(&_builder->walk->nodes[clone],
                                      dest)) )
        {
            return false;
        }

        original = (count == 1) ? first : original;
        clone    = dest;
    }

    return false;
}

/*
d_internal_walk_duplicate_first
  A clone found joins the branch as it is; a clone made joins it before its
closure is cloned, as GNU inserts it first.
*/
static
bool
d_internal_walk_duplicate_first(
    struct dj_internal_walk_builder* _builder,
    int                              _first,
    int                              _clone,
    int                              _root,
    unsigned                         _constraint
)
{
    const int found = d_internal_walk_find_clone(_builder,
                                                 _first,
                                                 _constraint);

    // a clone to reuse joins the branch, and the loop it closes ends here
    if (found >= 0)
    {
        return d_internal_walk_insert(&_builder->walk->nodes[_clone],
                                      found);
    }

    const int made = d_internal_walk_clone(_builder,
                                           _first,
                                           _constraint);

    return ( (made >= 0)                     &&
             (d_internal_walk_insert(&_builder->walk->nodes[_clone],
                                     made))  &&
             (d_internal_walk_duplicate(_builder,
                                        _first,
                                        made,
                                        _root,
                                        _constraint)) );
}

/**
 * @brief Merges an ascending set into another, as GNU's re_node_set_merge
 *        does.
 *
 * @param[in,out] _into   the set merged into; its items are replaced.
 * @param[in]     _items  the ascending items merged.
 * @param[in]     _count  their count.
 * @return true, or false when memory ran out, `_into` unchanged.
 */
static
bool
d_internal_walk_merge(
    struct dj_internal_walk_set* _into,
    const int*                   _items,
    int                          _count
)
{
    int* merged = malloc(((size_t)_into->count + (size_t)_count + 1u) *
                         sizeof(*merged));

    // the old set stays when the merged one cannot be held
    if (!merged)
    {
        return false;
    }

    int made = 0;
    int left = 0;
    int take = 0;

    // two ascending runs make one, each item once
    while ( (left < _into->count) ||
            (take < _count) )
    {
        const bool from_left = (take >= _count) ||
                               ( (left < _into->count) &&
                                 (_into->items[left] <= _items[take]) );
        const int  item      = from_left ? _into->items[left++]
                                         : _items[take++];

        // an item both runs hold is written once
        if ( (made == 0) ||
             (merged[made - 1] != item) )
        {
            merged[made++] = item;
        }
    }

    free(_into->items);
    _into->items = merged;
    _into->count = made;

    return true;
}

/**
 * @brief Works out one node's epsilon closure, as GNU's calc_eclosure_iter
 *        does, cloning a constrained node's closure first.
 *
 * @note A closure that met a node still being worked out is incomplete: below
 *       the root it is handed up but not kept, and is worked out again later,
 *       as GNU's is.  A constrained node whose first destination is a copied
 *       node is not cloned below, as GNU's is not.
 *
 * @param[in,out] _builder  the builder.
 * @param[in]     _node     the node.
 * @param[in]     _root     whether the call is the main loop's own.
 * @param[out]    _out      receives the closure, which the caller frees
 *                          unless the node keeps it.
 * @return true, or false on failure.
 */
static
bool
d_internal_walk_closure_of(
    struct dj_internal_walk_builder* _builder,
    int                              _node,
    bool                             _root,
    struct dj_internal_walk_set*     _out
);

/**
 * @brief Merges one destination's closure into a closure being worked out,
 *        working the destination's out first when it is not yet.
 *
 * @param[in,out] _builder  the builder.
 * @param[in]     _dest     the destination.
 * @param[in,out] _closure  the closure being worked out.
 * @param[in,out] _partial  set when the destination's closure is partial, or
 *                          is still being worked out.
 * @return true, or false on failure.
 */
static
bool
d_internal_walk_closure_add(
    struct dj_internal_walk_builder* _builder,
    int                              _dest,
    struct dj_internal_walk_set*     _closure,
    bool*                            _partial
)
{
    // a destination being worked out leaves the closure partial
    if (_builder->sets[_dest].status == -1)
    {
        *_partial = true;

        return true;
    }

    struct dj_internal_walk_set found = _builder->sets[_dest];

    // a closure not yet worked out is worked out now, where there is room for
    // one inside another
    if (found.status == 0)
    {
        ++_builder->depth;

        if ( (_builder->depth > D_INTERNAL_WALK_DEPTH_MAX) ||
             (!d_internal_walk_closure_of(_builder,
                                          _dest,
                                          false,
                                          &found)) )
        {
            return false;
        }

        --_builder->depth;
    }

    const bool merged = d_internal_walk_merge(_closure,
                                              found.items,
                                              found.count);

    // the merge wrote every item the closure now holds
    _builder->work += (size_t)_closure->count + 1u;

    // a partial closure below is handed up, not kept
    if (_builder->sets[_dest].status == 0)
    {
        *_partial = true;
        free(found.items);
    }

    return ( (merged) &&
             (_builder->work <= D_INTERNAL_WALK_WORK_MAX) );
}

/*
d_internal_walk_closure_of
  The node is marked as being worked out before its constrained closure is
cloned, as GNU marks it.
*/
static
bool
d_internal_walk_closure_of(
    struct dj_internal_walk_builder* _builder,
    int                              _node,
    bool                             _root,
    struct dj_internal_walk_set*     _out
)
{
    struct dj_internal_walk_set closure = { NULL, 0, 1 };
    bool                        partial = false;

    _builder->sets[_node].status = -1;

    // a constrained node's closure is cloned, unless its target is a copy
    if ( (_builder->walk->nodes[_node].constraint != 0u)  &&
         (_builder->walk->nodes[_node].edests > 0)        &&
         (!_builder->walk->nodes[_builder->walk->nodes[_node].edest[0]]
               .copied)                                   &&
         (!d_internal_walk_duplicate(_builder,
                                     _node,
                                     _node,
                                     _node,
                                     _builder->walk->nodes[_node]
                                         .constraint)) )
    {
        return false;
    }

    // a closure holds its node, then each destination's closure
    if (!d_internal_walk_merge(&closure,
                               &_node,
                               1))
    {
        return false;
    }

    // a consuming node or the end has no destination to expand
    for (int dest_at = 0;
         (_builder->walk->nodes[_node].kind >= D_INTERNAL_WALK_OPEN) &&
         (dest_at < _builder->walk->nodes[_node].edests);
         ++dest_at)
    {
        // a failure below ends the build
        if (!d_internal_walk_closure_add(_builder,
                                         _builder->walk->nodes[_node]
                                             .edest[dest_at],
                                         &closure,
                                         &partial))
        {
            free(closure.items);

            return false;
        }
    }

    // a partial closure below the root is worked out again later
    if ( (partial) &&
         (!_root) )
    {
        _builder->sets[_node].status = 0;
    }
    else
    {
        _builder->sets[_node] = closure;
    }

    *_out = closure;

    return true;
}

/**
 * @brief Works out every node's epsilon closure, as GNU's calc_eclosure
 *        does: in index order, again from the start while any was partial.
 *
 * @param[in,out] _builder  the builder.
 * @return true, or false on failure.
 */
static
bool
d_internal_walk_closures(
    struct dj_internal_walk_builder* _builder
)
{
    bool partial = false;

    // the node count grows as constrained closures are cloned
    for (size_t node = 0; ; ++node)
    {
        // a pass that left any closure partial is followed by another
        if (node == _builder->walk->node_count)
        {
            if (!partial)
            {
                return true;
            }

            partial = false;
            node    = 0;
        }

        // a closure worked out already is kept
        if (_builder->sets[node].status != 0)
        {
            continue;
        }

        struct dj_internal_walk_set found = { NULL, 0, 0 };

        // a failure, here or below, ends the build
        if (!d_internal_walk_closure_of(_builder,
                                        (int)node,
                                        true,
                                        &found))
        {
            return false;
        }

        // GNU's root keeps even a partial closure; this flag is its echo
        if (_builder->sets[node].status == 0)
        {
            partial = true;
            free(found.items);
        }
    }
}

/**
 * @brief Packs the closures, and the inverse of each, into the automaton's two
 *        offset tables, as GNU's calc_inveclosure orders the inverse: by the
 *        node whose closure holds it, ascending.
 *
 * @param[in,out] _builder  the builder.
 * @return true, or false when memory ran out.
 */
static
bool
d_internal_walk_pack(
    struct dj_internal_walk_builder* _builder
)
{
    struct dj_internal_walk* walk  = _builder->walk;
    const size_t             count = walk->node_count;
    size_t                   total = 0;

    // every closure's items, counted once for each table
    for (size_t node = 0; node < count; ++node)
    {
        total += (size_t)_builder->sets[node].count;
    }

    walk->closure_at = calloc(count + 1u,
                              sizeof(*walk->closure_at));
    walk->inverse_at = calloc(count + 1u,
                              sizeof(*walk->inverse_at));
    walk->closure    = malloc((total + 1u) * sizeof(*walk->closure));
    walk->inverse    = malloc((total + 1u) * sizeof(*walk->inverse));

    // all four or none
    if ( (!walk->closure_at)  ||
         (!walk->inverse_at)  ||
         (!walk->closure)     ||
         (!walk->inverse) )
    {
        return false;
    }

    // each node's closure in turn, and how many closures hold each node
    for (size_t node = 0; node < count; ++node)
    {
        walk->closure_at[node + 1u] = walk->closure_at[node] +
                                      (size_t)_builder->sets[node].count;

        for (int item = 0; item < _builder->sets[node].count; ++item)
        {
            walk->closure[walk->closure_at[node] + (size_t)item] =
                _builder->sets[node].items[item];
            walk->inverse_at[_builder->sets[node].items[item] + 1]++;
        }
    }

    // the inverse's offsets are the running sums of those counts
    for (size_t node = 0; node < count; ++node)
    {
        walk->inverse_at[node + 1u] += walk->inverse_at[node];
    }

    size_t* filled = calloc(count + 1u,
                            sizeof(*filled));

    // the inverse fills by holder, ascending, with a cursor per node
    if (!filled)
    {
        return false;
    }

    for (size_t holder = 0; holder < count; ++holder)
    {
        for (int item = 0; item < _builder->sets[holder].count; ++item)
        {
            const int held = _builder->sets[holder].items[item];

            walk->inverse[walk->inverse_at[held] + filled[held]++] =
                (int)holder;
        }
    }

    free(filled);

    walk->words      = (count + D_INTERNAL_WALK_WORD_BITS - 1u) /
                       D_INTERNAL_WALK_WORD_BITS;
    walk->line_start = calloc(walk->words + 1u,
                              sizeof(*walk->line_start));

    // the line-start mask is the tables' last
    if (!walk->line_start)
    {
        return false;
    }

    for (size_t node = 0; node < count; ++node)
    {
        if ((walk->nodes[node].constraint & D_INTERNAL_WALK_BOL) != 0u)
        {
            walk->line_start[node / D_INTERNAL_WALK_WORD_BITS] |=
                ((size_t)1u << (node % D_INTERNAL_WALK_WORD_BITS));
        }
    }

    return true;
}

/**
 * @brief Releases a walk automaton.
 *
 * @param[in] _walk  the automaton, or NULL.
 */
static
void
d_internal_walk_free(
    struct dj_internal_walk* _walk
)
{
    // nothing was built for a pattern without groups
    if (_walk)
    {
        free(_walk->nodes);
        free(_walk->closure_at);
        free(_walk->closure);
        free(_walk->inverse_at);
        free(_walk->inverse);
        free(_walk->line_start);
        free(_walk);
    }

    return;
}

/**
 * @brief Builds GNU's automaton from the tree and its end, closures and all.
 *
 * @param[in,out] _builder  the builder, its automaton allocated.
 * @param[in]     _root     the parse tree's root.
 * @return true, or false on failure, or past D_INTERNAL_WALK_NODES_MAX or
 *         D_INTERNAL_WALK_DEPTH_MAX.
 */
static
bool
d_internal_walk_assemble(
    struct dj_internal_walk_builder* _builder,
    int                              _root
)
{
    const int tree = d_internal_walk_convert(_builder,
                                             _root);
    const int end  = d_internal_walk_tree_new(_builder,
                                              D_INTERNAL_WALK_END,
                                              -1,
                                              -1);
    const int top  = (tree < 0)
                   ? end
                   : d_internal_walk_tree_new(_builder,
                                              D_INTERNAL_WALK_CAT,
                                              tree,
                                              end);

    // any failure so far has latched
    if (_builder->failed)
    {
        return false;
    }

    d_internal_walk_fold(_builder,
                         top);
    d_internal_walk_lower(_builder,
                          top);

    // lowering latches a failure, which leaves a child missing
    if (_builder->failed)
    {
        return false;
    }

    d_internal_walk_number(_builder,
                           top);
    d_internal_walk_link(_builder,
                         top,
                         -1);

    // numbering and linking latch theirs
    if (_builder->failed)
    {
        return false;
    }

    _builder->walk->init = _builder->tree[top].first;

    return ( (d_internal_walk_closures(_builder)) &&
             (d_internal_walk_pack(_builder)) );
}

/**
 * @brief Builds a pattern's walk automaton from its parse tree.
 *
 * @param[in] _parsed  the parse tree's pool.
 * @param[in] _root    its root.
 * @param[in] _groups  the pattern's group count.
 * @return the automaton; NULL when memory ran out or the automaton would pass
 *         D_INTERNAL_WALK_NODES_MAX, D_INTERNAL_WALK_DEPTH_MAX or
 *         D_INTERNAL_WALK_WORK_MAX, any of which leaves the pattern's groups to
 *         the backtracking pass.
 */
static
struct dj_internal_walk*
d_internal_walk_build(
    const struct dj_internal_node* _parsed,
    int                            _root,
    int                            _groups
)
{
    struct dj_internal_walk_builder builder = {0};

    builder.parsed = _parsed;
    builder.walk   = calloc(1,
                            sizeof(*builder.walk));

    // the automaton's own record comes first
    if (!builder.walk)
    {
        return NULL;
    }

    // each group reports itself until a fold says otherwise
    for (int group = 0; group <= _groups; ++group)
    {
        builder.walk->reported[group] = group;
    }

    const bool built = d_internal_walk_assemble(&builder,
                                                _root);

    // the build's pools go either way
    for (size_t node = 0; node < builder.walk->node_count; ++node)
    {
        free(builder.sets[node].items);
    }

    free(builder.sets);
    free(builder.tree);

    // a failed build leaves the groups to the backtracking pass
    if (!built)
    {
        d_internal_walk_free(builder.walk);

        return NULL;
    }

    return builder.walk;
}

// 7.5    The walk's state
//------------------------------------------------------------------------------
// 7.5.1
// dj_internal_walk_state
//   struct: the buffers one walk needs.  Node sets are held once each in
// `pool`, `words` words a set, and found again through `table`, whose slots
// hold a set's index plus one, or 0; `forward` and `sifted` hold, for each
// offset of the window, the set GNU's state log holds there before and after
// it is sifted.  `scratch` builds a set; `via` is GNU's eps_via_nodes;
// `registers` and `previous` are GNU's pmatch and prev_idx_match, a start and
// an end per group.
struct dj_internal_walk_state
{
    size_t* pool;
    size_t  pool_count;
    size_t  pool_capacity;
    size_t  words;
    size_t* table;
    size_t  table_size;
    size_t* forward;
    size_t* sifted;
    size_t* scratch;
    size_t* via;
    size_t  registers[(D_REGEX_GROUP_MAX + 1) * 2];
    size_t  previous[(D_REGEX_GROUP_MAX + 1) * 2];
};

/**
 * @brief Tests whether a node set holds a node.
 *
 * @param[in] _set   the set's words.
 * @param[in] _node  the node.
 * @return true if it does.
 */
static
bool
d_internal_walk_has(
    const size_t* _set,
    int           _node
)
{
    const size_t node = (size_t)_node;

    return ((_set[node / D_INTERNAL_WALK_WORD_BITS] >>
             (node % D_INTERNAL_WALK_WORD_BITS)) & 1u) != 0u;
}

/**
 * @brief Puts a node into a node set.
 *
 * @param[in,out] _set   the set's words.
 * @param[in]     _node  the node.
 */
static
void
d_internal_walk_put(
    size_t* _set,
    int     _node
)
{
    const size_t node = (size_t)_node;

    _set[node / D_INTERNAL_WALK_WORD_BITS] |=
        ((size_t)1u << (node % D_INTERNAL_WALK_WORD_BITS));

    return;
}

/**
 * @brief Finds the first node a set holds at or after another.
 *
 * @param[in] _set    the set's words.
 * @param[in] _words  its width.
 * @param[in] _from   the first node looked at.
 * @return the node, or -1 when the set holds none from there.
 */
static
int
d_internal_walk_next(
    const size_t* _set,
    size_t        _words,
    size_t        _from
)
{
    size_t word = _from / D_INTERNAL_WALK_WORD_BITS;
    size_t bit  = _from % D_INTERNAL_WALK_WORD_BITS;

    // an empty word is passed whole
    for (; word < _words; ++word, bit = 0)
    {
        const size_t bits = _set[word] >> bit;

        // the word's lowest held bit from `bit` on
        if (bits != 0u)
        {
            size_t at = 0;

            while (((bits >> at) & 1u) == 0u)
            {
                ++at;
            }

            return (int)((word * D_INTERNAL_WALK_WORD_BITS) + bit + at);
        }
    }

    return -1;
}

/**
 * @brief Gives the walk its buffers for one window.
 *
 * @param[in,out] _state   the state, zeroed.
 * @param[in]     _walk    the automaton.
 * @param[in]     _extent  the window's length.
 * @return true, or false when a size overflows or memory runs out, with
 *         nothing left allocated.
 */
static
bool
d_internal_walk_state_new(
    struct dj_internal_walk_state* _state,
    const struct dj_internal_walk* _walk,
    size_t                         _extent
)
{
    size_t offsets = 0;
    size_t bytes   = 0;

    _state->words      = _walk->words;
    _state->table_size = 64u;

    // one set index per offset of the window, the end's included
    if ( (d_ckd_add(&offsets,
                    _extent,
                    1u)) ||
         (d_ckd_mul(&bytes,
                    offsets,
                    sizeof(*_state->forward))) )
    {
        return false;
    }

    _state->forward = malloc(bytes);
    _state->sifted  = malloc(bytes);
    _state->scratch = calloc(_state->words,
                             sizeof(*_state->scratch));
    _state->via     = calloc(_state->words,
                             sizeof(*_state->via));
    _state->table   = calloc(_state->table_size,
                             sizeof(*_state->table));

    // all or nothing
    if ( (!_state->forward)  ||
         (!_state->sifted)   ||
         (!_state->scratch)  ||
         (!_state->via)      ||
         (!_state->table) )
    {
        free(_state->forward);
        free(_state->sifted);
        free(_state->scratch);
        free(_state->via);
        free(_state->table);
        memset(_state,
               0,
               sizeof(*_state));

        return false;
    }

    return true;
}

/**
 * @brief Releases the walk's buffers.
 *
 * @param[in,out] _state  the state.
 */
static
void
d_internal_walk_state_free(
    struct dj_internal_walk_state* _state
)
{
    free(_state->pool);
    free(_state->table);
    free(_state->forward);
    free(_state->sifted);
    free(_state->scratch);
    free(_state->via);
    memset(_state,
           0,
           sizeof(*_state));

    return;
}

/**
 * @brief Hashes a node set's words.
 *
 * @param[in] _set    the set.
 * @param[in] _words  its word count.
 * @return the hash.
 */
static
size_t
d_internal_walk_hash(
    const size_t* _set,
    size_t        _words
)
{
    size_t hash = 2166136261u;

    // each word stirs the hash in
    for (size_t word = 0; word < _words; ++word)
    {
        hash = (hash ^ _set[word]) * 16777619u;
        hash ^= hash >> 15;
    }

    return hash;
}

/**
 * @brief Doubles the set table, placing every held set again.
 *
 * @param[in,out] _state  the state.
 * @return true, or false when memory ran out, the old table kept.
 */
static
bool
d_internal_walk_rehash(
    struct dj_internal_walk_state* _state
)
{
    const size_t size  = _state->table_size * 2u;
    size_t*      table = calloc(size,
                                sizeof(*table));

    // the old table stays when the new one cannot be had
    if (!table)
    {
        return false;
    }

    // each held set goes to its first free slot in the new table
    for (size_t set = 0; set < _state->pool_count; ++set)
    {
        size_t slot = d_internal_walk_hash(&_state->pool[set * _state->words],
                                           _state->words) & (size - 1u);

        while (table[slot] != 0u)
        {
            slot = (slot + 1u) & (size - 1u);
        }

        table[slot] = set + 1u;
    }

    free(_state->table);
    _state->table      = table;
    _state->table_size = size;

    return true;
}

/**
 * @brief Finds the scratch set in the pool, adding it when it is new.
 *
 * @param[in,out] _state  the state; its scratch set is read.
 * @param[out]    _out    receives the set's index.
 * @return true, or false when memory ran out.
 */
static
bool
d_internal_walk_intern(
    struct dj_internal_walk_state* _state,
    size_t*                        _out
)
{
    const size_t words = _state->words;
    size_t       slot  = d_internal_walk_hash(_state->scratch,
                                              words) &
                         (_state->table_size - 1u);

    // a set held already is found in its run of slots
    while (_state->table[slot] != 0u)
    {
        const size_t held = _state->table[slot] - 1u;

        if (memcmp(&_state->pool[held * words],
                   _state->scratch,
                   words * sizeof(*_state->scratch)) == 0)
        {
            *_out = held;

            return true;
        }

        slot = (slot + 1u) & (_state->table_size - 1u);
    }

    // the pool doubles when full
    if (_state->pool_count == _state->pool_capacity)
    {
        const size_t capacity = (_state->pool_capacity == 0)
                              ? 16u
                              : (_state->pool_capacity * 2u);
        size_t*      pool     = realloc(_state->pool,
                                        capacity * words * sizeof(*pool));

        // the pool keeps its old block when growing fails
        if (!pool)
        {
            return false;
        }

        _state->pool          = pool;
        _state->pool_capacity = capacity;
    }

    memcpy(&_state->pool[_state->pool_count * words],
           _state->scratch,
           words * sizeof(*_state->scratch));
    _state->table[slot] = ++_state->pool_count;
    *_out               = _state->pool_count - 1u;

    // the table stays at most half full
    if ( ((_state->pool_count * 2u) > _state->table_size) &&
         (!d_internal_walk_rehash(_state)) )
    {
        return false;
    }

    return true;
}

// 7.6    The state log
//------------------------------------------------------------------------------
/**
 * @brief Tests whether a consuming node of the automaton takes a byte by its
 *        kind alone, as the simulation would.
 *
 * @param[in] _regex  the compiled pattern, for its classes.
 * @param[in] _node   the node.
 * @param[in] _byte   the byte.
 * @return true if the node's kind takes the byte.
 */
static
bool
d_internal_walk_takes(
    const struct dj_regex*              _regex,
    const struct dj_internal_walk_node* _node,
    unsigned char                       _byte
)
{
    // each consuming kind has its own test; nothing else consumes
    switch (_node->kind)
    {
        case D_INTERNAL_WALK_CHAR:
            return ((int)_byte == _node->value);

        case D_INTERNAL_WALK_ANY:
            return true;

        case D_INTERNAL_WALK_CLASS:
            return d_internal_class_test(&_regex->classes[(size_t)_node->value *
                                                          32u],
                                         _byte);

        default:
            return false;
    }
}

/**
 * @brief Tests whether GNU's line-start context holds at an offset, as its
 *        state log has it.
 *
 * @note Without REG_NEWLINE, GNU's matcher still gives the offset after a
 *       newline inside the match the newline context, though not the match's
 *       first offset; gawk's records see the same.
 *
 * @param[in] _text      the subject.
 * @param[in] _start     the window's start.
 * @param[in] _position  the offset.
 * @return true if a node bearing D_INTERNAL_WALK_BOL is kept there.
 */
static
bool
d_internal_walk_line_start(
    const char* _text,
    size_t      _start,
    size_t      _position
)
{
    return ( (_position == 0) ||
             ( (_position > _start) &&
               (_text[_position - 1u] == '\n') ) );
}

/**
 * @brief Puts a node's epsilon closure into the scratch set.
 *
 * @param[in]     _walk   the automaton.
 * @param[in,out] _state  the state.
 * @param[in]     _node   the node.
 */
static
void
d_internal_walk_put_closure(
    const struct dj_internal_walk* _walk,
    struct dj_internal_walk_state* _state,
    int                            _node
)
{
    for (size_t item = _walk->closure_at[_node];
         item < _walk->closure_at[_node + 1];
         ++item)
    {
        d_internal_walk_put(_state->scratch,
                            _walk->closure[item]);
    }

    return;
}

/**
 * @brief Drops from the scratch set every node a line-start constraint keeps
 *        out at an offset, as GNU's create_cd_newstate does, and keeps the
 *        result in the pool.
 *
 * @param[in]     _walk        the automaton.
 * @param[in,out] _state       the state.
 * @param[in]     _line_start  whether the line-start context holds.
 * @param[out]    _out         receives the set's index.
 * @return true, or false when the set is empty or memory ran out.
 */
static
bool
d_internal_walk_settle(
    const struct dj_internal_walk* _walk,
    struct dj_internal_walk_state* _state,
    bool                           _line_start,
    size_t*                        _out
)
{
    size_t any = 0;

    // a line-start constraint drops its nodes where the context fails; an
    // offset that holds no node has no match through it
    for (size_t word = 0; word < _state->words; ++word)
    {
        _state->scratch[word] &= _line_start ? ~(size_t)0u
                                             : ~_walk->line_start[word];
        any                   |= _state->scratch[word];
    }

    return ( (any != 0u) &&
             (d_internal_walk_intern(_state,
                                     _out)) );
}

/**
 * @brief Builds GNU's state log over the window: at each offset, the nodes
 *        its matcher holds there, from the first node's closure on.
 *
 * @param[in]     _regex   the compiled pattern.
 * @param[in,out] _state   the state; `forward` is filled.
 * @param[in]     _text    the subject.
 * @param[in]     _start   the window's start.
 * @param[in]     _end     its end.
 * @return true, or false when an offset holds no node or memory ran out.
 */
static
bool
d_internal_walk_forward(
    const struct dj_regex*         _regex,
    struct dj_internal_walk_state* _state,
    const char*                    _text,
    size_t                         _start,
    size_t                         _end
)
{
    const struct dj_internal_walk* walk = _regex->walk;

    memset(_state->scratch,
           0,
           _state->words * sizeof(*_state->scratch));
    d_internal_walk_put_closure(walk,
                                _state,
                                walk->init);

    // the window's first offset holds the first node's closure
    if (!d_internal_walk_settle(walk,
                                _state,
                                (_start == 0),
                                &_state->forward[0]))
    {
        return false;
    }

    // each byte leads from one offset's nodes to the next offset's
    for (size_t position = _start; position < _end; ++position)
    {
        const unsigned char byte = (unsigned char)_text[position];
        const size_t*       held =
            &_state->pool[_state->forward[position - _start] * _state->words];

        memset(_state->scratch,
               0,
               _state->words * sizeof(*_state->scratch));

        // a consuming node that takes the byte leads to its next's closure;
        // one bearing a line-end constraint takes a newline alone
        for (int node = d_internal_walk_next(held,
                                             _state->words,
                                             0);
             node >= 0;
             node = d_internal_walk_next(held,
                                         _state->words,
                                         (size_t)node + 1u))
        {
            if ( (d_internal_walk_takes(_regex,
                                        &walk->nodes[node],
                                        byte)) &&
                 ( ((walk->nodes[node].constraint & D_INTERNAL_WALK_EOL) ==
                    0u) ||
                   (byte == '\n') ) )
            {
                d_internal_walk_put_closure(walk,
                                            _state,
                                            walk->nodes[node].next);
            }
        }

        // the next offset's nodes, with the context its byte gives
        if (!d_internal_walk_settle(walk,
                                    _state,
                                    d_internal_walk_line_start(_text,
                                                               _start,
                                                               position + 1u),
                                    &_state->forward[position + 1u - _start]))
        {
            return false;
        }
    }

    return true;
}

/**
 * @brief Finds the node GNU's walk must end at: of the end nodes the last
 *        offset holds, the lowest-numbered whose constraint holds there, as
 *        GNU's check_halt_state_context finds it.
 *
 * @param[in] _walk    the automaton.
 * @param[in] _state   the state, its log built.
 * @param[in] _extent  the window's length.
 * @param[in] _at_end  whether the window ends where the subject does.
 * @return the end node, or -1 when there is none.
 */
static
int
d_internal_walk_halt(
    const struct dj_internal_walk*       _walk,
    const struct dj_internal_walk_state* _state,
    size_t                               _extent,
    bool                                 _at_end
)
{
    const size_t* held = &_state->pool[_state->forward[_extent] *
                                       _state->words];

    // the lowest-numbered end node that may halt here
    for (int node = d_internal_walk_next(held,
                                         _state->words,
                                         0);
         node >= 0;
         node = d_internal_walk_next(held,
                                     _state->words,
                                     (size_t)node + 1u))
    {
        if ( (_walk->nodes[node].kind == D_INTERNAL_WALK_END) &&
             ( (_at_end) ||
               ((_walk->nodes[node].constraint & D_INTERNAL_WALK_EOL) ==
                0u) ) )
        {
            return node;
        }
    }

    return -1;
}

/**
 * @brief Adds to the scratch set, which holds the nodes that consume onward
 *        from an offset, every node the log holds there whose closure reaches
 *        one of them, as GNU's add_epsilon_src_nodes does, and keeps the
 *        result.
 *
 * @param[in]     _walk   the automaton.
 * @param[in,out] _state  the state.
 * @param[in]     _held   the log's set at the offset.
 * @param[out]    _out    receives the sifted set's index.
 * @return true, or false when memory ran out.
 */
static
bool
d_internal_walk_reach(
    const struct dj_internal_walk* _walk,
    struct dj_internal_walk_state* _state,
    size_t                         _held,
    size_t*                        _out
)
{
    // each node onward, read from `via` as the scratch set grows, adds the
    // held nodes whose closures hold it
    for (int node = d_internal_walk_next(_state->via,
                                         _state->words,
                                         0);
         node >= 0;
         node = d_internal_walk_next(_state->via,
                                     _state->words,
                                     (size_t)node + 1u))
    {
        for (size_t item = _walk->inverse_at[node];
             item < _walk->inverse_at[node + 1];
             ++item)
        {
            if (d_internal_walk_has(&_state->pool[_held * _state->words],
                                    _walk->inverse[item]))
            {
                d_internal_walk_put(_state->scratch,
                                    _walk->inverse[item]);
            }
        }
    }

    return d_internal_walk_intern(_state,
                                  _out);
}

/**
 * @brief Sifts GNU's state log backward from the end node, as GNU's
 *        sift_states_backward does: an offset keeps the nodes from which the
 *        end node is still reached at the window's end.
 *
 * @param[in]     _regex   the compiled pattern.
 * @param[in,out] _state   the state; `sifted` is filled.
 * @param[in]     _text    the subject.
 * @param[in]     _start   the window's start.
 * @param[in]     _end     its end.
 * @param[in]     _halt    the end node.
 * @return true, or false when an offset keeps no node or memory ran out.
 */
static
bool
d_internal_walk_sift(
    const struct dj_regex*         _regex,
    struct dj_internal_walk_state* _state,
    const char*                    _text,
    size_t                         _start,
    size_t                         _end,
    int                            _halt
)
{
    const struct dj_internal_walk* walk  = _regex->walk;
    const size_t                   words = _state->words;

    memset(_state->via,
           0,
           words * sizeof(*_state->via));
    memcpy(_state->scratch,
           _state->via,
           words * sizeof(*_state->scratch));
    d_internal_walk_put(_state->via,
                        _halt);
    d_internal_walk_put(_state->scratch,
                        _halt);

    // the last offset keeps the end node and the nodes that reach it
    if (!d_internal_walk_reach(walk,
                               _state,
                               _state->forward[_end - _start],
                               &_state->sifted[_end - _start]))
    {
        return false;
    }

    // each earlier offset keeps what consumes its byte onward, and what
    // reaches that; a line-end constraint is never met before the subject's
    // end, where nothing consumes
    for (size_t position = _end; position > _start; --position)
    {
        const size_t        at   = position - 1u - _start;
        const unsigned char byte = (unsigned char)_text[position - 1u];
        const size_t*       held = &_state->pool[_state->forward[at] * words];
        const size_t*       kept = &_state->pool[_state->sifted[at + 1u] *
                                                 words];
        bool                any  = false;

        memset(_state->via,
               0,
               words * sizeof(*_state->via));

        for (int node = d_internal_walk_next(held,
                                             words,
                                             0);
             node >= 0;
             node = d_internal_walk_next(held,
                                         words,
                                         (size_t)node + 1u))
        {
            const struct dj_internal_walk_node* candidate = &walk->nodes[node];

            // a node that takes the byte and leads to a kept node consumes
            // onward, unless it bears a line-end constraint
            if ( (d_internal_walk_takes(_regex,
                                        candidate,
                                        byte))                          &&
                 ((candidate->constraint & D_INTERNAL_WALK_EOL) == 0u)  &&
                 (d_internal_walk_has(kept,
                                      candidate->next)) )
            {
                d_internal_walk_put(_state->via,
                                    node);
                any = true;
            }
        }

        memcpy(_state->scratch,
               _state->via,
               words * sizeof(*_state->scratch));

        // an offset that keeps nothing ends the sift, and the walk
        if ( (!any) ||
             (!d_internal_walk_reach(walk,
                                     _state,
                                     _state->forward[at],
                                     &_state->sifted[at])) )
        {
            return false;
        }
    }

    return true;
}

// 7.7    The walk
//------------------------------------------------------------------------------
/**
 * @brief Updates the registers on entering a node, as GNU's update_regs does:
 *        an opening node starts its group; a closing node ends it, and keeps
 *        the registers as the last good ones, unless the group matched empty.
 *
 * @note An empty match of an optional group that matched before puts back the
 *       last good registers, so (a?)* against "aa" keeps (1,1), and ((a?))*
 *       its inner group's too.  A group whose start is unset counts as
 *       non-empty, as GNU's start of -1 is less than every offset.
 *
 * @param[in]     _walk      the automaton.
 * @param[in,out] _state     the state, its registers.
 * @param[in]     _node      the node entered.
 * @param[in]     _position  the offset.
 * @param[in]     _tracked   the registers tracked, GNU's nmatch.
 */
static
void
d_internal_walk_registers(
    const struct dj_internal_walk* _walk,
    struct dj_internal_walk_state* _state,
    int                            _node,
    size_t                         _position,
    size_t                         _tracked
)
{
    const struct dj_internal_walk_node* entered = &_walk->nodes[_node];
    const size_t                        group   = (size_t)entered->value;
    const size_t                        bytes   = _tracked * 2u *
                                                  sizeof(*_state->registers);

    // only a group's own nodes, and a group tracked, touch the registers
    if ( ( (entered->kind != D_INTERNAL_WALK_OPEN) &&
           (entered->kind != D_INTERNAL_WALK_CLOSE) ) ||
         (group >= _tracked) )
    {
        return;
    }

    // an opening node starts the group afresh
    if (entered->kind == D_INTERNAL_WALK_OPEN)
    {
        _state->registers[group * 2u]      = _position;
        _state->registers[group * 2u + 1u] = D_REGEX_NO_MATCH;

        return;
    }

    // a non-empty match is kept at once, as the last good registers
    if ( (_state->registers[group * 2u] == D_REGEX_NO_MATCH) ||
         (_state->registers[group * 2u] < _position) )
    {
        _state->registers[group * 2u + 1u] = _position;
        memcpy(_state->previous,
               _state->registers,
               bytes);
    }
    // an optional group's empty match after an earlier one is undone
    else if ( (entered->optional) &&
              (_state->previous[group * 2u] != D_REGEX_NO_MATCH) )
    {
        memcpy(_state->registers,
               _state->previous,
               bytes);
    }
    // any other empty match ends the group, not kept as good
    else
    {
        _state->registers[group * 2u + 1u] = _position;
    }

    return;
}

/**
 * @brief Takes one step of the walk from a node, as GNU's proceed_next_node
 *        does without back-references.
 *
 * @note An epsilon node goes to its first destination the sifted log holds
 *       at the offset; when a second is held too and the first was already
 *       passed at this offset, to the second, which ends a loop such as
 *       (a*)*.  A consuming node takes its byte and clears what was passed.
 *
 * @param[in]     _regex     the compiled pattern.
 * @param[in,out] _state     the state.
 * @param[in]     _log       the log the walk reads: sifted, or the forward
 *                           log for a pattern GNU does not sift.
 * @param[in]     _text      the subject.
 * @param[in]     _length    the subject's length.
 * @param[in]     _start     the window's start.
 * @param[in]     _node      the node the walk is at.
 * @param[in,out] _position  the offset; advanced past a byte consumed.
 * @return the next node, or -1 when the walk cannot go on.
 */
static
int
d_internal_walk_proceed(
    const struct dj_regex*         _regex,
    struct dj_internal_walk_state* _state,
    const size_t*                  _log,
    const char*                    _text,
    size_t                         _length,
    size_t                         _start,
    int                            _node,
    size_t*                        _position
)
{
    const struct dj_internal_walk_node* at = &_regex->walk->nodes[_node];

    // an epsilon node picks among its destinations the log holds here
    if ( (at->kind >= D_INTERNAL_WALK_OPEN) &&
         (at->kind <= D_INTERNAL_WALK_ANCHOR) )
    {
        const size_t* held = &_state->pool[_log[*_position - _start] *
                                           _state->words];
        int           dest = -1;

        d_internal_walk_put(_state->via,
                            _node);

        for (int candidate = 0; candidate < at->edests; ++candidate)
        {
            // a destination the log does not hold here is no way on
            if (!d_internal_walk_has(held,
                                     at->edest[candidate]))
            {
                continue;
            }

            // the first held is the way, unless it was passed here already
            if (dest < 0)
            {
                dest = at->edest[candidate];

                continue;
            }

            return d_internal_walk_has(_state->via,
                                       dest) ? at->edest[candidate]
                                             : dest;
        }

        return dest;
    }

    // the end, a byte past the subject, or one refused, ends the walk; a
    // line-end constraint is never met before the subject's end
    if ( (at->kind == D_INTERNAL_WALK_END)               ||
         (*_position >= _length)                         ||
         ((at->constraint & D_INTERNAL_WALK_EOL) != 0u)  ||
         (!d_internal_walk_takes(_regex,
                                 at,
                                 (unsigned char)_text[*_position])) )
    {
        return -1;
    }

    (*_position)++;
    memset(_state->via,
           0,
           _state->words * sizeof(*_state->via));

    return at->next;
}

/**
 * @brief Walks the window from the first node to the end node, as GNU's
 *        set_regs does, updating the registers at each node entered.
 *
 * @note GNU's walk can circle without consuming in a pattern it would loop
 *       on; the walk is bounded by the steps a straight one could take.
 *
 * @param[in]     _regex    the compiled pattern.
 * @param[in,out] _state    the state, its logs built.
 * @param[in]     _text     the subject.
 * @param[in]     _length   the subject's length.
 * @param[in]     _start    the window's start.
 * @param[in]     _end      its end.
 * @param[in]     _halt     the end node.
 * @param[in]     _tracked  the registers tracked.
 * @return true when the walk reached the end node at the window's end.
 */
static
bool
d_internal_walk_run(
    const struct dj_regex*         _regex,
    struct dj_internal_walk_state* _state,
    const char*                    _text,
    size_t                         _length,
    size_t                         _start,
    size_t                         _end,
    int                            _halt,
    size_t                         _tracked
)
{
    const struct dj_internal_walk* walk  = _regex->walk;
    const size_t*                  log   = walk->plural ? _state->sifted
                                                        : _state->forward;
    const size_t                   limit = ((_end - _start) + 2u) *
                                           ((walk->node_count * 2u) + 2u);
    size_t                         position = _start;
    int                            node     = walk->init;

    // every register unset but the whole match's, and the good ones alike
    for (size_t slot = 2u; slot < (_tracked * 2u); ++slot)
    {
        _state->registers[slot] = D_REGEX_NO_MATCH;
    }

    _state->registers[0] = _start;
    _state->registers[1] = _end;
    memcpy(_state->previous,
           _state->registers,
           _tracked * 2u * sizeof(*_state->registers));
    memset(_state->via,
           0,
           _state->words * sizeof(*_state->via));

    // one node a step, until the end node at the window's end
    for (size_t step = 0; step < limit; ++step)
    {
        d_internal_walk_registers(walk,
                                  _state,
                                  node,
                                  position,
                                  _tracked);

        // the end node at the window's end completes the walk
        if ( (position == _end) &&
             (node == _halt) )
        {
            return true;
        }

        node = d_internal_walk_proceed(_regex,
                                       _state,
                                       log,
                                       _text,
                                       _length,
                                       _start,
                                       node,
                                       &position);

        // a dead end has no assignment; a step past the end has GNU's
        if (node < 0)
        {
            return false;
        }

        if (position > _end)
        {
            return true;
        }
    }

    return false;
}

/**
 * @brief Assigns a window's groups by GNU's walk.
 *
 * @param[in]  _regex       the compiled pattern, with its automaton.
 * @param[in]  _text        the subject.
 * @param[in]  _length      the subject's length.
 * @param[in]  _start       the window's start.
 * @param[in]  _end         its end.
 * @param[out] _out_groups  the caller's array; the groups past 0 are written
 *                          on success.
 * @param[in]  _count       its length.
 * @return D_INTERNAL_STEP_DONE when the groups are written;
 *         D_INTERNAL_STEP_FAIL when GNU's automaton has no path through the
 *         window, which leaves the groups to the backtracking pass; and
 *         D_INTERNAL_STEP_BUDGET when memory ran out.
 */
static
enum dj_internal_step
d_internal_walk_groups(
    const struct dj_regex* _regex,
    const char*            _text,
    size_t                 _length,
    size_t                 _start,
    size_t                 _end,
    struct dj_regex_match* _out_groups,
    size_t                 _count
)
{
    struct dj_internal_walk_state state   = {0};
    const size_t                  groups  = _regex->group_count + 1u;
    const size_t                  tracked = (_count < groups) ? _count
                                                              : groups;

    // the buffers come first; without them there is no walk
    if (!d_internal_walk_state_new(&state,
                                   _regex->walk,
                                   _end - _start))
    {
        return D_INTERNAL_STEP_BUDGET;
    }

    // the log, the end node, the sifted log, then the walk
    const bool logged = d_internal_walk_forward(_regex,
                                                &state,
                                                _text,
                                                _start,
                                                _end);
    const int  halt   = logged ? d_internal_walk_halt(_regex->walk,
                                                      &state,
                                                      _end - _start,
                                                      (_end == _length))
                               : -1;
    const bool sifted = (halt >= 0)  &&
                        ( (!_regex->walk->plural) ||
                          (d_internal_walk_sift(_regex,
                                                &state,
                                                _text,
                                                _start,
                                                _end,
                                                halt)) );
    const bool walked = sifted       &&
                        d_internal_walk_run(_regex,
                                            &state,
                                            _text,
                                            _length,
                                            _start,
                                            _end,
                                            halt,
                                            tracked);

    // each group reports its own registers, or the group it is the whole of
    for (size_t group = 1u; (walked) && (group < tracked); ++group)
    {
        const size_t source      = (size_t)_regex->walk->reported[group];
        const size_t group_start = state.registers[source * 2u];
        const size_t group_end   = state.registers[source * 2u + 1u];

        // a group with no extent took no part
        if ( (group_start != D_REGEX_NO_MATCH)  &&
             (group_end != D_REGEX_NO_MATCH)    &&
             (group_end >= group_start) )
        {
            _out_groups[group].start  = group_start;
            _out_groups[group].length = group_end - group_start;
        }
    }

    d_internal_walk_state_free(&state);

    return walked ? D_INTERNAL_STEP_DONE
                  : D_INTERNAL_STEP_FAIL;
}


//==============================================================================
// 8.  PUBLIC INTERFACE
//==============================================================================

/**
 * @brief Gives a compiled pattern the scratch buffers its simulation runs in:
 *        two thread lists, the seen marks and the closure stack, sized by its
 *        program.
 *
 * @param[in,out] _regex  the pattern, its scratch pointers NULL.
 * @param[in]     _slots  the program's length, in instructions.
 * @return true when every buffer was allocated; false when a size would not
 *         fit in a size_t, with nothing allocated, or when memory ran out,
 *         with what was allocated left for d_regex_free.
 *
 * Every size is checked before the first allocation, so a slot count too
 * large allocates nothing at all.
 */
static
bool
d_internal_scratch_new(
    struct dj_regex* _regex,
    size_t           _slots
)
{
    size_t pc_bytes    = 0;
    size_t start_bytes = 0;
    size_t depth       = 0;
    size_t stack_bytes = 0;

    // each size first, so that one too large allocates nothing
    if ( (d_ckd_mul(&pc_bytes,
                    _slots,
                    sizeof(*_regex->list_a.pc)))      ||
         (d_ckd_mul(&start_bytes,
                    _slots,
                    sizeof(*_regex->list_a.starts)))  ||
         (d_ckd_mul(&depth,
                    _slots,
                    2u))                              ||
         (d_ckd_add(&depth,
                    depth,
                    8u))                              ||
         (d_ckd_mul(&stack_bytes,
                    depth,
                    sizeof(*_regex->stack))) )
    {
        return false;
    }

    _regex->list_a.pc     = malloc(pc_bytes);
    _regex->list_a.starts = malloc(start_bytes);
    _regex->list_b.pc     = malloc(pc_bytes);
    _regex->list_b.starts = malloc(start_bytes);
    _regex->seen          = calloc(_slots,
                                   sizeof(*_regex->seen));
    _regex->stack         = malloc(stack_bytes);

    return ( (_regex->list_a.pc)      &&
             (_regex->list_a.starts)  &&
             (_regex->list_b.pc)      &&
             (_regex->list_b.starts)  &&
             (_regex->seen)           &&
             (_regex->stack) );
}

/**
 * @brief Reports an outcome where the caller asked for one.
 *
 * @param[out] _out_status  where to report it; may be NULL.
 * @param[in]  _status      the outcome.
 */
static
void
d_internal_report(
    enum dj_regex_status* _out_status,
    enum dj_regex_status  _status
)
{
    if (_out_status)
    {
        *_out_status = _status;
    }

    return;
}

/**
 * @brief Parses a whole pattern to its tree.
 *
 * @param[in,out] _parser    the parser to fill.
 * @param[in]     _pattern   the pattern text, NUL-terminated.
 * @param[out]    _out_root  receives the tree's root.
 * @return D_REGEX_OK, or the first error the parser latched; a pattern not
 *         wholly consumed is D_REGEX_ERR_SYNTAX.
 *
 * On failure the parser's pools are released.
 */
static
enum dj_regex_status
d_internal_compile_parse(
    struct dj_internal_parser* _parser,
    const char*                _pattern,
    int*                       _out_root
)
{
    memset(_parser,
           0,
           sizeof(*_parser));
    _parser->pattern = _pattern;
    _parser->length  = strlen(_pattern);
    _parser->status  = D_REGEX_OK;

    const int root = d_internal_parse_alternation(_parser);

    // the whole pattern must be consumed
    if ( (root >= 0) &&
         (_parser->position != _parser->length) )
    {
        _parser->status = D_REGEX_ERR_SYNTAX;
    }

    // abandon compilation when parsing failed
    if ( (root < 0) ||
         (_parser->status != D_REGEX_OK) )
    {
        free(_parser->nodes);
        free(_parser->classes);
        _parser->nodes   = NULL;
        _parser->classes = NULL;

        // the first error the parser latched
        return (_parser->status == D_REGEX_OK) ? D_REGEX_ERR_SYNTAX
                                               : _parser->status;
    }

    *_out_root = root;

    return D_REGEX_OK;
}

/**
 * @brief Lowers a parsed tree to the program, ending in the accepting
 *        instruction.
 *
 * @param[in,out] _emitter  the emitter to fill.
 * @param[in,out] _parser   the parser holding the tree and its classes.
 * @param[in]     _root     the tree's root.
 * @return D_REGEX_OK, or the error the emitter latched; a failure it latched
 *         none for is D_REGEX_ERR_MEMORY.
 *
 * The tree is released either way; on failure, the program and the parser's
 * classes are too.
 */
static
enum dj_regex_status
d_internal_compile_lower(
    struct dj_internal_emitter* _emitter,
    struct dj_internal_parser*  _parser,
    int                         _root
)
{
    memset(_emitter,
           0,
           sizeof(*_emitter));
    _emitter->status = D_REGEX_OK;

    const bool lowered = d_internal_compile_node(_emitter,
                                                 _parser->nodes,
                                                 _root);
    const int  accept  = lowered
                       ? d_internal_emit(_emitter,
                                         D_INTERNAL_OP_MATCH)
                       : -1;

    free(_parser->nodes);
    _parser->nodes = NULL;

    // abandon compilation when lowering failed
    if (accept < 0)
    {
        free(_emitter->program);
        free(_parser->classes);
        _emitter->program = NULL;
        _parser->classes  = NULL;

        // the error the emitter latched
        return (_emitter->status == D_REGEX_OK) ? D_REGEX_ERR_MEMORY
                                                : _emitter->status;
    }

    return D_REGEX_OK;
}

/*
d_regex_compile
  Parses and compiles a POSIX extended regular expression.
*/
struct dj_regex*
d_regex_compile(
    const char*           _pattern,
    enum dj_regex_status* _out_status
)
{
    struct dj_internal_parser  parser  = {0};
    struct dj_internal_emitter emitter = {0};
    int                        root    = -1;
    enum dj_regex_status       status  = D_REGEX_ERR_SYNTAX;

    // parameter validation first
    if (!_pattern)
    {
        d_internal_report(_out_status,
                          D_REGEX_ERR_SYNTAX);

        return NULL;
    }

    status = d_internal_compile_parse(&parser,
                                      _pattern,
                                      &root);

    // GNU's automaton for the groups is built from the tree before lowering
    // frees it; a pattern with none, or one it cannot be built for, leaves
    // its groups to the backtracking pass
    struct dj_internal_walk* walk = ( (status == D_REGEX_OK) &&
                                      (parser.group_count > 0) )
                                  ? d_internal_walk_build(parser.nodes,
                                                          root,
                                                          parser.group_count)
                                  : NULL;

    // abandon compilation when parsing failed
    if (status == D_REGEX_OK)
    {
        status = d_internal_compile_lower(&emitter,
                                          &parser,
                                          root);
    }

    // abandon compilation when parsing or lowering failed
    if (status != D_REGEX_OK)
    {
        d_internal_walk_free(walk);
        d_internal_report(_out_status,
                          status);

        return NULL;
    }

    struct dj_regex* regex = calloc(1,
                                    sizeof(*regex));

    // abandon compilation when the handle cannot be held
    if (!regex)
    {
        d_internal_walk_free(walk);
        d_internal_report(_out_status,
                          D_REGEX_ERR_MEMORY);
        free(emitter.program);
        free(parser.classes);

        return NULL;
    }

    regex->program       = emitter.program;
    regex->program_count = emitter.count;
    regex->classes       = parser.classes;
    regex->class_count   = parser.class_count;
    regex->group_count   = (size_t)parser.group_count;
    regex->loop_count    = (size_t)emitter.loop_count;
    regex->generation    = 0;
    regex->walk          = walk;

    // abandon compilation when any scratch buffer could not be held
    if (!d_internal_scratch_new(regex,
                                emitter.count))
    {
        d_regex_free(regex);
        d_internal_report(_out_status,
                          D_REGEX_ERR_MEMORY);

        return NULL;
    }

    d_internal_report(_out_status,
                      D_REGEX_OK);

    return regex;
}

/*
d_regex_free
  Releases a compiled pattern and its scratch buffers.
*/
void
d_regex_free(
    struct dj_regex* _regex
)
{
    if (_regex)
    {
        free(_regex->program);
        free(_regex->classes);
        free(_regex->list_a.pc);
        free(_regex->list_a.starts);
        free(_regex->list_b.pc);
        free(_regex->list_b.starts);
        free(_regex->seen);
        free(_regex->stack);
        d_internal_walk_free(_regex->walk);
        free(_regex);
    }

    return;
}

/*
d_regex_search
  Locates the leftmost-longest match at or after an offset.
*/
bool
d_regex_search(
    struct dj_regex*       _regex,
    const char*            _text,
    size_t                 _length,
    size_t                 _from,
    struct dj_regex_match* _out_match
)
{
    // parameter validation first
    if ( (!_regex)          ||
         ( (!_text) &&
           (_length > 0) )  ||
         (_from > _length) )
    {
        return false;
    }

    size_t start  = 0;
    size_t extent = 0;

    const bool found = d_internal_run(_regex,
                                      _text,
                                      _length,
                                      _from,
                                      false,
                                      &start,
                                      &extent);

    // report the extent when the caller asked for it
    if ( (found) &&
         (_out_match) )
    {
        _out_match->start  = start;
        _out_match->length = extent;
    }

    return found;
}

/*
d_regex_match_at
  Reports the longest match beginning exactly at an offset.
*/
bool
d_regex_match_at(
    struct dj_regex* _regex,
    const char*      _text,
    size_t           _length,
    size_t           _at,
    size_t*          _out_length
)
{
    // parameter validation first
    if ( (!_regex)          ||
         ( (!_text) &&
           (_length > 0) )  ||
         (_at > _length) )
    {
        return false;
    }

    size_t start  = 0;
    size_t extent = 0;

    const bool found = d_internal_run(_regex,
                                      _text,
                                      _length,
                                      _at,
                                      true,
                                      &start,
                                      &extent);

    // report the extent when the caller asked for it
    if ( (found) &&
         (_out_length) )
    {
        *_out_length = extent;
    }

    return found;
}

/*
d_regex_test
  Reports whether a pattern matches anywhere in a subject.
*/
bool
d_regex_test(
    struct dj_regex* _regex,
    const char*      _text,
    size_t           _length
)
{
    return d_regex_search(_regex,
                          _text,
                          _length,
                          0,
                          NULL);
}

/*
d_regex_status_text
  Returns a stable description of a status value.
*/
const char*
d_regex_status_text(
    enum dj_regex_status _status
)
{
    switch (_status)
    {
        case D_REGEX_OK:         return "ok";
        case D_REGEX_ERR_SYNTAX: return "syntax error in regular expression";
        case D_REGEX_ERR_RANGE:  return "repetition, group count or nesting "
                                        "out of range";
        case D_REGEX_ERR_MEMORY: return "out of memory";
        default:                 return "capture pass exceeded its budget";
    }
}

/*
d_regex_group_count
  Returns the number of capturing groups in a compiled pattern.
NOTE:
  Group 0 denotes the whole match and is not included in the count.
*/
size_t
d_regex_group_count(
    const struct dj_regex* _regex
)
{
    // parameter validation first
    if (!_regex)
    {
        return 0;
    }

    return _regex->group_count;
}

/**
 * @brief Allocates the capturing pass's buffers for one window: the marks,
 *        the best assignment, and the undo and choice stacks.
 *
 * @param[out] _state   the pass's state, zeroed; receives the buffers and the
 *                      stacks' capacities.
 * @param[in]  _regex   the compiled pattern, which has groups.
 * @param[in]  _extent  the window's length, in bytes.
 * @return true when every buffer was allocated; false when a size would not
 *         fit in a size_t or memory ran out, with nothing left allocated.
 *
 * The stacks hold eight entries for every instruction and every byte of the
 * window, and eight more; each product and sum is checked before the first
 * allocation, so a window too large allocates nothing.
 */
static
bool
d_internal_capture_state_new(
    struct dj_internal_capture_state* _state,
    const struct dj_regex*            _regex,
    size_t                            _extent
)
{
    size_t pairs        = 0;
    size_t loop_marks   = 0;
    size_t marks        = 0;
    size_t steps        = 0;
    size_t capacity     = 0;
    size_t mark_bytes   = 0;
    size_t best_bytes   = 0;
    size_t undo_bytes   = 0;
    size_t choice_bytes = 0;

    // (groups + 1) * 2 pairs, two marks a loop, (program + extent + 8) * 8
    // entries a stack, and the bytes of each: all checked before any is used
    if ( (d_ckd_add(&pairs,
                    _regex->group_count,
                    1u))                      ||
         (d_ckd_mul(&pairs,
                    pairs,
                    2u))                      ||
         (d_ckd_mul(&loop_marks,
                    _regex->loop_count,
                    2u))                      ||
         (d_ckd_add(&marks,
                    pairs,
                    loop_marks))              ||
         (d_ckd_add(&steps,
                    _regex->program_count,
                    _extent))                 ||
         (d_ckd_add(&steps,
                    steps,
                    8u))                      ||
         (d_ckd_mul(&capacity,
                    steps,
                    8u))                      ||
         (d_ckd_mul(&mark_bytes,
                    marks,
                    sizeof(*_state->marks)))  ||
         (d_ckd_mul(&best_bytes,
                    pairs,
                    sizeof(*_state->best)))   ||
         (d_ckd_mul(&undo_bytes,
                    capacity,
                    sizeof(*_state->undo)))   ||
         (d_ckd_mul(&choice_bytes,
                    capacity,
                    sizeof(*_state->choice))) )
    {
        return false;
    }

    _state->undo_capacity   = capacity;
    _state->choice_capacity = capacity;
    _state->marks           = malloc(mark_bytes);
    _state->best            = malloc(best_bytes);
    _state->undo            = malloc(undo_bytes);
    _state->choice          = malloc(choice_bytes);

    // all or nothing: a pass with one buffer short does not start
    if ( (!_state->marks)  ||
         (!_state->best)   ||
         (!_state->undo)   ||
         (!_state->choice) )
    {
        free(_state->marks);
        free(_state->best);
        free(_state->undo);
        free(_state->choice);
        memset(_state,
               0,
               sizeof(*_state));

        return false;
    }

    return true;
}

/**
 * @brief Writes the winning parse's groups into the caller's array; a group
 *        that took no part keeps its absent marker.
 *
 * @param[in]  _regex       the compiled pattern.
 * @param[in]  _state       the capture pass, holding the winning marks.
 * @param[out] _out_groups  the caller's array.
 * @param[in]  _count       its length.
 */
static
void
d_internal_capture_report(
    const struct dj_regex*                  _regex,
    const struct dj_internal_capture_state* _state,
    struct dj_regex_match*                  _out_groups,
    size_t                                  _count
)
{
    const size_t reported = (_count < (_regex->group_count + 1u))
                          ? _count
                          : (_regex->group_count + 1u);

    for (size_t group = 0; group < reported; ++group)
    {
        const size_t group_start = _state->best[group * 2u];
        const size_t group_end   = _state->best[(group * 2u) + 1u];

        // a group that did not participate keeps its absent marker
        if ( (group_start == D_REGEX_NO_MATCH) ||
             (group_end == D_REGEX_NO_MATCH) )
        {
            continue;
        }

        _out_groups[group].start  = group_start;
        _out_groups[group].length = group_end - group_start;
    }

    return;
}

/**
 * @brief Assigns a window's groups by the backtracking pass, for a pattern
 *        GNU's walk cannot take, and writes them into the caller's array.
 *
 * @param[in,out] _regex       the compiled pattern.
 * @param[in]     _text        the subject.
 * @param[in]     _length      the subject's length.
 * @param[in]     _start       the window's start.
 * @param[in]     _end         its end.
 * @param[out]    _out_groups  the caller's array.
 * @param[in]     _count       its length.
 * @return D_REGEX_OK; D_REGEX_ERR_MEMORY when the pass's buffers cannot be
 *         had; or D_REGEX_ERR_BUDGET when its budget ran out.
 */
static
enum dj_regex_status
d_internal_capture_groups(
    struct dj_regex*       _regex,
    const char*            _text,
    size_t                 _length,
    size_t                 _start,
    size_t                 _end,
    struct dj_regex_match* _out_groups,
    size_t                 _count
)
{
    struct dj_internal_capture_state state = {0};

    memset(&state,
           0,
           sizeof(state));

    // abandon the pass when any buffer could not be held
    if (!d_internal_capture_state_new(&state,
                                      _regex,
                                      _end - _start))
    {
        return D_REGEX_ERR_MEMORY;
    }

    const enum dj_regex_status status = d_internal_capture(_regex,
                                                           &state,
                                                           _text,
                                                           _length,
                                                           _start,
                                                           _end);

    // transcribe the winning assignment into the caller's array
    if (status == D_REGEX_OK)
    {
        d_internal_capture_report(_regex,
                                  &state,
                                  _out_groups,
                                  _count);
    }

    free(state.marks);
    free(state.best);
    free(state.undo);
    free(state.choice);

    return status;
}

/*
d_regex_search_groups
  Locates a match and reports the extent of each capturing group.
  Long as the window is fixed, the groups found in it and the buffers both
passes share freed, each a few lines.
NOTE:
  The simulation fixes the overall extent first, so the groups only divide
  one window.  GNU regex's walk divides it, as gawk's matcher would; where
  GNU's automaton has no path through it - a window GNU's own matcher would
  not report - or the pattern has no automaton, the backtracking pass does.
  Index zero is the whole match; a group that did not participate reports a
  start of D_REGEX_NO_MATCH.  A return of D_REGEX_OK with a group-zero start
  of D_REGEX_NO_MATCH means the pattern did not match, which is distinct from
  the error statuses.
CAUTION:
  A pattern too large for the walk's automaton may exhaust
  D_REGEX_BACKTRACK_MAX and report D_REGEX_ERR_BUDGET even though the fast
  path found a match.  The fast path is unaffected.
*/
enum dj_regex_status
d_regex_search_groups(
    struct dj_regex*       _regex,
    const char*            _text,
    size_t                 _length,
    size_t                 _from,
    struct dj_regex_match* _out_groups,
    size_t                 _count
)
{
    // parameter validation first
    if ( (!_regex)          ||
         ( (!_text) &&
           (_length > 0) )  ||
         (!_out_groups)     ||
         (_count == 0)      ||
         (_from > _length) )
    {
        return D_REGEX_ERR_SYNTAX;
    }

    // every entry begins absent, so a short array still reads correctly
    for (size_t entry = 0; entry < _count; ++entry)
    {
        _out_groups[entry].start  = D_REGEX_NO_MATCH;
        _out_groups[entry].length = 0;
    }

    size_t start  = 0;
    size_t extent = 0;

    // the simulation fixes the window before any parse of it is considered
    if (!d_internal_run(_regex,
                        _text,
                        _length,
                        _from,
                        false,
                        &start,
                        &extent))
    {
        return D_REGEX_OK;
    }

    _out_groups[0].start  = start;
    _out_groups[0].length = extent;

    // a pattern without groups needs no second pass
    if (_regex->group_count == 0)
    {
        return D_REGEX_OK;
    }

    const enum dj_internal_step walked =
        (_regex->walk) ? d_internal_walk_groups(_regex,
                                                _text,
                                                _length,
                                                start,
                                                start + extent,
                                                _out_groups,
                                                _count)
                       : D_INTERNAL_STEP_FAIL;

    // GNU's walk assigns the groups wherever its automaton has a path
    if (walked != D_INTERNAL_STEP_FAIL)
    {
        return (walked == D_INTERNAL_STEP_DONE) ? D_REGEX_OK
                                                : D_REGEX_ERR_MEMORY;
    }

    return d_internal_capture_groups(_regex,
                                     _text,
                                     _length,
                                     start,
                                     start + extent,
                                     _out_groups,
                                     _count);
}

/*
d_regex_program_size
  Returns the instruction count of a compiled pattern.
*/
size_t
d_regex_program_size(
    const struct dj_regex* _regex
)
{
    // parameter validation first
    if (!_regex)
    {
        return 0;
    }

    return _regex->program_count;
}
