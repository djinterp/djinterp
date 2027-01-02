/*******************************************************************************
* djinterp [tools]                                                    dexplain.c
*
*   Definitions for the non-inline declarations in dexplain.h.
*     The explanation is built in four passes over what dawk itself reads:
* the scanner's tokens, and the comments between them; the parser's tree,
* every node of it placed in the source; the names the program uses, each
* settled as a variable, an array, a parameter or a function; and the items,
* a group for each rule and function, a statement for each action and an
* expression for each value in one. Each token is then said by what it is
* and by the innermost item holding it, which is what makes `>` "greater
* than" in a condition and "write to the file" after print.
*     The words are built, never looked up whole: a statement's sentence is
* its verb and its values' phrases, a value's phrase its operator's words and
* its operands' phrases, so whatever the program nests reads as it nests.
* Nothing here guesses: an idiom - counting, a running total, the first time
* a key is seen - is named only where the tree is exactly that idiom, and a
* host function is said in its extension's own words (dexplain_hosts.h,
* written from the extensions' sources).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/tools/dawk/dexplain.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.03
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "../../../../inc/djinterp/tools/dawk/dexplain.h"  // corresponding header
// std
#include <math.h>    // floor, fabs
#include <stdarg.h>  // va_list, va_start, va_copy, va_end
#include <stdio.h>   // snprintf, vsnprintf
#include <stdlib.h>  // malloc, realloc, free, strtoul
#include <string.h>  // memcpy, memcmp, strcmp, strlen, strncmp, strstr
// djinterp
#include "../../../../inc/djinterp/tools/dawk/dparse.h"  // d_awk_parse
#include "./dexplain_hosts.h"                            // host functions
#include "./dstack.h"                                    // dj_internal_stack


//==============================================================================
// 1.  INTERNAL TYPES
//==============================================================================

// 1.1    Text
//------------------------------------------------------------------------------
// 1.1.1
// dj_internal_text
//   struct: a growing text.  `failed` latches when memory runs out, so a
//   sentence built of many puts is checked once, at the end.
struct dj_internal_text
{
    char*  data;
    size_t length;
    size_t capacity;
    bool   failed;
};

// 1.2    Names
//------------------------------------------------------------------------------
// 1.2.1
// dj_internal_symbol
//   struct: a name the program uses, and what it was settled as.  A
//   parameter is its function's own, so the same name in two functions is
//   two symbols, told apart by `function`.
struct dj_internal_symbol
{
    char*            name;
    enum dj_awk_role role;
    size_t           function;
    size_t           first_set;
    size_t           first_used;
    size_t           sets;
    size_t           uses;
};

// 1.3    The explanation
//------------------------------------------------------------------------------
// 1.3.1
// dj_awk_explanation
//   struct: the source and its line index; the program as parsed, or the
//   error; the tokens, the items and the node each item was made from; the
//   names; every string the explanation hands out; the extensions it needs
//   and its notes.
struct dj_awk_explanation
{
    char*                          source;
    size_t                         length;
    size_t*                        line_starts;
    size_t                         line_count;
    struct dj_awk_program*         program;

    char*                          error;
    char*                          error_plain;
    size_t                         error_line;
    size_t                         error_column;

    struct dj_awk_explained_token* tokens;
    size_t                         token_count;
    size_t                         token_capacity;

    struct dj_awk_explained_item*  items;
    const struct dj_awk_node**     item_nodes;
    size_t                         item_count;
    size_t                         item_capacity;

    struct dj_internal_symbol*     symbols;
    size_t                         symbol_count;
    size_t                         symbol_capacity;
    size_t                         function_now;

    char**                         strings;
    size_t                         string_count;
    size_t                         string_capacity;

    const char*                    needs[16];
    size_t                         need_count;
    const char*                    notes[16];
    size_t                         note_count;

    bool                           reads_input;
    bool                           records;     // RS is set: "record"
    bool                           failed;

    struct dj_internal_stack       stack;       // what saying it may use
};

// 1.4    Words
//------------------------------------------------------------------------------
// 1.4.1
// dj_internal_word
//   struct: a name and what is said of it: a short summary and a detail.
struct dj_internal_word
{
    const char* name;
    const char* summary;
    const char* detail;
};


//==============================================================================
// 2.  TEXT
//==============================================================================

/**
 * @brief Appends bytes to a text.
 *
 * @param[in,out] _t       the text.
 * @param[in]     _bytes   what to append; need not be terminated.
 * @param[in]     _length  how many bytes.
 */
static
void
d_internal_put_n(
    struct dj_internal_text* _t,
    const char*              _bytes,
    size_t                   _length
)
{
    // a text that failed once takes nothing more
    if ( (_t->failed) ||
         (!_bytes) )
    {
        return;
    }

    // a length the text could not hold, with its terminator, fails it
    if (_length > ((size_t)-1 - _t->length - 1u))
    {
        _t->failed = true;

        return;
    }

    const size_t needed = _t->length + _length + 1u;

    // grow, keeping room for the terminator
    if (needed > _t->capacity)
    {
        size_t capacity = (_t->capacity == 0u) ? 64u : _t->capacity;

        // doubling stops short of wrapping: past half, the need is taken
        while (capacity < needed)
        {
            capacity = (capacity > ((size_t)-1 / 2u)) ? needed
                                                      : (capacity * 2u);
        }

        char* const grown = realloc(_t->data,
                                    capacity);

        // a text that cannot grow is marked, not truncated silently
        if (!grown)
        {
            _t->failed = true;

            return;
        }

        _t->data     = grown;
        _t->capacity = capacity;
    }

    memcpy(&_t->data[_t->length],
           _bytes,
           _length);
    _t->length               += _length;
    _t->data[_t->length]     = '\0';

    return;
}

/**
 * @brief Appends a terminated string to a text.
 *
 * @param[in,out] _t     the text being built.
 * @param[in]     _text  the text.
 */
static
void
d_internal_put(
    struct dj_internal_text* _t,
    const char*              _text
)
{
    // nothing to put is nothing put
    if (_text)
    {
        d_internal_put_n(_t,
                         _text,
                         strlen(_text));
    }

    return;
}

/**
 * @brief Appends formatted text to a text.
 *
 * @param[in,out] _t       the text being built.
 * @param[in]     _format  the format, as printf takes it, and its values.
 */
static
void
d_internal_putf(
    struct dj_internal_text* _t,
    const char*              _format,
    ...
)
{
    char    small[256] = {0};
    va_list args;

    va_start(args,
             _format);
    const int needed = vsnprintf(small,
                                 sizeof(small),
                                 _format,
                                 args);
    va_end(args);

    // a format that fails puts nothing
    if (needed < 0)
    {
        return;
    }

    // what fits the small buffer goes in at once
    if ((size_t)needed < sizeof(small))
    {
        d_internal_put_n(_t,
                         small,
                         (size_t)needed);

        return;
    }

    char* const large = malloc((size_t)needed + 1u);

    // a text that cannot hold the line is marked
    if (!large)
    {
        _t->failed = true;

        return;
    }

    va_start(args,
             _format);
    (void)vsnprintf(large,
                    (size_t)needed + 1u,
                    _format,
                    args);
    va_end(args);

    d_internal_put_n(_t,
                     large,
                     (size_t)needed);
    free(large);

    return;
}

/**
 * @brief Releases a text's bytes.
 *
 * @param[in,out] _t  the text being built.
 */
static
void
d_internal_text_free(
    struct dj_internal_text* _t
)
{
    free(_t->data);
    _t->data     = NULL;
    _t->length   = 0u;
    _t->capacity = 0u;

    return;
}

/**
 * @brief Capitalises a text's first letter, for a phrase that begins a
 *        sentence.
 *
 * @param[in,out] _t  the text being built.
 */
static
void
d_internal_upper_first(
    struct dj_internal_text* _t
)
{
    // an empty text has no first letter
    if ( (_t->data)            &&
         (_t->length > 0u)     &&
         (_t->data[0] >= 'a')  &&
         (_t->data[0] <= 'z') )
    {
        _t->data[0] = (char)(_t->data[0] - 'a' + 'A');
    }

    return;
}

/**
 * @brief Takes a text's bytes into the explanation, which owns them from now
 *        on.
 *
 * @param[in,out] _ex  the explanation.
 * @param[in,out] _t   the text; emptied.
 * @return The kept string, or "" when memory ran out (and the explanation is
 *         marked).
 */
static
const char*
d_internal_keep(
    struct dj_awk_explanation* _ex,
    struct dj_internal_text*   _t
)
{
    // a text that failed, or one with nothing in it, keeps nothing
    if ( (_t->failed) ||
         (!_t->data) )
    {
        _ex->failed = ( (_ex->failed) ||
                        (_t->failed) );
        d_internal_text_free(_t);

        return "";
    }

    // grow the list of strings when it is full
    if (_ex->string_count == _ex->string_capacity)
    {
        const size_t capacity = (_ex->string_capacity == 0u)
                                  ? 64u
                                  : (_ex->string_capacity * 2u);
        char** const grown    = realloc(_ex->strings,
                                        capacity * sizeof(*grown));

        // the string cannot be kept, so the explanation is incomplete
        if (!grown)
        {
            _ex->failed = true;
            d_internal_text_free(_t);

            return "";
        }

        _ex->strings         = grown;
        _ex->string_capacity = capacity;
    }

    _ex->strings[_ex->string_count++] = _t->data;
    _t->data     = NULL;
    _t->length   = 0u;
    _t->capacity = 0u;

    return _ex->strings[_ex->string_count - 1u];
}


//==============================================================================
// 3.  WORDS
//==============================================================================
// what is said of the language's own names: its keywords, its builtin
// functions and its special variables.  These are the explainer's words,
// written for someone who has never written a program.

// 3.1    Keywords
//------------------------------------------------------------------------------
static const struct dj_internal_word dj_internal_keywords[] =
{
    { "BEGIN", "BEGIN: before any input is read",
      "A rule headed BEGIN runs once, before dawk reads the first line of "
      "input. It is where a program sets things up: the field separator, a "
      "heading to print, a counter to start from." },
    { "END", "END: after the last line has been read",
      "A rule headed END runs once, after every line of input has been read "
      "and every other rule has had its turn. It is where a program prints "
      "totals and summaries. NR still holds the number of the last line." },
    { "function", "function: defines a helper",
      "Defines a function: a named set of statements the rest of the "
      "program can run by writing its name with values in parentheses. "
      "Names in the parentheses after it are its parameters; ones the "
      "callers never fill in serve as its own working variables." },
    { "if", "if: only when a condition holds",
      "The statement after it runs only when the condition in parentheses "
      "is true: a number other than 0, or text that is not empty. An else "
      "after it says what to do otherwise." },
    { "else", "else: otherwise",
      "What follows runs when the if before it found its condition false." },
    { "while", "while: repeat as long as a condition holds",
      "Checks the condition in parentheses and, while it is true, runs the "
      "statement after it again and again. If it is false the first time, "
      "the statement never runs." },
    { "for", "for: repeat, counting or going through an array",
      "for (start; condition; step) runs start once, then repeats the "
      "statement after it while the condition holds, doing step after each "
      "round. for (key in array) runs it once for each key of the array, in "
      "no particular order." },
    { "do", "do: run, then repeat while a condition holds",
      "Runs the statement after it once, then checks the condition after "
      "while and repeats while it is true: unlike while, it always runs at "
      "least once." },
    { "break", "break: leave the loop",
      "Stops the innermost loop at once; the program goes on after it." },
    { "continue", "continue: next round of the loop",
      "Skips the rest of this round of the innermost loop and starts the "
      "next one." },
    { "next", "next: on to the next line",
      "Stops working on the current line: no further statement or rule runs "
      "for it, and dawk reads the next line and starts again from the first "
      "rule." },
    { "nextfile", "nextfile: on to the next file",
      "Stops reading the current input file; dawk goes on with the next "
      "file given, from its first line." },
    { "exit", "exit: stop",
      "Stops the program. Outside END, the END rules still run before it "
      "ends; in END it ends at once. A number after exit is the status the "
      "program ends with: 0 means all is well." },
    { "return", "return: give back a result",
      "Ends the function it is in. The value after it, if any, is the "
      "function's result, which the call stands for where it was made." },
    { "delete", "delete: remove from an array",
      "delete a[key] removes that one key and its value from the array a; "
      "delete a, with no key, empties the whole array." },
    { "in", "in: a key of an array",
      "(key in a) is true when the array a holds that key, without adding "
      "it; for (key in a) goes through every key a holds." },
    { "print", "print: write out",
      "Writes its values, with the output field separator (OFS, a space "
      "unless changed) between them and the output record separator (ORS, "
      "a new line) after them. With no values it writes the whole line." },
    { "printf", "printf: write out, formatted",
      "Writes its values laid out by the format, the first value: each % in "
      "the format takes the next value. printf adds no new line of its own: "
      "a format ends with \\n to end the line." },
    { "getline", "getline: read a line now",
      "Reads a line at once, instead of waiting for the next rule round: "
      "the next line of the input, or of a file after <, or of a command's "
      "output before |. It gives 1 for a line read, 0 at the end, and -1 "
      "when the file cannot be read." }
};

// 3.2    Builtin functions
//------------------------------------------------------------------------------
static const struct dj_internal_word dj_internal_builtins[] =
{
    { "length", "length: how many characters",
      "length(text) is the number of characters in the text; length alone, "
      "or length(), is the length of the whole line. Given an array, it is "
      "how many keys the array holds." },
    { "substr", "substr: part of a text",
      "substr(text, start, count) is count characters of the text from "
      "character number start, the first being 1; without count, the rest "
      "of the text from start." },
    { "index", "index: where a text appears",
      "index(text, find) is the position at which find first appears in "
      "text, counting from 1, or 0 when it does not appear." },
    { "split", "split: break a text into an array",
      "split(text, a, separator) breaks the text at each separator and puts "
      "the pieces in the array a, under the keys 1, 2, 3, ...; it gives the "
      "number of pieces. Without a separator it splits as fields are split, "
      "by FS." },
    { "sub", "sub: replace the first match",
      "sub(pattern, replacement, target) replaces the first part of the "
      "target that matches the pattern with the replacement, and gives 1 if "
      "it replaced something, 0 if not. Without a target it works on the "
      "whole line. An & in the replacement stands for what was matched." },
    { "gsub", "gsub: replace every match",
      "gsub(pattern, replacement, target) replaces every part of the target "
      "that matches the pattern, and gives how many it replaced. Without a "
      "target it works on the whole line. An & in the replacement stands "
      "for what was matched." },
    { "match", "match: find a pattern",
      "match(text, pattern) gives the position where the pattern first "
      "matches in the text, or 0, and sets RSTART to that position and "
      "RLENGTH to the length of the match (-1 when there is none)." },
    { "sprintf", "sprintf: format as text",
      "sprintf(format, values...) lays the values out by the format, as "
      "printf would, and gives the result as text instead of writing it." },
    { "sin", "sin: sine", "sin(x) is the sine of x, an angle in radians." },
    { "cos", "cos: cosine",
      "cos(x) is the cosine of x, an angle in radians." },
    { "atan2", "atan2: angle",
      "atan2(y, x) is the angle, in radians, of the point (x, y) from the "
      "x axis: between -pi and pi." },
    { "exp", "exp: e to the power", "exp(x) is e raised to the power x." },
    { "log", "log: natural logarithm",
      "log(x) is the natural logarithm of x." },
    { "sqrt", "sqrt: square root", "sqrt(x) is the square root of x." },
    { "int", "int: whole-number part",
      "int(x) is x with any fraction dropped, toward zero: int(3.9) is 3 "
      "and int(-3.9) is -3." },
    { "rand", "rand: a random number",
      "rand() is a random number from 0 up to, but not including, 1. The "
      "same numbers come every run unless srand() is called first." },
    { "srand", "srand: start the random numbers",
      "srand(seed) starts rand()'s numbers from the seed; srand() with no "
      "seed uses the time of day, so each run differs. It gives the seed "
      "used before." },
    { "tolower", "tolower: in small letters",
      "tolower(text) is the text with every capital letter made small." },
    { "toupper", "toupper: in capitals",
      "toupper(text) is the text with every small letter made a capital." },
    { "system", "system: run a command",
      "system(command) runs the command as a shell would and gives its exit "
      "status; its output goes straight out, not through the program." },
    { "close", "close: close a file or command",
      "close(name) closes the file or command the program opened under that "
      "name, so the next write starts it afresh, or the next read starts "
      "again from its first line." },
    { "fflush", "fflush: write out now",
      "fflush() writes out at once whatever is waiting to be written; "
      "fflush(name), what is waiting for that file or command." }
};

// 3.3    Special variables
//------------------------------------------------------------------------------
static const struct dj_internal_word dj_internal_specials[] =
{
    { "NR", "NR: the line number",
      "How many lines have been read so far, across every input file: while "
      "a line is being worked on, its number. In END, the total." },
    { "NF", "NF: how many fields",
      "How many fields the current line has. $NF is therefore the last "
      "field. Setting NF shortens or lengthens the line." },
    { "FNR", "FNR: the line number in this file",
      "Like NR, but counted from 1 again in each input file." },
    { "FS", "FS: the field separator",
      "What splits each line into fields. A single space, the default, "
      "means any run of spaces and tabs, ignoring them at the ends; any "
      "other single character splits at each one; anything longer is a "
      "pattern. Set in BEGIN, it applies from the first line." },
    { "OFS", "OFS: the output field separator",
      "What print writes between its values, and what joins fields when a "
      "field is changed. A space unless set." },
    { "ORS", "ORS: the output record separator",
      "What print writes after its values: a new line unless set." },
    { "RS", "RS: the record separator",
      "What splits the input into records. A new line, the default, makes "
      "each line a record; an empty RS makes each paragraph one." },
    { "FILENAME", "FILENAME: the input file's name",
      "The name of the file being read now; empty in BEGIN." },
    { "SUBSEP", "SUBSEP: the key separator",
      "What joins the parts of a key written with commas, a[i, j]: a "
      "character no text normally holds." },
    { "RSTART", "RSTART: where match() found its pattern",
      "The position at which the last match() call found its pattern, or 0." },
    { "RLENGTH", "RLENGTH: how long match()'s match was",
      "The length of what the last match() call matched, or -1 for none." },
    { "CONVFMT", "CONVFMT: how numbers become text",
      "The format a number with a fraction is turned into text with, %.6g "
      "unless set: six significant digits." },
    { "OFMT", "OFMT: how print writes numbers",
      "The format print writes a number with a fraction in, %.6g unless set." },
    { "ENVIRON", "ENVIRON: the environment",
      "An array of the environment's variables: ENVIRON[\"HOME\"] is the "
      "home directory." },
    { "ARGC", "ARGC: how many arguments",
      "How many entries ARGV has: the program's name and each operand." },
    { "ARGV", "ARGV: the arguments",
      "An array of the command line's operands: the files to read and "
      "name=value assignments, from ARGV[1]; ARGV[0] is the program's name." }
};

/**
 * @brief The word a table holds for a name, or NULL.
 *
 * @param[in] _table  the table.
 * @param[in] _count  how many there are.
 * @param[in] _name   the name.
 * @return the word; NULL when the table has none for the name.
 */
static
const struct dj_internal_word*
d_internal_word_of(
    const struct dj_internal_word* _table,
    size_t                         _count,
    const char*                    _name
)
{
    for (size_t at = 0u; at < _count; ++at)
    {
        // names are matched exactly
        if (strcmp(_table[at].name,
                   _name) == 0)
        {
            return &_table[at];
        }
    }

    return NULL;
}

// D_INTERNAL_COUNT_OF
//   macro: how many elements the array `_array` holds.  A macro, as only the
//   array itself, not a pointer it decays to, knows its size.
#define D_INTERNAL_COUNT_OF(_array) (sizeof(_array) / sizeof((_array)[0]))

/**
 * @brief What is said of a special variable, or NULL for any other name.
 *
 * @param[in] _name  the name.
 * @return the word; NULL for any other name.
 */
static
const struct dj_internal_word*
d_internal_special(
    const char* _name
)
{
    return d_internal_word_of(dj_internal_specials,
                              D_INTERNAL_COUNT_OF(dj_internal_specials),
                              _name);
}

/**
 * @brief An extension's host function of that name, or NULL.
 *
 * @param[in] _name  the name.
 * @return the function; NULL when no extension has one of that name.
 */
static
const struct dj_internal_host_doc*
d_internal_host_doc_of(
    const char* _name
)
{
    for (size_t at = 0u; at < D_INTERNAL_COUNT_OF(dj_internal_host_docs); ++at)
    {
        // host functions are matched by name exactly
        if (strcmp(dj_internal_host_docs[at].name,
                   _name) == 0)
        {
            return &dj_internal_host_docs[at];
        }
    }

    return NULL;
}

// 3.4    Names for the machine
//------------------------------------------------------------------------------
static const char* const dj_internal_role_names[D_AWK_ROLE_COUNT] =
{
    "keyword", "special-pattern", "builtin-function", "host-function",
    "user-function", "unknown-function", "special-variable", "variable",
    "array", "parameter", "local", "field", "number", "string", "regex",
    "operator", "assignment", "redirection", "punctuation", "terminator",
    "comment"
};

/*
d_awk_role_name
  The stable name of a role, as JSON gives it.
*/
const char*
d_awk_role_name(
    enum dj_awk_role _role
)
{
    return ( ((int)_role >= 0) &&
             (_role < D_AWK_ROLE_COUNT) )
               ? dj_internal_role_names[_role]
               : "unknown";
}

/*
d_awk_explain_level_name
  The stable name of a level.
*/
const char*
d_awk_explain_level_name(
    enum dj_awk_explain_level _level
)
{
    switch (_level)
    {
        case D_AWK_EXPLAIN_GROUP:      return "group";
        case D_AWK_EXPLAIN_STATEMENT:  return "statement";
        case D_AWK_EXPLAIN_EXPRESSION: return "expression";
        default:                       return "unknown";
    }
}

/*
d_awk_explain_stage_name
  The stable name of a stage.
*/
const char*
d_awk_explain_stage_name(
    enum dj_awk_explain_stage _stage
)
{
    switch (_stage)
    {
        case D_AWK_STAGE_BEFORE: return "before";
        case D_AWK_STAGE_EACH:   return "each";
        case D_AWK_STAGE_AFTER:  return "after";
        case D_AWK_STAGE_HELPER: return "helper";
        default:                 return "unknown";
    }
}


//==============================================================================
// 4.  PLACES
//==============================================================================

/**
 * @brief The byte a line and column name, as the parser computes it: the
 *        scanner counts both from 1, columns in bytes.
 *
 * @param[in] _ex      the explanation being built.
 * @param[in] _line    the line's number.
 * @param[in] _column  the column, counted from 1.
 * @return the offset; the source's length for a place past its end.
 */
static
size_t
d_internal_offset(
    const struct dj_awk_explanation* _ex,
    size_t                           _line,
    size_t                           _column
)
{
    // a place outside what was indexed is the end of the source
    if ( (_line == 0u) ||
         (_line > _ex->line_count) )
    {
        return _ex->length;
    }

    const size_t at = _ex->line_starts[_line - 1u] +
                      ((_column > 0u) ? (_column - 1u) : 0u);

    return (at < _ex->length) ? at : _ex->length;
}

/**
 * @brief The line and column of a byte.
 *
 * @param[in]     _ex      the explanation being built.
 * @param[in]     _offset  the offset.
 * @param[in,out] _line    the line.
 * @param[in,out] _column  the column.
 */
static
void
d_internal_place_of(
    const struct dj_awk_explanation* _ex,
    size_t                           _offset,
    size_t*                          _line,
    size_t*                          _column
)
{
    size_t low  = 0u;
    size_t high = _ex->line_count;

    // the last line beginning at or before the byte
    while ((low + 1u) < high)
    {
        const size_t middle = low + ((high - low) / 2u);

        if (_ex->line_starts[middle] <= _offset)
        {
            low = middle;
        }
        else
        {
            high = middle;
        }
    }

    *_line   = low + 1u;
    *_column = (_offset - _ex->line_starts[low]) + 1u;

    return;
}


//==============================================================================
// 5.  TOKENS
//==============================================================================

/**
 * @brief Appends a token, its role and words to come.
 *
 * @param[in,out] _ex     the explanation being built.
 * @param[in]     _kind   the kind.
 * @param[in]     _role   what the token does in the program.
 * @param[in]     _start  the offset where it starts.
 * @param[in]     _end    the offset where it ends.
 * @return true when added; false when the token list cannot grow.
 */
static
bool
d_internal_add_token(
    struct dj_awk_explanation* _ex,
    enum dj_awk_token_kind     _kind,
    enum dj_awk_role           _role,
    size_t                     _start,
    size_t                     _end
)
{
    // grow the token list when it is full
    if (_ex->token_count == _ex->token_capacity)
    {
        const size_t capacity = (_ex->token_capacity == 0u)
                                  ? 128u
                                  : (_ex->token_capacity * 2u);
        struct dj_awk_explained_token* const grown =
            realloc(_ex->tokens,
                    capacity * sizeof(*grown));

        // a token that cannot be held fails the explanation
        if (!grown)
        {
            _ex->failed = true;

            return false;
        }

        _ex->tokens         = grown;
        _ex->token_capacity = capacity;
    }

    struct dj_awk_explained_token* const token =
        &_ex->tokens[_ex->token_count++];

    token->kind    = _kind;
    token->role    = _role;
    token->start   = _start;
    token->end     = _end;
    token->item    = D_AWK_EXPLAIN_NONE;
    token->summary = "";
    token->detail  = "";
    d_internal_place_of(_ex,
                        _start,
                        &token->line,
                        &token->column);

    return true;
}

/**
 * @brief Adds the comments in a stretch of the source the scanner skipped: each
 *        # there that is not inside a token runs to the end of its line.
 *
 * @param[in,out] _ex    the explanation being built.
 * @param[in]     _from  the offset to start from.
 * @param[in]     _to    the offset the stretch ends at.
 */
static
void
d_internal_comments_between(
    struct dj_awk_explanation* _ex,
    size_t                     _from,
    size_t                     _to
)
{
    size_t at = _from;

    while (at < _to)
    {
        // a comment begins at a # the scanner did not read as a token
        if (_ex->source[at] == '#')
        {
            size_t end = at;

            while ( (end < _ex->length)         &&
                    (_ex->source[end] != '\n')  &&
                    (_ex->source[end] != '\r') )
            {
                end++;
            }

            (void)d_internal_add_token(_ex,
                                       D_AWK_TOK_EOF,
                                       D_AWK_ROLE_COMMENT,
                                       at,
                                       end);
            at = end;

            continue;
        }

        at++;
    }

    return;
}

/**
 * @brief Reads every token the scanner gives, placed by where it began and
 *        where the scanner stopped, and every comment between them.
 *
 * @param[in,out] _ex  the explanation being built.
 *
 * A scanning error stops the reading where it is; the parser reports it.
 */
static
void
d_internal_scan(
    struct dj_awk_explanation* _ex
)
{
    struct dj_awk_lexer* const lexer = d_awk_lexer_new(_ex->source,
                                                       _ex->length,
                                                       "-");
    struct dj_awk_token        token = {0};
    size_t                     after = 0u;

    // a scanner that cannot be made reads nothing
    if (!lexer)
    {
        _ex->failed = true;

        return;
    }

    while (d_awk_lexer_next(lexer,
                            &token))
    {
        const size_t start = d_internal_offset(_ex,
                                               token.line,
                                               token.column);
        const size_t end   = d_internal_offset(_ex,
                                               d_awk_lexer_line(lexer),
                                               d_awk_lexer_column(lexer));

        d_internal_comments_between(_ex,
                                    after,
                                    start);

        // a newline the grammar needed ends a statement; its role says so
        if (!d_internal_add_token(_ex,
                                  token.kind,
                                  (token.kind == D_AWK_TOK_NEWLINE)
                                      ? D_AWK_ROLE_TERMINATOR
                                      : D_AWK_ROLE_PUNCTUATION,
                                  start,
                                  end))
        {
            break;
        }

        after = end;
    }

    // what is left after the last token may still hold a comment
    if (!d_awk_lexer_error(lexer))
    {
        d_internal_comments_between(_ex,
                                    after,
                                    _ex->length);
    }

    d_awk_lexer_free(lexer);

    return;
}


