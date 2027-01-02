/*******************************************************************************
* djinterp [math]                                                    math_djin.c
*
*   Math's djin (math_djin.h): its record, its commands' options and operands,
* and their runs, over the expression language's entry for C (expr/expr.h)
* alone.
*   A run is made in three steps, each command's the same but for the last: the
* settings in force, and a refusal of a number the language does not take; the
* term, found in the block, the operands, the call's value or standard input,
* and read; and the command's own work, whose answer goes to the call's output
* and to its value. What a step refuses it says on the call's error, as "math
* eval: ...", with the place in the text marked beneath where it has one, and
* the call is trouble. What an antiderivative took not to be 0 is said there
* too, and is none.
*   An answer's text is kept as it is written, since the entry writes it whole,
* so that it goes to both the output and the value.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/math/c/math_djin.c
* link(s):   /docs/djinterp/modules/interp/cpp/DESIGN.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.26
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/math/c/math_djin.h"  // corresponding header
// std
#include <limits.h>   // UINT_MAX
#include <stdbool.h>  // bool
#include <stdio.h>    // snprintf, stdin
#include <stdlib.h>   // malloc, free
#include <string.h>   // memcpy, memset, strcmp, strlen
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../inc/djinterp/c/dversion.h"  // D_VERSION_STRING
#include "../../../../../inc/djinterp/c/filesys/file_io.h"  // d_file_read_all_stream
#include "../../../../../inc/djinterp/c/option/option_env.h"  // the rows' names
#include "../../../../../inc/djinterp/c/util/dvalue.h"  // the call's values
#include "../../../../../inc/djinterp/c/util/sink_common.h"  // dj_pack_sink
#include "../../../../../inc/djinterp/modules/math/c/expr/expr.h"  // the language
#include "../../../../../inc/djinterp/modules/math/c/settings.h"  // its settings
#include "../../../../../inc/djinterp/modules/parse/c/cli/arg_parser/arg_parser.h"  // the parse's options
#include "../../../../../inc/djinterp/modules/parse/c/diagnostic.h"  // a block's report
#include "../../../../../inc/djinterp/modules/parse/c/expr/parse.h"  // D_PARSE_EXPR_DIAG_UNCLOSED
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t, uint32_t,
                                                          // RE_STD_HAS_INT64

#if RE_STD_HAS_INT64


// D_INTERNAL_MATH_DJIN_OPERANDS
//   constant: the operands' name.
#define D_INTERNAL_MATH_DJIN_OPERANDS  "OPERANDS"

// D_INTERNAL_MATH_DJIN_TYPE
//   constant: eval's -t's names.
#define D_INTERNAL_MATH_DJIN_TYPE      "-t,--type"

// D_INTERNAL_MATH_DJIN_ORDER
//   constant: diff's -n's names.
#define D_INTERNAL_MATH_DJIN_ORDER     "-n,--order"

// D_INTERNAL_MATH_DJIN_FROM, D_INTERNAL_MATH_DJIN_TO
//   constants: the names of integrate's bounds.
#define D_INTERNAL_MATH_DJIN_FROM      "-a,--from"
#define D_INTERNAL_MATH_DJIN_TO        "-b,--to"

// D_INTERNAL_MATH_DJIN_VARIABLE
//   constant: diff's and integrate's -v's names.
#define D_INTERNAL_MATH_DJIN_VARIABLE  "-v,--variable"

// D_INTERNAL_MATH_DJIN_WORDS
//   constant: the room a refusal that names something is made in.
#define D_INTERNAL_MATH_DJIN_WORDS     256u

// dj_internal_math_djin_text
//   struct: a text kept as a sink is given it: its bytes, owned, and how many.
struct dj_internal_math_djin_text
{
    char*  data;
    size_t length;
};

// dj_internal_math_djin_run
//   struct: what a run holds: its call; the settings in force; the operands,
// and the first the term did not take; the term's text, borrowed, or read whole
// from standard input by filesys, which frees its own; and the term.
struct dj_internal_math_djin_run
{
    struct dj_djin_call*        call;
    struct dj_math_expr_syntax  syntax;
    struct dj_math_expr_context context;
    const struct dj_pack_text*  operands;
    size_t                      count;
    size_t                      next;
    const char*                 text;
    size_t                      length;
    void*                       read;
    struct dj_math_expr*        term;
};


//==============================================================================
// FILE-LOCAL DEFINITIONS
//==============================================================================

/**
 * @brief Writes bytes to a sink of the call's, where it has one.
 *
 * @param[in] _sink    the sink.
 * @param[in] _text    the bytes.
 * @param[in] _length  how many.
 *
 * What a sink refuses is its owner's to say: the program watches its output.
 */
static
void
d_internal_math_djin_put(
    const struct dj_pack_sink* _sink,
    const char*                _text,
    size_t                     _length
)
{
    if ( (_sink->write != NULL) &&
         (_length > 0u) )
    {
        (void)_sink->write(_sink->context,
                           _text,
                           _length);
    }

    return;
}

/**
 * @brief Says something on the call's error: the djin's name and the command's,
 *        the words, and a newline.
 *
 * @param[in] _run     the run.
 * @param[in] _words   the words.
 * @param[in] _more    more of them, not ended by a NUL; NULL where there is
 *                     nothing more.
 * @param[in] _length  its bytes.
 */
static
void
d_internal_math_djin_say(
    const struct dj_internal_math_djin_run* _run,
    const char*                             _words,
    const char*                             _more,
    size_t                                  _length
)
{
    const struct dj_pack_sink* const err  = &_run->call->err;
    const char* const                djin = _run->call->djin->name;
    const char* const                name = _run->call->command->name;

    d_internal_math_djin_put(err,
                             djin,
                             strlen(djin));
    d_internal_math_djin_put(err,
                             " ",
                             1u);
    d_internal_math_djin_put(err,
                             name,
                             strlen(name));
    d_internal_math_djin_put(err,
                             ": ",
                             2u);
    d_internal_math_djin_put(err,
                             _words,
                             strlen(_words));
    d_internal_math_djin_put(err,
                             _more,
                             (_more != NULL) ? _length : 0u);
    d_internal_math_djin_put(err,
                             "\n",
                             1u);

    return;
}

/**
 * @brief Says a refusal on the call's error (d_internal_math_djin_say).
 *
 * @param[in] _run    the run.
 * @param[in] _words  what was refused, and why.
 * @return 2, trouble, for the caller to return.
 */