//==============================================================================
// 6.  NAMES
//==============================================================================

/**
 * @brief The symbol of a name, in a function or global, made on first asking.
 *
 * @param[in,out] _ex        the explanation.
 * @param[in]     _name      the name.
 * @param[in]     _function  the function whose parameter it may be, or
 *                           D_AWK_EXPLAIN_NONE.
 * @return The symbol, or NULL when memory runs out.
 */
static
struct dj_internal_symbol*
d_internal_symbol(
    struct dj_awk_explanation* _ex,
    const char*                _name,
    size_t                     _function
)
{
    // a parameter of the function in question comes first, then a global
    for (size_t pass = 0u; pass < 2u; ++pass)
    {
        const size_t wanted = (pass == 0u) ? _function : D_AWK_EXPLAIN_NONE;

        // the function's own names are asked only inside a function
        if ( (pass == 0u) &&
             (_function == D_AWK_EXPLAIN_NONE) )
        {
            continue;
        }

        for (size_t at = 0u; at < _ex->symbol_count; ++at)
        {
            // a name in another scope is another symbol
            if ( (_ex->symbols[at].function == wanted) &&
                 (strcmp(_ex->symbols[at].name,
                         _name) == 0) )
            {
                return &_ex->symbols[at];
            }
        }
    }

    // grow the list when it is full
    if (_ex->symbol_count == _ex->symbol_capacity)
    {
        const size_t capacity = (_ex->symbol_capacity == 0u)
                                  ? 32u
                                  : (_ex->symbol_capacity * 2u);
        struct dj_internal_symbol* const grown =
            realloc(_ex->symbols,
                    capacity * sizeof(*grown));

        // a name that cannot be held fails the explanation
        if (!grown)
        {
            _ex->failed = true;

            return NULL;
        }

        _ex->symbols         = grown;
        _ex->symbol_capacity = capacity;
    }

    const size_t length = strlen(_name);
    char* const  copy   = malloc(length + 1u);

    // a name that cannot be copied fails the explanation
    if (!copy)
    {
        _ex->failed = true;

        return NULL;
    }

    memcpy(copy,
           _name,
           length + 1u);

    struct dj_internal_symbol* const symbol =
        &_ex->symbols[_ex->symbol_count++];

    symbol->name       = copy;
    symbol->role       = d_internal_special(_name)
                             ? D_AWK_ROLE_SPECIAL_VARIABLE
                             : D_AWK_ROLE_VARIABLE;
    symbol->function   = D_AWK_EXPLAIN_NONE;
    symbol->first_set  = 0u;
    symbol->first_used = 0u;
    symbol->sets       = 0u;
    symbol->uses       = 0u;

    return symbol;
}

/**
 * @brief The index of the program's function of that name, or
 *        D_AWK_EXPLAIN_NONE.
 *
 * @param[in] _ex    the explanation being built.
 * @param[in] _name  the name.
 * @return the function's index; D_AWK_EXPLAIN_NONE when the program has none of
 *         that name.
 */
static
size_t
d_internal_function_index(
    const struct dj_awk_explanation* _ex,
    const char*                      _name
)
{
    // a program that did not parse defines nothing
    if (!_ex->program)
    {
        return D_AWK_EXPLAIN_NONE;
    }

    for (size_t at = 0u; at < _ex->program->function_count; ++at)
    {
        // functions are named exactly
        if (strcmp(_ex->program->functions[at].name,
                   _name) == 0)
        {
            return at;
        }
    }

    return D_AWK_EXPLAIN_NONE;
}

/**
 * @brief The symbol a VAR node names, in the function being walked.
 *
 * @param[in] _ex    the explanation being built.
 * @param[in] _node  the node.
 * @return the symbol; NULL when the node names none.
 */
static
struct dj_internal_symbol*
d_internal_name_of(
    struct dj_awk_explanation* _ex,
    const struct dj_awk_node*  _node
)
{
    // only a name names a symbol
    if ( (!_node)                      ||
         (_node->kind != D_AWK_N_VAR)  ||
         (!_node->text) )
    {
        return NULL;
    }

    return d_internal_symbol(_ex,
                             _node->text,
                             _ex->function_now);
}

/**
 * @brief Settles a name as an array: subscripted, looped over by key, split
 *        into, deleted from, or tested with `in`.
 *
 * @param[in] _ex    the explanation being built.
 * @param[in] _node  the node.
 */
static
void
d_internal_mark_array(
    struct dj_awk_explanation* _ex,
    const struct dj_awk_node*  _node
)
{
    struct dj_internal_symbol* const symbol = d_internal_name_of(_ex,
                                                                 _node);

    // a parameter or a local holds an array as readily; a global becomes one
    if ( (symbol) &&
         (symbol->role == D_AWK_ROLE_VARIABLE) )
    {
        symbol->role = D_AWK_ROLE_ARRAY;
    }

    return;
}

/**
 * @brief Counts a name as set, at a line.
 *
 * @param[in,out] _ex      the explanation being built.
 * @param[in]     _target  the node that is set: a name, or an array element.
 */
static
void
d_internal_mark_set(
    struct dj_awk_explanation* _ex,
    const struct dj_awk_node*  _target
)
{
    // an element is set through its array
    if ( (_target) &&
         (_target->kind == D_AWK_N_INDEX) )
    {
        _target = _target->a;
    }

    struct dj_internal_symbol* const symbol = d_internal_name_of(_ex,
                                                                 _target);

    // only a name counts
    if (!symbol)
    {
        return;
    }

    symbol->sets++;
    symbol->first_set = (symbol->first_set == 0u) ? _target->line
                                                   : symbol->first_set;

    // a program that sets RS reads records, not lines
    if (strcmp(symbol->name,
               "RS") == 0)
    {
        _ex->records = true;
    }

    return;
}

/**
 * @brief Adds a remark about the whole program, once.
 *
 * @param[in,out] _ex    the explanation being built.
 * @param[in]     _note  the remark.
 */
static
void
d_internal_note(
    struct dj_awk_explanation* _ex,
    const char*                _note
)
{
    for (size_t at = 0u; at < _ex->note_count; ++at)
    {
        // a remark made already is not repeated
        if (strcmp(_ex->notes[at],
                   _note) == 0)
        {
            return;
        }
    }

    // the notes are few; a seventeenth is dropped rather than grown for
    if (_ex->note_count < D_INTERNAL_COUNT_OF(_ex->notes))
    {
        _ex->notes[_ex->note_count++] = _note;
    }

    return;
}

/**
 * @brief Adds an extension the program needs, once, in the order first called.
 *
 * @param[in,out] _ex         the explanation being built.
 * @param[in]     _extension  the extension's name.
 */
static
void
d_internal_need(
    struct dj_awk_explanation* _ex,
    const char*                _extension
)
{
    for (size_t at = 0u; at < _ex->need_count; ++at)
    {
        // an extension needed already is not repeated
        if (strcmp(_ex->needs[at],
                   _extension) == 0)
        {
            return;
        }
    }

    // there are fewer extensions than the list holds
    if (_ex->need_count < D_INTERNAL_COUNT_OF(_ex->needs))
    {
        _ex->needs[_ex->need_count++] = _extension;
    }

    return;
}

/**
 * @brief Settles the names one node uses: arrays, what is set and used, the
 *        extensions called, and the remarks the program earns.
 *
 * @param[in,out] _ex    the explanation being built.
 * @param[in]     _node  the node.
 *
 * Long as a dispatch on the node's kind is: each kind that uses or sets a name
 * counts it in a few lines.
 */
static
void
d_internal_settle_node(
    struct dj_awk_explanation* _ex,
    const struct dj_awk_node*  _node
)
{
    switch (_node->kind)
    {
        case D_AWK_N_VAR:
        {
            struct dj_internal_symbol* const symbol = d_internal_name_of(_ex,
                                                                         _node);

            // each use counted, the first remembered
            if (symbol)
            {
                symbol->uses++;
                symbol->first_used = (symbol->first_used == 0u)
                                         ? _node->line
                                         : symbol->first_used;
            }

            break;
        }

        case D_AWK_N_INDEX:
        case D_AWK_N_DELETE:
        case D_AWK_N_DELETE_ALL:
            d_internal_mark_array(_ex,
                                  _node->a);
            break;

        case D_AWK_N_IN:
        case D_AWK_N_FORIN:
            d_internal_mark_array(_ex,
                                  _node->b);
            break;

        case D_AWK_N_ASSIGN:
        case D_AWK_N_PREINCR:
        case D_AWK_N_POSTINCR:
            d_internal_mark_set(_ex,
                                _node->a);
            break;

        case D_AWK_N_GETLINE:
            d_internal_mark_set(_ex,
                                _node->a);

            // a command's output is another program's
            if (_node->op == D_AWK_TOK_PIPE)
            {
                d_internal_note(_ex,
                                "It runs commands: getline reads from "
                                "one.");
            }

            break;

        case D_AWK_N_PRINT:
        case D_AWK_N_PRINTF:
            // a redirection to a command, or to a file
            if (_node->op == D_AWK_TOK_PIPE)
            {
                d_internal_note(_ex,
                                "It runs commands: print sends to "
                                "one.");
            }
            else if ( (_node->op == D_AWK_TOK_GT) ||
                      (_node->op == D_AWK_TOK_APPEND) )
            {
                d_internal_note(_ex,
                                "It writes files.");
            }

            break;

        case D_AWK_N_BUILTIN:
            // split fills its second argument, an array
            if ( (_node->text)           &&
                 (strcmp(_node->text,
                         "split") == 0)  &&
                 (_node->count > 1u) )
            {
                d_internal_mark_array(_ex,
                                      _node->list[1]);
                d_internal_mark_set(_ex,
                                    _node->list[1]);
            }

            // sub and gsub write their third argument back
            if ( (_node->text)              &&
                 ( (strcmp(_node->text,
                           "sub") == 0) ||
                   (strcmp(_node->text,
                           "gsub") == 0) )  &&
                 (_node->count > 2u) )
            {
                d_internal_mark_set(_ex,
                                    _node->list[2]);
            }

            // system runs another program
            if ( (_node->text) &&
                 (strcmp(_node->text,
                         "system") == 0) )
            {
                d_internal_note(_ex,
                                "It runs commands: system() runs one.");
            }

            break;

        case D_AWK_N_CALL:
        {
            const struct dj_internal_host_doc* const host =
                ( (_node->text) &&
                  (d_internal_function_index(_ex,
                                             _node->text) ==
                   D_AWK_EXPLAIN_NONE) )
                    ? d_internal_host_doc_of(_node->text)
                    : NULL;

            // an extension's function needs the extension installed
            if (host)
            {
                d_internal_need(_ex,
                                host->extension);
            }

            break;
        }

        default:
            break;
    }

    return;
}

/**
 * @brief Walks a tree settling every name it uses, a node before what is
 *        beneath it.
 *
 * @note It goes down the first children in a loop, and back up by the node
 *       above each; it calls itself for the others alone.  What the stack has
 *       no room for is left unsettled, as it will be unsaid.
 *
 * @param[in,out] _ex    the explanation being built.
 * @param[in]     _node  the tree; may be NULL.
 */
static
void
d_internal_settle(
    struct dj_awk_explanation* _ex,
    const struct dj_awk_node*  _node
)
{
    // nothing to settle in nothing, or where the stack has no room
    if ( (!_node) ||
         (d_internal_stack_spent(&_ex->stack)) )
    {
        return;
    }

    const struct dj_awk_node* at = _node;

    d_internal_settle_node(_ex,
                           at);

    while (at->a)
    {
        at = at->a;
        d_internal_settle_node(_ex,
                               at);
    }

    for (bool done = false; !done; )
    {
        d_internal_settle(_ex,
                          at->b);
        d_internal_settle(_ex,
                          at->c);
        d_internal_settle(_ex,
                          at->d);

        for (size_t child = 0u; child < at->count; ++child)
        {
            d_internal_settle(_ex,
                              at->list[child]);
        }

        done = (at == _node);
        at   = at->above;
    }

    return;
}

/**
 * @brief Settles every name of the program: each function's parameters first,
 *        as its own, then every rule's and every body's uses.
 *
 * @param[in,out] _ex  the explanation being built.
 */
static
void
d_internal_settle_program(
    struct dj_awk_explanation* _ex
)
{
    const struct dj_awk_program* const program = _ex->program;

    for (size_t f = 0u; f < program->function_count; ++f)
    {
        for (size_t p = 0u; p < program->functions[f].param_count; ++p)
        {
            struct dj_internal_symbol* const symbol =
                d_internal_symbol(_ex,
                                  program->functions[f].params[p],
                                  f);

            // a parameter belongs to its function
            if (symbol)
            {
                symbol->function = f;
                symbol->role     = D_AWK_ROLE_PARAMETER;
            }
        }
    }

    for (size_t r = 0u; r < program->rule_count; ++r)
    {
        _ex->function_now = D_AWK_EXPLAIN_NONE;
        d_internal_settle(_ex,
                          program->rules[r].pattern);
        d_internal_settle(_ex,
                          program->rules[r].pattern_end);
        d_internal_settle(_ex,
                          program->rules[r].action);

        // a rule other than BEGIN reads the input
        if (program->rules[r].kind != D_AWK_RULE_BEGIN)
        {
            _ex->reads_input = true;
        }
    }

    for (size_t f = 0u; f < program->function_count; ++f)
    {
        _ex->function_now = f;
        d_internal_settle(_ex,
                          program->functions[f].body);
    }

    _ex->function_now = D_AWK_EXPLAIN_NONE;

    return;
}


//==============================================================================
// 7.  PHRASES
//==============================================================================
// A value is said as a noun phrase ("field 2", "the total of x and 1"), a
// condition as a clause ("field 2 is greater than 100"), and a statement as
// an instruction ("Add field 2 to total").  Each builds on the others, so the
// three are declared together.

// forward declarations
/**
 * @brief A value as a noun phrase.
 *
 * @param[in]     _ex    the explanation being built.
 * @param[in,out] _t     the text, appended to.
 * @param[in]     _node  the value.
 */
static
void
d_internal_value(
    struct dj_awk_explanation* _ex,
    struct dj_internal_text*   _t,
    const struct dj_awk_node*  _node
);

/**
 * @brief A value as a clause, true or false: "field 3 is greater than 100",
 *        "the line contains "error"".
 *
 * @param[in]     _ex    the explanation being built.
 * @param[in,out] _t     the text, appended to.
 * @param[in]     _node  the value.
 */
static
void
d_internal_condition(
    struct dj_awk_explanation* _ex,
    struct dj_internal_text*   _t,
    const struct dj_awk_node*  _node
);

/**
 * @brief A statement as an instruction.
 *
 * @param[in]     _ex     the explanation being built.
 * @param[in,out] _t      the text, appended to.
 * @param[in]     _node   the statement.
 * @param[in]     _stage  the stage it stands in: before, each, after or a
 *                        helper.
 */
static
void
d_internal_instruction(
    struct dj_awk_explanation* _ex,
    struct dj_internal_text*   _t,
    const struct dj_awk_node*  _node,
    enum dj_awk_explain_stage  _stage
);

/**
 * @brief An item for an expression, its phrase its title, and items for its
 *        parts beneath it.
 *
 * @param[in] _ex            the explanation being built.
 * @param[in] _parent        the parent item's index.
 * @param[in] _node          the expression.
 * @param[in] _as_condition  whether it is read as true or false.
 */
static
void
d_internal_expression_items(
    struct dj_awk_explanation* _ex,
    size_t                     _parent,
    const struct dj_awk_node*  _node,
    bool                       _as_condition
);

/**
 * @brief The items of a statement or of a block's statements, a nested block's
 *        statements counted as its own and the empty statement as none.
 *
 * @note Recursive, as the parser is.
 *
 * @param[in] _ex      the explanation being built.
 * @param[in] _parent  the parent item's index.
 * @param[in] _node    the statement or block.
 */
static
void
d_internal_statement_items(
    struct dj_awk_explanation* _ex,
    size_t                     _parent,
    const struct dj_awk_node*  _node
);

/**
 * @brief "line", or "record" in a program that sets RS.
 *
 * @param[in] _ex  the explanation being built.
 * @return "line" or "record".
 */
static
const char*
d_internal_line_word(
    const struct dj_awk_explanation* _ex
)
{
    return (_ex->records) ? "record" : "line";
}

/**
 * @brief A number as awk would print a whole one, else with up to six
 *        significant digits.
 *
 * @param[in] _t       the text being built.
 * @param[in] _number  the number.
 */
static
void
d_internal_put_number(
    struct dj_internal_text* _t,
    double                   _number
)
{
    // a whole number is written whole
    if ( (floor(_number) == _number) &&
         (fabs(_number) < 1e15) )
    {
        d_internal_putf(_t,
                        "%.0f",
                        _number);
    }
    else
    {
        d_internal_putf(_t,
                        "%.6g",
                        _number);
    }

    return;
}

/**
 * @brief Whether a node is the number literal given.
 *
 * @param[in] _node    the node.
 * @param[in] _number  the number.
 * @return true if so; false otherwise.
 */
static
bool
d_internal_is_number(
    const struct dj_awk_node* _node,
    double                    _number
)
{
    return ( (_node)                          &&
             (_node->kind == D_AWK_N_NUMBER)  &&
             (_node->number == _number) );
}

/**
 * @brief Whether a node is the name given.
 *
 * @param[in] _node  the node.
 * @param[in] _name  the name.
 * @return true if so; false otherwise.
 */
static
bool
d_internal_is_name(
    const struct dj_awk_node* _node,
    const char*               _name
)
{
    return ( (_node)                       &&
             (_node->kind == D_AWK_N_VAR)  &&
             (_node->text)                 &&
             (strcmp(_node->text,
                     _name) == 0) );
}

/**
 * @brief Whether a regular expression's text is plain characters, matched as
 *        they are, so it can be said as text in quotes.
 *
 * @param[in] _text    the text.
 * @param[in] _length  the length of `_text`, in bytes.
 * @return true if so; false otherwise.
 */
static
bool
d_internal_is_plain(
    const char* _text,
    size_t      _length
)
{
    // an empty pattern matches everywhere; it is not plain text
    if (_length == 0u)
    {
        return false;
    }

    for (size_t at = 0u; at < _length; ++at)
    {
        // any operator character makes it a pattern
        if (strchr("\\^$.[]|()*+?{}",
                   _text[at]))
        {
            return false;
        }
    }

    return true;
}

/**
 * @brief Text as the program wrote it, in double quotes: its escapes kept as
 *        written, so "\t" reads as it was typed.
 *
 * @param[in,out] _t       the text being built.
 * @param[in]     _text    the text.
 * @param[in]     _length  the length of `_text`, in bytes.
 */
static
void
d_internal_put_quoted(
    struct dj_internal_text* _t,
    const char*              _text,
    size_t                   _length
)
{
    d_internal_put(_t,
                   "\"");

    for (size_t at = 0u; at < _length; ++at)
    {
        const char ch = _text[at];

        // the characters a reader cannot see are written as their escapes
        switch (ch)
        {
            case '\n': d_internal_put(_t,
                                      "\\n");  break;
            case '\t': d_internal_put(_t,
                                      "\\t");  break;
            case '\r': d_internal_put(_t,
                                      "\\r");  break;
            case '"':  d_internal_put(_t,
                                      "\\\""); break;
            case '\\': d_internal_put(_t,
                                      "\\\\"); break;
            default:   d_internal_put_n(_t,
                                        &ch,
                                        1u); break;
        }
    }

    d_internal_put(_t,
                   "\"");

    return;
}

/**
 * @brief A string literal as a phrase: the few that are one character a reader
 *        might not see are named, the rest quoted.
 *
 * @param[in,out] _t       the text being built.
 * @param[in]     _text    the text.
 * @param[in]     _length  the length of `_text`, in bytes.
 */
static
void
d_internal_put_string(
    struct dj_internal_text* _t,
    const char*              _text,
    size_t                   _length
)
{
    // dj_internal_name_char
    //   struct: a one-character text and what it is called.
    struct dj_internal_name_char
    {
        const char* text;
        const char* name;
    };

    static const struct dj_internal_name_char names[] =
    {
        { " ", "a space" }, { "\t", "a tab" }, { "\n", "a new line" },
        { ",", "a comma" }, { ";", "a semicolon" }, { ":", "a colon" },
        { "|", "a bar (|)" }, { "-", "a dash" }
    };

    // the empty text is nothing at all
    if (_length == 0u)
    {
        d_internal_put(_t,
                       "empty text (\"\")");

        return;
    }

    for (size_t at = 0u;
         ( (_length == 1u) &&
           (at < D_INTERNAL_COUNT_OF(names)) );
         ++at)
    {
        // a character with a name is said by it
        if (names[at].text[0] == _text[0])
        {
            d_internal_put(_t,
                           names[at].name);

            return;
        }
    }

    d_internal_put_quoted(_t,
                          _text,
                          _length);

    return;
}

/**
 * @brief A regular expression as a phrase: plain text in quotes, else the
 *        pattern between slashes.
 *
 * @param[in,out] _t     the text being built.
 * @param[in]     _node  the node.
 */
static
void
d_internal_put_regex(
    struct dj_internal_text*  _t,
    const struct dj_awk_node* _node
)
{
    // plain characters are text to look for
    if (d_internal_is_plain(_node->text,
                            _node->length))
    {
        d_internal_put_quoted(_t,
                              _node->text,
                              _node->length);

        return;
    }

    d_internal_put(_t,
                   "the pattern /");
    d_internal_put_n(_t,
                     _node->text,
                     _node->length);
    d_internal_put(_t,
                   "/");

    return;
}

/**
 * @brief Whether a stretch of a pattern is literal characters, a backslash
 *        before punctuation making it literal too; the characters, unescaped,
 *        into `_out`, which holds `_length` bytes and a terminator.
 *
 * @param[in]  _text    the text.
 * @param[in]  _length  the length of `_text`, in bytes.
 * @param[out] _out     receives the text, terminated.
 * @return true if so; false otherwise.
 */
static
bool
d_internal_regex_literal(
    const char* _text,
    size_t      _length,
    char*       _out
)
{
    size_t used = 0u;

    for (size_t at = 0u; at < _length; ++at)
    {
        // a backslash before punctuation is that punctuation itself
        if ( (_text[at] == '\\')    &&
             ((at + 1u) < _length)  &&
             (strchr("\\^$.[]|()*+?{}/\"",
                     _text[at + 1u])) )
        {
            _out[used++] = _text[++at];

            continue;
        }

        // any other operator makes it a pattern
        if (strchr("\\^$.[]|()*+?{}",
                   _text[at]))
        {
            return false;
        }

        _out[used++] = _text[at];
    }

    _out[used] = '\0';

    return (used > 0u);
}

/**
 * @brief What testing a text against a pattern says, as a verb phrase: contains
 *        "x", starts with "x", ends with "x", is exactly "x", is empty, or
 *        matches the pattern /x/; or, negated, the opposite of each.
 *
 * @param[in,out] _t        the text being built.
 * @param[in]     _node     the node.
 * @param[in]     _negated  whether it is said negated.
 */
static
void
d_internal_regex_test(
    struct dj_internal_text*  _t,
    const struct dj_awk_node* _node,
    bool                      _negated
)
{
    const char* const text   = _node->text;
    const size_t      length = _node->length;
    const bool        first  = ( (length > 0u) &&
                                 (text[0] == '^') );
    const bool        last   = ( (length > (first ? 1u : 0u))  &&
                                 (text[length - 1u] == '$')    &&
                                 ( (length < 2u) ||
                                   (text[length - 2u] != '\\') ) );
    const size_t      inner  = length - (first ? 1u : 0u) - (last ? 1u : 0u);
    char* const       plain  = malloc(inner + 1u);

    // ^$ is an empty text
    if ( (first)  &&
         (last)   &&
         (inner == 0u) )
    {
        d_internal_put(_t,
                       (_negated) ? "is not empty" : "is empty");
        free(plain);

        return;
    }

    // literal characters, anchored or not, are said as text
    if ( (plain) &&
         (d_internal_regex_literal(&text[first ? 1u : 0u],
                                   inner,
                                   plain)) )
    {
        const char* verb = NULL;

        if ( (first) &&
             (last) )
        {
            verb = (_negated) ? "is not exactly " : "is exactly ";
        }
        else if (first)
        {
            verb = (_negated) ? "does not start with " : "starts with ";
        }
        else if (last)
        {
            verb = (_negated) ? "does not end with " : "ends with ";
        }
        else
        {
            verb = (_negated) ? "does not contain " : "contains ";
        }

        d_internal_put(_t,
                       verb);
        d_internal_put_quoted(_t,
                              plain,
                              strlen(plain));
        free(plain);

        return;
    }

    free(plain);
    d_internal_put(_t,
                   (_negated) ? "does not match the pattern /"
                              : "matches the pattern /");
    d_internal_put_n(_t,
                     text,
                     length);
    d_internal_put(_t,
                   "/");

    return;
}

/**
 * @brief Whether a value's phrase needs no parentheses inside another's: a
 *        name, a literal, a field, an element or a call.
 *
 * @param[in] _node  the node.
 * @return true if so; false otherwise.
 */
static
bool
d_internal_is_simple(
    const struct dj_awk_node* _node
)
{
    // nothing is simple enough
    if (!_node)
    {
        return true;
    }

    switch (_node->kind)
    {
        case D_AWK_N_NUMBER:
        case D_AWK_N_STRING:
        case D_AWK_N_REGEX:
        case D_AWK_N_VAR:
        case D_AWK_N_FIELD:
        case D_AWK_N_INDEX:
        case D_AWK_N_CALL:
        case D_AWK_N_BUILTIN:
            return true;

        default:
            return false;
    }
}

/**
 * @brief A value inside another's phrase, in parentheses where it is itself an
 *        operation, so "(x plus 1) times 2" cannot be read two ways.
 *
 * @param[in]     _ex    the explanation being built.
 * @param[in,out] _t     the text being built.
 * @param[in]     _node  the node.
 */
static
void
d_internal_operand(
    struct dj_awk_explanation* _ex,
    struct dj_internal_text*   _t,
    const struct dj_awk_node*  _node
)
{
    const bool wrap = !d_internal_is_simple(_node);

    d_internal_put(_t,
                   wrap ? "(" : "");
    d_internal_value(_ex,
                     _t,
                     _node);
    d_internal_put(_t,
                   wrap ? ")" : "");

    return;
}

/**
 * @brief Values as a list: "a", "a and b", "a, b and c".
 *
 * @param[in]     _ex     the explanation being built.
 * @param[in,out] _t      the text being built.
 * @param[in]     _nodes  the values.
 * @param[in]     _count  how many there are.
 * @param[in]     _and    the word before the last: "and" or "or".
 */
static
void
d_internal_list(
    struct dj_awk_explanation*       _ex,
    struct dj_internal_text*         _t,
    const struct dj_awk_node* const* _nodes,
    size_t                           _count,
    const char*                      _and
)
{
    for (size_t at = 0u; at < _count; ++at)
    {
        // the last joins with "and", every other with a comma
        if (at > 0u)
        {
            d_internal_put(_t,
                           ((at + 1u) == _count) ? _and : ", ");
        }

        // a choice holds a comma of its own, so it is set apart
        if ( (_nodes[at]) &&
             (_nodes[at]->kind == D_AWK_N_TERNARY) )
        {
            d_internal_put(_t,
                           "(");
            d_internal_value(_ex,
                             _t,
                             _nodes[at]);
            d_internal_put(_t,
                           ")");
        }
        else
        {
            d_internal_value(_ex,
                             _t,
                             _nodes[at]);
        }
    }

    return;
}

/**
 * @brief The phrase of the field a FIELD node reads: "the whole line", "the
 *        last field", "field 3", "field number i".
 *
 * @param[in]     _ex    the explanation being built.
 * @param[in,out] _t     the text being built.
 * @param[in]     _node  the FIELD node.
 */
static
void
d_internal_field(
    struct dj_awk_explanation* _ex,
    struct dj_internal_text*   _t,
    const struct dj_awk_node*  _node
)
{
    const struct dj_awk_node* const which = _node->a;

    // $0 is the whole line
    if (d_internal_is_number(which,
                             0.0))
    {
        d_internal_putf(_t,
                        "the whole %s",
                        d_internal_line_word(_ex));
    }
    else if ( (which) &&
              (which->kind == D_AWK_N_NUMBER) )
    {
        d_internal_put(_t,
                       "field ");
        d_internal_put_number(_t,
                              which->number);
    }
    else if (d_internal_is_name(which,
                                "NF"))
    {
        d_internal_put(_t,
                       "the last field");
    }
    else if ( (which) &&
              (which->kind == D_AWK_N_VAR) )
    {
        d_internal_put(_t,
                       "field ");
        d_internal_put(_t,
                       which->text);
    }
    else if ( (which)                          &&
              (which->kind == D_AWK_N_BINARY)  &&
              (which->op == D_AWK_TOK_MINUS)   &&
              (d_internal_is_name(which->a,
                                  "NF"))       &&
              (which->b)                       &&
              (which->b->kind == D_AWK_N_NUMBER) )
    {
        // $(NF-1) is the one before the last
        if (which->b->number == 1.0)
        {
            d_internal_put(_t,
                           "the field before the last");
        }
        else
        {
            d_internal_put(_t,
                           "the field ");
            d_internal_put_number(_t,
                                  which->b->number);
            d_internal_put(_t,
                           " before the last");
        }
    }
    else
    {
        d_internal_put(_t,
                       "the field numbered by ");
        d_internal_operand(_ex,
                           _t,
                           which);
    }

    return;
}

/**
 * @brief An array's element: "count's entry for field 1".
 *
 * @param[in]     _ex    the explanation being built.
 * @param[in,out] _t     the text being built.
 * @param[in]     _node  the node.
 */
static
void
d_internal_element(
    struct dj_awk_explanation* _ex,
    struct dj_internal_text*   _t,
    const struct dj_awk_node*  _node
)
{
    const char* const name   = ( (_node->a) &&
                                 (_node->a->text) ) ? _node->a->text
                                                              : "?";
    const size_t      length = strlen(name);

    d_internal_put(_t,
                   name);
    d_internal_put(_t,
                   ( (length > 0u) &&
                     (name[length - 1u] == 's') )
                       ? "' entry for "
                       : "'s entry for ");

    // a key that is itself an operation is set apart
    for (size_t at = 0u; at < _node->count; ++at)
    {
        d_internal_put(_t,
                       (at == 0u) ? ""
                       : ((at + 1u) == _node->count) ? " and " : ", ");
        d_internal_operand(_ex,
                           _t,
                           _node->list[at]);
    }

    return;
}

/**
 * @brief A special variable said as what it holds, or false for any other name.
 *
 * @param[in]     _ex    the explanation being built.
 * @param[in,out] _t     the text being built.
 * @param[in]     _name  the name.
 * @return true when the name is a special variable and was said; false for any
 *         other name.
 */
static
bool
d_internal_special_value(
    struct dj_awk_explanation* _ex,
    struct dj_internal_text*   _t,
    const char*                _name
)
{
    // dj_internal_said
    //   struct: a special variable and how a phrase says it.
    struct dj_internal_said
    {
        const char* name;
        const char* phrase;
    };

    static const struct dj_internal_said said[] =
    {
        { "NF",       "the number of fields (NF)" },
        { "FNR",      "the line number within this file (FNR)" },
        { "FS",       "the field separator (FS)" },
        { "OFS",      "the output field separator (OFS)" },
        { "ORS",      "the output record separator (ORS)" },
        { "RS",       "the record separator (RS)" },
        { "FILENAME", "the input file's name (FILENAME)" },
        { "SUBSEP",   "the key separator (SUBSEP)" },
        { "RSTART",   "where the last match began (RSTART)" },
        { "RLENGTH",  "the length of the last match (RLENGTH)" },
        { "CONVFMT",  "the number-to-text format (CONVFMT)" },
        { "OFMT",     "print's number format (OFMT)" },
        { "ARGC",     "the number of arguments (ARGC)" }
    };

    // NR is the line's number, or a record's
    if (strcmp(_name,
               "NR") == 0)
    {
        d_internal_putf(_t,
                        "the %s number (NR)",
                        d_internal_line_word(_ex));

        return true;
    }

    for (size_t at = 0u; at < D_INTERNAL_COUNT_OF(said); ++at)
    {
        // the rest are said by the table
        if (strcmp(said[at].name,
                   _name) == 0)
        {
            d_internal_put(_t,
                           said[at].phrase);

            return true;
        }
    }

    return false;
}

/**
 * @brief A separator after "at each": a named character without its article,
 *        "at each colon", anything else as a value.
 *
 * @param[in]     _ex    the explanation being built.
 * @param[in,out] _t     the text being built.
 * @param[in]     _node  the node.
 */
static
void
d_internal_separator(
    struct dj_awk_explanation* _ex,
    struct dj_internal_text*   _t,
    const struct dj_awk_node*  _node
)
{
    struct dj_internal_text said = { NULL, 0u, 0u, false };

    d_internal_value(_ex,
                     &said,
                     _node);

    // "a colon" is put as "colon"
    if ( (said.data)         &&
         (strncmp(said.data,
                  "a ",
                  2u) == 0)  &&
         (_node)             &&
         (_node->kind == D_AWK_N_STRING) )
    {
        d_internal_put(_t,
                       &said.data[2]);
    }
    else
    {
        d_internal_put_n(_t,
                         said.data,
                         said.length);
    }

    _t->failed = ( (_t->failed) ||
                   (said.failed) );
    d_internal_text_free(&said);

    return;
}

/**
 * @brief A call's phrase: a builtin's by what it does, a function's by its
 *        name.
 *
 * @param[in]     _ex    the explanation being built.
 * @param[in,out] _t     the text being built.
 * @param[in]     _node  the node.
 *
 * Long as each builtin has words of its own, said here one after another.
 */
static
void
d_internal_call(
    struct dj_awk_explanation* _ex,
    struct dj_internal_text*   _t,
    const struct dj_awk_node*  _node
)
{
    const char* const                name = (_node->text) ? _node->text : "";
    const struct dj_awk_node* const* args =
        (const struct dj_awk_node* const*)_node->list;
    const size_t                     n    = _node->count;

    // the builtins each have words of their own
    if (_node->kind == D_AWK_N_BUILTIN)
    {
        if (strcmp(name,
                   "length") == 0)
        {
            d_internal_put(_t,
                           "the length of ");

            // length alone measures the line
            if (n == 0u)
            {
                d_internal_putf(_t,
                                "the whole %s",
                                d_internal_line_word(_ex));
            }
            else
            {
                d_internal_value(_ex,
                                 _t,
                                 args[0]);
            }

            return;
        }

        if ( (strcmp(name,
                     "substr") == 0) &&
             (n >= 2u) )
        {
            // a count from the first character reads as "the first n"
            if ( (n == 3u) &&
                 (d_internal_is_number(args[1],
                                       1.0)) )
            {
                d_internal_put(_t,
                               "the first ");
                d_internal_operand(_ex,
                                   _t,
                                   args[2]);
                d_internal_put(_t,
                               " characters of ");
                d_internal_operand(_ex,
                                   _t,
                                   args[0]);

                return;
            }

            d_internal_put(_t,
                           (n == 3u) ? "" : "the rest of ");

            if (n == 3u)
            {
                d_internal_operand(_ex,
                                   _t,
                                   args[2]);
                d_internal_put(_t,
                               " characters of ");
            }

            d_internal_operand(_ex,
                               _t,
                               args[0]);
            d_internal_put(_t,
                           " from character ");
            d_internal_operand(_ex,
                               _t,
                               args[1]);

            return;
        }

        if ( (strcmp(name,
                     "index") == 0) &&
             (n == 2u) )
        {
            d_internal_put(_t,
                           "the position of ");
            d_internal_operand(_ex,
                               _t,
                               args[1]);
            d_internal_put(_t,
                           " in ");
            d_internal_operand(_ex,
                               _t,
                               args[0]);

            return;
        }

        if ( (strcmp(name,
                     "toupper") == 0) &&
             (n == 1u) )
        {
            d_internal_operand(_ex,
                               _t,
                               args[0]);
            d_internal_put(_t,
                           " in capitals");

            return;
        }

        if ( (strcmp(name,
                     "tolower") == 0) &&
             (n == 1u) )
        {
            d_internal_operand(_ex,
                               _t,
                               args[0]);
            d_internal_put(_t,
                           " in small letters");

            return;
        }

        if ( (strcmp(name,
                     "int") == 0) &&
             (n == 1u) )
        {
            d_internal_put(_t,
                           "the whole-number part of ");
            d_internal_operand(_ex,
                               _t,
                               args[0]);

            return;
        }

        if ( (strcmp(name,
                     "sqrt") == 0) &&
             (n == 1u) )
        {
            d_internal_put(_t,
                           "the square root of ");
            d_internal_operand(_ex,
                               _t,
                               args[0]);

            return;
        }

        if (strcmp(name,
                   "rand") == 0)
        {
            d_internal_put(_t,
                           "a random number from 0 to 1");

            return;
        }

        if ( (strcmp(name,
                     "split") == 0) &&
             (n >= 2u) )
        {
            d_internal_put(_t,
                           "the number of pieces ");
            d_internal_operand(_ex,
                               _t,
                               args[0]);
            d_internal_put(_t,
                           " splits into");

            // the separator, where one is given
            if (n == 3u)
            {
                d_internal_put(_t,
                               " at each ");
                d_internal_separator(_ex,
                                     _t,
                                     args[2]);
            }

            d_internal_put(_t,
                           ", put in ");
            d_internal_value(_ex,
                             _t,
                             args[1]);

            return;
        }

        if ( ( (strcmp(name,
                       "sub") == 0) ||
               (strcmp(name,
                       "gsub") == 0) ) &&
             (n >= 2u) )
        {
            d_internal_put(_t,
                           (name[0] == 'g')
                               ? "the number of replacements of every "
                                 "match of "
                               : "whether the first match of ");
            d_internal_value(_ex,
                             _t,
                             args[0]);
            d_internal_put(_t,
                           (name[0] == 'g') ? " in " : " was replaced in ");

            // the target, or the line
            if (n == 3u)
            {
                d_internal_value(_ex,
                                 _t,
                                 args[2]);
            }
            else
            {
                d_internal_putf(_t,
                                "the whole %s",
                                d_internal_line_word(_ex));
            }

            d_internal_put(_t,
                           " by ");
            d_internal_value(_ex,
                             _t,
                             args[1]);

            return;
        }

        if ( (strcmp(name,
                     "match") == 0) &&
             (n == 2u) )
        {
            d_internal_put(_t,
                           "where ");
            d_internal_value(_ex,
                             _t,
                             args[1]);
            d_internal_put(_t,
                           " first matches in ");
            d_internal_value(_ex,
                             _t,
                             args[0]);

            return;
        }

        if ( (strcmp(name,
                     "sprintf") == 0) &&
             (n >= 1u) )
        {
            // the values first, then the format they are laid out by
            if (n > 1u)
            {
                d_internal_list(_ex,
                                _t,
                                &args[1],
                                n - 1u,
                                " and ");
                d_internal_put(_t,
                               " formatted by ");
            }
            else
            {
                d_internal_put(_t,
                               "the text formatted by ");
            }

            d_internal_value(_ex,
                             _t,
                             args[0]);

            return;
        }

        if ( (strcmp(name,
                     "system") == 0) &&
             (n == 1u) )
        {
            d_internal_put(_t,
                           "the status of running the command ");
            d_internal_value(_ex,
                             _t,
                             args[0]);

            return;
        }
    }

    // any other call is said by its name and its values
    d_internal_put(_t,
                   (_node->kind == D_AWK_N_BUILTIN)
                       ? "the result of "
                       : "what ");
    d_internal_put(_t,
                   name);
    d_internal_put(_t,
                   (_node->kind == D_AWK_N_BUILTIN) ? "(" : " gives");

    // a builtin's values sit in its parentheses; a function's follow "for"
    if (_node->kind == D_AWK_N_BUILTIN)
    {
        d_internal_list(_ex,
                        _t,
                        args,
                        n,
                        ", ");
        d_internal_put(_t,
                       ")");
    }
    else if (n > 0u)
    {
        d_internal_put(_t,
                       " for ");
        d_internal_list(_ex,
                        _t,
                        args,
                        n,
                        " and ");
    }

    return;
}

/**
 * @brief The phrase of what a getline reads and where it puts it: from a
 *        command, a file or the input, into its target or into the line.
 *
 * @param[in]     _ex    the explanation being built.
 * @param[in,out] _t     the text being built.
 * @param[in]     _node  the getline node.
 */
static
void
d_internal_getline(
    struct dj_awk_explanation* _ex,
    struct dj_internal_text*   _t,
    const struct dj_awk_node*  _node
)
{
    // from a command, from a file, or from the input
    if (_node->op == D_AWK_TOK_PIPE)
    {
        d_internal_put(_t,
                       "the next line of output from the command ");
        d_internal_value(_ex,
                         _t,
                         _node->b);
    }
    else if (_node->op == D_AWK_TOK_LT)
    {
        d_internal_put(_t,
                       "the next line of the file ");
        d_internal_value(_ex,
                         _t,
                         _node->b);
    }
    else
    {
        d_internal_putf(_t,
                        "the next %s of input",
                        d_internal_line_word(_ex));
    }

    d_internal_put(_t,
                   ", read into ");

    // into its target, or into the line
    if (_node->a)
    {
        d_internal_value(_ex,
                         _t,
                         _node->a);
    }
    else
    {
        d_internal_putf(_t,
                        "the whole %s",
                        d_internal_line_word(_ex));
    }

    return;
}

/**
 * @brief The words of an arithmetic operator between its operands.
 *
 * @param[in] _op  the operator.
 * @return the words, spaced on both sides; "" for an operator that is not
 *         arithmetic.
 */
static
const char*
d_internal_operator_words(
    enum dj_awk_token_kind _op
)
{
    switch (_op)
    {
        case D_AWK_TOK_PLUS:    return " plus ";
        case D_AWK_TOK_MINUS:   return " minus ";
        case D_AWK_TOK_STAR:    return " times ";
        case D_AWK_TOK_SLASH:   return " divided by ";
        case D_AWK_TOK_PERCENT: return " modulo ";
        case D_AWK_TOK_CARET:   return " to the power of ";
        default:                return NULL;
    }
}

/**
 * @brief The parts a run of concatenations joins, leftmost first.
 *
 * @param[in]  _node      the node.
 * @param[out] _out       receives the parts.
 * @param[in]  _capacity  how many `_out` holds.
 * @return how many parts there are; `_out` is given the first `_capacity` of
 *         them.
 */
static
size_t
d_internal_concat_parts(
    const struct dj_awk_node*  _node,
    const struct dj_awk_node** _out,
    size_t                     _capacity
)
{
    const struct dj_awk_node* first = _node;
    size_t                    count = 1u;

    // the leftmost is what the first of the run joins
    while ( (first) &&
            (first->kind == D_AWK_N_CONCAT) )
    {
        first = first->a;
        ++count;
    }

    const struct dj_awk_node* at = _node;

    // and each other is the second of one of them, the last of the last
    for (size_t part = count - 1u; part > 0u; --part)
    {
        if (part < _capacity)
        {
            _out[part] = at->b;
        }

        at = at->a;
    }

    if (_capacity > 0u)
    {
        _out[0] = first;
    }

    return count;
}

/**
 * @brief A value as a noun phrase.
 *
 * @param[in]     _ex    the explanation being built.
 * @param[in,out] _t     the text, appended to.
 * @param[in]     _node  the value.
 *
 * Long as a dispatch on the node's kind is: each kind of value is said in a few
 * lines.
 */
static
void
d_internal_value(
    struct dj_awk_explanation* _ex,
    struct dj_internal_text*   _t,
    const struct dj_awk_node*  _node
)
{
    // nothing is said as nothing
    if (!_node)
    {
        d_internal_put(_t,
                       "nothing");

        return;
    }

    // what the stack has no room to say is said to be so
    if (d_internal_stack_spent(&_ex->stack))
    {
        d_internal_put(_t,
                       "a value nested too deep to say");

        return;
    }

    switch (_node->kind)
    {
        case D_AWK_N_NUMBER:
            d_internal_put_number(_t,
                                  _node->number);
            break;

        case D_AWK_N_STRING:
            d_internal_put_string(_t,
                                  _node->text,
                                  _node->length);
            break;

        case D_AWK_N_REGEX:
            d_internal_put_regex(_t,
                                 _node);
            break;

        case D_AWK_N_VAR:
            // a special variable is said by what it holds
            if (!d_internal_special_value(_ex,
                                          _t,
                                          _node->text))
            {
                d_internal_put(_t,
                               _node->text);
            }

            break;

        case D_AWK_N_FIELD:
            d_internal_field(_ex,
                             _t,
                             _node);
            break;

        case D_AWK_N_INDEX:
            d_internal_element(_ex,
                               _t,
                               _node);
            break;

        case D_AWK_N_ASSIGN:
            d_internal_operand(_ex,
                               _t,
                               _node->a);
            d_internal_put(_t,
                           ", once set to ");
            d_internal_operand(_ex,
                               _t,
                               _node->b);
            break;

        case D_AWK_N_TERNARY:
            d_internal_operand(_ex,
                               _t,
                               _node->b);
            d_internal_put(_t,
                           " if ");
            d_internal_condition(_ex,
                                 _t,
                                 _node->a);
            d_internal_put(_t,
                           ", otherwise ");
            d_internal_operand(_ex,
                               _t,
                               _node->c);
            break;

        case D_AWK_N_BINARY:
        {
            const char* const words = d_internal_operator_words(_node->op);

            // x + 0 is awk's way to read x as a number
            if ( (_node->op == D_AWK_TOK_PLUS) &&
                 (d_internal_is_number(_node->b,
                                       0.0)) )
            {
                d_internal_operand(_ex,
                                   _t,
                                   _node->a);
                d_internal_put(_t,
                               " as a number");

                break;
            }

            // arithmetic is said by its operator; the rest is a condition
            if (words)
            {
                d_internal_operand(_ex,
                                   _t,
                                   _node->a);
                d_internal_put(_t,
                               words);
                d_internal_operand(_ex,
                                   _t,
                                   _node->b);
            }
            else
            {
                d_internal_put(_t,
                               "whether ");
                d_internal_condition(_ex,
                                     _t,
                                     _node);
            }

            break;
        }

        case D_AWK_N_UNARY:
            // minus negates; not is a condition
            if (_node->op == D_AWK_TOK_MINUS)
            {
                d_internal_put(_t,
                               "minus ");
                d_internal_operand(_ex,
                                   _t,
                                   _node->a);
            }
            else if (_node->op == D_AWK_TOK_PLUS)
            {
                d_internal_operand(_ex,
                                   _t,
                                   _node->a);
                d_internal_put(_t,
                               " as a number");
            }
            else
            {
                d_internal_put(_t,
                               "whether ");
                d_internal_condition(_ex,
                                     _t,
                                     _node);
            }

            break;

        case D_AWK_N_CONCAT:
        {
            const struct dj_awk_node* parts[32] = {0};
            const size_t              count     = d_internal_concat_parts(_node,
                                                                          parts,
                                                                          32u);

            // two parts read as one after the other; more as a list
            if (count == 2u)
            {
                d_internal_operand(_ex,
                                   _t,
                                   parts[0]);
                d_internal_put(_t,
                               " followed by ");
                d_internal_operand(_ex,
                                   _t,
                                   parts[1]);
            }
            else
            {
                d_internal_list(_ex,
                                _t,
                                parts,
                                (count < 32u) ? count : 32u,
                                (count > 32u) ? ", " : " and ");

                if (count > 32u)
                {
                    d_internal_putf(_t,
                                    " and %lu more",
                                    (unsigned long)(count - 32u));
                }

                d_internal_put(_t,
                               ", joined together");
            }

            break;
        }

        case D_AWK_N_MATCH:
        case D_AWK_N_IN:
            d_internal_put(_t,
                           "whether ");
            d_internal_condition(_ex,
                                 _t,
                                 _node);
            break;

        case D_AWK_N_GROUPLIST:
            d_internal_list(_ex,
                            _t,
                            (const struct dj_awk_node* const*)_node->list,
                            _node->count,
                            " and ");
            break;

        case D_AWK_N_PREINCR:
            d_internal_operand(_ex,
                               _t,
                               _node->a);
            d_internal_put(_t,
                           (_node->op == D_AWK_TOK_INCR)
                               ? " after 1 is added to it"
                               : " after 1 is taken from it");
            break;

        case D_AWK_N_POSTINCR:
            d_internal_operand(_ex,
                               _t,
                               _node->a);
            d_internal_put(_t,
                           (_node->op == D_AWK_TOK_INCR)
                               ? " (then 1 is added to it)"
                               : " (then 1 is taken from it)");
            break;

        case D_AWK_N_CALL:
        case D_AWK_N_BUILTIN:
            d_internal_call(_ex,
                            _t,
                            _node);
            break;

        case D_AWK_N_GETLINE:
            d_internal_getline(_ex,
                               _t,
                               _node);
            break;

        default:
            d_internal_put(_t,
                           "a value");
            break;
    }

    return;
}

/**
 * @brief The words of a comparison between its operands.
 *
 * @param[in] _op  the operator.
 * @return the words, spaced on both sides; "" for an operator that is no
 *         comparison.
 */
static
const char*
d_internal_comparison_words(
    enum dj_awk_token_kind _op
)
{
    switch (_op)
    {
        case D_AWK_TOK_EQ: return " is ";
        case D_AWK_TOK_NE: return " is not ";
        case D_AWK_TOK_LT: return " is less than ";
        case D_AWK_TOK_LE: return " is at most ";
        case D_AWK_TOK_GT: return " is greater than ";
        case D_AWK_TOK_GE: return " is at least ";
        default:           return NULL;
    }
}

/**
 * @brief A comparison as a clause, the common ones on line numbers, field
 *        counts and lengths said as a reader would say them.
 *
 * @param[in]     _ex    the explanation being built.
 * @param[in,out] _t     the text being built.
 * @param[in]     _node  the node.
 *
 * Long as the idioms a comparison may be are each recognised in turn before it
 * is said plainly.
 */
static
void
d_internal_comparison(
    struct dj_awk_explanation* _ex,
    struct dj_internal_text*   _t,
    const struct dj_awk_node*  _node
)
{
    const struct dj_awk_node* const left  = _node->a;
    const struct dj_awk_node* const right = _node->b;
    const char* const               word  = d_internal_line_word(_ex);

    // NR == FNR holds while the first file is read
    if ( (_node->op == D_AWK_TOK_EQ) &&
         ( ( (d_internal_is_name(left,
                                 "NR")) &&
             (d_internal_is_name(right,
                                 "FNR")) ) ||
           ( (d_internal_is_name(left,
                                 "FNR")) &&
             (d_internal_is_name(right,
                                 "NR")) ) ) )
    {
        d_internal_put(_t,
                       "the first input file is being read");

        return;
    }

    // NF == 0: a line with no fields
    if ( (d_internal_is_name(left,
                             "NF"))   &&
         (d_internal_is_number(right,
                               0.0))  &&
         ( (_node->op == D_AWK_TOK_EQ)  ||
           (_node->op == D_AWK_TOK_GT)  ||
           (_node->op == D_AWK_TOK_NE) ) )
    {
        d_internal_putf(_t,
                        (_node->op == D_AWK_TOK_EQ)
                            ? "the %s is blank (has no fields)"
                            : "the %s is not blank",
                        word);

        return;
    }

    // $0 == "": an empty line
    if ( (left)                           &&
         (left->kind == D_AWK_N_FIELD)    &&
         (d_internal_is_number(left->a,
                               0.0))      &&
         (right)                          &&
         (right->kind == D_AWK_N_STRING)  &&
         (right->length == 0u)            &&
         ( (_node->op == D_AWK_TOK_EQ) ||
           (_node->op == D_AWK_TOK_NE) ) )
    {
        d_internal_putf(_t,
                        (_node->op == D_AWK_TOK_EQ)
                            ? "the %s is empty"
                            : "the %s is not empty",
                        word);

        return;
    }

    // compared with empty text: empty, or not
    if ( (right)                          &&
         (right->kind == D_AWK_N_STRING)  &&
         (right->length == 0u)            &&
         ( (_node->op == D_AWK_TOK_EQ) ||
           (_node->op == D_AWK_TOK_NE) ) )
    {
        d_internal_operand(_ex,
                           _t,
                           left);
        d_internal_put(_t,
                       (_node->op == D_AWK_TOK_EQ) ? " is empty"
                                                   : " is not empty");

        return;
    }

    // NF compared with a number: how many fields the line has
    if ( (d_internal_is_name(left,
                             "NF"))  &&
         (right)                     &&
         (right->kind == D_AWK_N_NUMBER) )
    {
        const char* how = NULL;

        switch (_node->op)
        {
            case D_AWK_TOK_EQ: how = "exactly";       break;
            case D_AWK_TOK_NE: how = "other than";    break;
            case D_AWK_TOK_LT: how = "fewer than";    break;
            case D_AWK_TOK_LE: how = "at most";       break;
            case D_AWK_TOK_GT: how = "more than";     break;
            case D_AWK_TOK_GE: how = "at least";      break;
            default:           how = "";              break;
        }

        d_internal_putf(_t,
                        "the %s has %s ",
                        word,
                        how);
        d_internal_put_number(_t,
                              right->number);
        d_internal_put(_t,
                       (right->number == 1.0) ? " field" : " fields");

        return;
    }

    // a length compared with a number: longer or shorter
    if ( (left)                           &&
         (left->kind == D_AWK_N_BUILTIN)  &&
         (left->text)                     &&
         (strcmp(left->text,
                 "length") == 0)          &&
         (right)                          &&
         (right->kind == D_AWK_N_NUMBER)  &&
         ( (_node->op == D_AWK_TOK_GT) ||
           (_node->op == D_AWK_TOK_LT) ) )
    {
        // length alone, or length($0), is the line's
        if ( (left->count == 0u) ||
             ( (left->list[0]->kind == D_AWK_N_FIELD) &&
               (d_internal_is_number(left->list[0]->a,
                                     0.0)) ) )
        {
            d_internal_putf(_t,
                            "the %s",
                            word);
        }
        else
        {
            d_internal_operand(_ex,
                               _t,
                               left->list[0]);
        }

        d_internal_put(_t,
                       (_node->op == D_AWK_TOK_GT) ? " is longer than "
                                                     : " is shorter than ");
        d_internal_put_number(_t,
                              right->number);
        d_internal_put(_t,
                       (right->number == 1.0) ? " character"
                                                : " characters");

        return;
    }

    d_internal_operand(_ex,
                       _t,
                       left);
    d_internal_put(_t,
                   d_internal_comparison_words(_node->op));
    d_internal_operand(_ex,
                       _t,
                       right);

    return;
}

/**
 * @brief sub or gsub as a clause: whether it replaced anything, or, negated,
 *        that it found nothing to replace.
 *
 * @param[in]     _ex       the explanation being built.
 * @param[in,out] _t        the text being built.
 * @param[in]     _node     the node.
 * @param[in]     _negated  whether it is said negated.
 * @return true for sub and gsub, said; false for any other builtin.
 */
static
bool
d_internal_replacement(
    struct dj_awk_explanation* _ex,
    struct dj_internal_text*   _t,
    const struct dj_awk_node*  _node,
    bool                       _negated
)
{
    const bool global = ( (_node->text) &&
                          (strcmp(_node->text,
                                  "gsub") == 0) );

    // only sub and gsub, with their two values at least
    if ( (!_node->text)            ||
         ( (!global) &&
           (strcmp(_node->text,
                   "sub") != 0) )  ||
         (_node->count < 2u) )
    {
        return false;
    }

    // plain text is said as itself; a pattern, by its matches
    if ( (_node->list[0]) &&
         ( ( (_node->list[0]->kind == D_AWK_N_REGEX) &&
             (d_internal_is_plain(_node->list[0]->text,
                                  _node->list[0]->length)) ) ||
           (_node->list[0]->kind == D_AWK_N_STRING) ) )
    {
        d_internal_put(_t,
                       (_negated) ? "no " : "");
    }
    else
    {
        d_internal_put(_t,
                       (_negated) ? "no match of " : "a match of ");
    }

    d_internal_value(_ex,
                     _t,
                     _node->list[0]);
    d_internal_put(_t,
                   " was found in ");

    // in the target, or the line
    if (_node->count == 3u)
    {
        d_internal_value(_ex,
                         _t,
                         _node->list[2]);
    }
    else
    {
        d_internal_putf(_t,
                        "the whole %s",
                        d_internal_line_word(_ex));
    }

    d_internal_put(_t,
                   (_negated) ? " to replace with " : " and replaced with ");
    d_internal_value(_ex,
                     _t,
                     _node->list[1]);

    return true;
}