static
int
d_internal_math_djin_refuse(
    const struct dj_internal_math_djin_run* _run,
    const char*                             _words
)
{
    d_internal_math_djin_say(_run,
                             _words,
                             NULL,
                             0u);

    return 2;
}

/**
 * @brief Writes the line of a text a place is in on the call's error, and a
 *        mark beneath the place.
 *
 * @param[in] _run     the run.
 * @param[in] _text    the text.
 * @param[in] _length  its bytes.
 * @param[in] _offset  the place, in bytes.
 *
 * The mark stands a column in for each character before the place: a byte of
 * UTF-8 that goes on a character counts for none, and a tab is a tab.
 */
static
void
d_internal_math_djin_mark(
    const struct dj_internal_math_djin_run* _run,
    const char*                             _text,
    size_t                                  _length,
    size_t                                  _offset
)
{
    const struct dj_pack_sink* const err   = &_run->call->err;
    const size_t                     place = (_offset < _length) ? _offset
                                                                 : _length;
    size_t                           first = place;
    size_t                           end   = place;

    // back to the line's first byte
    while ( (first > 0u) &&
            (_text[first - 1u] != '\n') )
    {
        --first;
    }

    // on to its last
    while ( (end < _length)       &&
            (_text[end] != '\n')  &&
            (_text[end] != '\r') )
    {
        ++end;
    }

    d_internal_math_djin_put(err,
                             "    ",
                             4u);
    d_internal_math_djin_put(err,
                             _text + first,
                             end - first);
    d_internal_math_djin_put(err,
                             "\n    ",
                             5u);

    // a column for each character before the place
    for (size_t i = first; i < place; ++i)
    {
        if (((unsigned char)_text[i] & 0xC0u) != 0x80u)
        {
            d_internal_math_djin_put(err,
                                     (_text[i] == '\t') ? "\t" : " ",
                                     1u);
        }
    }

    d_internal_math_djin_put(err,
                             "^\n",
                             2u);

    return;
}

/**
 * @brief Says one of the language's errors: its message, and its place marked
 *        where it has one.
 *
 * @param[in] _run     the run.
 * @param[in] _text    the text it is of; or NULL.
 * @param[in] _length  its bytes.
 * @param[in] _error   the error.
 * @return 2, trouble, for the caller to return.
 */
static
int
d_internal_math_djin_wrong(
    const struct dj_internal_math_djin_run* _run,
    const char*                             _text,
    size_t                                  _length,
    const struct dj_math_expr_error*        _error
)
{
    (void)d_internal_math_djin_refuse(_run,
                                      _error->message);

    // its place, in a text there is
    if ( (_text != NULL) &&
         (_error->offset != D_MATH_EXPR_NO_OFFSET) )
    {
        d_internal_math_djin_mark(_run,
                                  _text,
                                  _length,
                                  _error->offset);
    }

    return 2;
}

/**
 * @brief Keeps a text: a sink's write.
 *
 * @param[in,out] _context  the text kept, a struct dj_internal_math_djin_text.
 * @param[in]     _data     the bytes, all of the text's.
 * @param[in]     _size     how many.
 * @return `_size`; 0 where memory ran out.
 *
 * The entry writes a text in one write, so what is kept is that write's.
 */
static
size_t
d_internal_math_djin_keep(
    void*       _context,
    const void* _data,
    size_t      _size
)
{
    struct dj_internal_math_djin_text* const kept =
        (struct dj_internal_math_djin_text*)_context;
    char* const                              data = (char*)malloc(_size + 1u);

    // no memory
    if (data == NULL)
    {
        return 0u;
    }

    memcpy(data,
           _data,
           _size);
    data[_size] = '\0';
    free(kept->data);
    kept->data   = data;
    kept->length = _size;

    return _size;
}

/**
 * @brief Whether a character may stand in a name of the language's, as its
 *        scanner reads one: a letter or `_`, and past the first a digit too.
 *
 * @param[in] _c      the character.
 * @param[in] _first  whether it is the name's first.
 * @return `true` if it may.
 */
static
bool
d_internal_math_djin_names(
    char _c,
    bool _first
)
{
    return ( ( (_c >= 'a') && (_c <= 'z') )  ||
             ( (_c >= 'A') && (_c <= 'Z') )  ||
             (_c == '_')                     ||
             ( (!_first)    &&
               (_c >= '0')  &&
               (_c <= '9') ) );
}

/**
 * @brief The length of the name a text begins with.
 *
 * @param[in] _text  the text, ending in a NUL.
 * @return how many bytes; 0 for none.
 */
static
size_t
d_internal_math_djin_name(
    const char* _text
)
{
    size_t length = 0u;

    // each character a name may have
    while (d_internal_math_djin_names(_text[length],
                                      length == 0u))
    {
        ++length;
    }

    return length;
}

/**
 * @brief Whether an operand gives a variable its value: NAME=VALUE.
 *
 * @param[in] _operand  the operand.
 * @return `true` if it does.
 *
 * An equation is a term too, x = 2, so one that is the operand is written with
 * a space before its sign, or in brackets.
 */
static
bool
d_internal_math_djin_binds(
    const struct dj_pack_text* _operand
)
{
    const size_t name = d_internal_math_djin_name(_operand->data);

    return ( (name > 0u) &&
             (_operand->data[name] == '=') );
}

/**
 * @brief Starts a run: the call, the settings in force, and the operands.
 *
 * @param[out]    _run   the run.
 * @param[in,out] _call  the call.
 * @return 0; 2, said, for a real setting the language does not take, which its
 *         row does.
 */
static
int
d_internal_math_djin_begin(
    struct dj_internal_math_djin_run* _run,
    struct dj_djin_call*              _call
)
{
    memset(_run,
           0,
           sizeof(*_run));
    _run->call     = _call;
    _run->syntax   = d_math_settings_syntax();
    _run->context  = d_math_settings_context();
    _run->operands =
        d_arg_option_values(d_arg_command_option(_call->parsed,
                                                 D_INTERNAL_MATH_DJIN_OPERANDS),
                            &_run->count);

    // none given
    if (_run->operands == NULL)
    {
        _run->count = 0u;
    }

    // a tolerance out of its range, or a NaN
    if ( (!(_run->context.series.tolerance >= 0.0L)) ||
         (!(_run->context.series.tolerance < 1.0L)) )
    {
        return d_internal_math_djin_refuse(_run,
                                           "math.expr_series_tolerance must "
                                           "be from 0 to below 1");
    }

    if ( (!(_run->context.limits.tolerance >= 0.0L)) ||
         (!(_run->context.limits.tolerance < 1.0L)) )
    {
        return d_internal_math_djin_refuse(_run,
                                           "math.expr_limit_tolerance must be "
                                           "from 0 to below 1");
    }

    // below 0, an integral's takes any answer
    if (!(_run->context.integrals.tolerance < 1.0L))
    {
        return d_internal_math_djin_refuse(_run,
                                           "math.expr_quadrature_tolerance "
                                           "must be below 1");
    }

    // a step below 0, or a NaN
    if (!(_run->context.limits.step >= 0.0L))
    {
        return d_internal_math_djin_refuse(_run,
                                           "math.expr_limit_step must be from "
                                           "0");
    }

    return 0;
}

/**
 * @brief Ends a run: frees what it holds.
 *
 * @param[in,out] _run  the run.
 */
static
void
d_internal_math_djin_end(
    struct dj_internal_math_djin_run* _run
)
{
    d_math_expr_free(_run->term);

    // standard input's text: filesys's to free
    if (_run->read != NULL)
    {
        D_CFG_FILE_FREE(_run->read);
    }

    return;
}

/**
 * @brief Makes the call's value the run's term: a text its text, and an
 *        integer, a real or a truth the number itself.
 *
 * @param[in,out] _run  the run.
 * @return 0; 2, said, for a value that is none of these, or where memory ran
 *         out.
 */
static
int
d_internal_math_djin_value(
    struct dj_internal_math_djin_run* _run
)
{
    const struct dj_value* const input   = _run->call->input;
    struct dj_math_value         number  = d_math_value_none();
    struct dj_math_expr_error    error;  // filled before it is read
    int64_t                      integer = 0;
    double                       real    = 0.0;
    bool                         truth   = false;

    // a text: read as a term is
    if (d_value_tag(input) == D_VALUE_TEXT)
    {
        _run->text = d_value_text(input,
                                  &_run->length);

        return 0;
    }

    // a number or a truth
    if (d_value_get_integer(input,
                            &integer))
    {
        number = d_math_value_from_int((dj_math_imax)integer);
    }
    else if (d_value_get_real(input,
                              &real))
    {
        number = d_math_value_from_d(real);
    }
    else if (d_value_get_boolean(input,
                                 &truth))
    {
        number = d_math_value_from_bool(truth);
    }
    else
    {
        return d_internal_math_djin_refuse(_run,
                                           "the value given is no term: a "
                                           "text or a number is");
    }

    return (d_math_expr_from_value(&number,
                                   &_run->term,
                                   &error) == D_MATH_EXPR_STATUS_OK)
           ? 0
           : d_internal_math_djin_wrong(_run,
                                        NULL,
                                        0u,
                                        &error);
}

/**
 * @brief Finds the run's term: the block, else the first operand, else the
 *        call's value, else, on the command line, standard input; and reads it.
 *
 * @param[in,out] _run    the run.
 * @param[in]     _binds  whether an operand NAME=VALUE is a variable's value,
 *                        and not the term.
 * @return 0; 2, said, for no term, or one that is none, or where memory ran
 *         out.
 */
static
int
d_internal_math_djin_term(
    struct dj_internal_math_djin_run* _run,
    bool                              _binds
)
{
    const struct dj_djin_call* const call = _run->call;
    struct dj_math_expr_error        error;  // filled before it is read

    // more than one block
    if (call->block_count > 1u)
    {
        return d_internal_math_djin_refuse(_run,
                                           "one term, so one block");
    }

    if (call->block_count == 1u)
    {
        // the block's text
        _run->text   = call->blocks[0].text;
        _run->length = call->blocks[0].length;
    }
    else if ( (_run->count > 0u) &&
              ( (!_binds) ||
                (!d_internal_math_djin_binds(&_run->operands[0])) ) )
    {
        // the first operand
        _run->text   = _run->operands[0].data;
        _run->length = _run->operands[0].length;
        _run->next   = 1u;
    }
    else if (call->input != NULL)
    {
        // the value given
        const int status = d_internal_math_djin_value(_run);

        if ( (status != 0) ||
             (_run->term != NULL) )
        {
            return status;
        }
    }
    else if (call->run_block == NULL)
    {
        // the command line's standard input, the whole of it
        _run->read = d_file_read_all_stream(stdin,
                                            &_run->length);
        _run->text = (const char*)_run->read;
    }

    // none, or not read
    if (_run->text == NULL)
    {
        return d_internal_math_djin_refuse(_run,
                                           "no term: give one as a block, a "
                                           "text or the value");
    }

    return (d_math_expr_parse(_run->text,
                              _run->length,
                              &_run->syntax,
                              &_run->term,
                              &error) == D_MATH_EXPR_STATUS_OK)
           ? 0
           : d_internal_math_djin_wrong(_run,
                                        _run->text,
                                        _run->length,
                                        &error);
}

/**
 * @brief Gives an answer's text: written to the call's output, with a newline
 *        after it, and left as its value.
 *
 * @param[in]     _run     the run.
 * @param[in,out] _answer  the text, freed; none of it where it was not kept.
 * @return 0; 2, said, where it was not kept, or could not be the value.
 */
static
int
d_internal_math_djin_give(
    const struct dj_internal_math_djin_run* _run,
    struct dj_internal_math_djin_text*      _answer
)
{
    bool given = (_answer->data != NULL);

    if (given)
    {
        d_internal_math_djin_put(&_run->call->out,
                                 _answer->data,
                                 _answer->length);
        d_internal_math_djin_put(&_run->call->out,
                                 "\n",
                                 1u);
        given = d_value_set_text(_run->call->output,
                                 _answer->data,
                                 _answer->length);
    }

    free(_answer->data);
    _answer->data = NULL;

    return (given) ? 0
                   : d_internal_math_djin_refuse(_run,
                                                 "out of memory");
}

/**
 * @brief Gives an expression as a command's answer.
 *
 * @param[in] _run   the run.
 * @param[in] _expr  the expression.
 * @return as d_internal_math_djin_give.
 */
static
int
d_internal_math_djin_give_expr(
    const struct dj_internal_math_djin_run* _run,
    const struct dj_math_expr*              _expr
)
{
    struct dj_internal_math_djin_text answer = { NULL, 0u };
    const struct dj_pack_sink         sink   = { d_internal_math_djin_keep,
                                                 &answer };

    (void)d_math_expr_write(_expr,
                            &_run->syntax,
                            sink);

    return d_internal_math_djin_give(_run,
                                     &answer);
}