/**
 * @brief Whether a node is !a[k]++, the first time a key is seen.
 *
 * @param[in] _node  the node.
 * @return true if so; false otherwise.
 */
static
bool
d_internal_is_seen_idiom(
    const struct dj_awk_node* _node
)
{
    return ( (_node)                               &&
             (_node->kind == D_AWK_N_UNARY)        &&
             (_node->op == D_AWK_TOK_NOT)          &&
             (_node->a)                            &&
             (_node->a->kind == D_AWK_N_POSTINCR)  &&
             (_node->a->op == D_AWK_TOK_INCR)      &&
             (_node->a->a)                         &&
             (_node->a->a->kind == D_AWK_N_INDEX) );
}

/**
 * @brief Whether a node is (getline ...) > 0, or its like: a line could be
 *        read.
 *
 * @param[in] _node  the node.
 * @return true if so; false otherwise.
 */
static
bool
d_internal_is_getline_test(
    const struct dj_awk_node* _node
)
{
    return ( (_node)                              &&
             (_node->kind == D_AWK_N_BINARY)      &&
             (_node->a)                           &&
             (_node->a->kind == D_AWK_N_GETLINE)  &&
             ( ( (_node->op == D_AWK_TOK_GT) &&
                 (d_internal_is_number(_node->b,
                                       0.0)) ) ||
               ( (_node->op == D_AWK_TOK_EQ) &&
                 (d_internal_is_number(_node->b,
                                       1.0)) ) ) );
}

/**
 * @brief A value as a clause, true or false: "field 3 is greater than 100",
 *        "the line contains "error"".
 *
 * @param[in]     _ex    the explanation being built.
 * @param[in,out] _t     the text, appended to.
 * @param[in]     _node  the value.
 *
 * Long as the idioms a condition may be are each recognised in turn, then a
 * dispatch on its kind.
 */
static
void
d_internal_condition(
    struct dj_awk_explanation* _ex,
    struct dj_internal_text*   _t,
    const struct dj_awk_node*  _node
)
{
    const char* const word = d_internal_line_word(_ex);

    // nothing is always true, as a missing for condition is
    if (!_node)
    {
        d_internal_put(_t,
                       "always");

        return;
    }

    // what the stack has no room to say is said to be so
    if (d_internal_stack_spent(&_ex->stack))
    {
        d_internal_put(_t,
                       "a test nested too deep to say holds");

        return;
    }

    // the idioms first, each only when the tree is exactly it
    if (d_internal_is_seen_idiom(_node))
    {
        const struct dj_awk_node* const element = _node->a->a;

        d_internal_list(_ex,
                        _t,
                        (const struct dj_awk_node* const*)element->list,
                        element->count,
                        " and ");
        d_internal_put(_t,
                       " has not been seen before (");
        d_internal_put(_t,
                       ( (element->a) &&
                         (element->a->text) )
                           ? element->a->text
                           : "?");
        d_internal_put(_t,
                       " counts each one)");

        return;
    }

    if (d_internal_is_getline_test(_node))
    {
        const struct dj_awk_node* const read = _node->a;

        d_internal_put(_t,
                       "another line can be read");

        // from where
        if (read->op == D_AWK_TOK_PIPE)
        {
            d_internal_put(_t,
                           " from the command ");
            d_internal_value(_ex,
                             _t,
                             read->b);
        }
        else if (read->op == D_AWK_TOK_LT)
        {
            d_internal_put(_t,
                           " from the file ");
            d_internal_value(_ex,
                             _t,
                             read->b);
        }
        else
        {
            d_internal_put(_t,
                           " from the input");
        }

        // into what
        if (read->a)
        {
            d_internal_put(_t,
                           " into ");
            d_internal_value(_ex,
                             _t,
                             read->a);
        }

        return;
    }

    switch (_node->kind)
    {
        case D_AWK_N_REGEX:
            d_internal_putf(_t,
                            "the %s ",
                            word);
            d_internal_regex_test(_t,
                                  _node,
                                  false);

            return;

        case D_AWK_N_MATCH:
            d_internal_operand(_ex,
                               _t,
                               _node->a);
            d_internal_put(_t,
                           " ");

            // a pattern written /.../ is said as one; any other value is one
            if ( (_node->b) &&
                 (_node->b->kind == D_AWK_N_REGEX) )
            {
                d_internal_regex_test(_t,
                                      _node->b,
                                      (_node->op == D_AWK_TOK_NOMATCH));
            }
            else
            {
                d_internal_put(_t,
                               (_node->op == D_AWK_TOK_NOMATCH)
                                   ? "has no match for "
                                   : "has a match for ");
                d_internal_operand(_ex,
                                   _t,
                                   _node->b);
            }

            return;

        case D_AWK_N_BINARY:
            // and, or: two clauses; a comparison: one
            if (_node->op == D_AWK_TOK_AND)
            {
                d_internal_condition(_ex,
                                     _t,
                                     _node->a);
                d_internal_put(_t,
                               ", and ");
                d_internal_condition(_ex,
                                     _t,
                                     _node->b);

                return;
            }

            if (_node->op == D_AWK_TOK_OR)
            {
                d_internal_condition(_ex,
                                     _t,
                                     _node->a);
                d_internal_put(_t,
                               ", or ");
                d_internal_condition(_ex,
                                     _t,
                                     _node->b);

                return;
            }

            if (d_internal_comparison_words(_node->op))
            {
                d_internal_comparison(_ex,
                                      _t,
                                      _node);

                return;
            }

            break;

        case D_AWK_N_UNARY:
            if (_node->op != D_AWK_TOK_NOT)
            {
                break;
            }

            // not of a key test: not yet a key
            if ( (_node->a) &&
                 (_node->a->kind == D_AWK_N_IN) )
            {
                d_internal_list(_ex,
                                _t,
                                (const struct dj_awk_node* const*)
                                    _node->a->list,
                                _node->a->count,
                                " and ");
                d_internal_put(_t,
                               " is not a key of ");
                d_internal_value(_ex,
                                 _t,
                                 _node->a->b);

                return;
            }

            // not of a bare regex: a line without it
            if ( (_node->a) &&
                 (_node->a->kind == D_AWK_N_REGEX) )
            {
                d_internal_putf(_t,
                                "the %s ",
                                word);
                d_internal_regex_test(_t,
                                      _node->a,
                                      true);

                return;
            }

            // not NF: a blank line
            if (d_internal_is_name(_node->a,
                                   "NF"))
            {
                d_internal_putf(_t,
                                "the %s is blank (has no fields)",
                                word);

                return;
            }

            // not of sub or gsub: nothing was replaced
            if ( (_node->a)                           &&
                 (_node->a->kind == D_AWK_N_BUILTIN)  &&
                 (d_internal_replacement(_ex,
                                         _t,
                                         _node->a,
                                         true)) )
            {
                return;
            }

            // not of a clause is said as one; not of any other value is
            // that value's being zero or empty
            if ( (_node->a) &&
                 ( (_node->a->kind == D_AWK_N_BINARY)  ||
                   (_node->a->kind == D_AWK_N_MATCH)   ||
                   (_node->a->kind == D_AWK_N_UNARY) ) )
            {
                d_internal_put(_t,
                               "it is not so that ");
                d_internal_condition(_ex,
                                     _t,
                                     _node->a);

                return;
            }

            d_internal_value(_ex,
                             _t,
                             _node->a);
            d_internal_put(_t,
                           " is zero or empty");

            return;

        case D_AWK_N_IN:
            d_internal_list(_ex,
                            _t,
                            (const struct dj_awk_node* const*)_node->list,
                            _node->count,
                            " and ");
            d_internal_put(_t,
                           " is a key of ");
            d_internal_value(_ex,
                             _t,
                             _node->b);

            return;

        case D_AWK_N_NUMBER:
            d_internal_put(_t,
                           (_node->number != 0.0) ? "always" : "never");

            return;

        case D_AWK_N_VAR:
            // NF alone: a line with fields
            if (d_internal_is_name(_node,
                                   "NF"))
            {
                d_internal_putf(_t,
                                "the %s is not blank",
                                word);

                return;
            }

            break;

        case D_AWK_N_BUILTIN:
            // sub and gsub are true when they replaced something
            if ( (d_internal_replacement(_ex,
                                         _t,
                                         _node,
                                         false)) )
            {
                return;
            }

            break;

        default:
            break;
    }

    // any other value is true when not zero and not empty
    d_internal_value(_ex,
                     _t,
                     _node);
    d_internal_put(_t,
                   " is not zero or empty");

    return;
}


//==============================================================================
// 8.  INSTRUCTIONS
//==============================================================================
// A statement said as what to do, an imperative without its full stop:
// "Add field 2 to total".  Compound statements say their head - "If field 1
// is "x":" - and their bodies become items beneath them.

/**
 * @brief Whether a for loop counts a name from a value to a limit by one: for
 *        (i = a; i <= b; i++), or < b, or down with >= and --.
 *
 * @param[in]  _node  the for node.
 * @param[out] _up    receives whether it counts up.
 * @return true when it does; false otherwise.
 */
static
bool
d_internal_is_counting_loop(
    const struct dj_awk_node* _node,
    bool*                     _up
)
{
    const struct dj_awk_node* const start = _node->a;
    const struct dj_awk_node* const test  = _node->b;
    const struct dj_awk_node* const step  = _node->c;

    // the start sets a plain name
    if ( (!start)                         ||
         (start->kind != D_AWK_N_ASSIGN)  ||
         (start->op != D_AWK_TOK_ASSIGN)  ||
         (!start->a)                      ||
         (start->a->kind != D_AWK_N_VAR) )
    {
        return false;
    }

    const char* const name = start->a->text;

    // the test compares the same name with a limit
    if ( (!test)                         ||
         (test->kind != D_AWK_N_BINARY)  ||
         (!d_internal_is_name(test->a,
                              name)) )
    {
        return false;
    }

    // the step adds or takes one
    if ( (!step)                              ||
         ( (step->kind != D_AWK_N_POSTINCR) &&
           (step->kind != D_AWK_N_PREINCR) )  ||
         (!d_internal_is_name(step->a,
                              name)) )
    {
        return false;
    }

    *_up = (step->op == D_AWK_TOK_INCR);

    return ( ( (*_up) &&
               ( (test->op == D_AWK_TOK_LE) ||
                 (test->op == D_AWK_TOK_LT) ) ) ||
             ( (!*_up) &&
               ( (test->op == D_AWK_TOK_GE) ||
                 (test->op == D_AWK_TOK_GT) ) ) );
}

/**
 * @brief An assignment as an instruction: "Set x to 1", "Add field 2 to total",
 *        and the special ones said by what they change.
 *
 * @param[in]     _ex    the explanation being built.
 * @param[in,out] _t     the text being built.
 * @param[in]     _node  the node.
 *
 * Long as the idioms an assignment may be are each recognised in turn before it
 * is said plainly.
 */
static
void
d_internal_assignment(
    struct dj_awk_explanation* _ex,
    struct dj_internal_text*   _t,
    const struct dj_awk_node*  _node
)
{
    const struct dj_awk_node* const target = _node->a;
    const struct dj_awk_node* const value  = _node->b;

    switch (_node->op)
    {
        case D_AWK_TOK_ADD_ASSIGN:
            d_internal_put(_t,
                           "Add ");
            d_internal_value(_ex,
                             _t,
                             value);
            d_internal_put(_t,
                           " to ");
            d_internal_value(_ex,
                             _t,
                             target);

            return;

        case D_AWK_TOK_SUB_ASSIGN:
            d_internal_put(_t,
                           "Take ");
            d_internal_value(_ex,
                             _t,
                             value);
            d_internal_put(_t,
                           " from ");
            d_internal_value(_ex,
                             _t,
                             target);

            return;

        case D_AWK_TOK_MUL_ASSIGN:
            d_internal_put(_t,
                           "Multiply ");
            d_internal_value(_ex,
                             _t,
                             target);
            d_internal_put(_t,
                           " by ");
            d_internal_value(_ex,
                             _t,
                             value);

            return;

        case D_AWK_TOK_DIV_ASSIGN:
            d_internal_put(_t,
                           "Divide ");
            d_internal_value(_ex,
                             _t,
                             target);
            d_internal_put(_t,
                           " by ");
            d_internal_value(_ex,
                             _t,
                             value);

            return;

        case D_AWK_TOK_MOD_ASSIGN:
            d_internal_put(_t,
                           "Set ");
            d_internal_value(_ex,
                             _t,
                             target);
            d_internal_put(_t,
                           " to what is left after dividing it by ");
            d_internal_value(_ex,
                             _t,
                             value);

            return;

        case D_AWK_TOK_POW_ASSIGN:
            d_internal_put(_t,
                           "Raise ");
            d_internal_value(_ex,
                             _t,
                             target);
            d_internal_put(_t,
                           " to the power of ");
            d_internal_value(_ex,
                             _t,
                             value);

            return;

        default:
            break;
    }

    // $0 set is the line replaced, and split again
    if ( (target)                         &&
         (target->kind == D_AWK_N_FIELD)  &&
         (d_internal_is_number(target->a,
                               0.0)) )
    {
        d_internal_putf(_t,
                        "Replace the whole %s with ",
                        d_internal_line_word(_ex));
        d_internal_value(_ex,
                         _t,
                         value);

        return;
    }

    // a = b = c = 0 sets every one of them to the last value
    if ( (value)                          &&
         (value->kind == D_AWK_N_ASSIGN)  &&
         (value->op == D_AWK_TOK_ASSIGN) )
    {
        const struct dj_awk_node* targets[32] = {0};
        size_t                    count       = 0u;
        const struct dj_awk_node* last        = _node;

        while ( (last->kind == D_AWK_N_ASSIGN)  &&
                (last->op == D_AWK_TOK_ASSIGN)  &&
                (count < 32u) )
        {
            targets[count++] = last->a;
            last             = last->b;
        }

        d_internal_put(_t,
                       "Set ");
        d_internal_list(_ex,
                        _t,
                        targets,
                        count,
                        " and ");
        d_internal_put(_t,
                       " to ");
        d_internal_value(_ex,
                         _t,
                         last);

        return;
    }

    d_internal_put(_t,
                   "Set ");
    d_internal_value(_ex,
                     _t,
                     target);
    d_internal_put(_t,
                   " to ");
    d_internal_value(_ex,
                     _t,
                     value);

    return;
}

/**
 * @brief An expression run for what it does: an assignment, a count, a call.
 *
 * @param[in]     _ex    the explanation being built.
 * @param[in,out] _t     the text being built.
 * @param[in]     _node  the node.
 *
 * Long as a dispatch on the statement's kind is, each kind and its idioms a few
 * lines.
 */
static
void
d_internal_expression_statement(
    struct dj_awk_explanation* _ex,
    struct dj_internal_text*   _t,
    const struct dj_awk_node*  _node
)
{
    const char* const word = d_internal_line_word(_ex);

    // nothing to run is nothing done
    if (!_node)
    {
        d_internal_put(_t,
                       "Do nothing");

        return;
    }

    switch (_node->kind)
    {
        case D_AWK_N_ASSIGN:
            d_internal_assignment(_ex,
                                  _t,
                                  _node);

            return;

        case D_AWK_N_PREINCR:
        case D_AWK_N_POSTINCR:
            // an element counted up by its key is a tally of each key
            if ( (_node->op == D_AWK_TOK_INCR)  &&
                 (_node->a)                     &&
                 (_node->a->kind == D_AWK_N_INDEX) )
            {
                d_internal_put(_t,
                               "Count ");
                d_internal_list(_ex,
                                _t,
                                (const struct dj_awk_node* const*)
                                    _node->a->list,
                                _node->a->count,
                                " and ");
                d_internal_put(_t,
                               " in the array ");
                d_internal_put(_t,
                               ( (_node->a->a) &&
                                 (_node->a->a->text) )
                                   ? _node->a->a->text
                                   : "?");

                return;
            }

            d_internal_put(_t,
                           (_node->op == D_AWK_TOK_INCR) ? "Add 1 to "
                                                          : "Take 1 from ");
            d_internal_value(_ex,
                             _t,
                             _node->a);

            return;

        case D_AWK_N_GETLINE:
            d_internal_put(_t,
                           "Read ");
            d_internal_getline(_ex,
                               _t,
                               _node);

            return;

        case D_AWK_N_CALL:
            d_internal_put(_t,
                           "Run ");
            d_internal_put(_t,
                           (_node->text) ? _node->text : "?");

            // its values, if it is given any
            if (_node->count > 0u)
            {
                d_internal_put(_t,
                               " with ");
                d_internal_list(_ex,
                                _t,
                                (const struct dj_awk_node* const*)_node->list,
                                _node->count,
                                " and ");
            }

            return;

        case D_AWK_N_BUILTIN:
        {
            const char* const               name = (_node->text) ? _node->text
                                                                 : "";
            const struct dj_awk_node* const* args =
                (const struct dj_awk_node* const*)_node->list;

            // the builtins run for what they change
            if ( ( (strcmp(name,
                           "sub") == 0) ||
                   (strcmp(name,
                           "gsub") == 0) ) &&
                 (_node->count >= 2u) )
            {
                d_internal_put(_t,
                               (name[0] == 'g')
                                   ? "Replace every match of "
                                   : "Replace the first match of ");
                d_internal_value(_ex,
                                 _t,
                                 args[0]);
                d_internal_put(_t,
                               " in ");

                // in its target, or in the line
                if (_node->count == 3u)
                {
                    d_internal_value(_ex,
                                     _t,
                                     args[2]);
                }
                else
                {
                    d_internal_putf(_t,
                                    "the whole %s",
                                    word);
                }

                d_internal_put(_t,
                               " with ");
                d_internal_value(_ex,
                                 _t,
                                 args[1]);

                return;
            }

            if ( (strcmp(name,
                         "split") == 0) &&
                 (_node->count >= 2u) )
            {
                d_internal_put(_t,
                               "Split ");
                d_internal_value(_ex,
                                 _t,
                                 args[0]);

                // at its separator, or as fields are split
                if (_node->count == 3u)
                {
                    d_internal_put(_t,
                                   " at each ");
                    d_internal_separator(_ex,
                                         _t,
                                         args[2]);
                }

                d_internal_put(_t,
                               " into the array ");
                d_internal_value(_ex,
                                 _t,
                                 args[1]);

                return;
            }

            if ( (strcmp(name,
                         "system") == 0) &&
                 (_node->count == 1u) )
            {
                d_internal_put(_t,
                               "Run the command ");
                d_internal_value(_ex,
                                 _t,
                                 args[0]);

                return;
            }

            if ( (strcmp(name,
                         "close") == 0) &&
                 (_node->count == 1u) )
            {
                d_internal_put(_t,
                               "Close ");
                d_internal_value(_ex,
                                 _t,
                                 args[0]);

                return;
            }

            if (strcmp(name,
                       "fflush") == 0)
            {
                d_internal_put(_t,
                               "Write out whatever is waiting to be "
                               "written");

                return;
            }

            if (strcmp(name,
                       "srand") == 0)
            {
                d_internal_put(_t,
                               "Start the random numbers from ");

                // from its seed, or the time of day
                if (_node->count == 1u)
                {
                    d_internal_value(_ex,
                                     _t,
                                     args[0]);
                }
                else
                {
                    d_internal_put(_t,
                                   "the time of day");
                }

                return;
            }

            break;
        }

        default:
            break;
    }

    d_internal_put(_t,
                   "Work out ");
    d_internal_value(_ex,
                     _t,
                     _node);
    d_internal_put(_t,
                   " (and do nothing with it)");

    return;
}

/**
 * @brief An expression statement said inside another sentence: in small
 *        letters.
 *
 * @param[in]     _ex    the explanation being built.
 * @param[in,out] _t     the text being built.
 * @param[in]     _node  the node.
 */
static
void
d_internal_embedded(
    struct dj_awk_explanation* _ex,
    struct dj_internal_text*   _t,
    const struct dj_awk_node*  _node
)
{
    struct dj_internal_text inner = { NULL, 0u, 0u, false };

    d_internal_expression_statement(_ex,
                                    &inner,
                                    _node);

    // its first letter made small, unless it is a name's capital
    if ( (inner.data)            &&
         (inner.length > 1u)     &&
         (inner.data[0] >= 'A')  &&
         (inner.data[0] <= 'Z')  &&
         (inner.data[1] >= 'a')  &&
         (inner.data[1] <= 'z') )
    {
        inner.data[0] = (char)(inner.data[0] - 'A' + 'a');
    }

    d_internal_put_n(_t,
                     inner.data,
                     inner.length);
    _t->failed = ( (_t->failed) ||
                   (inner.failed) );
    d_internal_text_free(&inner);

    return;
}

/**
 * @brief A print or printf as an instruction, its destination said.
 *
 * @param[in]     _ex    the explanation being built.
 * @param[in,out] _t     the text being built.
 * @param[in]     _node  the node.
 *
 * Long as where the output goes, what goes, and how the values are laid out are
 * each said in turn.
 */
static
void
d_internal_print_statement(
    struct dj_awk_explanation* _ex,
    struct dj_internal_text*   _t,
    const struct dj_awk_node*  _node
)
{
    const struct dj_awk_node* const* args =
        (const struct dj_awk_node* const*)_node->list;
    const size_t                     n    = _node->count;
    const bool                       to   = (_node->b != NULL);

    // where it goes: a file emptied first, a file added to, a command
    if ( (to) &&
         (_node->op == D_AWK_TOK_APPEND) )
    {
        d_internal_put(_t,
                       "Add ");
    }
    else if ( (to) &&
              (_node->op == D_AWK_TOK_PIPE) )
    {
        d_internal_put(_t,
                       "Send ");
    }
    else
    {
        d_internal_put(_t,
                       (to) ? "Write " : "Print ");
    }

    // what goes: printf's values laid out by its format, print's as they are
    if (_node->kind == D_AWK_N_PRINTF)
    {
        // a format and nothing else is printed as it is
        if (n == 1u)
        {
            d_internal_value(_ex,
                             _t,
                             args[0]);
        }
        else if (n > 1u)
        {
            d_internal_list(_ex,
                            _t,
                            &args[1],
                            n - 1u,
                            " and ");
            d_internal_put(_t,
                           ", formatted by ");
            d_internal_value(_ex,
                             _t,
                             args[0]);
            d_internal_put(_t,
                           (to) ? "," : "");
        }
    }
    else if (n == 0u)
    {
        d_internal_putf(_t,
                        "the whole %s",
                        d_internal_line_word(_ex));
    }
    else
    {
        d_internal_list(_ex,
                        _t,
                        args,
                        n,
                        " and ");
    }

    // where to: the two standard outputs by their names, else the file or
    // the command
    if ( (to)                                &&
         (_node->op != D_AWK_TOK_PIPE)       &&
         (_node->b->kind == D_AWK_N_STRING)  &&
         ( (strcmp(_node->b->text,
                   "/dev/stderr") == 0) ||
           (strcmp(_node->b->text,
                   "/dev/stdout") == 0) ) )
    {
        d_internal_put(_t,
                       (strcmp(_node->b->text,
                               "/dev/stderr") == 0)
                           ? " to standard error, where errors are shown"
                           : " to standard output");
    }
    else if (to)
    {
        d_internal_put(_t,
                       (_node->op == D_AWK_TOK_APPEND)
                           ? " to the end of the file "
                           : (_node->op == D_AWK_TOK_PIPE)
                                 ? " to the command "
                                 : " to the file ");
        d_internal_value(_ex,
                         _t,
                         _node->b);
    }

    // several values print writes apart by OFS
    if ( (_node->kind == D_AWK_N_PRINT) &&
         (n > 1u) )
    {
        d_internal_put(_t,
                       ", with the output field separator between them");
    }

    return;
}

/**
 * @brief A statement as an instruction.
 *
 * @param[in]     _ex     the explanation being built.
 * @param[in,out] _t      the text, appended to.
 * @param[in]     _node   the statement.
 * @param[in]     _stage  the stage it stands in: before, each, after or a
 *                        helper.
 *
 * Long as a dispatch on the statement's kind is: every statement awk has is
 * said in a few lines.
 */
static
void
d_internal_instruction(
    struct dj_awk_explanation* _ex,
    struct dj_internal_text*   _t,
    const struct dj_awk_node*  _node,
    enum dj_awk_explain_stage  _stage
)
{
    const char* const word = d_internal_line_word(_ex);

    switch (_node->kind)
    {
        case D_AWK_N_EXPR_STMT:
            d_internal_expression_statement(_ex,
                                            _t,
                                            _node->a);

            return;

        case D_AWK_N_PRINT:
        case D_AWK_N_PRINTF:
            d_internal_print_statement(_ex,
                                       _t,
                                       _node);

            return;

        case D_AWK_N_IF:
            d_internal_put(_t,
                           "If ");
            d_internal_condition(_ex,
                                 _t,
                                 _node->a);
            d_internal_put(_t,
                           ":");

            return;

        case D_AWK_N_WHILE:
            d_internal_put(_t,
                           "While ");
            d_internal_condition(_ex,
                                 _t,
                                 _node->a);
            d_internal_put(_t,
                           ", repeat:");

            return;

        case D_AWK_N_DO:
            d_internal_put(_t,
                           "Do this, then again while ");
            d_internal_condition(_ex,
                                 _t,
                                 _node->b);
            d_internal_put(_t,
                           ":");

            return;

        case D_AWK_N_FOR:
        {
            bool up = true;

            // a count by one from a start to a limit says so
            if (d_internal_is_counting_loop(_node,
                                            &up))
            {
                const struct dj_awk_node* const test = _node->b;

                d_internal_putf(_t,
                                "For each %s from ",
                                _node->a->a->text);
                d_internal_value(_ex,
                                 _t,
                                 _node->a->b);
                d_internal_put(_t,
                               (up) ? " up to " : " down to ");
                d_internal_value(_ex,
                                 _t,
                                 test->b);
                d_internal_put(_t,
                               ( (test->op == D_AWK_TOK_LT) ||
                                 (test->op == D_AWK_TOK_GT) )
                                   ? " (not including it):"
                                   : ":");

                return;
            }

            // any other is its three parts
            if (_node->a)
            {
                d_internal_put(_t,
                               "First ");
                d_internal_embedded(_ex,
                                    _t,
                                    _node->a);
                d_internal_put(_t,
                               "; then, ");
            }

            d_internal_put(_t,
                           "while ");
            d_internal_condition(_ex,
                                 _t,
                                 _node->b);
            d_internal_put(_t,
                           ", repeat");

            if (_node->c)
            {
                d_internal_put(_t,
                               ", and after each round ");
                d_internal_embedded(_ex,
                                    _t,
                                    _node->c);
            }

            d_internal_put(_t,
                           ":");
            d_internal_upper_first(_t);

            return;
        }

        case D_AWK_N_FORIN:
            d_internal_put(_t,
                           "For each key ");
            d_internal_value(_ex,
                             _t,
                             _node->a);
            d_internal_put(_t,
                           " of ");
            d_internal_value(_ex,
                             _t,
                             _node->b);
            d_internal_put(_t,
                           ", in no particular order:");

            return;

        case D_AWK_N_NEXT:
            d_internal_putf(_t,
                            "Stop here and go on to the next %s",
                            word);

            return;

        case D_AWK_N_NEXTFILE:
            d_internal_put(_t,
                           "Stop reading this file and go on to the "
                           "next");

            return;

        case D_AWK_N_EXIT:
            // in END it ends at once; elsewhere END still runs
            d_internal_put(_t,
                           (_stage == D_AWK_STAGE_AFTER)
                               ? "End the program now"
                               : "Stop reading input (the END rules "
                                 "still run)");

            if (_node->a)
            {
                d_internal_put(_t,
                               ", with the status ");
                d_internal_value(_ex,
                                 _t,
                                 _node->a);
            }

            return;

        case D_AWK_N_RETURN:
            // a result, or none
            if (_node->a)
            {
                d_internal_put(_t,
                               "Give back ");
                d_internal_value(_ex,
                                 _t,
                                 _node->a);
                d_internal_put(_t,
                               " as the result");
            }
            else
            {
                d_internal_put(_t,
                               "Return from this function");
            }

            return;

        case D_AWK_N_BREAK:
            d_internal_put(_t,
                           "Leave the loop");

            return;

        case D_AWK_N_CONTINUE:
            d_internal_put(_t,
                           "Go straight on to the loop's next round");

            return;

        case D_AWK_N_DELETE:
            d_internal_put(_t,
                           "Remove ");
            d_internal_list(_ex,
                            _t,
                            (const struct dj_awk_node* const*)_node->list,
                            _node->count,
                            " and ");
            d_internal_put(_t,
                           " from ");
            d_internal_value(_ex,
                             _t,
                             _node->a);

            return;

        case D_AWK_N_DELETE_ALL:
            d_internal_put(_t,
                           "Empty the array ");
            d_internal_value(_ex,
                             _t,
                             _node->a);

            return;

        case D_AWK_N_BLOCK:
            d_internal_put(_t,
                           "Do these:");

            return;

        default:
            d_internal_put(_t,
                           "Do this");

            return;
    }

    return;
}