/**
 * @brief Says why a value is none.
 *
 * @param[in] _run   the run.
 * @param[in] _name  the variable whose value it is, not ended by a NUL; NULL
 *                   for the term's own.
 * @param[in] _size  the name's bytes.
 * @param[in] _code  the value's error, an enum dj_math_value_error.
 * @return 2, trouble, for the caller to return.
 */
static
int
d_internal_math_djin_no_value(
    const struct dj_internal_math_djin_run* _run,
    const char*                             _name,
    size_t                                  _size,
    int                                     _code
)
{
    const char* const why = (_code == D_MATH_VALUE_ERROR_POLE)
                            ? "a pole, as 1 / 0 is"
                            : (_code == D_MATH_VALUE_ERROR_INVALID)
                            ? "no number, as 0 / 0 is none"
                            : (_code == D_MATH_VALUE_ERROR_RANGE)
                            ? "past every number"
                            : (_code == D_MATH_VALUE_ERROR_MEMORY)
                            ? "out of memory"
                            : "outside a function's domain";
    char              words[D_INTERNAL_MATH_DJIN_WORDS];  // filled before it is
                                                          // read

    (void)snprintf(words,
                   sizeof(words),
                   "%.*s has no value: %s",
                   (_name != NULL) ? (int)( (_size < 64u) ? _size : 64u )
                                   : (int)strlen("the term"),
                   (_name != NULL) ? _name : "the term",
                   why);

    return d_internal_math_djin_refuse(_run,
                                       words);
}

/**
 * @brief Gives a value as eval's answer: its text to the call's output, and as
 *        the call's value an integer, a real or a truth where it is one, else
 *        the text.
 *
 * @param[in] _run    the run.
 * @param[in] _value  the value.
 * @return 0; 1 for false; 2, said, for an error, or where memory ran out.
 */
static
int
d_internal_math_djin_give_value(
    const struct dj_internal_math_djin_run* _run,
    const struct dj_math_value*             _value
)
{
    struct dj_internal_math_djin_text answer  = { NULL, 0u };
    const struct dj_pack_sink         sink    = { d_internal_math_djin_keep,
                                                  &answer };
    const int64_t                     integer = (int64_t)_value->exact.num;
    int                               status  = 0;

    // no value
    if (_value->kind == D_MATH_VALUE_ERROR)
    {
        return d_internal_math_djin_no_value(_run,
                                             NULL,
                                             0u,
                                             _value->code);
    }

    (void)d_math_expr_write_value(_value,
                                  sink);
    status = d_internal_math_djin_give(_run,
                                       &answer);

    // not given
    if (status != 0)
    {
        return status;
    }

    // the call's value in its own kind, where it has one
    if (_value->kind == D_MATH_VALUE_BOOLEAN)
    {
        d_value_set_boolean(_run->call->output,
                            _value->code != 0);

        return (_value->code != 0) ? 0 : 1;
    }

    if ( (_value->kind == D_MATH_VALUE_INTEGER) &&
         ((dj_math_imax)integer == _value->exact.num) )
    {
        d_value_set_integer(_run->call->output,
                            integer);
    }

    if ( (_value->kind == D_MATH_VALUE_FLOAT)   ||
         (_value->kind == D_MATH_VALUE_DOUBLE)  ||
         (_value->kind == D_MATH_VALUE_LONG_DOUBLE) )
    {
        d_value_set_real(_run->call->output,
                         (double)_value->real);
    }

    return 0;
}

/**
 * @brief Gives a variable the value of the term an operand gives it.
 *
 * @param[in]     _run       the run.
 * @param[in]     _operand   the operand, NAME=VALUE.
 * @param[in,out] _bindings  the variables' values so far, which the term may
 *                           name, and room for this one's.
 * @param[in]     _count     how many there are so far.
 * @return 0, the binding's value held; 2, said, for a term that is none, or
 *         has no value.
 */
static
int
d_internal_math_djin_bind(
    const struct dj_internal_math_djin_run* _run,
    const struct dj_pack_text*              _operand,
    struct dj_math_expr_binding*            _bindings,
    size_t                                  _count
)
{
    const size_t                name   =
        d_internal_math_djin_name(_operand->data);
    const char* const           text   = _operand->data + name + 1u;
    const size_t                length = _operand->length - name - 1u;
    struct dj_math_expr*        term   = NULL;
    struct dj_math_value* const value  = &_bindings[_count].value;
    struct dj_math_expr_error   error;  // filled before it is read

    // a term that is none, or that names a variable of no value yet
    if ( (d_math_expr_parse(text,
                            length,
                            &_run->syntax,
                            &term,
                            &error) != D_MATH_EXPR_STATUS_OK) ||
         (d_math_expr_evaluate(term,
                               _bindings,
                               _count,
                               D_MATH_EXPR_TYPE_VALUE,
                               &_run->context,
                               value,
                               &error) != D_MATH_EXPR_STATUS_OK) )
    {
        d_math_expr_free(term);

        return d_internal_math_djin_wrong(_run,
                                          text,
                                          length,
                                          &error);
    }

    d_math_expr_free(term);

    return (value->kind != D_MATH_VALUE_ERROR)
           ? 0
           : d_internal_math_djin_no_value(_run,
                                           _operand->data,
                                           name,
                                           value->code);
}

/**
 * @brief Evaluates the run's term with the values its operands give, and gives
 *        the answer.
 *
 * @param[in] _run    the run, its term read.
 * @param[in] _type   what it is computed in.
 * @param[in] _room   room for a binding an operand.
 * @param[in] _names  room for their names, each with its NUL.
 * @return as d_internal_math_djin_give_value; 2, said, for an operand that
 *         gives no variable a value.
 */
static
int
d_internal_math_djin_evaluate(
    const struct dj_internal_math_djin_run* _run,
    enum dj_math_expr_type                  _type,
    struct dj_math_expr_binding*            _room,
    char*                                   _names
)
{
    struct dj_math_value      value  = d_math_value_none();
    size_t                    bound  = 0u;
    int                       status = 0;
    struct dj_math_expr_error error;  // filled before it is read

    // each operand left: a variable's value
    for (size_t i = _run->next; ( (status == 0) && (i < _run->count) ); ++i)
    {
        const struct dj_pack_text* const operand = &_run->operands[i];
        const size_t                     name    =
            d_internal_math_djin_name(operand->data);

        // no NAME=VALUE
        if (!d_internal_math_djin_binds(operand))
        {
            char words[D_INTERNAL_MATH_DJIN_WORDS];  // filled before it is read

            (void)snprintf(words,
                           sizeof(words),
                           "'%.160s' gives no variable a value: NAME=VALUE "
                           "does",
                           operand->data);
            status = d_internal_math_djin_refuse(_run,
                                                 words);

            break;
        }

        memcpy(_names,
               operand->data,
               name);
        _names[name]       = '\0';
        _room[bound].name  = _names;
        _room[bound].value = d_math_value_none();
        _names            += name + 1u;
        status             = d_internal_math_djin_bind(_run,
                                                       operand,
                                                       _room,
                                                       bound);
        ++bound;
    }

    if (status == 0)
    {
        status = (d_math_expr_evaluate(_run->term,
                                       _room,
                                       bound,
                                       _type,
                                       &_run->context,
                                       &value,
                                       &error) == D_MATH_EXPR_STATUS_OK)
                 ? d_internal_math_djin_give_value(_run,
                                                   &value)
                 : d_internal_math_djin_wrong(_run,
                                              _run->text,
                                              _run->length,
                                              &error);
    }

    d_math_value_release(&value);

    // each value given
    for (size_t i = 0u; i < bound; ++i)
    {
        d_math_value_release(&_room[i].value);
    }

    return status;
}

/**
 * @brief What eval computes in: -t's type, else the setting's.
 *
 * @param[in]  _run   the run.
 * @param[out] _type  the type.
 * @return 0; 2, said, for a type there is not.
 */
static
int
d_internal_math_djin_type(
    const struct dj_internal_math_djin_run* _run,
    enum dj_math_expr_type*                 _type
)
{
    size_t                                count = 0u;
    const struct dj_pack_text* const      words =
        d_arg_option_values(d_arg_command_option(_run->call->parsed,
                                                 "--type"),
                            &count);
    const struct dj_option_env_var* const row   =
        d_option_env_var_at(d_math_djin(),
                            D_OPTION_ENV_DJIN_VAR(math, eval_type));

    *_type = d_math_settings_eval_type();

    // none asked for
    if ( (words == NULL) ||
         (count == 0u) )
    {
        return 0;
    }

    // the setting's own names for them
    for (uint32_t i = 0u; ( (row != NULL) && (i < row->name_count) ); ++i)
    {
        if (strcmp(row->names[i].name,
                   words[count - 1u].data) == 0)
        {
            *_type = (enum dj_math_expr_type)row->names[i].value;

            return 0;
        }
    }

    return d_internal_math_djin_refuse(_run,
                                       "a type is value, float, double or "
                                       "long_double");
}

/**
 * @brief Runs `eval`.
 *
 * @param[in,out] _call  the call.
 * @return 0; 1 for a term that is false; 2, said, for trouble.
 */
static
int
d_internal_math_djin_run_eval(
    struct dj_djin_call* _call
)
{
    struct dj_internal_math_djin_run run;  // filled before it is read
    enum dj_math_expr_type           type   = D_MATH_EXPR_TYPE_VALUE;
    struct dj_math_expr_binding*     room   = NULL;
    char*                            names  = NULL;
    size_t                           size   = 0u;
    int                              status =
        d_internal_math_djin_begin(&run,
                                   _call);

    if (status == 0)
    {
        status = d_internal_math_djin_type(&run,
                                           &type);
    }

    if (status == 0)
    {
        status = d_internal_math_djin_term(&run,
                                           true);
    }

    // room for each operand as a binding, its name no longer than it
    if (status == 0)
    {
        for (size_t i = 0u; i < run.count; ++i)
        {
            size += run.operands[i].length + 1u;
        }

        room   = (struct dj_math_expr_binding*)malloc((run.count + 1u) *
                                                      sizeof(*room));
        names  = (char*)malloc(size + 1u);
        status = ( (room != NULL) &&
                   (names != NULL) )
                 ? d_internal_math_djin_evaluate(&run,
                                                 type,
                                                 room,
                                                 names)
                 : d_internal_math_djin_refuse(&run,
                                               "out of memory");
    }

    free(names);
    free(room);
    d_internal_math_djin_end(&run);

    return status;
}

/**
 * @brief Gives a term, or another made of it, as an answer: simplify's work
 *        and parse's.
 *
 * @param[in,out] _call      the call.
 * @param[in]     _simplify  whether the answer is the term simplified.
 * @return 0; 2, said, for trouble.
 */
static
int
d_internal_math_djin_rewrite(
    struct dj_djin_call* _call,
    bool                 _simplify
)
{
    struct dj_internal_math_djin_run run;  // filled before it is read
    struct dj_math_expr*             simple = NULL;
    struct dj_math_expr_error        error;  // filled before it is read
    int                              status =
        d_internal_math_djin_begin(&run,
                                   _call);

    if (status == 0)
    {
        status = d_internal_math_djin_term(&run,
                                           false);
    }

    // an operand beside the block that is the term
    if ( (status == 0) &&
         (run.next < run.count) )
    {
        status = d_internal_math_djin_refuse(&run,
                                             "one term: the block is it");
    }

    if ( (status == 0)  &&
         (_simplify)    &&
         (d_math_expr_simplify(run.term,
                               &simple,
                               &error) != D_MATH_EXPR_STATUS_OK) )
    {
        status = d_internal_math_djin_wrong(&run,
                                            run.text,
                                            run.length,
                                            &error);
    }

    if (status == 0)
    {
        status = d_internal_math_djin_give_expr(&run,
                                                (_simplify) ? simple
                                                            : run.term);
    }

    d_math_expr_free(simple);
    d_internal_math_djin_end(&run);

    return status;
}

/**
 * @brief Runs `simplify`.
 *
 * @param[in,out] _call  the call.
 * @return 0; 2, said, for trouble.
 */
static
int
d_internal_math_djin_run_simplify(
    struct dj_djin_call* _call
)
{
    return d_internal_math_djin_rewrite(_call,
                                        true);
}

/**
 * @brief Runs `parse`.
 *
 * @param[in,out] _call  the call.
 * @return 0; 2, said, for trouble.
 */
static
int
d_internal_math_djin_run_parse(
    struct dj_djin_call* _call
)
{
    return d_internal_math_djin_rewrite(_call,
                                        false);
}