//==============================================================================
// 9.  ITEMS
//==============================================================================

/**
 * @brief The detail the keywords' table gives a keyword.
 *
 * @param[in] _name  the name.
 * @return the detail; "" for a word that is no keyword.
 */
static
const char*
d_internal_keyword_detail(
    const char* _name
)
{
    const struct dj_internal_word* const word =
        d_internal_word_of(dj_internal_keywords,
                           D_INTERNAL_COUNT_OF(dj_internal_keywords),
                           _name);

    return (word) ? word->detail : "";
}

/**
 * @brief One more than the most values any call of a function gives it, in a
 *        tree, or 0 where nothing calls it.
 *
 * @note It goes along the first children in a loop, and calls itself for the
 *       others, where the stack has room.
 *
 * @param[in] _ex    the explanation being built.
 * @param[in] _node  the tree.
 * @param[in] _name  the function's name.
 * @return one more than the most values given; 0 where nothing calls it.
 */
static
size_t
d_internal_most_given(
    const struct dj_awk_explanation* _ex,
    const struct dj_awk_node*        _node,
    const char*                      _name
)
{
    size_t most = 0u;

    // no deeper than the stack has room for
    if (d_internal_stack_spent(&_ex->stack))
    {
        return 0u;
    }

    for (const struct dj_awk_node* at = _node; at; at = at->a)
    {
        // this node's own count, where it is such a call
        if ( (at->kind == D_AWK_N_CALL)  &&
             (at->text)                  &&
             (strcmp(at->text,
                     _name) == 0)        &&
             (at->count >= most) )
        {
            most = at->count + 1u;
        }

        const struct dj_awk_node* const fixed[3] = { at->b, at->c, at->d };

        for (size_t child = 0u; child < (3u + at->count); ++child)
        {
            const size_t below =
                d_internal_most_given(_ex,
                                      (child < 3u) ? fixed[child]
                                                   : at->list[child - 3u],
                                      _name);

            most = (below > most) ? below : most;
        }
    }

    return most;
}

/**
 * @brief The stable name of a node's kind, as an item gives it.
 *
 * @param[in] _node  the node.
 * @return the name; "unknown" for a kind past the table.
 */
static
const char*
d_internal_kind_name(
    const struct dj_awk_node* _node
)
{
    static const char* const names[] =
    {
        "number", "string", "regex", "variable", "field", "element",
        "assign", "choice", "operation", "unary", "join", "match", "in",
        "list", "pre-increment", "post-increment", "call", "builtin",
        "getline", "block", "expression", "print", "printf", "if", "while",
        "do", "for", "for-in", "next", "nextfile", "exit", "return",
        "break", "continue", "delete", "delete-all"
    };

    // a kind past the table is one this explainer does not know yet
    if ( (!_node) ||
         ((size_t)_node->kind >= D_INTERNAL_COUNT_OF(names)) )
    {
        return "unknown";
    }

    return names[_node->kind];
}

/**
 * @brief Appends an item.
 *
 * @param[in,out] _ex    the explanation.
 * @param[in]     _item  the item, its strings kept already.
 * @param[in]     _node  the node it was made from, or NULL.
 * @return Its index, or D_AWK_EXPLAIN_NONE when memory runs out.
 */
static
size_t
d_internal_add_item(
    struct dj_awk_explanation*          _ex,
    const struct dj_awk_explained_item* _item,
    const struct dj_awk_node*           _node
)
{
    // grow the item list, and the nodes beside it, when they are full
    if (_ex->item_count == _ex->item_capacity)
    {
        const size_t capacity = (_ex->item_capacity == 0u)
                                  ? 64u
                                  : (_ex->item_capacity * 2u);
        struct dj_awk_explained_item* const items =
            realloc(_ex->items,
                    capacity * sizeof(*items));

        // an item that cannot be held fails the explanation
        if (!items)
        {
            _ex->failed = true;

            return D_AWK_EXPLAIN_NONE;
        }

        _ex->items = items;

        const struct dj_awk_node** const nodes =
            realloc(_ex->item_nodes,
                    capacity * sizeof(*nodes));

        if (!nodes)
        {
            _ex->failed = true;

            return D_AWK_EXPLAIN_NONE;
        }

        _ex->item_nodes    = nodes;
        _ex->item_capacity = capacity;
    }

    _ex->items[_ex->item_count]      = *_item;
    _ex->item_nodes[_ex->item_count] = _node;

    return _ex->item_count++;
}

/**
 * @brief An item made from a node, below a parent: placed where the node was
 *        read, its strings kept.
 *
 * @param[in,out] _ex       the explanation being built.
 * @param[in]     _level    the level.
 * @param[in]     _parent   the parent item's index.
 * @param[in]     _node     the node.
 * @param[in]     _kind     the kind.
 * @param[in]     _title    the title, kept.
 * @param[in]     _summary  the summary, kept.
 * @param[in]     _detail   the detail, kept.
 * @return the item's index; D_AWK_EXPLAIN_NONE when it cannot be stored.
 */
static
size_t
d_internal_item_of(
    struct dj_awk_explanation* _ex,
    enum dj_awk_explain_level  _level,
    size_t                     _parent,
    const struct dj_awk_node*  _node,
    const char*                _kind,
    struct dj_internal_text*   _title,
    struct dj_internal_text*   _summary,
    struct dj_internal_text*   _detail
)
{
    const struct dj_awk_explained_item* const parent = &_ex->items[_parent];
    struct dj_awk_explained_item              item   = {0};

    item.level   = _level;
    item.stage   = parent->stage;
    item.parent  = _parent;
    item.group   = parent->group;
    item.depth   = parent->depth + 1u;
    item.start   = _node->start;
    item.end     = _node->end;
    item.kind    = _kind;
    item.title   = d_internal_keep(_ex,
                                   _title);
    item.summary = d_internal_keep(_ex,
                                   _summary);
    item.detail  = (_detail) ? d_internal_keep(_ex,
                                               _detail) : "";
    d_internal_place_of(_ex,
                        item.start,
                        &item.line,
                        &item.column);

    return d_internal_add_item(_ex,
                               &item,
                               _node);
}

/**
 * @brief Whether a node's child at a slot is read as true or false: the
 *        operands of and, or and not, a choice's test.
 *
 * @param[in] _node   the node.
 * @param[in] _child  the child.
 * @return true when the child is read as true or false; false otherwise.
 */
static
bool
d_internal_is_condition_child(
    const struct dj_awk_node* _node,
    const struct dj_awk_node* _child
)
{
    switch (_node->kind)
    {
        case D_AWK_N_BINARY:
            return ( (_node->op == D_AWK_TOK_AND) ||
                     (_node->op == D_AWK_TOK_OR) );

        case D_AWK_N_UNARY:
            return (_node->op == D_AWK_TOK_NOT);

        case D_AWK_N_TERNARY:
            return (_child == _node->a);

        default:
            return false;
    }
}

/**
 * @brief An expression's sentence: what kind of value it is, and its phrase.
 *
 * @param[in]     _ex      the explanation being built.
 * @param[in,out] _t       the text being built.
 * @param[in]     _node    the node.
 * @param[in]     _phrase  the expression's phrase.
 *
 * Long as a dispatch on the expression's kind is, each a phrase of its own.
 */
static
void
d_internal_expression_summary(
    struct dj_awk_explanation*     _ex,
    struct dj_internal_text*       _t,
    const struct dj_awk_node*      _node,
    const struct dj_internal_text* _phrase
)
{
    const char* const word = d_internal_line_word(_ex);

    switch (_node->kind)
    {
        case D_AWK_N_NUMBER:
            d_internal_put(_t,
                           "The number ");
            break;

        case D_AWK_N_STRING:
            d_internal_put(_t,
                           "The text ");
            d_internal_put_quoted(_t,
                                  _node->text,
                                  _node->length);
            d_internal_put(_t,
                           ( (_node->length == 1u)  &&
                             (_phrase->data)        &&
                             (_phrase->data[0] != '"') ) ? ": " : ".");

            // a named character is named after its quotes
            if ( (_node->length == 1u)  &&
                 (_phrase->data)        &&
                 (_phrase->data[0] != '"') )
            {
                d_internal_put_n(_t,
                                 _phrase->data,
                                 _phrase->length);
                d_internal_put(_t,
                               ".");
            }

            return;

        case D_AWK_N_REGEX:
            d_internal_put(_t,
                           "The pattern /");
            d_internal_put_n(_t,
                             _node->text,
                             _node->length);
            d_internal_put(_t,
                           "/.");

            return;

        case D_AWK_N_VAR:
        {
            struct dj_internal_symbol* const symbol = d_internal_name_of(_ex,
                                                                         _node);

            // a name is said by what it was settled as
            if ( (symbol) &&
                 (symbol->role == D_AWK_ROLE_ARRAY) )
            {
                d_internal_put(_t,
                               "The array ");
            }
            else if ( (symbol) &&
                      (symbol->role == D_AWK_ROLE_PARAMETER) )
            {
                d_internal_put(_t,
                               "The value given as ");
            }
            else if ( (symbol) &&
                      (symbol->role != D_AWK_ROLE_SPECIAL_VARIABLE) )
            {
                d_internal_put(_t,
                               "The variable ");
            }

            break;
        }

        case D_AWK_N_FIELD:
            d_internal_put_n(_t,
                             _phrase->data,
                             _phrase->length);
            d_internal_upper_first(_t);

            // the whole line is the line itself
            if (!d_internal_is_number(_node->a,
                                      0.0))
            {
                d_internal_putf(_t,
                                " of the current %s",
                                word);
            }

            d_internal_put(_t,
                           ".");

            return;

        default:
            break;
    }

    d_internal_put_n(_t,
                     _phrase->data,
                     _phrase->length);

    // a phrase that begins the sentence begins with a capital
    if ( (_t->length == _phrase->length) &&
         (_node->kind != D_AWK_N_VAR) )
    {
        d_internal_upper_first(_t);
    }

    d_internal_put(_t,
                   ".");

    return;
}

/**
 * @brief An item for each operand of a node.
 *
 * @param[in] _ex      the explanation being built.
 * @param[in] _parent  the parent item's index.
 * @param[in] _node    the node.
 */
static
void
d_internal_expression_children(
    struct dj_awk_explanation* _ex,
    size_t                     _parent,
    const struct dj_awk_node*  _node
)
{
    const struct dj_awk_node* const fixed[4] = { _node->a, _node->b,
                                                 _node->c, _node->d };

    for (size_t at = 0u; at < (4u + _node->count); ++at)
    {
        const struct dj_awk_node* const child = (at < 4u)
                                                    ? fixed[at]
                                                    : _node->list[at - 4u];

        d_internal_expression_items(_ex,
                                    _parent,
                                    child,
                                    (child) &&
                                    (d_internal_is_condition_child(_node,
                                                                   child)));
    }

    return;
}

/**
 * @brief An item for an expression, its phrase its title, and items for its
 *        parts beneath it.
 *
 * @param[in] _ex            the explanation being built.
 * @param[in] _parent        the parent item's index.
 * @param[in] _node          the expression.
 * @param[in] _as_condition  whether it is read as true or false.
 */
static
void
d_internal_expression_items(
    struct dj_awk_explanation* _ex,
    size_t                     _parent,
    const struct dj_awk_node*  _node,
    bool                       _as_condition
)
{
    // nothing has no item, nor what the stack has no room for; a failed
    // explanation makes no more
    if ( (!_node)                         ||
         (_ex->failed)                    ||
         (_parent == D_AWK_EXPLAIN_NONE)  ||
         (d_internal_stack_spent(&_ex->stack)) )
    {
        return;
    }

    // a parenthesised list is its elements
    if (_node->kind == D_AWK_N_GROUPLIST)
    {
        d_internal_expression_children(_ex,
                                       _parent,
                                       _node);

        return;
    }

    struct dj_internal_text title   = { NULL, 0u, 0u, false };
    struct dj_internal_text summary = { NULL, 0u, 0u, false };

    // a condition is said as a clause, any other value as a phrase
    if (_as_condition)
    {
        d_internal_condition(_ex,
                             &title,
                             _node);
        d_internal_put(&summary,
                       "True when ");
        d_internal_put_n(&summary,
                         title.data,
                         title.length);
        d_internal_put(&summary,
                       ".");
    }
    else
    {
        d_internal_value(_ex,
                         &title,
                         _node);
        d_internal_expression_summary(_ex,
                                      &summary,
                                      _node,
                                      &title);
    }

    const size_t item = d_internal_item_of(_ex,
                                           D_AWK_EXPLAIN_EXPRESSION,
                                           _parent,
                                           _node,
                                           d_internal_kind_name(_node),
                                           &title,
                                           &summary,
                                           NULL);

    d_internal_expression_children(_ex,
                                   item,
                                   _node);

    return;
}

/**
 * @brief The item of an if's else arm, "Otherwise:", placed from `else` to the
 *        end of the arm, with the arm's statements beneath it.
 *
 * @param[in,out] _ex      the explanation being built.
 * @param[in]     _parent  the parent item's index.
 * @param[in]     _if      the if node.
 */
static
void
d_internal_else_item(
    struct dj_awk_explanation* _ex,
    size_t                     _parent,
    const struct dj_awk_node*  _if
)
{
    const struct dj_awk_node* const arm   = _if->c;
    size_t                          start = arm->start;

    // the else keyword lies between the two arms
    for (size_t at = 0u; at < _ex->token_count; ++at)
    {
        if ( (_ex->tokens[at].kind == D_AWK_TOK_ELSE)  &&
             (_ex->tokens[at].start >= _if->b->end)    &&
             (_ex->tokens[at].end <= arm->start) )
        {
            start = _ex->tokens[at].start;
        }
    }

    struct dj_awk_node place = *arm;

    place.start = start;

    struct dj_internal_text title   = { NULL, 0u, 0u, false };
    struct dj_internal_text summary = { NULL, 0u, 0u, false };

    d_internal_put(&title,
                   "Otherwise:");
    d_internal_put(&summary,
                   "What runs when the condition was false: ");
    d_internal_condition(_ex,
                         &summary,
                         _if->a);
    d_internal_put(&summary,
                   " did not hold.");

    const size_t item = d_internal_item_of(_ex,
                                           D_AWK_EXPLAIN_STATEMENT,
                                           _parent,
                                           &place,
                                           "else",
                                           &title,
                                           &summary,
                                           NULL);

    // the item was made from a copy; it stands for the arm itself
    if (item != D_AWK_EXPLAIN_NONE)
    {
        _ex->item_nodes[item] = NULL;
    }

    d_internal_statement_items(_ex,
                               item,
                               arm);

    return;
}

/**
 * @brief What more a statement's item says: what its kind of statement does.
 *
 * @param[in,out] _t     the text being built.
 * @param[in]     _node  the node.
 */
static
void
d_internal_statement_detail(
    struct dj_internal_text*  _t,
    const struct dj_awk_node* _node
)
{
    const char* keyword = NULL;

    switch (_node->kind)
    {
        case D_AWK_N_PRINT:      keyword = "print";    break;
        case D_AWK_N_PRINTF:     keyword = "printf";   break;
        case D_AWK_N_IF:         keyword = "if";       break;
        case D_AWK_N_WHILE:      keyword = "while";    break;
        case D_AWK_N_DO:         keyword = "do";       break;
        case D_AWK_N_FOR:
        case D_AWK_N_FORIN:      keyword = "for";      break;
        case D_AWK_N_NEXT:       keyword = "next";     break;
        case D_AWK_N_NEXTFILE:   keyword = "nextfile"; break;
        case D_AWK_N_EXIT:       keyword = "exit";     break;
        case D_AWK_N_RETURN:     keyword = "return";   break;
        case D_AWK_N_BREAK:      keyword = "break";    break;
        case D_AWK_N_CONTINUE:   keyword = "continue"; break;
        case D_AWK_N_DELETE:
        case D_AWK_N_DELETE_ALL: keyword = "delete";   break;
        default:                                       break;
    }

    // a keyword's statement is said by the keyword's words
    if (keyword)
    {
        const struct dj_internal_word* const word =
            d_internal_word_of(dj_internal_keywords,
                               D_INTERNAL_COUNT_OF(dj_internal_keywords),
                               keyword);

        d_internal_put(_t,
                       (word) ? word->detail : "");

        return;
    }

    // an assignment, a count or a call
    if ( (_node->kind == D_AWK_N_EXPR_STMT) &&
         (_node->a) )
    {
        switch (_node->a->kind)
        {
            case D_AWK_N_ASSIGN:
                d_internal_put(_t,
                               "Changes what a name, a field or an "
                               "array's entry holds. The = sets it; += "
                               "-= *= /= %= ^= change it by the value on "
                               "the right.");
                break;

            case D_AWK_N_PREINCR:
            case D_AWK_N_POSTINCR:
                d_internal_put(_t,
                               "++ adds 1 and -- takes 1 away. A name "
                               "never set counts from 0, so x++ counts "
                               "from the first time it runs.");
                break;

            default:
                break;
        }
    }

    return;
}

/**
 * @brief The item of one statement, and below it its values and any statements
 *        it holds.
 *
 * @param[in] _ex      the explanation being built.
 * @param[in] _parent  the parent item's index.
 * @param[in] _node    the statement.
 *
 * Long as a dispatch on the statement's kind is, each with its sentence and
 * what it holds beneath it.
 */
static
void
d_internal_statement_item(
    struct dj_awk_explanation* _ex,
    size_t                     _parent,
    const struct dj_awk_node*  _node
)
{
    struct dj_internal_text title   = { NULL, 0u, 0u, false };
    struct dj_internal_text summary = { NULL, 0u, 0u, false };
    struct dj_internal_text detail  = { NULL, 0u, 0u, false };

    d_internal_instruction(_ex,
                           &title,
                           _node,
                           _ex->items[_parent].stage);

    // a statement's sentence ends with a full stop, a head with its colon
    d_internal_put_n(&summary,
                     title.data,
                     title.length);

    if ( (title.length == 0u) ||
         (title.data[title.length - 1u] != ':') )
    {
        d_internal_put(&summary,
                       ".");
    }

    d_internal_statement_detail(&detail,
                                _node);

    const size_t item = d_internal_item_of(_ex,
                                           D_AWK_EXPLAIN_STATEMENT,
                                           _parent,
                                           _node,
                                           d_internal_kind_name(_node),
                                           &title,
                                           &summary,
                                           &detail);

    // a failed explanation makes no more
    if (item == D_AWK_EXPLAIN_NONE)
    {
        return;
    }

    // its values, and the statements it holds, beneath it
    switch (_node->kind)
    {
        case D_AWK_N_EXPR_STMT:
            // the expression is the statement; its parts are beneath it
            if (_node->a)
            {
                d_internal_expression_children(_ex,
                                               item,
                                               _node->a);
            }

            break;

        case D_AWK_N_IF:
            d_internal_expression_items(_ex,
                                        item,
                                        _node->a,
                                        true);
            d_internal_statement_items(_ex,
                                       item,
                                       _node->b);

            // the else arm is a statement of its own, "Otherwise:"
            if (_node->c)
            {
                d_internal_else_item(_ex,
                                     item,
                                     _node);
            }

            break;

        case D_AWK_N_WHILE:
            d_internal_expression_items(_ex,
                                        item,
                                        _node->a,
                                        true);
            d_internal_statement_items(_ex,
                                       item,
                                       _node->b);
            break;

        case D_AWK_N_DO:
            d_internal_statement_items(_ex,
                                       item,
                                       _node->a);
            d_internal_expression_items(_ex,
                                        item,
                                        _node->b,
                                        true);
            break;

        case D_AWK_N_FOR:
            d_internal_expression_items(_ex,
                                        item,
                                        _node->a,
                                        false);
            d_internal_expression_items(_ex,
                                        item,
                                        _node->b,
                                        true);
            d_internal_expression_items(_ex,
                                        item,
                                        _node->c,
                                        false);
            d_internal_statement_items(_ex,
                                       item,
                                       _node->d);
            break;

        case D_AWK_N_FORIN:
            d_internal_expression_items(_ex,
                                        item,
                                        _node->a,
                                        false);
            d_internal_expression_items(_ex,
                                        item,
                                        _node->b,
                                        false);
            d_internal_statement_items(_ex,
                                       item,
                                       _node->d);
            break;

        default:
            d_internal_expression_children(_ex,
                                           item,
                                           _node);
            break;
    }

    return;
}

/**
 * @brief The items of a statement or of a block's statements, a nested block's
 *        statements counted as its own and the empty statement as none.
 *
 * @note Recursive, as the parser is.
 *
 * @param[in] _ex      the explanation being built.
 * @param[in] _parent  the parent item's index.
 * @param[in] _node    the statement or block.
 */
static
void
d_internal_statement_items(
    struct dj_awk_explanation* _ex,
    size_t                     _parent,
    const struct dj_awk_node*  _node
)
{
    // nothing has no item, nor what the stack has no room for; a failed
    // explanation makes no more
    if ( (!_node)                         ||
         (_ex->failed)                    ||
         (_parent == D_AWK_EXPLAIN_NONE)  ||
         (d_internal_stack_spent(&_ex->stack)) )
    {
        return;
    }

    // a block is its statements
    if (_node->kind == D_AWK_N_BLOCK)
    {
        for (size_t at = 0u; at < _node->count; ++at)
        {
            d_internal_statement_items(_ex,
                                       _parent,
                                       _node->list[at]);
        }

        return;
    }

    d_internal_statement_item(_ex,
                              _parent,
                              _node);

    return;
}

/**
 * @brief A rule's panel caption, from when it runs.
 *
 * @param[in]     _ex    the explanation being built.
 * @param[in,out] _t     the text being built.
 * @param[in]     _rule  the rule.
 *
 * Long as each kind of pattern a rule may have is titled in turn.
 */
static
void
d_internal_rule_title(
    struct dj_awk_explanation* _ex,
    struct dj_internal_text*   _t,
    const struct dj_awk_rule*  _rule
)
{
    const struct dj_awk_node* const pattern = _rule->pattern;
    const char* const               word    = d_internal_line_word(_ex);

    switch (_rule->kind)
    {
        case D_AWK_RULE_BEGIN:
            d_internal_put(_t,
                           (_ex->reads_input)
                               ? "Before reading any input"
                               : "When the program starts");

            return;

        case D_AWK_RULE_END:
            d_internal_putf(_t,
                            "After the last %s",
                            word);

            return;

        default:
            break;
    }

    // no pattern: every line
    if (!pattern)
    {
        d_internal_putf(_t,
                        "For every %s",
                        word);

        return;
    }

    // a range runs from a line matching one to the next matching the other
    if (_rule->pattern_end)
    {
        const struct dj_awk_node* const ends[2] = { pattern,
                                                    _rule->pattern_end };

        d_internal_putf(_t,
                        "For the %ss from one",
                        word);

        for (size_t at = 0u; at < 2u; ++at)
        {
            d_internal_put(_t,
                           (at == 0u) ? "" : " through the next");

            // a pattern says what the line does; anything else, where
            if (ends[at]->kind == D_AWK_N_REGEX)
            {
                d_internal_put(_t,
                               " that ");
                d_internal_regex_test(_t,
                                      ends[at],
                                      false);
            }
            else
            {
                d_internal_put(_t,
                               " where ");
                d_internal_condition(_ex,
                                     _t,
                                     ends[at]);
            }
        }

        return;
    }

    // the patterns said best whole
    if (pattern->kind == D_AWK_N_REGEX)
    {
        d_internal_putf(_t,
                        "For every %s that ",
                        word);
        d_internal_regex_test(_t,
                              pattern,
                              false);

        return;
    }

    if ( (pattern->kind == D_AWK_N_UNARY)  &&
         (pattern->op == D_AWK_TOK_NOT)    &&
         (pattern->a)                      &&
         (pattern->a->kind == D_AWK_N_REGEX) )
    {
        d_internal_putf(_t,
                        "For every %s that ",
                        word);
        d_internal_regex_test(_t,
                              pattern->a,
                              true);

        return;
    }

    if ( (pattern->kind == D_AWK_N_BINARY)  &&
         (d_internal_is_name(pattern->a,
                             "NR"))         &&
         (d_internal_is_number(pattern->b,
                               1.0)) )
    {
        // the first line, or every one after it
        if (pattern->op == D_AWK_TOK_EQ)
        {
            d_internal_putf(_t,
                            "For the first %s only",
                            word);

            return;
        }

        if ( (pattern->op == D_AWK_TOK_GT) ||
             (pattern->op == D_AWK_TOK_NE) )
        {
            d_internal_putf(_t,
                            "For every %s after the first",
                            word);

            return;
        }
    }

    if (d_internal_is_seen_idiom(pattern))
    {
        const struct dj_awk_node* const element = pattern->a->a;

        // keyed by the whole line: each line the first time it appears
        if ( (element->count == 1u)                     &&
             (element->list[0]->kind == D_AWK_N_FIELD)  &&
             (d_internal_is_number(element->list[0]->a,
                                   0.0)) )
        {
            d_internal_putf(_t,
                            "For every %s not seen before",
                            word);

            return;
        }

        d_internal_putf(_t,
                        "For the first %s with each ",
                        word);
        d_internal_list(_ex,
                        _t,
                        (const struct dj_awk_node* const*)element->list,
                        element->count,
                        " and ");

        return;
    }

    d_internal_putf(_t,
                    "For every %s where ",
                    word);
    d_internal_condition(_ex,
                         _t,
                         pattern);

    return;
}

/**
 * @brief A rule's group: its caption, what it says of itself, its pattern's
 *        items and its statements'.
 *
 * @param[in,out] _ex    the explanation being built.
 * @param[in]     _rule  the rule.
 *
 * Long as a dispatch on the rule's kind is, each with its title and its
 * statements beneath it.
 */