/**
 * @brief Finds the variable `diff` differentiates by, and `integrate`
 *        integrates in: -v's, else the operand after the term, else the term's
 *        only one.
 *
 * @param[in]  _run       the run, its term read.
 * @param[out] _variable  the variable's name, borrowed.
 * @return 0; 2, said, for two of them, for one that is no name, or for a term
 *         of no variable, or more than one, that names none.
 */
static
int
d_internal_math_djin_variable(
    const struct dj_internal_math_djin_run* _run,
    const char**                            _variable
)
{
    size_t                           count = 0u;
    const struct dj_pack_text* const words =
        d_arg_option_values(d_arg_command_option(_run->call->parsed,
                                                 "--variable"),
                            &count);
    const char*                      name  =
        ( (words != NULL) && (count > 0u) ) ? words[count - 1u].data : NULL;
    const size_t                     left  = _run->count - _run->next;
    char                             refusal[D_INTERNAL_MATH_DJIN_WORDS];
    // filled before it is read

    // more than one
    if (left > ( (name != NULL) ? 0u : 1u ))
    {
        return d_internal_math_djin_refuse(_run,
                                           "one variable, not more");
    }

    if (left > 0u)
    {
        name = _run->operands[_run->next].data;
    }

    // named, but no name
    if ( (name != NULL) &&
         ( (name[0] == '\0') ||
           (name[d_internal_math_djin_name(name)] != '\0') ) )
    {
        (void)snprintf(refusal,
                       sizeof(refusal),
                       "'%.160s' is no variable's name",
                       name);

        return d_internal_math_djin_refuse(_run,
                                           refusal);
    }

    // not named: the term's only one
    if (name == NULL)
    {
        const char* const second = d_math_expr_variable(_run->term,
                                                        1u);

        name = d_math_expr_variable(_run->term,
                                    0u);

        if (name == NULL)
        {
            return d_internal_math_djin_refuse(_run,
                                               "the term has no variable: "
                                               "name one");
        }

        if (second != NULL)
        {
            (void)snprintf(refusal,
                           sizeof(refusal),
                           "the term has more than one variable, %.80s and "
                           "%.80s: name one",
                           name,
                           second);

            return d_internal_math_djin_refuse(_run,
                                               refusal);
        }
    }

    *_variable = name;

    return 0;
}

/**
 * @brief How many times `diff` differentiates: -n's number, else once.
 *
 * @param[in]  _run    the run.
 * @param[out] _order  how many.
 * @return 0; 2, said, for a number that is no whole one an unsigned holds.
 */
static
int
d_internal_math_djin_order(
    const struct dj_internal_math_djin_run* _run,
    unsigned*                               _order
)
{
    size_t                           count = 0u;
    const struct dj_pack_text* const words =
        d_arg_option_values(d_arg_command_option(_run->call->parsed,
                                                 "--order"),
                            &count);
    unsigned                         order = 0u;

    *_order = 1u;

    // none asked for
    if ( (words == NULL) ||
         (count == 0u) )
    {
        return 0;
    }

    const char* const digits = words[count - 1u].data;
    size_t            i      = 0u;

    // each digit, while the number is one an unsigned holds
    for (; ( (digits[i] >= '0') && (digits[i] <= '9') ); ++i)
    {
        const unsigned digit = (unsigned)(digits[i] - '0');

        if (order > (UINT_MAX - digit) / 10u)
        {
            break;
        }

        order = (order * 10u) + digit;
    }

    // no digit, or more than digits
    if ( (i == 0u) ||
         (digits[i] != '\0') )
    {
        return d_internal_math_djin_refuse(_run,
                                           "an order is a whole number from "
                                           "0");
    }

    *_order = order;

    return 0;
}

/**
 * @brief Runs `diff`.
 *
 * @param[in,out] _call  the call.
 * @return 0; 2, said, for trouble.
 */
static
int
d_internal_math_djin_run_diff(
    struct dj_djin_call* _call
)
{
    // filled before they are read
    struct dj_internal_math_djin_run             run;
    struct dj_math_expr_error                    error;
    const struct dj_math_expr_derivative_options options    =
        d_math_settings_derivative();
    struct dj_math_expr*                         derivative = NULL;
    const char*                                  variable   = NULL;
    unsigned                                     order      = 1u;
    int                                          status     =
        d_internal_math_djin_begin(&run,
                                   _call);

    if (status == 0)
    {
        status = d_internal_math_djin_order(&run,
                                            &order);
    }

    if (status == 0)
    {
        status = d_internal_math_djin_term(&run,
                                           false);
    }

    if (status == 0)
    {
        status = d_internal_math_djin_variable(&run,
                                               &variable);
    }

    if (status == 0)
    {
        status = (d_math_expr_derivative(run.term,
                                         variable,
                                         order,
                                         &options,
                                         &derivative,
                                         &error) == D_MATH_EXPR_STATUS_OK)
                 ? d_internal_math_djin_give_expr(&run,
                                                  derivative)
                 : d_internal_math_djin_wrong(&run,
                                              run.text,
                                              run.length,
                                              &error);
    }

    d_math_expr_free(derivative);
    d_internal_math_djin_end(&run);

    return status;
}

/**
 * @brief Reads one of `integrate`'s bounds, where it is given.
 *
 * @param[in,out] _run    the run.
 * @param[in]     _name   the option's name.
 * @param[out]    _bound  the bound, for the caller to free; NULL where it is
 *                        not given.
 * @return 0; 2, said, for a text that is no term.
 */
static
int
d_internal_math_djin_bound(
    struct dj_internal_math_djin_run* _run,
    const char*                       _name,
    struct dj_math_expr**             _bound
)
{
    size_t                           count = 0u;
    const struct dj_pack_text* const words =
        d_arg_option_values(d_arg_command_option(_run->call->parsed,
                                                 _name),
                            &count);
    struct dj_math_expr_error        error;  // filled before it is read

    *_bound = NULL;

    // not given
    if ( (words == NULL) ||
         (count == 0u) )
    {
        return 0;
    }

    return (d_math_expr_parse(words[count - 1u].data,
                              words[count - 1u].length,
                              &_run->syntax,
                              _bound,
                              &error) == D_MATH_EXPR_STATUS_OK)
           ? 0
           : d_internal_math_djin_wrong(_run,
                                        words[count - 1u].data,
                                        words[count - 1u].length,
                                        &error);
}