static
void
d_internal_rule_item(
    struct dj_awk_explanation* _ex,
    const struct dj_awk_rule*  _rule
)
{
    struct dj_awk_explained_item item    = {0};
    struct dj_internal_text      title   = { NULL, 0u, 0u, false };
    struct dj_internal_text      summary = { NULL, 0u, 0u, false };
    struct dj_internal_text      detail  = { NULL, 0u, 0u, false };
    const char* const            word    = d_internal_line_word(_ex);

    d_internal_rule_title(_ex,
                          &title,
                          _rule);

    switch (_rule->kind)
    {
        case D_AWK_RULE_BEGIN:
            item.stage = D_AWK_STAGE_BEFORE;
            item.kind  = "begin";
            // a program of BEGIN alone reads no input at all
            if (_ex->reads_input)
            {
                d_internal_putf(&summary,
                                "Runs once, before the first %s "
                                "is read.",
                                word);
            }
            else
            {
                d_internal_put(&summary,
                               "Runs once, and is the whole "
                               "program: it reads no input.");
            }

            d_internal_put(&detail,
                           d_internal_keyword_detail("BEGIN"));
            break;

        case D_AWK_RULE_END:
            item.stage = D_AWK_STAGE_AFTER;
            item.kind  = "end";
            d_internal_put(&summary,
                           "Runs once, after all the input has "
                           "been read.");
            d_internal_put(&detail,
                           d_internal_keyword_detail("END"));
            break;

        default:
            item.stage = D_AWK_STAGE_EACH;
            item.kind  = (_rule->pattern_end) ? "range"
                       : (_rule->pattern)     ? "rule"
                                              : "every";
            d_internal_putf(&summary,
                            "Runs for each %s of input",
                            word);

            // what it holds for
            if (_rule->pattern_end)
            {
                d_internal_putf(&summary,
                                " in such a run of %ss",
                                word);
            }
            else if (_rule->pattern)
            {
                d_internal_put(&summary,
                               " for which this holds: ");
                d_internal_condition(_ex,
                                     &summary,
                                     _rule->pattern);
            }

            d_internal_put(&summary,
                           ".");

            // with no action it prints
            if (!_rule->action)
            {
                d_internal_putf(&summary,
                                " Having no action of its own, it "
                                "prints the %s.",
                                word);
            }

            d_internal_putf(&detail,
                            "A rule is a pattern and an action: "
                            "for each %s, in turn, every rule's "
                            "pattern is tested, top to bottom, and "
                            "the action of each that holds runs. A "
                            "rule with no pattern holds for every "
                            "%s; one with no action prints the %s.",
                            word,
                            word,
                            word);
            break;
    }

    item.level   = D_AWK_EXPLAIN_GROUP;
    item.parent  = D_AWK_EXPLAIN_NONE;
    item.group   = _ex->item_count;
    item.depth   = 0u;
    item.start   = _rule->start;
    item.end     = _rule->end;
    item.line    = _rule->line;
    item.column  = _rule->column;
    item.title   = d_internal_keep(_ex,
                                   &title);
    item.summary = d_internal_keep(_ex,
                                   &summary);
    item.detail  = d_internal_keep(_ex,
                                   &detail);

    const size_t group = d_internal_add_item(_ex,
                                             &item,
                                             NULL);

    // a failed explanation makes no more
    if (group == D_AWK_EXPLAIN_NONE)
    {
        return;
    }

    d_internal_expression_items(_ex,
                                group,
                                _rule->pattern,
                                true);
    d_internal_expression_items(_ex,
                                group,
                                _rule->pattern_end,
                                true);

    // the action's statements, or the print a rule without one does
    if (_rule->action)
    {
        d_internal_statement_items(_ex,
                                   group,
                                   _rule->action);
    }
    else
    {
        struct dj_awk_explained_item printing = item;
        struct dj_internal_text      said     = { NULL, 0u, 0u, false };
        struct dj_internal_text      why      = { NULL, 0u, 0u, false };

        d_internal_putf(&said,
                        "Print the whole %s",
                        word);
        d_internal_putf(&why,
                        "Print the whole %s: a rule with no action "
                        "prints it.",
                        word);
        printing.level   = D_AWK_EXPLAIN_STATEMENT;
        printing.parent  = group;
        printing.group   = group;
        printing.depth   = 1u;
        printing.kind    = "print";
        printing.title   = d_internal_keep(_ex,
                                           &said);
        printing.summary = d_internal_keep(_ex,
                                           &why);
        printing.detail  = d_internal_keyword_detail("print");
        (void)d_internal_add_item(_ex,
                                  &printing,
                                  NULL);
    }

    return;
}

/**
 * @brief How many of a function's parameters its header writes as parameters:
 *        by awk's convention its own working variables follow a wider gap, more
 *        than one blank or a line break after the comma, so those before the
 *        first such gap are the parameters.
 *
 * @param[in] _ex        the explanation being built.
 * @param[in] _function  the function.
 * @return how many of its names are parameters.
 */
static
size_t
d_internal_written_parameters(
    const struct dj_awk_explanation* _ex,
    const struct dj_awk_function*    _function
)
{
    size_t names = 0u;

    for (size_t at = 0u; at < _ex->token_count; ++at)
    {
        const struct dj_awk_explained_token* const token = &_ex->tokens[at];

        // only the header's names, between `function` and the body
        if ( (token->start < _function->start) ||
             (token->kind == D_AWK_TOK_LBRACE) )
        {
            if (token->start >= _function->start)
            {
                break;
            }

            continue;
        }

        if ( (token->kind != D_AWK_TOK_NAME)  ||
             (at == 0u)                       ||
             (_ex->tokens[at - 1u].kind == D_AWK_TOK_FUNCTION) )
        {
            continue;
        }

        // a name after a comma and a wide gap begins the working variables
        if ( (_ex->tokens[at - 1u].kind == D_AWK_TOK_COMMA) &&
             ( ((token->start - _ex->tokens[at - 1u].end) > 1u) ||
               (memchr(&_ex->source[_ex->tokens[at - 1u].end],
                       '\n',
                       token->start - _ex->tokens[at - 1u].end)) ) )
        {
            return names;
        }

        names++;
    }

    return _function->param_count;
}

/**
 * @brief A function's group: "Helper: name(a, b)", titled by the values a call
 *        gives it, its parameters said - those no call fills in as its own
 *        working variables - and its statements.
 *
 * @param[in,out] _ex        the explanation being built.
 * @param[in]     _index     the function's index.
 * @param[in]     _function  the function.
 *
 * Long as a function's parameters, locals, calls and statements are each said
 * in turn.
 */
static
void
d_internal_function_item(
    struct dj_awk_explanation*    _ex,
    size_t                        _index,
    const struct dj_awk_function* _function
)
{
    struct dj_awk_explained_item item    = {0};
    struct dj_internal_text      title   = { NULL, 0u, 0u, false };
    struct dj_internal_text      summary = { NULL, 0u, 0u, false };
    struct dj_internal_text      detail  = { NULL, 0u, 0u, false };
    const struct dj_awk_program* program = _ex->program;
    size_t                       given   = 0u;

    // the most values any call gives it: past them, parameters are locals
    for (size_t at = 0u; at < program->rule_count; ++at)
    {
        const size_t found[3] =
        {
            d_internal_most_given(_ex,
                                  program->rules[at].pattern,
                                  _function->name),
            d_internal_most_given(_ex,
                                  program->rules[at].pattern_end,
                                  _function->name),
            d_internal_most_given(_ex,
                                  program->rules[at].action,
                                  _function->name)
        };

        for (size_t k = 0u; k < 3u; ++k)
        {
            given = (found[k] > given) ? found[k] : given;
        }
    }

    for (size_t at = 0u; at < program->function_count; ++at)
    {
        const size_t found = d_internal_most_given(_ex,
                                                   program->functions[at].body,
                                                   _function->name);

        given = (found > given) ? found : given;
    }

    // what the calls give; a function no one calls is read as written,
    // its working variables after the wider gap awk's convention leaves
    given = (given > 0u) ? (given - 1u)
                         : d_internal_written_parameters(_ex,
                                                         _function);

    d_internal_put(&title,
                   "Helper: ");
    d_internal_put(&title,
                   _function->name);
    d_internal_put(&title,
                   "(");

    // the title names what a call gives it; its working names are said below
    for (size_t at = 0u;
         ( (at < given) &&
           (at < _function->param_count) );
         ++at)
    {
        d_internal_put(&title,
                       (at > 0u) ? ", " : "");
        d_internal_put(&title,
                       _function->params[at]);
    }

    d_internal_put(&title,
                   ")");

    d_internal_put(&summary,
                   "A function, ");
    d_internal_put(&summary,
                   _function->name);
    d_internal_put(&summary,
                   ", run wherever the program calls it");

    // the values it is given, and the names it keeps for itself
    if ( (given > 0u) &&
         (_function->param_count > 0u) )
    {
        d_internal_put(&summary,
                       ", given ");

        for (size_t at = 0u;
             ( (at < given) &&
               (at < _function->param_count) );
             ++at)
        {
            d_internal_put(&summary,
                           (at == 0u) ? ""
                           : ((at + 1u) == given) ? " and "
                                                  : ", ");
            d_internal_put(&summary,
                           _function->params[at]);
        }
    }

    d_internal_put(&summary,
                   ".");

    if (given < _function->param_count)
    {
        d_internal_put(&summary,
                       " ");

        for (size_t at = given; at < _function->param_count; ++at)
        {
            d_internal_put(&summary,
                           (at == given) ? ""
                           : ((at + 1u) == _function->param_count)
                                 ? " and "
                                 : ", ");
            d_internal_put(&summary,
                           _function->params[at]);
        }

        d_internal_put(&summary,
                       ((_function->param_count - given) == 1u)
                           ? " is its own working variable: no "
                             "call gives it a value."
                           : " are its own working variables: no "
                             "call gives them values.");
    }

    d_internal_put(&detail,
                   d_internal_keyword_detail("function"));

    item.level   = D_AWK_EXPLAIN_GROUP;
    item.stage   = D_AWK_STAGE_HELPER;
    item.parent  = D_AWK_EXPLAIN_NONE;
    item.group   = _ex->item_count;
    item.depth   = 0u;
    item.start   = _function->start;
    item.end     = _function->end;
    item.line    = _function->line;
    item.column  = _function->column;
    item.kind    = "function";
    item.title   = d_internal_keep(_ex,
                                   &title);
    item.summary = d_internal_keep(_ex,
                                   &summary);
    item.detail  = d_internal_keep(_ex,
                                   &detail);

    const size_t group = d_internal_add_item(_ex,
                                             &item,
                                             NULL);

    // its parameters past what any call gives are its locals
    for (size_t at = given; at < _function->param_count; ++at)
    {
        struct dj_internal_symbol* const symbol =
            d_internal_symbol(_ex,
                              _function->params[at],
                              _index);

        if ( (symbol) &&
             (symbol->role == D_AWK_ROLE_PARAMETER) )
        {
            symbol->role = D_AWK_ROLE_LOCAL;
        }
    }

    d_internal_statement_items(_ex,
                               group,
                               _function->body);

    return;
}

/**
 * @brief Every group in the order the storyboard runs: BEGIN rules, the rules
 *        for each line, END rules, then the functions.
 *
 * @param[in] _ex  the explanation being built.
 */
static
void
d_internal_build_items(
    struct dj_awk_explanation* _ex
)
{
    const struct dj_awk_program* const program  = _ex->program;
    const enum dj_awk_rule_kind        order[3] = { D_AWK_RULE_BEGIN,
                                                    D_AWK_RULE_MAIN,
                                                    D_AWK_RULE_END };

    for (size_t stage = 0u; stage < 3u; ++stage)
    {
        for (size_t at = 0u; at < program->rule_count; ++at)
        {
            // each stage's rules in the order they are written
            if (program->rules[at].kind == order[stage])
            {
                d_internal_rule_item(_ex,
                                     &program->rules[at]);
            }
        }
    }

    for (size_t at = 0u; at < program->function_count; ++at)
    {
        d_internal_function_item(_ex,
                                 at,
                                 &program->functions[at]);
    }

    return;
}


//==============================================================================
// 10. TOKENS SAID
//==============================================================================

/**
 * @brief The innermost item whose bytes hold a stretch: the narrowest, and of
 *        two as narrow the later made, which is the deeper.
 *
 * @param[in] _ex     the explanation being built.
 * @param[in] _start  the offset where it starts.
 * @param[in] _end    the offset where it ends.
 * @return the item's index; D_AWK_EXPLAIN_NONE when no item holds the stretch.
 */
static
size_t
d_internal_innermost(
    const struct dj_awk_explanation* _ex,
    size_t                           _start,
    size_t                           _end
)
{
    size_t best  = D_AWK_EXPLAIN_NONE;
    size_t width = (size_t)-1;

    for (size_t at = 0u; at < _ex->item_count; ++at)
    {
        const struct dj_awk_explained_item* const item = &_ex->items[at];

        // an item holds the stretch when it starts before it and ends after
        if ( (item->start <= _start)  &&
             (_end <= item->end)      &&
             ((item->end - item->start) <= width) )
        {
            best  = at;
            width = item->end - item->start;
        }
    }

    return best;
}

/**
 * @brief The node an item was made from, or NULL; and the node of the nearest
 *        item above it made from one.
 *
 * @param[in]  _ex     the explanation being built.
 * @param[in]  _item   the item's index.
 * @param[out] _outer  receives the nearest node above, or NULL.
 * @return the node; NULL when the item was made from none.
 */
static
const struct dj_awk_node*
d_internal_node_at(
    const struct dj_awk_explanation* _ex,
    size_t                           _item,
    const struct dj_awk_node**       _outer
)
{
    *_outer = NULL;

    // no item, no node
    if (_item == D_AWK_EXPLAIN_NONE)
    {
        return NULL;
    }

    for (size_t up = _ex->items[_item].parent;
         up != D_AWK_EXPLAIN_NONE;
         up = _ex->items[up].parent)
    {
        // the first item above made from a node
        if (_ex->item_nodes[up])
        {
            *_outer = _ex->item_nodes[up];
            break;
        }
    }

    return _ex->item_nodes[_item];
}

/**
 * @brief The index of the function a group defines, or D_AWK_EXPLAIN_NONE.
 *
 * @param[in] _ex    the explanation being built.
 * @param[in] _item  the item's index.
 * @return the function's index; D_AWK_EXPLAIN_NONE when the item defines none.
 */
static
size_t
d_internal_function_of_group(
    const struct dj_awk_explanation* _ex,
    size_t                           _item
)
{
    // no item is in no function
    if ( (_item == D_AWK_EXPLAIN_NONE) ||
         (!_ex->program) )
    {
        return D_AWK_EXPLAIN_NONE;
    }

    const struct dj_awk_explained_item* const group =
        &_ex->items[_ex->items[_item].group];

    // a function's group begins where the function does
    for (size_t at = 0u;
         ( (group->stage == D_AWK_STAGE_HELPER) &&
           (at < _ex->program->function_count) );
         ++at)
    {
        if (_ex->program->functions[at].start == group->start)
        {
            return at;
        }
    }

    return D_AWK_EXPLAIN_NONE;
}

/**
 * @brief Says what the escapes in a quoted text or a pattern stand for, as a
 *        sentence after the rest.
 *
 * @param[in,out] _t       the text being built.
 * @param[in]     _text    the text.
 * @param[in]     _length  the length of `_text`, in bytes.
 */
static
void
d_internal_escapes(
    struct dj_internal_text* _t,
    const char*              _text,
    size_t                   _length
)
{
    // dj_internal_escape
    //   struct: an escape and what it stands for.
    struct dj_internal_escape
    {
        char        letter;
        const char* means;
    };

    static const struct dj_internal_escape escapes[] =
    {
        { 'n', "a new line" }, { 't', "a tab" }, { 'r', "a carriage return" },
        { '"', "a double quote" }, { '\\', "a backslash" },
        { '/', "a slash" }, { 'a', "a bell" }, { 'b', "a backspace" },
        { 'f', "a form feed" }, { 'v', "a vertical tab" }
    };

    bool said[D_INTERNAL_COUNT_OF(escapes)] = { false };
    bool any                                = false;

    for (size_t at = 0u; (at + 1u) < _length; ++at)
    {
        // only a backslash begins an escape
        if (_text[at] != '\\')
        {
            continue;
        }

        for (size_t e = 0u; e < D_INTERNAL_COUNT_OF(escapes); ++e)
        {
            // each escape is said once, however often it appears
            if ( (escapes[e].letter == _text[at + 1u]) &&
                 (!said[e]) )
            {
                d_internal_put(_t,
                               (any) ? "; " : " In it, ");
                d_internal_putf(_t,
                                "\\%c is %s",
                                escapes[e].letter,
                                escapes[e].means);
                said[e] = true;
                any     = true;
            }
        }

        at++;
    }

    d_internal_put(_t,
                   (any) ? "." : "");

    return;
}

/**
 * @brief Says a bracket expression, [...], from after its `[` to its `]`.
 *
 * @param[in,out] _t       the text being built.
 * @param[in]     _text    the text.
 * @param[in]     _length  the length of `_text`, in bytes.
 */
static
void
d_internal_regex_class(
    struct dj_internal_text* _t,
    const char*              _text,
    size_t                   _length
)
{
    // dj_internal_class_name
    //   struct: a character class and what it is called.
    struct dj_internal_class_name
    {
        const char* name;
        const char* means;
    };

    static const struct dj_internal_class_name classes[] =
    {
        { "[:digit:]", "a digit" }, { "[:alpha:]", "a letter" },
        { "[:alnum:]", "a letter or digit" }, { "[:upper:]", "a capital" },
        { "[:lower:]", "a small letter" }, { "[:space:]", "a blank" },
        { "[:blank:]", "a space or tab" },
        { "[:punct:]", "a punctuation mark" },
        { "[:xdigit:]", "a hex digit" }, { "[:cntrl:]", "a control character" },
        { "[:print:]", "a printable character" },
        { "[:graph:]", "a visible character" }
    };

    size_t at    = 0u;
    bool   first = true;

    // a ^ first makes it any character but these
    if ( (at < _length) &&
         (_text[at] == '^') )
    {
        d_internal_put(_t,
                       "any one character except ");
        at++;
    }
    else
    {
        d_internal_put(_t,
                       "one of ");
    }

    while (at < _length)
    {
        d_internal_put(_t,
                       (first) ? "" : ", ");
        first = false;

        // a named class
        if (_text[at] == '[')
        {
            bool named = false;

            for (size_t c = 0u; c < D_INTERNAL_COUNT_OF(classes); ++c)
            {
                const size_t n = strlen(classes[c].name);

                if ( ((at + n) <= _length) &&
                     (memcmp(&_text[at],
                             classes[c].name,
                             n) == 0) )
                {
                    d_internal_put(_t,
                                   classes[c].means);
                    at   += n;
                    named = true;
                    break;
                }
            }

            if (named)
            {
                continue;
            }
        }

        // a range: a-z
        if ( ((at + 2u) < _length) &&
             (_text[at + 1u] == '-') )
        {
            d_internal_putf(_t,
                            "%c to %c",
                            _text[at],
                            _text[at + 2u]);
            at += 3u;

            continue;
        }

        d_internal_putf(_t,
                        "\"%c\"",
                        _text[at]);
        at++;
    }

    return;
}

/**
 * @brief Says a pattern's parts in order: "the start of the text, then one of 0
 *        to 9, one or more times, then the end of the text".
 *
 * @param[in,out] _t       the text being built.
 * @param[in]     _text    the text.
 * @param[in]     _length  the length of `_text`, in bytes.
 *
 * Long as a regular expression is read a part at a time - alternatives, atoms,
 * classes, runs and repeats - each said as it is met.
 */
static
void
d_internal_regex_parts(
    struct dj_internal_text* _t,
    const char*              _text,
    size_t                   _length
)
{
    size_t at    = 0u;
    bool   first = true;

    while (at < _length)
    {
        const char ch = _text[at];

        // an alternative begins: either what came before, or what follows
        if (ch == '|')
        {
            d_internal_put(_t,
                           "; or else ");
            first = true;
            at++;

            continue;
        }

        d_internal_put(_t,
                       (first) ? "" : ", then ");
        first = false;

        // the atom
        if (ch == '^')
        {
            d_internal_put(_t,
                           "the start of the text");
            at++;
        }
        else if (ch == '$')
        {
            d_internal_put(_t,
                           "the end of the text");
            at++;
        }
        else if (ch == '.')
        {
            d_internal_put(_t,
                           "any one character");
            at++;
        }
        else if (ch == '[')
        {
            size_t close = at + 1u;

            // a ] first, or after ^, is a member, not the end
            if ( (close < _length) &&
                 (_text[close] == '^') )
            {
                close++;
            }

            if ( (close < _length) &&
                 (_text[close] == ']') )
            {
                close++;
            }

            while ( (close < _length) &&
                    (_text[close] != ']') )
            {
                // a named class holds brackets of its own
                if ( (_text[close] == '[')     &&
                     ((close + 1u) < _length)  &&
                     (_text[close + 1u] == ':') )
                {
                    const char* const end = strstr(&_text[close],
                                                   ":]");

                    close = (end) ? (size_t)(end - _text) + 2u : _length;

                    continue;
                }

                close++;
            }

            d_internal_regex_class(_t,
                                   &_text[at + 1u],
                                   close - at - 1u);
            at = (close < _length) ? (close + 1u) : _length;
        }
        else if (ch == '(')
        {
            size_t depth = 1u;
            size_t close = at + 1u;

            while ( (close < _length) &&
                    (depth > 0u) )
            {
                depth += (_text[close] == '(') ? 1u : 0u;
                depth -= (_text[close] == ')') ? 1u : 0u;
                close += (depth > 0u) ? 1u : 0u;
            }

            d_internal_put(_t,
                           "a group: (");
            d_internal_regex_parts(_t,
                                   &_text[at + 1u],
                                   close - at - 1u);
            d_internal_put(_t,
                           ")");
            at = (close < _length) ? (close + 1u) : _length;
        }
        else if ( (ch == '\\') &&
                  ((at + 1u) < _length) )
        {
            const char next = _text[at + 1u];

            d_internal_putf(_t,
                            (next == 'n') ? "a new line"
                          : (next == 't') ? "a tab"
                                          : "the character \"%c\"",
                            next);
            at += 2u;
        }
        else
        {
            size_t run = at;

            // a run of plain characters is said as text
            while ( (run < _length) &&
                    (!strchr("\\^$.[]|()*+?{}",
                             _text[run])) )
            {
                run++;
            }

            // the last character of a run a repeat follows is its own atom
            if ( ((run - at) > 1u)  &&
                 (run < _length)    &&
                 (strchr("*+?{",
                         _text[run])) )
            {
                run--;
            }

            run = (run == at) ? (at + 1u) : run;
            d_internal_put(_t,
                           "\"");
            d_internal_put_n(_t,
                             &_text[at],
                             run - at);
            d_internal_put(_t,
                           "\"");
            at = run;
        }

        // what repeats it
        if (at < _length)
        {
            switch (_text[at])
            {
                case '*':
                    d_internal_put(_t,
                                   ", any number of times (or not at "
                                   "all)");
                    at++;
                    break;

                case '+':
                    d_internal_put(_t,
                                   ", once or more");
                    at++;
                    break;

                case '?':
                    d_internal_put(_t,
                                   ", optionally");
                    at++;
                    break;

                case '{':
                {
                    const char* const close = memchr(&_text[at],
                                                     '}',
                                                     _length - at);
                    const size_t      end   = (close)
                                                  ? (size_t)(close - _text)
                                                  : _length;

                    d_internal_put(_t,
                                   ", repeated {");
                    d_internal_put_n(_t,
                                     &_text[at + 1u],
                                     end - at - 1u);
                    d_internal_put(_t,
                                   "} times");
                    at = (end < _length) ? (end + 1u) : _length;
                    break;
                }

                default:
                    break;
            }
        }
    }

    return;
}

/**
 * @brief What a pattern matches, said part by part.
 *
 * @param[in,out] _t       the text being built.
 * @param[in]     _text    the text.
 * @param[in]     _length  the length of `_text`, in bytes.
 */
static
void
d_internal_regex_detail(
    struct dj_internal_text* _t,
    const char*              _text,
    size_t                   _length
)
{
    // plain text is looked for as it is
    if (d_internal_is_plain(_text,
                            _length))
    {
        d_internal_put(_t,
                       "A pattern of plain characters: it matches "
                       "wherever ");
        d_internal_put_quoted(_t,
                              _text,
                              _length);
        d_internal_put(_t,
                       " appears, anywhere in the text.");

        return;
    }

    d_internal_put(_t,
                   "A pattern (a regular expression). It matches "
                   "text holding, in order: ");
    d_internal_regex_parts(_t,
                           _text,
                           _length);
    d_internal_put(_t,
                   ".");

    return;
}

/**
 * @brief What a printf format lays out: each % conversion said, with its width,
 *        precision and flags.
 *
 * @param[in,out] _t       the text being built.
 * @param[in]     _text    the text.
 * @param[in]     _length  the length of `_text`, in bytes.
 *
 * Long as a format is read a conversion at a time: its flags, width, precision
 * and letter each said as they are met.
 */
static
void
d_internal_format_detail(
    struct dj_internal_text* _t,
    const char*              _text,
    size_t                   _length
)
{
    bool any = false;

    d_internal_put(_t,
                   " As a format, each % takes the next value:");

    for (size_t at = 0u; at < _length; ++at)
    {
        // only a % begins a conversion
        if (_text[at] != '%')
        {
            continue;
        }

        const size_t begin = at++;
        bool         left  = false;
        bool         zero  = false;
        bool         plus  = false;

        // %% is a percent sign itself
        if ( (at < _length) &&
             (_text[at] == '%') )
        {
            d_internal_put(_t,
                           (any) ? ";" : "");
            d_internal_put(_t,
                           " %% is a percent sign");
            any = true;

            continue;
        }

        while ( (at < _length) &&
                (strchr("-+ #0",
                        _text[at])) )
        {
            left = ( (left) ||
                     (_text[at] == '-') );
            zero = ( (zero) ||
                     (_text[at] == '0') );
            plus = ( (plus) ||
                     (_text[at] == '+') );
            at++;
        }

        const size_t width_at = at;

        while ( (at < _length) &&
                ( ( (_text[at] >= '0') &&
                    (_text[at] <= '9') ) ||
                  (_text[at] == '*') ) )
        {
            at++;
        }

        const size_t width_end = at;
        size_t       prec_at   = 0u;
        size_t       prec_end  = 0u;

        if ( (at < _length) &&
             (_text[at] == '.') )
        {
            prec_at = ++at;

            while ( (at < _length) &&
                    ( ( (_text[at] >= '0') &&
                        (_text[at] <= '9') ) ||
                      (_text[at] == '*') ) )
            {
                at++;
            }

            prec_end = at;
        }

        // a conversion cut short at the end of the format
        if (at >= _length)
        {
            break;
        }

        const char  conversion = _text[at];
        const char* what       = NULL;

        switch (conversion)
        {
            case 'd': case 'i': what = "a whole number";                break;
            case 'u':           what = "a whole number, unsigned";      break;
            case 'f': case 'F': what = "a number with a fraction";      break;
            case 'e': case 'E': what = "a number in scientific form";   break;
            case 'g': case 'G': what = "a number, plain or scientific"; break;
            case 'x': case 'X': what = "a whole number in hexadecimal"; break;
            case 'o':           what = "a whole number in octal";       break;
            case 'c':           what = "one character";                 break;
            case 's':           what = "text";                          break;
            default:            what = "a value";                       break;
        }

        d_internal_put(_t,
                       (any) ? ";" : "");
        d_internal_put(_t,
                       " ");
        d_internal_put_n(_t,
                         &_text[begin],
                         at - begin + 1u);
        d_internal_putf(_t,
                        " is %s",
                        what);

        // the precision: decimals for a number, characters for text
        if (prec_end > prec_at)
        {
            d_internal_put(_t,
                           (conversion == 's') ? ", at most "
                                               : ", with ");
            d_internal_put_n(_t,
                             &_text[prec_at],
                             prec_end - prec_at);
            d_internal_put(_t,
                           (conversion == 's') ? " characters of it"
                                               : " digits after the "
                                                 "point");
        }

        // the width, and how it is filled
        if (width_end > width_at)
        {
            d_internal_put(_t,
                           ", ");
            d_internal_put(_t,
                           (left) ? "left-aligned" : "right-aligned");
            d_internal_put(_t,
                           " in ");
            d_internal_put_n(_t,
                             &_text[width_at],
                             width_end - width_at);
            d_internal_put(_t,
                           " columns");
            d_internal_put(_t,
                           ( (zero) &&
                             (!left) ) ? ", filled with zeros"
                                                 : "");
        }

        d_internal_put(_t,
                       (plus) ? ", its sign always shown" : "");
        any = true;
    }

    d_internal_put(_t,
                   (any) ? "." : " it has none, so it is printed as it "
                                 "is.");

    return;
}

/**
 * @brief Whether a node, an argument of a builtin, is read as a pattern there:
 *        the first of sub, gsub and the second of match, and split's separator.
 *
 * @param[out] _outer  the builtin call.
 * @param[in]  _node   the node.
 * @return true when it is; false otherwise.
 */