/**
 * @brief Says on the call's error what an answer took not to be 0, or is
 *        refused for.
 *
 * @param[in] _run    the run.
 * @param[in] _parts  the parts, a vector of them; NULL for none.
 * @param[in] _given  whether there is an answer.
 *
 * It is no trouble: the answer holds wherever no part is 0.
 */
static
void
d_internal_math_djin_taken(
    const struct dj_internal_math_djin_run* _run,
    const struct dj_math_expr*              _parts,
    bool                                    _given
)
{
    struct dj_internal_math_djin_text text = { NULL, 0u };
    const struct dj_pack_sink         sink = { d_internal_math_djin_keep,
                                               &text };

    if (_parts == NULL)
    {
        return;
    }

    (void)d_math_expr_write(_parts,
                            &_run->syntax,
                            sink);

    // without the vector's brackets
    if ( (text.data != NULL) &&
         (text.length > 2u) )
    {
        d_internal_math_djin_say(_run,
                                 (_given) ? "taken not to be 0: "
                                          : "may be 0: ",
                                 text.data + 1,
                                 text.length - 2u);
    }

    free(text.data);

    return;
}

/**
 * @brief Runs `integrate`.
 *
 * @param[in,out] _call  the call.
 * @return 0; 2, said, for trouble.
 */
static
int
d_internal_math_djin_run_integrate(
    struct dj_djin_call* _call
)
{
    // filled before they are read
    struct dj_internal_math_djin_run           run;
    struct dj_math_expr_antiderivative_options options;
    struct dj_math_expr_error                  error;
    struct dj_math_expr*                       bounds[2] = { NULL, NULL };
    struct dj_math_expr*                       found     = NULL;
    struct dj_math_expr*                       taken     = NULL;
    const char*                                variable  = NULL;
    int                                        status    =
        d_internal_math_djin_begin(&run,
                                   _call);

    if (status == 0)
    {
        status = d_internal_math_djin_term(&run,
                                           false);
    }

    if (status == 0)
    {
        status = d_internal_math_djin_variable(&run,
                                               &variable);
    }

    if (status == 0)
    {
        status = d_internal_math_djin_bound(&run,
                                            "--from",
                                            &bounds[0]);
    }

    if (status == 0)
    {
        status = d_internal_math_djin_bound(&run,
                                            "--to",
                                            &bounds[1]);
    }

    // one bound alone
    if ( (status == 0) &&
         ( (bounds[0] == NULL) != (bounds[1] == NULL) ) )
    {
        status = d_internal_math_djin_refuse(&run,
                                             "both bounds, or neither");
    }

    if (status == 0)
    {
        options = d_math_settings_antiderivative();

        const enum dj_math_expr_status came =
            (bounds[0] == NULL)
            ? d_math_expr_antiderivative(run.term,
                                         variable,
                                         &options,
                                         &found,
                                         &taken,
                                         &error)
            : d_math_expr_integral(run.term,
                                   variable,
                                   bounds[0],
                                   bounds[1],
                                   &options,
                                   &found,
                                   &taken,
                                   &error);

        status = (came == D_MATH_EXPR_STATUS_OK)
                 ? d_internal_math_djin_give_expr(&run,
                                                  found)
                 : d_internal_math_djin_wrong(&run,
                                              run.text,
                                              run.length,
                                              &error);
        d_internal_math_djin_taken(&run,
                                   taken,
                                   (came == D_MATH_EXPR_STATUS_OK));
    }

    d_math_expr_free(taken);
    d_math_expr_free(found);
    d_math_expr_free(bounds[0]);
    d_math_expr_free(bounds[1]);
    d_internal_math_djin_end(&run);

    return status;
}

/**
 * @brief Adds an option that takes one value, or the operands, to a command.
 *
 * @param[in,out] _command  the command.
 * @param[in]     _names    the option's names.
 * @param[in]     _type     its value's name in help; or NULL.
 * @param[in]     _help     what it is.
 * @param[in]     _most     how many values it takes at most, -1 for any number;
 *                          the fewest is none for the operands, and one for an
 *                          option.
 * @return `true` if it was added.
 */
static
bool
d_internal_math_djin_add(
    struct dj_arg_command* _command,
    const char*            _names,
    const char*            _type,
    const char*            _help,
    int                    _most
)
{
    struct dj_arg_option* const option = d_arg_command_add_option(_command,
                                                                  _names,
                                                                  _help);

    // not added
    if (option == NULL)
    {
        return false;
    }

    // an option's value, by the last one given
    if (_type != NULL)
    {
        (void)d_arg_option_set_type_name(option,
                                         _type);
        d_arg_option_set_multi_option_policy(option,
                                             D_ARG_MULTI_TAKE_LAST);
    }
    else
    {
        d_arg_option_set_expected_range(option,
                                        0,
                                        _most);
    }

    return true;
}

/**
 * @brief Defines `eval`'s options and operands.
 *
 * @param[in]     _program  the program; unused.
 * @param[in,out] _command  the command.
 * @return D_ARG_OK; D_ARG_ERROR_OUT_OF_MEMORY where one was not added.
 */
static
int
d_internal_math_djin_define_eval(
    struct dj_cli_program* _program,
    struct dj_arg_command* _command
)
{
    (void)_program;

    return ( (d_internal_math_djin_add(_command,
                                       D_INTERNAL_MATH_DJIN_TYPE,
                                       "TYPE",
                                       "what it is computed in: value, float, "
                                       "double or long_double, in place of "
                                       "math.eval_type",
                                       1)) &&
             (d_internal_math_djin_add(_command,
                                       D_INTERNAL_MATH_DJIN_OPERANDS,
                                       NULL,
                                       "the term, where no block or value "
                                       "gives it, then NAME=VALUE for each "
                                       "of its variables",
                                       -1)) )
           ? D_ARG_OK
           : D_ARG_ERROR_OUT_OF_MEMORY;
}

/**
 * @brief Defines the operand of `simplify` and of `parse`.
 *
 * @param[in]     _program  the program; unused.
 * @param[in,out] _command  the command.
 * @return D_ARG_OK; D_ARG_ERROR_OUT_OF_MEMORY where it was not added.
 */
static
int
d_internal_math_djin_define_rewrite(
    struct dj_cli_program* _program,
    struct dj_arg_command* _command
)
{
    (void)_program;

    return (d_internal_math_djin_add(_command,
                                     D_INTERNAL_MATH_DJIN_OPERANDS,
                                     NULL,
                                     "the term, where no block or value gives "
                                     "it",
                                     1))
           ? D_ARG_OK
           : D_ARG_ERROR_OUT_OF_MEMORY;
}