static
bool
d_internal_is_pattern_argument(
    const struct dj_awk_node* _outer,
    const struct dj_awk_node* _node
)
{
    // only a builtin's arguments
    if ( (!_outer)                          ||
         (_outer->kind != D_AWK_N_BUILTIN)  ||
         (!_outer->text) )
    {
        return ( (_outer)                         &&
                 (_outer->kind == D_AWK_N_MATCH)  &&
                 (_outer->b == _node) );
    }

    return ( ( ( (strcmp(_outer->text,
                         "sub") == 0) ||
                 (strcmp(_outer->text,
                         "gsub") == 0) )  &&
               (_outer->count > 0u)       &&
               (_outer->list[0] == _node) )  ||
             ( (strcmp(_outer->text,
                       "match") == 0)  &&
               (_outer->count > 1u)    &&
               (_outer->list[1] == _node) )  ||
             ( (strcmp(_outer->text,
                       "split") == 0)  &&
               (_outer->count > 2u)    &&
               (_outer->list[2] == _node) ) );
}

/**
 * @brief What is said of a name where it stands: a special variable's words, or
 *        a variable's, an array's, a parameter's, with where it is set and
 *        used.
 *
 * @param[in]     _ex        the explanation being built.
 * @param[in]     _function  the index of the function the name is in, or
 *                           D_AWK_EXPLAIN_NONE at the top level.
 * @param[in]     _name      the name.
 * @param[in,out] _summary   the summary, appended to.
 * @param[in,out] _detail    the detail, appended to.
 * @return the name's role.
 *
 * Long as a dispatch on what a name is - special, a parameter, an array, a
 * variable - is.
 */
static
enum dj_awk_role
d_internal_name_words(
    struct dj_awk_explanation* _ex,
    size_t                     _function,
    const char*                _name,
    struct dj_internal_text*   _summary,
    struct dj_internal_text*   _detail
)
{
    const struct dj_internal_word* const special = d_internal_special(_name);
    struct dj_internal_symbol* const     symbol  = d_internal_symbol(_ex,
                                                                     _name,
                                                                     _function);
    const enum dj_awk_role               role    =
        (symbol) ? symbol->role : D_AWK_ROLE_VARIABLE;
    const char* const                    owner   =
        ( (_function != D_AWK_EXPLAIN_NONE) &&
          (_ex->program) )
            ? _ex->program->functions[_function].name
            : "";

    // a special variable says itself, unless a function's own name hides it
    if ( (special) &&
         (role == D_AWK_ROLE_SPECIAL_VARIABLE) )
    {
        d_internal_put(_summary,
                       special->summary);
        d_internal_put(_detail,
                       special->detail);

        return D_AWK_ROLE_SPECIAL_VARIABLE;
    }

    switch (role)
    {
        case D_AWK_ROLE_ARRAY:
            d_internal_putf(_summary,
                            "%s: an array",
                            _name);
            d_internal_putf(_detail,
                            "A name holding many values, each "
                            "under a key, as a table of two "
                            "columns does: %s[key]. A key is any "
                            "text or number; an entry not yet set "
                            "is empty.",
                            _name);
            break;

        case D_AWK_ROLE_PARAMETER:
            d_internal_putf(_summary,
                            "%s: a value given to %s",
                            _name,
                            owner);
            d_internal_putf(_detail,
                            "A parameter of the function %s: each "
                            "call gives it a value, the one in its "
                            "place in the parentheses.",
                            owner);
            break;

        case D_AWK_ROLE_LOCAL:
            d_internal_putf(_summary,
                            "%s: %s's own working variable",
                            _name,
                            owner);
            d_internal_putf(_detail,
                            "Listed among %s's parameters, but no "
                            "call gives it a value: so it starts "
                            "empty each time %s runs, and is "
                            "%s's alone. That is how a function "
                            "keeps names of its own.",
                            owner,
                            owner,
                            owner);
            break;

        default:
            d_internal_putf(_summary,
                            "%s: a variable",
                            _name);
            d_internal_put(_detail,
                           "A name the program keeps a value in. "
                           "Until it is set it holds nothing: "
                           "empty as text, 0 as a number.");
            break;
    }

    // where it is set and how often it is used
    if ( (symbol) &&
         ( (symbol->sets > 0u) ||
           (symbol->uses > 0u) ) )
    {
        const size_t times = symbol->sets + symbol->uses;

        if (symbol->sets > 0u)
        {
            d_internal_putf(_detail,
                            " It is first set on line %lu",
                            (unsigned long)symbol->first_set);
        }
        else
        {
            d_internal_put(_detail,
                           " It is never set");
        }

        // once, or how many times
        if (times == 1u)
        {
            d_internal_put(_detail,
                           "; it appears once.");
        }
        else
        {
            d_internal_putf(_detail,
                            "; it appears %lu times in all.",
                            (unsigned long)times);
        }
    }

    return role;
}

/**
 * @brief What is said of a function's name, called or defined: the program's
 *        own, an extension's, or one dawk does not know.
 *
 * @param[in]     _ex       the explanation being built.
 * @param[in]     _name     the name.
 * @param[in,out] _summary  the summary, appended to.
 * @param[in,out] _detail   the detail, appended to.
 * @return the name's role: the program's own function, an extension's, or one
 *         dawk does not know.
 */
static
enum dj_awk_role
d_internal_function_words(
    struct dj_awk_explanation* _ex,
    const char*                _name,
    struct dj_internal_text*   _summary,
    struct dj_internal_text*   _detail
)
{
    const size_t index = d_internal_function_index(_ex,
                                                   _name);

    // the program's own comes first: it wins over a host function
    if (index != D_AWK_EXPLAIN_NONE)
    {
        const struct dj_awk_function* const function =
            &_ex->program->functions[index];

        d_internal_putf(_summary,
                        "%s: a function of this program",
                        _name);
        d_internal_putf(_detail,
                        "Defined on line %lu. Calling it runs its "
                        "statements with the values given in the "
                        "parentheses, and stands for what it "
                        "returns.",
                        (unsigned long)function->line);

        return D_AWK_ROLE_USER_FUNCTION;
    }

    const struct dj_internal_host_doc* const host =
        d_internal_host_doc_of(_name);

    // an extension's, in its own words
    if (host)
    {
        d_internal_putf(_summary,
                        "%s: ",
                        _name);
        d_internal_put(_summary,
                       (host->phrase[0] != '\0')
                           ? host->phrase
                           : "a function of an extension");
        d_internal_putf(_detail,
                        "From dawk's %s extension, which a run "
                        "installs with -x %s. %s(%s)",
                        host->extension,
                        host->extension,
                        _name,
                        host->params);
        d_internal_put(_detail,
                       (host->sentence[0] != '\0') ? ": " : ".");
        d_internal_put(_detail,
                       host->sentence);

        return D_AWK_ROLE_HOST_FUNCTION;
    }

    d_internal_putf(_summary,
                    "%s: no such function",
                    _name);
    d_internal_putf(_detail,
                    "This program defines no function %s, and no "
                    "extension of dawk has one: running the call "
                    "stops with an error.",
                    _name);

    return D_AWK_ROLE_UNKNOWN_FUNCTION;
}

/**
 * @brief What an operator token says, given the node it belongs to.
 *
 * @param[in]     _token    the token.
 * @param[in]     _node     the node.
 * @param[in,out] _summary  the summary, appended to.
 * @param[in,out] _detail   the detail, appended to.
 * @return the token's role.
 *
 * Long as a dispatch on the operator is: every operator awk has, a line or two
 * each.
 */
static
enum dj_awk_role
d_internal_operator_token(
    const struct dj_awk_explained_token* _token,
    const struct dj_awk_node*            _node,
    struct dj_internal_text*             _summary,
    struct dj_internal_text*             _detail
)
{
    const bool printing = ( (_node) &&
                            ( (_node->kind == D_AWK_N_PRINT) ||
                              (_node->kind == D_AWK_N_PRINTF) ) );
    const bool reading  = ( (_node) &&
                            (_node->kind == D_AWK_N_GETLINE) );

    switch (_token->kind)
    {
        case D_AWK_TOK_GT:
            if (printing)
            {
                d_internal_put(_summary,
                               ">: write to a file");
                d_internal_put(_detail,
                               "Sends what print writes to the "
                               "file named after it instead of "
                               "the screen. The file is emptied the "
                               "first time; later prints to it add "
                               "to it, until it is closed.");

                return D_AWK_ROLE_REDIRECTION;
            }

            d_internal_put(_summary,
                           ">: greater than");
            d_internal_put(_detail,
                           "True when the left side is greater than "
                           "the right. Two numbers, or text that "
                           "looks like numbers read from input, "
                           "compare as numbers; otherwise as text, "
                           "letter by letter.");

            return D_AWK_ROLE_OPERATOR;

        case D_AWK_TOK_APPEND:
            d_internal_put(_summary,
                           ">>: add to the end of a file");
            d_internal_put(_detail,
                           "Sends what print writes to the end of "
                           "the file named after it, keeping what "
                           "the file held.");

            return D_AWK_ROLE_REDIRECTION;

        case D_AWK_TOK_PIPE:
            if (reading)
            {
                d_internal_put(_summary,
                               "|: read a command's output");
                d_internal_put(_detail,
                               "Runs the command before it and lets "
                               "getline read its output, a line at a "
                               "time.");

                return D_AWK_ROLE_REDIRECTION;
            }

            d_internal_put(_summary,
                           "|: send to a command");
            d_internal_put(_detail,
                           "Runs the command named after it and "
                           "sends what print writes into it, as a "
                           "shell's pipe does: print | \"sort\" "
                           "sorts the lines printed.");

            return D_AWK_ROLE_REDIRECTION;

        case D_AWK_TOK_LT:
            if (reading)
            {
                d_internal_put(_summary,
                               "<: read from a file");
                d_internal_put(_detail,
                               "Lets getline read the file named "
                               "after it, a line at a time, instead "
                               "of the input.");

                return D_AWK_ROLE_REDIRECTION;
            }

            d_internal_put(_summary,
                           "<: less than");
            d_internal_put(_detail,
                           "True when the left side is less than the "
                           "right: as numbers where both are, as "
                           "text otherwise.");

            return D_AWK_ROLE_OPERATOR;

        case D_AWK_TOK_LE:
            d_internal_put(_summary,
                           "<=: at most");
            d_internal_put(_detail,
                           "True when the left side is less than or "
                           "equal to the right.");

            return D_AWK_ROLE_OPERATOR;

        case D_AWK_TOK_GE:
            d_internal_put(_summary,
                           ">=: at least");
            d_internal_put(_detail,
                           "True when the left side is greater than "
                           "or equal to the right.");

            return D_AWK_ROLE_OPERATOR;

        case D_AWK_TOK_EQ:
            d_internal_put(_summary,
                           "==: is equal to");
            d_internal_put(_detail,
                           "True when the two sides are the same: "
                           "as numbers where both are, as text "
                           "otherwise. One = sets; two compare.");

            return D_AWK_ROLE_OPERATOR;

        case D_AWK_TOK_NE:
            d_internal_put(_summary,
                           "!=: is not equal to");
            d_internal_put(_detail,
                           "True when the two sides differ.");

            return D_AWK_ROLE_OPERATOR;

        case D_AWK_TOK_MATCH:
            d_internal_put(_summary,
                           "~: contains a match for");
            d_internal_put(_detail,
                           "True when the text on the left has a "
                           "match for the pattern on the right "
                           "anywhere in it.");

            return D_AWK_ROLE_OPERATOR;

        case D_AWK_TOK_NOMATCH:
            d_internal_put(_summary,
                           "!~: has no match for");
            d_internal_put(_detail,
                           "True when the text on the left has no "
                           "match for the pattern on the right.");

            return D_AWK_ROLE_OPERATOR;

        case D_AWK_TOK_AND:
            d_internal_put(_summary,
                           "&&: and");
            d_internal_put(_detail,
                           "True when both sides are true. When the "
                           "left is false the right is not even "
                           "worked out.");

            return D_AWK_ROLE_OPERATOR;

        case D_AWK_TOK_OR:
            d_internal_put(_summary,
                           "||: or");
            d_internal_put(_detail,
                           "True when either side is true. When the "
                           "left is true the right is not worked "
                           "out.");

            return D_AWK_ROLE_OPERATOR;

        case D_AWK_TOK_NOT:
            d_internal_put(_summary,
                           "!: not");
            d_internal_put(_detail,
                           "Turns true into false and false into "
                           "true: !x is true when x is 0 or "
                           "empty.");

            return D_AWK_ROLE_OPERATOR;

        case D_AWK_TOK_PLUS:
            d_internal_put(_summary,
                           "+: plus");
            d_internal_put(_detail,
                           "Adds two numbers; text is read as the "
                           "number it begins with, or 0.");

            return D_AWK_ROLE_OPERATOR;

        case D_AWK_TOK_MINUS:
            d_internal_put(_summary,
                           "-: minus");
            d_internal_put(_detail,
                           "Takes the right from the left, or, "
                           "before a single value, makes it "
                           "negative.");

            return D_AWK_ROLE_OPERATOR;

        case D_AWK_TOK_STAR:
            d_internal_put(_summary,
                           "*: times");
            d_internal_put(_detail,
                           "Multiplies two numbers.");

            return D_AWK_ROLE_OPERATOR;

        case D_AWK_TOK_SLASH:
            d_internal_put(_summary,
                           "/: divided by");
            d_internal_put(_detail,
                           "Divides the left by the right, with any "
                           "fraction kept: 7 / 2 is 3.5. Dividing "
                           "by 0 stops the program with an error.");

            return D_AWK_ROLE_OPERATOR;

        case D_AWK_TOK_PERCENT:
            d_internal_put(_summary,
                           "%: remainder");
            d_internal_put(_detail,
                           "What is left over after dividing the "
                           "left by the right: 7 % 2 is 1, which is "
                           "how a program tells odd from even.");

            return D_AWK_ROLE_OPERATOR;

        case D_AWK_TOK_CARET:
            d_internal_put(_summary,
                           "^: to the power of");
            d_internal_put(_detail,
                           "Raises the left to the power of the "
                           "right: 2 ^ 3 is 8.");

            return D_AWK_ROLE_OPERATOR;

        case D_AWK_TOK_ASSIGN:
            d_internal_put(_summary,
                           "=: set to");
            d_internal_put(_detail,
                           "Puts the value on the right into the "
                           "name, field or entry on the left. "
                           "(To compare, write ==.)");

            return D_AWK_ROLE_ASSIGNMENT;

        case D_AWK_TOK_ADD_ASSIGN:
            d_internal_put(_summary,
                           "+=: add to");
            d_internal_put(_detail,
                           "x += y adds y to x: the same as "
                           "x = x + y.");

            return D_AWK_ROLE_ASSIGNMENT;

        case D_AWK_TOK_SUB_ASSIGN:
            d_internal_put(_summary,
                           "-=: take from");
            d_internal_put(_detail,
                           "x -= y takes y from x.");

            return D_AWK_ROLE_ASSIGNMENT;

        case D_AWK_TOK_MUL_ASSIGN:
            d_internal_put(_summary,
                           "*=: multiply by");
            d_internal_put(_detail,
                           "x *= y multiplies x by y.");

            return D_AWK_ROLE_ASSIGNMENT;

        case D_AWK_TOK_DIV_ASSIGN:
            d_internal_put(_summary,
                           "/=: divide by");
            d_internal_put(_detail,
                           "x /= y divides x by y.");

            return D_AWK_ROLE_ASSIGNMENT;

        case D_AWK_TOK_MOD_ASSIGN:
            d_internal_put(_summary,
                           "%=: keep the remainder");
            d_internal_put(_detail,
                           "x %= y sets x to what is left after "
                           "dividing it by y.");

            return D_AWK_ROLE_ASSIGNMENT;

        case D_AWK_TOK_POW_ASSIGN:
            d_internal_put(_summary,
                           "^=: raise to the power");
            d_internal_put(_detail,
                           "x ^= y raises x to the power of y.");

            return D_AWK_ROLE_ASSIGNMENT;

        case D_AWK_TOK_INCR:
            d_internal_put(_summary,
                           "++: add 1");
            d_internal_put(_detail,
                           "Adds 1. After a name, x++ stands for "
                           "x's value before the 1 is added; "
                           "before it, ++x for the value after.");

            return D_AWK_ROLE_ASSIGNMENT;

        case D_AWK_TOK_DECR:
            d_internal_put(_summary,
                           "--: take 1");
            d_internal_put(_detail,
                           "Takes 1 away, as ++ adds it.");

            return D_AWK_ROLE_ASSIGNMENT;

        default:
            return D_AWK_ROLE_OPERATOR;
    }
}

/**
 * @brief What a bracket, a comma or a terminator says, given where it stands.
 *
 * @param[in]     _ex       the explanation being built.
 * @param[in]     _token    the token.
 * @param[in]     _item     the item's index.
 * @param[in]     _node     the node.
 * @param[in,out] _summary  the summary, appended to.
 * @param[in,out] _detail   the detail, appended to.
 * @return the token's role.
 *
 * Long as a dispatch on the punctuation is, each mark said by where it stands.
 */
static
enum dj_awk_role
d_internal_punctuation_token(
    struct dj_awk_explanation*           _ex,
    const struct dj_awk_explained_token* _token,
    size_t                               _item,
    const struct dj_awk_node*            _node,
    struct dj_internal_text*             _summary,
    struct dj_internal_text*             _detail
)
{
    const char* const kind = (_item != D_AWK_EXPLAIN_NONE)
                                 ? _ex->items[_item].kind
                                 : "";
    const bool        call = ( (_node) &&
                               ( (_node->kind == D_AWK_N_CALL) ||
                                 (_node->kind == D_AWK_N_BUILTIN) ) );
    const bool        head = ( (_node) &&
                               ( (_node->kind == D_AWK_N_IF)     ||
                                 (_node->kind == D_AWK_N_WHILE)  ||
                                 (_node->kind == D_AWK_N_DO)     ||
                                 (_node->kind == D_AWK_N_FOR)    ||
                                 (_node->kind == D_AWK_N_FORIN) ) );

    switch (_token->kind)
    {
        case D_AWK_TOK_LPAREN:
        case D_AWK_TOK_RPAREN:
            d_internal_putf(_summary,
                            "%s ",
                            (_token->kind == D_AWK_TOK_LPAREN)
                                ? "(" : ")");

            if (call)
            {
                d_internal_put(_summary,
                               "the values given to the function");
                d_internal_put(_detail,
                               "Parentheses after a function's name "
                               "hold the values it is given, apart "
                               "by commas.");
            }
            else if (head)
            {
                d_internal_put(_summary,
                               "around the condition");
                d_internal_put(_detail,
                               "The parentheses after if, while and "
                               "for hold what is tested, or the "
                               "loop's header.");
            }
            else if (strcmp(kind,
                            "function") == 0)
            {
                d_internal_put(_summary,
                               "the function's parameters");
                d_internal_put(_detail,
                               "The names a function's callers give "
                               "values to, and after them its own "
                               "working variables.");
            }
            else
            {
                d_internal_put(_summary,
                               "grouping");
                d_internal_put(_detail,
                               "Parentheses group what is inside, so "
                               "it is worked out first, as in "
                               "arithmetic: (1 + 2) * 3 is 9.");
            }

            return D_AWK_ROLE_PUNCTUATION;

        case D_AWK_TOK_LBRACE:
        case D_AWK_TOK_RBRACE:
            d_internal_put(_summary,
                           (_token->kind == D_AWK_TOK_LBRACE)
                               ? "{ begins "
                               : "} ends ");
            d_internal_put(_summary,
                           (_item != D_AWK_EXPLAIN_NONE) &&
                           (_ex->items[_item].level ==
                            D_AWK_EXPLAIN_GROUP)
                               ? "the action"
                               : "a block of statements");
            d_internal_put(_detail,
                           "Braces hold statements that run "
                           "together: a rule's action, or what an "
                           "if or a loop runs.");

            return D_AWK_ROLE_PUNCTUATION;

        case D_AWK_TOK_LBRACKET:
        case D_AWK_TOK_RBRACKET:
            d_internal_put(_summary,
                           "[ ] the key of an array's entry");
            d_internal_put(_detail,
                           "Square brackets after an array's name "
                           "hold the key of the entry meant: "
                           "count[\"apple\"] is the entry for "
                           "apple.");

            return D_AWK_ROLE_PUNCTUATION;

        case D_AWK_TOK_COMMA:
            if ( (_node) &&
                 ( (_node->kind == D_AWK_N_PRINT) ||
                   (_node->kind == D_AWK_N_PRINTF) ) )
            {
                d_internal_put(_summary,
                               ", next value to print");
                d_internal_put(_detail,
                               "Separates print's values. print "
                               "writes the output field separator "
                               "(OFS, a space) between them; to join "
                               "values with nothing between, leave "
                               "out the comma.");
            }
            else if (call)
            {
                d_internal_put(_summary,
                               ", next value given");
                d_internal_put(_detail,
                               "Separates the values given to a "
                               "function.");
            }
            else if (strcmp(kind,
                            "range") == 0)
            {
                d_internal_put(_summary,
                               ", through");
                d_internal_put(_detail,
                               "Two patterns with a comma between "
                               "make a range: from a line where the "
                               "first holds through the next line "
                               "where the second does.");
            }
            else if (strcmp(kind,
                            "function") == 0)
            {
                d_internal_put(_summary,
                               ", next parameter");
                d_internal_put(_detail,
                               "Separates a function's parameters.");
            }
            else
            {
                d_internal_put(_summary,
                               ", next part of the key");
                d_internal_put(_detail,
                               "Separates the parts of a key, which "
                               "are joined with SUBSEP: a[i, j] is "
                               "one entry, for i and j together.");
            }

            return D_AWK_ROLE_PUNCTUATION;

        case D_AWK_TOK_QUESTION:
        case D_AWK_TOK_COLON:
            d_internal_put(_summary,
                           (_token->kind == D_AWK_TOK_QUESTION)
                               ? "? if so"
                               : ": otherwise");
            d_internal_put(_detail,
                           "test ? a : b is a when the test is true "
                           "and b when it is not.");

            return D_AWK_ROLE_OPERATOR;

        case D_AWK_TOK_SEMI:
            if ( (_node) &&
                 (_node->kind == D_AWK_N_FOR) )
            {
                d_internal_put(_summary,
                               "; between the loop's parts");
                d_internal_put(_detail,
                               "Separates a for loop's three parts: "
                               "what to do first, what to test "
                               "before each round, what to do after "
                               "each.");

                return D_AWK_ROLE_PUNCTUATION;
            }

            d_internal_put(_summary,
                           "; end of a statement");
            d_internal_put(_detail,
                           "A semicolon ends a statement, as a line "
                           "break does, so another can follow on "
                           "the same line.");

            return D_AWK_ROLE_TERMINATOR;

        case D_AWK_TOK_NEWLINE:
            d_internal_put(_summary,
                           "end of a statement");
            d_internal_put(_detail,
                           "This line break ends a statement.");

            return D_AWK_ROLE_TERMINATOR;

        default:
            return D_AWK_ROLE_PUNCTUATION;
    }
}

/**
 * @brief What a keyword says; `in` and getline by where they stand.
 *
 * @param[in]     _ex       the explanation being built.
 * @param[in]     _token    the token.
 * @param[in,out] _summary  the summary, appended to.
 * @param[in,out] _detail   the detail, appended to.
 * @return D_AWK_ROLE_KEYWORD.
 */
static
enum dj_awk_role
d_internal_keyword_token(
    const struct dj_awk_explanation*     _ex,
    const struct dj_awk_explained_token* _token,
    struct dj_internal_text*             _summary,
    struct dj_internal_text*             _detail
)
{
    const size_t length   = _token->end - _token->start;
    char         name[16] = {0};

    // keywords are short; anything longer is not one
    if (length >= sizeof(name))
    {
        return D_AWK_ROLE_KEYWORD;
    }

    memcpy(name,
           &_ex->source[_token->start],
           length);
    name[length] = '\0';

    const struct dj_internal_word* const word =
        d_internal_word_of(dj_internal_keywords,
                           D_INTERNAL_COUNT_OF(dj_internal_keywords),
                           name);

    // the words for the keyword
    if (word)
    {
        d_internal_put(_summary,
                       word->summary);
        d_internal_put(_detail,
                       word->detail);
    }

    return ( (_token->kind == D_AWK_TOK_BEGIN) ||
             (_token->kind == D_AWK_TOK_END) )
               ? D_AWK_ROLE_SPECIAL_PATTERN
               : D_AWK_ROLE_KEYWORD;
}

/**
 * @brief A token's role and words, from its kind and the innermost item holding
 *        it.
 *
 * @param[in] _ex     the explanation being built.
 * @param[in] _index  the index.
 *
 * Long as a dispatch on the token's kind is, each said by what holds it.
 */
static
void
d_internal_say_token(
    struct dj_awk_explanation* _ex,
    size_t                     _index
)
{
    struct dj_awk_explained_token* const token     = &_ex->tokens[_index];
    const size_t                         item      =
        d_internal_innermost(_ex,
                             token->start,
                             token->end);
    const struct dj_awk_node*            outer     = NULL;
    const struct dj_awk_node* const      node      = d_internal_node_at(_ex,
                                                                        item,
                                                                        &outer);
    const size_t                         scope     =
        d_internal_function_of_group(_ex,
                                     item);
    const char* const                    text      = &_ex->source[token->start];
    const size_t                         size      = token->end - token->start;
    struct dj_internal_text              sum       = { NULL, 0u, 0u, false };
    struct dj_internal_text              det       = { NULL, 0u, 0u, false };
    char                                 name[128] = {0};

    token->item = item;

    // an expression statement is its expression: a call's argument's outer
    // is the call
    if ( (outer) &&
         (outer->kind == D_AWK_N_EXPR_STMT) )
    {
        outer = outer->a;
    }

    // a name's text, terminated, for the tables
    if (size < sizeof(name))
    {
        memcpy(name,
               text,
               size);
        name[size] = '\0';
    }
    else
    {
        name[0] = '\0';
    }

    switch (token->kind)
    {
        case D_AWK_TOK_EOF:
            // the only tokens of this kind kept are comments
            token->role = D_AWK_ROLE_COMMENT;
            d_internal_put(&sum,
                           "# a comment");
            d_internal_put(&det,
                           "A note for people reading the program: "
                           "dawk ignores everything from # to the end "
                           "of the line.");
            break;

        case D_AWK_TOK_NUMBER:
            token->role = D_AWK_ROLE_NUMBER;
            d_internal_put(&sum,
                           "the number ");
            d_internal_put_n(&sum,
                             text,
                             size);
            d_internal_put(&det,
                           "A number written into the program.");
            break;

        case D_AWK_TOK_STRING:
            token->role = D_AWK_ROLE_STRING;
            d_internal_put(&sum,
                           "the text ");
            d_internal_put_n(&sum,
                             text,
                             size);
            d_internal_put(&det,
                           "Text, written between double quotes.");
            d_internal_escapes(&det,
                               text,
                               size);

            // a format, or a pattern, says what it lays out or matches
            if ( (outer)  &&
                 (node)   &&
                 ( ( (outer->kind == D_AWK_N_PRINTF)  &&
                     (outer->count > 0u)              &&
                     (outer->list[0] == node) ) ||
                   ( (outer->kind == D_AWK_N_BUILTIN)  &&
                     (outer->text)                     &&
                     (strcmp(outer->text,
                             "sprintf") == 0)          &&
                     (outer->count > 0u)               &&
                     (outer->list[0] == node) ) ) )
            {
                d_internal_format_detail(&det,
                                         node->text,
                                         node->length);
            }
            else if ( (node) &&
                      (d_internal_is_pattern_argument(outer,
                                                      node)) )
            {
                d_internal_put(&det,
                               " Here it is read as a pattern. ");
                d_internal_regex_detail(&det,
                                        node->text,
                                        node->length);
            }

            break;

        case D_AWK_TOK_ERE:
            token->role = D_AWK_ROLE_REGEX;
            d_internal_put(&sum,
                           "the pattern ");
            d_internal_put_n(&sum,
                             text,
                             size);

            // the pattern's text is between its slashes
            d_internal_regex_detail(&det,
                                    (size > 2u) ? &text[1] : text,
                                    (size > 2u) ? (size - 2u) : 0u);

            // a pattern alone tests the line
            if ( (!outer) ||
                 ( (outer->kind != D_AWK_N_MATCH) &&
                   (!d_internal_is_pattern_argument(outer,
                                                    node)) ) )
            {
                d_internal_putf(&det,
                                " Standing alone, as here, it tests "
                                "the whole %s: /x/ is short for $0 ~ "
                                "/x/.",
                                d_internal_line_word(_ex));
            }

            break;

        case D_AWK_TOK_NAME:
            token->role = d_internal_name_words(_ex,
                                                scope,
                                                name,
                                                &sum,
                                                &det);
            break;

        case D_AWK_TOK_FUNC_NAME:
            token->role = d_internal_function_words(_ex,
                                                    name,
                                                    &sum,
                                                    &det);
            break;

        case D_AWK_TOK_BUILTIN:
        {
            const struct dj_internal_word* const word =
                d_internal_word_of(dj_internal_builtins,
                                   D_INTERNAL_COUNT_OF(dj_internal_builtins),
                                   name);

            token->role = D_AWK_ROLE_BUILTIN_FUNCTION;
            d_internal_put(&sum,
                           (word) ? word->summary : name);
            d_internal_put(&det,
                           (word) ? word->detail : "");
            break;
        }

        case D_AWK_TOK_DOLLAR:
            token->role = D_AWK_ROLE_FIELD;
            d_internal_put(&sum,
                           "$: a field");
            d_internal_putf(&det,
                            "A field is one of the pieces a %s is "
                            "split into, at the field separator (FS: "
                            "blanks unless set). $1 is the first, $NF "
                            "the last, $0 the whole %s.",
                            d_internal_line_word(_ex),
                            d_internal_line_word(_ex));

            // which field, here
            if ( (node) &&
                 (node->kind == D_AWK_N_FIELD) )
            {
                d_internal_put(&det,
                               " Here: ");
                d_internal_value(_ex,
                                 &det,
                                 node);
                d_internal_put(&det,
                               ".");
            }

            break;

        case D_AWK_TOK_BEGIN:
        case D_AWK_TOK_END:
        case D_AWK_TOK_FUNCTION:
        case D_AWK_TOK_IF:
        case D_AWK_TOK_ELSE:
        case D_AWK_TOK_WHILE:
        case D_AWK_TOK_FOR:
        case D_AWK_TOK_DO:
        case D_AWK_TOK_BREAK:
        case D_AWK_TOK_CONTINUE:
        case D_AWK_TOK_NEXT:
        case D_AWK_TOK_NEXTFILE:
        case D_AWK_TOK_EXIT:
        case D_AWK_TOK_RETURN:
        case D_AWK_TOK_DELETE:
        case D_AWK_TOK_IN:
        case D_AWK_TOK_PRINT:
        case D_AWK_TOK_PRINTF:
        case D_AWK_TOK_GETLINE:
            token->role = d_internal_keyword_token(_ex,
                                                   token,
                                                   &sum,
                                                   &det);
            break;

        case D_AWK_TOK_LPAREN:
        case D_AWK_TOK_RPAREN:
        case D_AWK_TOK_LBRACE:
        case D_AWK_TOK_RBRACE:
        case D_AWK_TOK_LBRACKET:
        case D_AWK_TOK_RBRACKET:
        case D_AWK_TOK_COMMA:
        case D_AWK_TOK_QUESTION:
        case D_AWK_TOK_COLON:
        case D_AWK_TOK_SEMI:
        case D_AWK_TOK_NEWLINE:
            token->role = d_internal_punctuation_token(_ex,
                                                       token,
                                                       item,
                                                       node,
                                                       &sum,
                                                       &det);
            break;

        default:
            token->role = d_internal_operator_token(token,
                                                    node,
                                                    &sum,
                                                    &det);
            break;
    }

    token->summary = d_internal_keep(_ex,
                                     &sum);
    token->detail  = d_internal_keep(_ex,
                                     &det);

    return;
}