/**
 * @brief Defines `diff`'s options and operands.
 *
 * @param[in]     _program  the program; unused.
 * @param[in,out] _command  the command.
 * @return D_ARG_OK; D_ARG_ERROR_OUT_OF_MEMORY where one was not added.
 */
static
int
d_internal_math_djin_define_diff(
    struct dj_cli_program* _program,
    struct dj_arg_command* _command
)
{
    (void)_program;

    return ( (d_internal_math_djin_add(_command,
                                       D_INTERNAL_MATH_DJIN_ORDER,
                                       "N",
                                       "how many times; once by default",
                                       1))  &&
             (d_internal_math_djin_add(_command,
                                       D_INTERNAL_MATH_DJIN_VARIABLE,
                                       "NAME",
                                       "the variable, where no operand names "
                                       "it",
                                       1))  &&
             (d_internal_math_djin_add(_command,
                                       D_INTERNAL_MATH_DJIN_OPERANDS,
                                       NULL,
                                       "the term, where no block or value "
                                       "gives it, then the variable, where "
                                       "the term has more than one",
                                       2)) )
           ? D_ARG_OK
           : D_ARG_ERROR_OUT_OF_MEMORY;
}

/**
 * @brief Defines `integrate`'s options and operands.
 *
 * @param[in]     _program  the program; unused.
 * @param[in,out] _command  the command.
 * @return D_ARG_OK; D_ARG_ERROR_OUT_OF_MEMORY where one was not added.
 */
static
int
d_internal_math_djin_define_integrate(
    struct dj_cli_program* _program,
    struct dj_arg_command* _command
)
{
    (void)_program;

    return ( (d_internal_math_djin_add(_command,
                                       D_INTERNAL_MATH_DJIN_FROM,
                                       "TERM",
                                       "the lower bound, inf among them; with "
                                       "--to, the integral between them",
                                       1))  &&
             (d_internal_math_djin_add(_command,
                                       D_INTERNAL_MATH_DJIN_TO,
                                       "TERM",
                                       "the upper bound",
                                       1))  &&
             (d_internal_math_djin_add(_command,
                                       D_INTERNAL_MATH_DJIN_VARIABLE,
                                       "NAME",
                                       "the variable, where no operand names "
                                       "it",
                                       1))  &&
             (d_internal_math_djin_add(_command,
                                       D_INTERNAL_MATH_DJIN_OPERANDS,
                                       NULL,
                                       "the term, where no block or value "
                                       "gives it, then the variable, where "
                                       "the term has more than one",
                                       2)) )
           ? D_ARG_OK
           : D_ARG_ERROR_OUT_OF_MEMORY;
}

// dj_internal_math_djin_commands
//   constant: math's commands, each of which takes the term as a raw block.
static const struct dj_djin_command dj_internal_math_djin_commands[] =
{
    D_DJIN_COMMAND_BLOCK("eval",
                         "evaluate a term, exactly while it can be",
                         d_internal_math_djin_define_eval,
                         d_internal_math_djin_run_eval,
                         D_DJIN_BLOCK_RAW,
                         d_math_djin_block_end),
    D_DJIN_COMMAND_BLOCK("simplify",
                         "simplify a term",
                         d_internal_math_djin_define_rewrite,
                         d_internal_math_djin_run_simplify,
                         D_DJIN_BLOCK_RAW,
                         d_math_djin_block_end),
    D_DJIN_COMMAND_BLOCK("diff",
                         "differentiate a term by a variable",
                         d_internal_math_djin_define_diff,
                         d_internal_math_djin_run_diff,
                         D_DJIN_BLOCK_RAW,
                         d_math_djin_block_end),
    D_DJIN_COMMAND_BLOCK("integrate",
                         "integrate a term by a variable",
                         d_internal_math_djin_define_integrate,
                         d_internal_math_djin_run_integrate,
                         D_DJIN_BLOCK_RAW,
                         d_math_djin_block_end),
    D_DJIN_COMMAND_BLOCK("parse",
                         "read a term and write it back",
                         d_internal_math_djin_define_rewrite,
                         d_internal_math_djin_run_parse,
                         D_DJIN_BLOCK_RAW,
                         d_math_djin_block_end)
};

// dj_internal_math_djin_record
//   object: math's record, its settings the module's, set at the first call.
static struct dj_djin dj_internal_math_djin_record =
    D_DJIN("math",
           D_VERSION_STRING,
           "expressions: evaluated, simplified, differentiated, integrated",
           dj_internal_math_djin_commands,
           sizeof(dj_internal_math_djin_commands) /
               sizeof(dj_internal_math_djin_commands[0]),
           NULL);


//==============================================================================
// 1.  THE RECORD
//==============================================================================

/*
d_math_djin_record
  The static record, its frame the module's settings.
*/
const struct dj_djin*
d_math_djin_record(void)
{
    dj_internal_math_djin_record.settings = d_math_djin();

    return &dj_internal_math_djin_record;
}

/*
d_math_djin_block_end
  The language has no brace, no string and no comment, so braces alone are
counted.
*/
bool
d_math_djin_block_end(
    const char*                 _text,
    size_t                      _length,
    const struct dj_parse_span* _at,
    struct dj_parse_diag_sink*  _diag,
    size_t*                     _end
)
{
    size_t                      depth  = 1u;
    struct dj_parse_diag_report report = {0};

    // each byte, to the brace that closes the block
    for (size_t i = 0u; i < _length; ++i)
    {
        depth += (_text[i] == '{') ? 1u : 0u;
        depth -= (_text[i] == '}') ? 1u : 0u;

        if (depth == 0u)
        {
            *_end = i;

            return true;
        }
    }

    // the text ran out: said, where the block starts
    report.severity = (uint8_t)D_PARSE_SEVERITY_ERROR;
    report.flags    = (uint8_t)D_PARSE_DIAG_FLAG_INCOMPLETE;
    report.domain   = (uint16_t)D_PARSE_DIAG_DOMAIN_EXPR;
    report.code     = (uint16_t)D_PARSE_EXPR_DIAG_UNCLOSED;
    report.message  = "the text ends before the block's closing brace";

    if (_at != NULL)
    {
        report.span = *_at;
    }

    // a null sink takes no report
    if (_diag != NULL)
    {
        (void)d_parse_diag_report(_diag,
                                  &report,
                                  1u);
    }

    return false;
}


#endif  // RE_STD_HAS_INT64