//==============================================================================
// 11. ERRORS
//==============================================================================

/**
 * @brief A token kind's name, as the parser gives it, said for a reader.
 *
 * @param[in] _name    the name.
 * @param[in] _length  the length of `_name`, in bytes.
 * @return the words; NULL for a kind the table does not know.
 */
static
const char*
d_internal_token_said(
    const char* _name,
    size_t      _length
)
{
    // dj_internal_said_token
    //   struct: a token's name in a diagnostic and how a reader says it.
    struct dj_internal_said_token
    {
        const char* name;
        const char* said;
    };

    static const struct dj_internal_said_token said[] =
    {
        { "end of input", "the end of the program" },
        { "newline", "the end of a line" },
        { "number", "a number" }, { "string", "a text in quotes" },
        { "regexp", "a pattern /.../" }, { "name", "a name" },
        { "function name", "a function's name" },
        { "builtin", "a builtin function" },
        { "(", "an opening parenthesis (" },
        { ")", "a closing parenthesis )" },
        { "{", "an opening brace {" }, { "}", "a closing brace }" },
        { "[", "an opening bracket [" }, { "]", "a closing bracket ]" },
        { ";", "a semicolon ;" }, { ",", "a comma ," }
    };

    for (size_t at = 0u; at < D_INTERNAL_COUNT_OF(said); ++at)
    {
        // a name the table knows is said by it
        if ( (strlen(said[at].name) == _length) &&
             (strncmp(said[at].name,
                      _name,
                      _length) == 0) )
        {
            return said[at].said;
        }
    }

    return NULL;
}

/**
 * @brief The parser's diagnostic said for someone who does not write programs.
 *
 * @param[in,out] _ex       the explanation being built.
 * @param[in]     _message  the message.
 *
 * Long as each error the parser gives is matched and said plainly in turn.
 */
static
void
d_internal_plain_error(
    struct dj_awk_explanation* _ex,
    const char*                _message
)
{
    struct dj_internal_text t    = { NULL, 0u, 0u, false };
    const char*             what = strstr(_message,
                                          "syntax error: ");

    what = (what) ? (what + strlen("syntax error: ")) : _message;

    d_internal_putf(&t,
                    "dawk could not read the program at line %lu, "
                    "column %lu: ",
                    (unsigned long)_ex->error_line,
                    (unsigned long)_ex->error_column);

    // "expected X, found Y": something missing or out of place
    if (strncmp(what,
                "expected ",
                9u) == 0)
    {
        const char* const found = strstr(what,
                                         ", found ");

        if (found)
        {
            const char* const wanted     = what + 9u;
            const char* const wanted_say =
                d_internal_token_said(wanted,
                                      (size_t)(found - wanted));
            const char* const got        = found + 8u;
            const char* const got_say    = d_internal_token_said(got,
                                                                 strlen(got));

            d_internal_put(&t,
                           "something is missing or out of place. It "
                           "expected ");

            // each said plainly where it can be
            if (wanted_say)
            {
                d_internal_put(&t,
                               wanted_say);
            }
            else
            {
                d_internal_put_n(&t,
                                 wanted,
                                 (size_t)(found - wanted));
            }

            d_internal_put(&t,
                           " but found ");
            d_internal_put(&t,
                           (got_say) ? got_say : got);
            d_internal_put(&t,
                           ".");
        }
        else if (strcmp(what,
                        "expected an expression") == 0)
        {
            d_internal_put(&t,
                           "a value is missing here: a number, a text "
                           "in quotes, a name, or a field such as $1.");
        }
        else
        {
            d_internal_put(&t,
                           what);
            d_internal_put(&t,
                           ".");
        }
    }
    else if (strncmp(what,
                     "expected a newline or ; before",
                     30u) == 0)
    {
        d_internal_put(&t,
                       "two statements run together. Put a ; or start "
                       "a new line between them.");
    }
    else if (strstr(what,
                    "unterminated string"))
    {
        d_internal_put(&t,
                       "a text in quotes has no closing \".");
    }
    else if (strstr(what,
                    "unterminated regular expression"))
    {
        d_internal_put(&t,
                       "a pattern begun with / has no closing /.");
    }
    else if (strstr(what,
                    "BEGIN and END require an action"))
    {
        d_internal_put(&t,
                       "BEGIN and END need an action in braces, as in "
                       "BEGIN { print \"hello\" }.");
    }
    else if (strstr(what,
                    "called with too few arguments"))
    {
        d_internal_put(&t,
                       "a builtin function is given too few values in "
                       "its parentheses.");
    }
    else if (strstr(what,
                    "called with too many arguments"))
    {
        d_internal_put(&t,
                       "a builtin function is given too many values in "
                       "its parentheses.");
    }
    else if (strstr(what,
                    "requires a variable or field"))
    {
        d_internal_put(&t,
                       "only a name, a field or an array's entry can be "
                       "changed here.");
    }
    else
    {
        d_internal_put(&t,
                       what);
        d_internal_put(&t,
                       ".");
    }

    _ex->error_plain = t.data;

    return;
}

/**
 * @brief Records the parser's diagnostic, and where it points.
 *
 * @param[in,out] _ex  the explanation being built.
 */
static
void
d_internal_take_error(
    struct dj_awk_explanation* _ex
)
{
    const char* const message = d_awk_parse_error();
    const char*       place   = (message) ? strchr(message,
                                                   ':') : NULL;
    const size_t      length  = (message) ? strlen(message) : 0u;

    _ex->error = malloc(length + 1u);

    // an error that cannot be held is an explanation that failed
    if (!_ex->error)
    {
        _ex->failed = true;

        return;
    }

    memcpy(_ex->error,
           (message) ? message : "",
           length + 1u);

    // "-:line:column: syntax error: what"
    if (place)
    {
        char* rest = NULL;

        _ex->error_line   = (size_t)strtoul(place + 1,
                                            &rest,
                                            10);
        _ex->error_column = ( (rest) &&
                              (*rest == ':') )
                                ? (size_t)strtoul(rest + 1,
                                                  NULL,
                                                  10)
                                : 0u;
    }

    d_internal_plain_error(_ex,
                           (message) ? message : "");

    return;
}


//==============================================================================
// 12. RENDERINGS
//==============================================================================

/**
 * @brief A string as JSON: quoted, its quotes, backslashes and control
 *        characters escaped.
 *
 * @param[in,out] _t     the text being built.
 * @param[in]     _text  the text.
 */
static
void
d_internal_json_string(
    struct dj_internal_text* _t,
    const char*              _text
)
{
    d_internal_put(_t,
                   "\"");

    for (const char* at = (_text) ? _text : ""; *at != '\0'; ++at)
    {
        const unsigned char ch = (unsigned char)*at;

        // what JSON cannot hold bare is escaped
        if (ch == '"')
        {
            d_internal_put(_t,
                           "\\\"");
        }
        else if (ch == '\\')
        {
            d_internal_put(_t,
                           "\\\\");
        }
        else if (ch == '\n')
        {
            d_internal_put(_t,
                           "\\n");
        }
        else if (ch == '\t')
        {
            d_internal_put(_t,
                           "\\t");
        }
        else if (ch < 0x20u)
        {
            d_internal_putf(_t,
                            "\\u%04x",
                            (unsigned)ch);
        }
        else
        {
            d_internal_put_n(_t,
                             at,
                             1u);
        }
    }

    d_internal_put(_t,
                   "\"");

    return;
}

/**
 * @brief An index as JSON: a number, or -1 for none.
 *
 * @param[in,out] _t      the text being built.
 * @param[in]     _index  the index.
 */
static
void
d_internal_json_index(
    struct dj_internal_text* _t,
    size_t                   _index
)
{
    // none is -1, which no index is
    if (_index == D_AWK_EXPLAIN_NONE)
    {
        d_internal_put(_t,
                       "-1");
    }
    else
    {
        d_internal_putf(_t,
                        "%lu",
                        (unsigned long)_index);
    }

    return;
}

/*
d_awk_explain_json
  The explanation as JSON.
  Long as the explanation's object is written a member at a time: the error,
the rules, the functions and the names.
*/
char*
d_awk_explain_json(
    const struct dj_awk_explanation* _explanation,
    size_t*                          _out_length
)
{
    struct dj_internal_text t = { NULL, 0u, 0u, false };

    // parameter validation first
    if (!_explanation)
    {
        return NULL;
    }

    d_internal_putf(&t,
                    "{\"ok\":%s,\"error\":",
                    (_explanation->program) ? "true" : "false");

    // the error, when there is one
    if (_explanation->error)
    {
        d_internal_put(&t,
                       "{\"message\":");
        d_internal_json_string(&t,
                               _explanation->error);
        d_internal_put(&t,
                       ",\"plain\":");
        d_internal_json_string(&t,
                               _explanation->error_plain);
        d_internal_putf(&t,
                        ",\"line\":%lu,\"column\":%lu}",
                        (unsigned long)_explanation->error_line,
                        (unsigned long)_explanation->error_column);
    }
    else
    {
        d_internal_put(&t,
                       "null");
    }

    d_internal_putf(&t,
                    ",\"readsInput\":%s,\"needs\":[",
                    (_explanation->reads_input) ? "true" : "false");

    for (size_t at = 0u; at < _explanation->need_count; ++at)
    {
        d_internal_put(&t,
                       (at > 0u) ? "," : "");
        d_internal_json_string(&t,
                               _explanation->needs[at]);
    }

    d_internal_put(&t,
                   "],\"notes\":[");

    for (size_t at = 0u; at < _explanation->note_count; ++at)
    {
        d_internal_put(&t,
                       (at > 0u) ? "," : "");
        d_internal_json_string(&t,
                               _explanation->notes[at]);
    }

    d_internal_put(&t,
                   "],\"tokens\":[");

    for (size_t at = 0u; at < _explanation->token_count; ++at)
    {
        const struct dj_awk_explained_token* const token =
            &_explanation->tokens[at];

        d_internal_putf(&t,
                        "%s{\"start\":%lu,\"end\":%lu,\"line\":%lu,"
                        "\"column\":%lu,\"role\":",
                        (at > 0u) ? "," : "",
                        (unsigned long)token->start,
                        (unsigned long)token->end,
                        (unsigned long)token->line,
                        (unsigned long)token->column);
        d_internal_json_string(&t,
                               d_awk_role_name(token->role));
        d_internal_put(&t,
                       ",\"item\":");
        d_internal_json_index(&t,
                              token->item);
        d_internal_put(&t,
                       ",\"summary\":");
        d_internal_json_string(&t,
                               token->summary);
        d_internal_put(&t,
                       ",\"detail\":");
        d_internal_json_string(&t,
                               token->detail);
        d_internal_put(&t,
                       "}");
    }

    d_internal_put(&t,
                   "],\"items\":[");

    for (size_t at = 0u; at < _explanation->item_count; ++at)
    {
        const struct dj_awk_explained_item* const item =
            &_explanation->items[at];

        d_internal_putf(&t,
                        "%s{\"level\":",
                        (at > 0u) ? "," : "");
        d_internal_json_string(&t,
                               d_awk_explain_level_name(item->level));
        d_internal_put(&t,
                       ",\"stage\":");
        d_internal_json_string(&t,
                               d_awk_explain_stage_name(item->stage));
        d_internal_put(&t,
                       ",\"parent\":");
        d_internal_json_index(&t,
                              item->parent);
        d_internal_putf(&t,
                        ",\"group\":%lu,\"depth\":%lu,\"start\":%lu,"
                        "\"end\":%lu,\"line\":%lu,\"column\":%lu,"
                        "\"kind\":",
                        (unsigned long)item->group,
                        (unsigned long)item->depth,
                        (unsigned long)item->start,
                        (unsigned long)item->end,
                        (unsigned long)item->line,
                        (unsigned long)item->column);
        d_internal_json_string(&t,
                               item->kind);
        d_internal_put(&t,
                       ",\"title\":");
        d_internal_json_string(&t,
                               item->title);
        d_internal_put(&t,
                       ",\"summary\":");
        d_internal_json_string(&t,
                               item->summary);
        d_internal_put(&t,
                       ",\"detail\":");
        d_internal_json_string(&t,
                               item->detail);
        d_internal_put(&t,
                       "}");
    }

    d_internal_put(&t,
                   "]}");

    // a text that could not grow is no text
    if (t.failed)
    {
        d_internal_text_free(&t);

        return NULL;
    }

    if (_out_length)
    {
        *_out_length = t.length;
    }

    return t.data;
}

/*
d_awk_explain_text
  The storyboard in words: each panel's title and its beats, numbered and
nested.
  Long as the explanation's text is written a section at a time, its numbering
kept as it goes.
*/
char*
d_awk_explain_text(
    const struct dj_awk_explanation* _explanation,
    size_t*                          _out_length
)
{
    struct dj_internal_text t = { NULL, 0u, 0u, false };

    // parameter validation first
    if (!_explanation)
    {
        return NULL;
    }

    d_internal_put(&t,
                   "");

    // a program dawk could not read is its error; an empty one, empty
    if (!_explanation->program)
    {
        d_internal_put(&t,
                       (_explanation->error_plain)
                           ? _explanation->error_plain
                           : "dawk could not read the program.");
        d_internal_put(&t,
                       "\n");
    }
    else if (_explanation->item_count == 0u)
    {
        d_internal_put(&t,
                       "The program is empty: it does nothing yet.\n");
    }

    size_t* const numbers = calloc(_explanation->item_count + 1u,
                                   sizeof(*numbers));
    size_t* const counts  = calloc(_explanation->item_count + 1u,
                                   sizeof(*counts));

    // the numbering needs its two lists
    if ( (!numbers) ||
         (!counts) )
    {
        free(numbers);
        free(counts);
        d_internal_text_free(&t);

        return NULL;
    }

    for (size_t at = 0u; at < _explanation->item_count; ++at)
    {
        const struct dj_awk_explained_item* const item =
            &_explanation->items[at];

        // a group is a panel: its title, then its beats
        if (item->level == D_AWK_EXPLAIN_GROUP)
        {
            d_internal_put(&t,
                           (at > 0u) ? "\n" : "");
            d_internal_put(&t,
                           item->title);
            d_internal_put(&t,
                           "\n");

            continue;
        }

        // only statements are beats
        if (item->level != D_AWK_EXPLAIN_STATEMENT)
        {
            continue;
        }

        // an else arm is numbered as its if's own: what it holds goes on
        // counting from the if's
        size_t parent = item->parent;
        size_t elses  = 0u;

        for (size_t up = at;
             ( (up != D_AWK_EXPLAIN_NONE) &&
               (_explanation->items[up].level ==
                D_AWK_EXPLAIN_STATEMENT) );
             up = _explanation->items[up].parent)
        {
            elses += (strcmp(_explanation->items[up].kind,
                             "else") == 0)
                         ? 1u : 0u;
        }

        while ( (parent != D_AWK_EXPLAIN_NONE) &&
                (strcmp(_explanation->items[parent].kind,
                        "else") == 0) )
        {
            parent = _explanation->items[parent].parent;
        }

        // "Otherwise:" itself is said at its arm's level, unnumbered
        if (strcmp(item->kind,
                   "else") == 0)
        {
            d_internal_putf(&t,
                            "%*s%s\n",
                            (int)(2u * (item->depth - elses + 1u)),
                            "",
                            item->title);

            continue;
        }

        numbers[at] = ++counts[parent];

        // the number is the path of numbers down to it: 2.1.
        size_t path[64] = {0};
        size_t depth    = 0u;

        for (size_t up = at;
             ( (up != D_AWK_EXPLAIN_NONE)  &&
               (_explanation->items[up].level ==
                D_AWK_EXPLAIN_STATEMENT)   &&
               (depth < 64u) );
             up = _explanation->items[up].parent)
        {
            // an else arm adds no number of its own
            if (strcmp(_explanation->items[up].kind,
                       "else") != 0)
            {
                path[depth++] = numbers[up];
            }
        }

        d_internal_putf(&t,
                        "%*s",
                        (int)(2u * (item->depth - elses)),
                        "");

        while (depth > 0u)
        {
            d_internal_putf(&t,
                            "%lu.",
                            (unsigned long)path[--depth]);
        }

        d_internal_put(&t,
                       " ");
        d_internal_put(&t,
                       item->title);

        // a beat's sentence ends with a full stop; a head ends with a colon
        if ( (item->title[0] != '\0') &&
             (item->title[strlen(item->title) - 1u] != ':') )
        {
            d_internal_put(&t,
                           ".");
        }

        d_internal_put(&t,
                       "\n");
    }

    free(numbers);
    free(counts);

    // a text that could not grow is no text
    if (t.failed)
    {
        d_internal_text_free(&t);

        return NULL;
    }

    if (_out_length)
    {
        *_out_length = t.length;
    }

    return t.data;
}


//==============================================================================
// 13. THE EXPLANATION
//==============================================================================

/*
d_awk_explain
  Explains a program: its tokens, its parse, its names, its items and what
each token is where it stands.
*/
struct dj_awk_explanation*
d_awk_explain(
    const char* _source,
    size_t      _length,
    const char* _origin
)
{
    struct dj_awk_explanation* const ex = calloc(1u,
                                                 sizeof(*ex));

    // an explanation that cannot be held is none
    if (!ex)
    {
        return NULL;
    }

    ex->stack.budget = D_AWK_STACK_BUDGET_DEFAULT;
    d_internal_stack_begin(&ex->stack);

    ex->length       = (_source) ? _length : 0u;
    ex->source       = malloc(ex->length + 1u);
    ex->function_now = D_AWK_EXPLAIN_NONE;
    ex->line_count   = 1u;

    for (size_t at = 0u; at < ex->length; ++at)
    {
        ex->line_count += (_source[at] == '\n') ? 1u : 0u;
    }

    ex->line_starts = malloc(ex->line_count * sizeof(*ex->line_starts));

    // the source and its index are needed for everything
    if ( (!ex->source) ||
         (!ex->line_starts) )
    {
        d_awk_explain_free(ex);

        return NULL;
    }

    if (ex->length > 0u)
    {
        memcpy(ex->source,
               _source,
               ex->length);
    }

    ex->source[ex->length] = '\0';
    ex->line_starts[0]     = 0u;

    for (size_t at = 0u, line = 1u; at < ex->length; ++at)
    {
        // each line begins after a LF
        if (ex->source[at] == '\n')
        {
            ex->line_starts[line++] = at + 1u;
        }
    }

    d_internal_scan(ex);
    ex->program = d_awk_parse(ex->source,
                              ex->length,
                              (_origin) ? _origin : "-");

    // a program that will not parse keeps its tokens and its error
    if (!ex->program)
    {
        d_internal_take_error(ex);
    }
    else
    {
        d_internal_settle_program(ex);
        d_internal_build_items(ex);
    }

    for (size_t at = 0u; at < ex->token_count; ++at)
    {
        d_internal_say_token(ex,
                             at);
    }

    // an explanation memory ran out in the middle of is none
    if (ex->failed)
    {
        d_awk_explain_free(ex);

        return NULL;
    }

    return ex;
}

/*
d_awk_explain_free
  Releases an explanation and every string it holds.
*/
void
d_awk_explain_free(
    struct dj_awk_explanation* _explanation
)
{
    // nothing to release
    if (!_explanation)
    {
        return;
    }

    for (size_t at = 0u; at < _explanation->string_count; ++at)
    {
        free(_explanation->strings[at]);
    }

    for (size_t at = 0u; at < _explanation->symbol_count; ++at)
    {
        free(_explanation->symbols[at].name);
    }

    d_awk_program_free(_explanation->program);
    free(_explanation->strings);
    free(_explanation->symbols);
    free(_explanation->items);
    free(_explanation->item_nodes);
    free(_explanation->tokens);
    free(_explanation->error);
    free(_explanation->error_plain);
    free(_explanation->line_starts);
    free(_explanation->source);
    free(_explanation);

    return;
}

/*
d_awk_explain_ok
  An explanation is ok when it exists and its parse succeeded.
*/
bool
d_awk_explain_ok(
    const struct dj_awk_explanation* _explanation
)
{
    return ( (_explanation) &&
             (_explanation->program) );
}

/*
d_awk_explain_error
  The parser's message, kept as it was given.
*/
const char*
d_awk_explain_error(
    const struct dj_awk_explanation* _explanation
)
{
    return (_explanation) ? _explanation->error : NULL;
}

/*
d_awk_explain_error_plain
  The message said for a reader, made when the parse failed.
*/
const char*
d_awk_explain_error_plain(
    const struct dj_awk_explanation* _explanation
)
{
    return (_explanation) ? _explanation->error_plain : NULL;
}

/*
d_awk_explain_error_line
  The line the parser stopped on, as it counted it, from 1.
*/
size_t
d_awk_explain_error_line(
    const struct dj_awk_explanation* _explanation
)
{
    return (_explanation) ? _explanation->error_line : 0u;
}

/*
d_awk_explain_error_column
  The column the parser stopped on, in bytes, from 1.
*/
size_t
d_awk_explain_error_column(
    const struct dj_awk_explanation* _explanation
)
{
    return (_explanation) ? _explanation->error_column : 0u;
}

/*
d_awk_explain_need_count
  The extensions are gathered once each, in the order first called.
*/
size_t
d_awk_explain_need_count(
    const struct dj_awk_explanation* _explanation
)
{
    return (_explanation) ? _explanation->need_count : 0u;
}

/*
d_awk_explain_need
  An index past them names nothing.
*/
const char*
d_awk_explain_need(
    const struct dj_awk_explanation* _explanation,
    size_t                           _index
)
{
    return ( (_explanation) &&
             (_index < _explanation->need_count) )
               ? _explanation->needs[_index]
               : NULL;
}

/*
d_awk_explain_note_count
  Each remark is kept once.
*/
size_t
d_awk_explain_note_count(
    const struct dj_awk_explanation* _explanation
)
{
    return (_explanation) ? _explanation->note_count : 0u;
}

/*
d_awk_explain_note
  An index past them names nothing.
*/
const char*
d_awk_explain_note(
    const struct dj_awk_explanation* _explanation,
    size_t                           _index
)
{
    return ( (_explanation) &&
             (_index < _explanation->note_count) )
               ? _explanation->notes[_index]
               : NULL;
}

/*
d_awk_explain_reads_input
  Set while the program was walked: a main rule, or a getline from the input.
*/
bool
d_awk_explain_reads_input(
    const struct dj_awk_explanation* _explanation
)
{
    return ( (_explanation) &&
             (_explanation->reads_input) );
}

/*
d_awk_explain_token_count
  Every token the scanner gave, and every comment it skipped.
*/
size_t
d_awk_explain_token_count(
    const struct dj_awk_explanation* _explanation
)
{
    return (_explanation) ? _explanation->token_count : 0u;
}

/*
d_awk_explain_token
  An index past them names nothing.
*/
const struct dj_awk_explained_token*
d_awk_explain_token(
    const struct dj_awk_explanation* _explanation,
    size_t                           _index
)
{
    return ( (_explanation) &&
             (_index < _explanation->token_count) )
               ? &_explanation->tokens[_index]
               : NULL;
}

/*
d_awk_explain_token_at
  The token holding a byte: tokens are in the order of the source, so the
last beginning at or before it, if it reaches that far.
*/
size_t
d_awk_explain_token_at(
    const struct dj_awk_explanation* _explanation,
    size_t                           _offset
)
{
    size_t low  = 0u;
    size_t high = (_explanation) ? _explanation->token_count : 0u;

    while (low < high)
    {
        const size_t middle = low + ((high - low) / 2u);

        if (_explanation->tokens[middle].start <= _offset)
        {
            low = middle + 1u;
        }
        else
        {
            high = middle;
        }
    }

    // the token before the first beginning past the byte, if it holds it
    if ( (low > 0u) &&
         (_offset < _explanation->tokens[low - 1u].end) )
    {
        return low - 1u;
    }

    return D_AWK_EXPLAIN_NONE;
}

/*
d_awk_explain_item_count
  Every item, in the order made.
*/
size_t
d_awk_explain_item_count(
    const struct dj_awk_explanation* _explanation
)
{
    return (_explanation) ? _explanation->item_count : 0u;
}

/*
d_awk_explain_item
  An index past them names nothing.
*/
const struct dj_awk_explained_item*
d_awk_explain_item(
    const struct dj_awk_explanation* _explanation,
    size_t                           _index
)
{
    return ( (_explanation) &&
             (_index < _explanation->item_count) )
               ? &_explanation->items[_index]
               : NULL;
}

/*
d_awk_explain_item_at
  The innermost item holding the byte, as d_internal_innermost finds it.
*/
size_t
d_awk_explain_item_at(
    const struct dj_awk_explanation* _explanation,
    size_t                           _offset
)
{
    return (_explanation)
               ? d_internal_innermost(_explanation,
                                      _offset,
                                      _offset + 1u)
               : D_AWK_EXPLAIN_NONE;
}
